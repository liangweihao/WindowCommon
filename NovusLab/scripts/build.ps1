#Requires -Version 5.1
<#
.SYNOPSIS
  NovusLab 一键配置 + 编译（MSVC x64）+ 可选 smoke / 启动。

.DESCRIPTION
  依赖：先跑 scripts/init-env.ps1（写出 .local/env.ps1），或已设 CMAKE_PREFIX_PATH。
  默认增量：有 CMakeCache 则跳过 configure；只编 NovusLab 目标；Qt 已部署则跳过 windeployqt。
  编译阶段心跳轻量（读日志尾，不扫整个 build/）。

.PARAMETER Config
  Release | Debug | RelWithDebInfo。默认 Release。

.PARAMETER Clean
  删除 build/ 后重新 configure。

.PARAMETER Configure
  强制再跑 cmake configure（不删 build/）。换 Qt / 改 CMakeLists 时用。

.PARAMETER All
  编 ALL_BUILD（含 smoke 等），而不是只编 NovusLab。

.PARAMETER Target
  指定 cmake --target（默认 NovusLab；-All 时忽略）。

.PARAMETER Smoke
  编完跑 nl_scan_smoke（及存在则 nl_engine_smoke）；会一并编对应 smoke 目标。

.PARAMETER NoDeploy
  跳过 windeployqt（只出 exe、不拷 Qt 运行库）。

.PARAMETER ForceDeploy
  即使旁路已有 Qt DLL 也强制 windeployqt。

.PARAMETER Run
  编完启动 NovusLab.exe。

.PARAMETER Verbosity
  MSBuild 详细度：q|m|n|d|diag。默认 m（minimal，有文件名）。

.PARAMETER HeartbeatSec
  心跳间隔秒数。默认 5。

.EXAMPLE
  .\scripts\build.ps1
  .\scripts\build.ps1 -Clean -Smoke
  .\scripts\build.ps1 -Configure
  .\scripts\build.ps1 -All
  .\scripts\build.ps1 -Config Debug -Run
  .\scripts\build.ps1 -Verbosity n -HeartbeatSec 3
#>
[CmdletBinding()]
param(
  [ValidateSet("Release", "Debug", "RelWithDebInfo")]
  [string]$Config = "Release",
  [switch]$Clean,
  [switch]$Configure,
  [switch]$All,
  [string]$Target = "NovusLab",
  [switch]$Smoke,
  [switch]$NoDeploy,
  [switch]$ForceDeploy,
  [switch]$Run,
  [ValidateSet("q", "m", "n", "d", "diag")]
  [string]$Verbosity = "m",
  [ValidateRange(2, 60)]
  [int]$HeartbeatSec = 5
)

$ErrorActionPreference = "Stop"
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$NovusRoot = Split-Path -Parent $ScriptDir
Set-Location $NovusRoot

function Write-Step([string]$msg) {
  $ts = Get-Date -Format "HH:mm:ss"
  Write-Host "[$ts] ==> $msg" -ForegroundColor Cyan
}
function Write-Ok([string]$msg) {
  $ts = Get-Date -Format "HH:mm:ss"
  Write-Host "[$ts] OK: $msg" -ForegroundColor Green
}
function Write-Info([string]$msg) {
  $ts = Get-Date -Format "HH:mm:ss"
  Write-Host "[$ts] -- $msg" -ForegroundColor DarkGray
}

# --- env ---
$envPs1 = Join-Path $NovusRoot ".local\env.ps1"
if (Test-Path $envPs1) {
  . $envPs1
} elseif (-not $env:CMAKE_PREFIX_PATH) {
  Write-Host "缺少 .local/env.ps1 且未设 CMAKE_PREFIX_PATH。" -ForegroundColor Red
  Write-Host "请先: powershell -ExecutionPolicy Bypass -File .\scripts\init-env.ps1" -ForegroundColor Yellow
  exit 1
}

$prefix = $env:NOVUSLAB_QT_PREFIX
if (-not $prefix) { $prefix = ($env:CMAKE_PREFIX_PATH -split ";")[0] }
if (-not (Test-Path $prefix)) {
  Write-Host "Qt prefix 不存在: $prefix" -ForegroundColor Red
  exit 1
}

if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) {
  Write-Host "找不到 cmake。请安装 Kitware CMake 并加入 PATH。" -ForegroundColor Red
  exit 1
}

function Import-MsVcEnv {
  # 普通 PowerShell 没有 INCLUDE/LIB；Ninja 直接调 cl 会 C1083 Windows.h / stddef.h
  if ($env:INCLUDE -and ($env:INCLUDE -match 'Windows Kits|MSVC')) {
    Write-Info "MSVC env 已就绪（INCLUDE 含 Windows Kits/MSVC）"
    return
  }
  $vcvars = $env:VCVARS64
  if (-not $vcvars -or -not (Test-Path $vcvars)) {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"
    $vsPath = $null
    if (Test-Path $vswhere) {
      $vsPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    }
    $candidates = @()
    if ($vsPath) { $candidates += (Join-Path $vsPath "VC\Auxiliary\Build\vcvars64.bat") }
    $candidates += @(
      "${env:ProgramFiles(x86)}\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat",
      "${env:ProgramFiles}\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat",
      "${env:ProgramFiles(x86)}\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat",
      "${env:ProgramFiles}\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat",
      "E:\VS\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
    )
    foreach ($c in $candidates) {
      if ($c -and (Test-Path $c)) { $vcvars = $c; break }
    }
  }
  if (-not $vcvars -or -not (Test-Path $vcvars)) {
    throw "找不到 vcvars64.bat。请装 VS 2022 C++ 工具集，或设 VCVARS64=完整路径。"
  }
  Write-Step "import MSVC env: $vcvars"
  $tmp = [System.IO.Path]::GetTempFileName()
  cmd.exe /c "`"$vcvars`" >nul && set > `"$tmp`""
  if (-not (Test-Path $tmp)) { throw "vcvars64 未能写出环境变量" }
  Get-Content $tmp | ForEach-Object {
    if ($_ -match '^(.*?)=(.*)$') {
      $name = $Matches[1]
      $val = $Matches[2]
      if ($name -and ($name -notmatch '^\(')) {
        Set-Item -Path "Env:$name" -Value $val
      }
    }
  }
  Remove-Item -Force $tmp -ErrorAction SilentlyContinue
  if (-not $env:INCLUDE) {
    throw "vcvars64 导入后仍无 INCLUDE。检查 C++ 工作负载是否完整。"
  }
  Write-Ok "MSVC INCLUDE 已导入"
}

Import-MsVcEnv

# TitanEngine.rc 嵌入 LibraryLoader.exe；缺 x64 会导致 RC2135。
function Ensure-LibraryLoader {
  $llRoot = Join-Path $NovusRoot "..\third_party\novus_engine\TitanEngine\TitanEngineLoaders\LibraryLoader"
  $llRoot = [System.IO.Path]::GetFullPath($llRoot)
  $x64Exe = Join-Path $llRoot "x64\LibraryLoader.exe"
  $x32Exe = Join-Path $llRoot "x32\LibraryLoader.exe"
  if ((Test-Path $x64Exe) -and (Test-Path $x32Exe)) {
    return
  }
  $src = Join-Path $llRoot "LibraryLoader.cpp"
  if (-not (Test-Path $src)) {
    Write-Warning "未找到 LibraryLoader.cpp: $src"
    return
  }
  Write-Step "ensure Titan LibraryLoader (RC embed)"
  $vswhere = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"
  $vsPath = $null
  if (Test-Path $vswhere) {
    $vsPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
  }
  if (-not $vsPath) {
    throw "缺 LibraryLoader.exe 且找不到 VS/BuildTools。请安装 MSVC 工具集。"
  }
  $vcvars64 = Join-Path $vsPath "VC\Auxiliary\Build\vcvars64.bat"
  $vcvars32 = Join-Path $vsPath "VC\Auxiliary\Build\vcvars32.bat"
  New-Item -ItemType Directory -Force -Path (Join-Path $llRoot "x64") | Out-Null
  New-Item -ItemType Directory -Force -Path (Join-Path $llRoot "x32") | Out-Null
  if (-not (Test-Path $x64Exe)) {
    if (-not (Test-Path $vcvars64)) { throw "找不到 vcvars64.bat" }
    $cmd = "call `"$vcvars64`" >nul && cd /d `"$llRoot`" && cl /nologo /O1 /MT /DWIN32 /DNDEBUG /D_CONSOLE `"$src`" /Fe:`"x64\LibraryLoader.exe`" /link /SUBSYSTEM:CONSOLE user32.lib"
    cmd.exe /c $cmd
    if ($LASTEXITCODE -ne 0 -or -not (Test-Path $x64Exe)) {
      throw "LibraryLoader x64 编译失败（TitanEngine.rc 需要 x64\LibraryLoader.exe）"
    }
  }
  if (-not (Test-Path $x32Exe)) {
    if (Test-Path $vcvars32) {
      $cmd32 = "call `"$vcvars32`" >nul && cd /d `"$llRoot`" && cl /nologo /O1 /MT /DWIN32 /DNDEBUG /D_CONSOLE `"$src`" /Fe:`"x32\LibraryLoader.exe`" /link /SUBSYSTEM:CONSOLE user32.lib"
      cmd.exe /c $cmd32
      if ($LASTEXITCODE -ne 0 -or -not (Test-Path $x32Exe)) {
        Write-Warning "LibraryLoader Win32 未产出；若随后 RC2135 再处理 x32"
      }
    }
  }
}

Ensure-LibraryLoader

$buildDir = Join-Path $NovusRoot "build"

# 增量前先解开 LNK1104：正在跑的 exe 会锁输出文件
Get-Process NovusLab -ErrorAction SilentlyContinue | ForEach-Object {
  Write-Host "结束占用中的 NovusLab PID=$($_.Id)" -ForegroundColor Yellow
  Stop-Process -Id $_.Id -Force -ErrorAction SilentlyContinue
  Start-Sleep -Milliseconds 400
}

if ($Clean -and (Test-Path $buildDir)) {
  Write-Step "clean build/"
  Remove-Item -Recurse -Force $buildDir
}

$cacheFile = Join-Path $buildDir "CMakeCache.txt"
$needConfigure = $Clean -or $Configure -or -not (Test-Path $cacheFile)
if (-not $needConfigure -and (Test-Path $cacheFile)) {
  $cachedPrefix = $null
  try {
    $hit = Select-String -Path $cacheFile -Pattern '^CMAKE_PREFIX_PATH:PATH=(.+)$' |
      Select-Object -First 1
    if ($hit) { $cachedPrefix = $hit.Matches[0].Groups[1].Value.Trim() }
  } catch {}
  if ($cachedPrefix -and ($cachedPrefix -ne $prefix)) {
    Write-Info "Qt prefix 变了 ($cachedPrefix → $prefix)，强制 configure"
    $needConfigure = $true
  }
}

if ($needConfigure) {
  Write-Step "cmake configure (Qt: $prefix)"
  Write-Info "S=$NovusRoot"
  Write-Info "B=$buildDir  Config=$Config"
  & cmake -S $NovusRoot -B $buildDir -G "Visual Studio 17 2022" -A x64 "-DCMAKE_PREFIX_PATH=$prefix"
  if ($LASTEXITCODE -ne 0) { throw "cmake configure failed" }
} else {
  Write-Step "skip configure（已有 CMakeCache · 增量）"
  Write-Info "换 Qt / 改 CMakeLists 请加 -Configure；要全清用 -Clean"
}

$buildTargets = @()
if ($All) {
  $buildTargets = @()  # cmake 默认 ALL_BUILD
} else {
  $buildTargets = @($Target)
  if ($Smoke) {
    foreach ($t in @("nl_scan_smoke", "nl_engine_smoke")) {
      if ($buildTargets -notcontains $t) { $buildTargets += $t }
    }
  }
}
$targetLabel = if ($All -or $buildTargets.Count -eq 0) { "ALL_BUILD" } else { ($buildTargets -join ", ") }
Write-Info "B=$buildDir  Config=$Config  Target=$targetLabel  Verbosity=$Verbosity  Heartbeat=${HeartbeatSec}s"

function Invoke-CmakeBuildWithHeartbeat {
  param(
    [string]$BuildDir,
    [string]$Configuration,
    [string]$MsbuildVerbosity,
    [int]$BeatSec,
    [string[]]$Targets
  )

  $logPath = Join-Path $BuildDir "last-build.log"
  if (Test-Path $logPath) { Remove-Item -Force $logPath -ErrorAction SilentlyContinue }

  Write-Step "cmake build ($Configuration) — 心跳每 ${BeatSec}s；完整日志: $logPath"
  Write-Info "大文件（如 MainWindow.cpp）单编译单元可能静默 1～3 分钟，属正常"
  Write-Info "若 LNK1104：先关掉正在跑的 NovusLab.exe"

  $sw = [System.Diagnostics.Stopwatch]::StartNew()
  $argList = New-Object System.Collections.Generic.List[string]
  [void]$argList.Add("--build"); [void]$argList.Add($BuildDir)
  [void]$argList.Add("--config"); [void]$argList.Add($Configuration)
  [void]$argList.Add("--parallel")
  foreach ($t in $Targets) {
    if ([string]::IsNullOrWhiteSpace($t)) { continue }
    [void]$argList.Add("--target"); [void]$argList.Add($t)
  }
  # MSBuild 专用开关；Ninja/NMake 传 /nologo 会变成 unknown target
  $gen = ""
  $cacheFile = Join-Path $BuildDir "CMakeCache.txt"
  if (Test-Path $cacheFile) {
    $genLine = Select-String -Path $cacheFile -Pattern '^CMAKE_GENERATOR:INTERNAL=(.+)$' |
      Select-Object -First 1
    if ($genLine) { $gen = $genLine.Matches[0].Groups[1].Value }
  }
  $isMsbuild = $gen -match 'Visual Studio|MSBuild'
  if ($isMsbuild) {
    [void]$argList.Add("--")
    [void]$argList.Add("/nologo")
    [void]$argList.Add("/v:$MsbuildVerbosity")
    [void]$argList.Add("/m")
    [void]$argList.Add("/consoleloggerparameters:ShowTimestamp;Summary;ForceNoAlign")
  } elseif ($gen) {
    Write-Info "generator=$gen · 跳过 MSBuild /nologo 等透传参数"
  }

  $stdoutPath = Join-Path $BuildDir "last-build.stdout.log"
  $stderrPath = Join-Path $BuildDir "last-build.stderr.log"
  foreach ($f in @($stdoutPath, $stderrPath)) {
    if (Test-Path $f) { Remove-Item -Force $f -ErrorAction SilentlyContinue }
  }

  $proc = Start-Process -FilePath "cmake" `
    -ArgumentList $argList.ToArray() `
    -WorkingDirectory $NovusRoot `
    -NoNewWindow `
    -PassThru `
    -RedirectStandardOutput $stdoutPath `
    -RedirectStandardError $stderrPath

  # 轻量心跳：只读日志尾，不递归扫整个 build/（扫盘会拖慢增量）
  $probeDirs = @(
    (Join-Path $BuildDir "NovusLab.dir\$Configuration"),
    (Join-Path $BuildDir "$Configuration")
  )
  $lastObjName = ""
  while (-not $proc.HasExited) {
    Start-Sleep -Seconds $BeatSec
    $elapsed = $sw.Elapsed.ToString("mm\:ss")

    $newest = $null
    foreach ($pd in $probeDirs) {
      if (-not (Test-Path $pd)) { continue }
      try {
        $cand = Get-ChildItem -Path $pd -File -ErrorAction SilentlyContinue |
          Where-Object { $_.Extension -match '\.(obj|exe|pdb|lib)$' } |
          Sort-Object LastWriteTime -Descending |
          Select-Object -First 1
        if ($cand -and (-not $newest -or $cand.LastWriteTime -gt $newest.LastWriteTime)) {
          $newest = $cand
        }
      } catch {}
    }

    $objInfo = "(waiting)"
    if ($newest) {
      $age = [int]((Get-Date) - $newest.LastWriteTime).TotalSeconds
      $objInfo = "$($newest.Name)  (+${age}s)"
      if ($newest.Name -ne $lastObjName) {
        $lastObjName = $newest.Name
        Write-Host "[$elapsed] * 产物更新: $($newest.Name)" -ForegroundColor Yellow
      }
    }

    $tailBits = @()
    foreach ($lf in @($stdoutPath, $stderrPath)) {
      if (-not (Test-Path $lf)) { continue }
      try {
        $lines = Get-Content -Path $lf -Tail 6 -ErrorAction SilentlyContinue
        if ($lines) { $tailBits += $lines }
      } catch {}
    }
    $tailText = ($tailBits | Select-Object -Last 3) -join " | "
    if ($tailText.Length -gt 160) { $tailText = $tailText.Substring($tailText.Length - 160) }

    Write-Host "[$elapsed] ... 仍在编译  last=$objInfo" -ForegroundColor DarkCyan
    if ($tailText) {
      Write-Host "         log: $tailText" -ForegroundColor DarkGray
    }
  }

  if (-not $proc.HasExited) { $proc.WaitForExit() }
  # Start-Process 偶发 ExitCode=$null；null -ne 0 在 PS 里为 $true，会误报失败
  $code = 0
  try {
    if ($null -ne $proc.ExitCode) { $code = [int]$proc.ExitCode }
  } catch {
    $code = 1
  }
  $sw.Stop()

  # 合并日志
  $combined = New-Object System.Text.StringBuilder
  [void]$combined.AppendLine("=== stdout ===")
  if (Test-Path $stdoutPath) { [void]$combined.AppendLine((Get-Content $stdoutPath -Raw -ErrorAction SilentlyContinue)) }
  [void]$combined.AppendLine("=== stderr ===")
  if (Test-Path $stderrPath) { [void]$combined.AppendLine((Get-Content $stderrPath -Raw -ErrorAction SilentlyContinue)) }
  Set-Content -Path $logPath -Value $combined.ToString() -Encoding UTF8

  # 若 ExitCode 异常为空，用产物/日志二次判定
  if ($code -eq 0) {
    $exeProbe = @(
      (Join-Path $BuildDir "$Configuration\NovusLab.exe"),
      (Join-Path $BuildDir "NovusLab.exe")
    ) | Where-Object { Test-Path $_ } | Select-Object -First 1
    $logText = ""
    if (Test-Path $stdoutPath) {
      $logText = Get-Content $stdoutPath -Raw -ErrorAction SilentlyContinue
    }
    $errText = $logText
    if (Test-Path $stderrPath) {
      $errText += "`n" + (Get-Content $stderrPath -Raw -ErrorAction SilentlyContinue)
    }
    $hasError = $false
    if ($errText -match '(?i)\berror\s+C\d{4}\b|\berror\s+LNK\d{4}\b|:\s*error\s|ninja:\s*error:') {
      $hasError = $true
    }
    if ($hasError) {
      Write-Info "ExitCode 为空/0，但日志含 error — 按失败处理"
      $code = 1
    } elseif (-not $exeProbe) {
      Write-Info "ExitCode 为空/0，但未找到 NovusLab.exe — 按失败处理"
      $code = 1
    } else {
      Write-Info ("产物确认: {0}" -f $exeProbe)
    }
  }

  Write-Info ("编译进程结束 exit={0} 耗时 {1}" -f $code, $sw.Elapsed.ToString("mm\:ss"))

  if ($code -ne 0) {
    Write-Host "---- 最近错误线索（stderr/stdout 尾部）----" -ForegroundColor Red
    if (Test-Path $stderrPath) {
      Get-Content $stderrPath -Tail 40 -ErrorAction SilentlyContinue | ForEach-Object {
        if ($_ -match "error |错误|fatal|LNK|C[0-9]{4}") {
          Write-Host $_ -ForegroundColor Red
        } else {
          Write-Host $_ -ForegroundColor DarkYellow
        }
      }
    }
    if (Test-Path $stdoutPath) {
      Get-Content $stdoutPath -Tail 60 -ErrorAction SilentlyContinue |
        Where-Object { $_ -match "error |错误|fatal|LNK|C[0-9]{4}" } |
        Select-Object -Last 20 |
        ForEach-Object { Write-Host $_ -ForegroundColor Red }
    }
    Write-Host "完整日志: $logPath" -ForegroundColor Yellow
  }

  return $code
}

$buildExit = Invoke-CmakeBuildWithHeartbeat -BuildDir $buildDir -Configuration $Config `
  -MsbuildVerbosity $Verbosity -BeatSec $HeartbeatSec -Targets $buildTargets
if ($buildExit -ne 0) {
  Write-Host "若 LNK1104 锁文件：先关掉正在跑的 NovusLab.exe 再编。" -ForegroundColor Yellow
  Write-Host "若 RC2135 LibraryLoader：脚本应已预编；检查 third_party/.../LibraryLoader/x64。" -ForegroundColor Yellow
  throw "cmake build failed (exit $buildExit)"
}

function Find-Exe([string]$name) {
  $candidates = @(
    (Join-Path $buildDir "$Config\$name"),
    (Join-Path $buildDir $name),
    (Join-Path $buildDir "novus_scan\$Config\$name"),
    (Join-Path $buildDir "novus_engine\$Config\$name")
  )
  foreach ($c in $candidates) {
    if (Test-Path $c) { return $c }
  }
  return $null
}

$exe = Find-Exe "NovusLab.exe"
if (-not $exe) { throw "NovusLab.exe not found under $buildDir" }

if (-not $NoDeploy) {
  $exeDir = Split-Path -Parent $exe
  $qtCoreHint = @(
    (Join-Path $exeDir "Qt6Core.dll"),
    (Join-Path $exeDir "Qt5Core.dll")
  ) | Where-Object { Test-Path $_ } | Select-Object -First 1
  if ($qtCoreHint -and -not $ForceDeploy) {
    Write-Step "skip windeployqt（已有 $(Split-Path -Leaf $qtCoreHint)；要强制用 -ForceDeploy）"
  } else {
    Write-Step "windeployqt"
    $windeploy = Join-Path $prefix "bin\windeployqt.exe"
    if (Test-Path $windeploy) {
      if ($Config -eq "Debug") { $wdArgs = @("--debug", "--no-translations", $exe) }
      else { $wdArgs = @("--release", "--no-translations", $exe) }
      & $windeploy @wdArgs
      if ($LASTEXITCODE -ne 0) { Write-Warning "windeployqt returned $LASTEXITCODE" }
    } else {
      Write-Warning "未找到 windeployqt: $windeploy"
    }
  }
}

Write-Ok $exe

if ($Smoke) {
  Write-Step "smoke"
  $scanSmoke = Find-Exe "nl_scan_smoke.exe"
  if ($scanSmoke) {
    & $scanSmoke
    if ($LASTEXITCODE -ne 0) { throw "nl_scan_smoke failed: $LASTEXITCODE" }
    Write-Ok "nl_scan_smoke"
  } else {
    Write-Warning "nl_scan_smoke.exe 未找到，跳过"
  }
  $engSmoke = Find-Exe "nl_engine_smoke.exe"
  if ($engSmoke) {
    & $engSmoke
    if ($LASTEXITCODE -ne 0) { Write-Warning "nl_engine_smoke exit $LASTEXITCODE" }
    else { Write-Ok "nl_engine_smoke" }
  }
}

if ($Run) {
  Write-Step "launch"
  Start-Process $exe
}
