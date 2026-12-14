#Requires -Version 5.1
<#
.SYNOPSIS
  NovusLab 一键配置 + 编译（MSVC x64）+ 可选 smoke / 启动。

.DESCRIPTION
  依赖：先跑 scripts/init-env.ps1（写出 .local/env.ps1），或已设 CMAKE_PREFIX_PATH。
  默认：Visual Studio 2022 生成器 · Release · windeployqt 部署 Qt DLL。

.PARAMETER Config
  Release | Debug | RelWithDebInfo。默认 Release。

.PARAMETER Clean
  删除 build/ 后重新 configure。

.PARAMETER Smoke
  编完跑 nl_scan_smoke（及存在则 nl_engine_smoke）。

.PARAMETER NoDeploy
  跳过 windeployqt（只出 exe、不拷 Qt 运行库）。

.PARAMETER Run
  编完启动 NovusLab.exe。

.EXAMPLE
  .\scripts\build.ps1
  .\scripts\build.ps1 -Clean -Smoke
  .\scripts\build.ps1 -Config Debug -Run
#>
[CmdletBinding()]
param(
  [ValidateSet("Release", "Debug", "RelWithDebInfo")]
  [string]$Config = "Release",
  [switch]$Clean,
  [switch]$Smoke,
  [switch]$NoDeploy,
  [switch]$Run
)

$ErrorActionPreference = "Stop"
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$NovusRoot = Split-Path -Parent $ScriptDir
Set-Location $NovusRoot

function Write-Step([string]$msg) { Write-Host "==> $msg" -ForegroundColor Cyan }
function Write-Ok([string]$msg) { Write-Host "OK: $msg" -ForegroundColor Green }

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
  # 旧 vcxproj 强制 1-byte packing，与新 WinSDK 冲突；用 cl 直编（默认对齐）+ user32。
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
if ($Clean -and (Test-Path $buildDir)) {
  Write-Step "clean build/"
  # 若 exe 被占用，提示结束进程
  Get-Process NovusLab -ErrorAction SilentlyContinue | ForEach-Object {
    Write-Host "结束占用中的 NovusLab PID=$($_.Id)" -ForegroundColor Yellow
    Stop-Process -Id $_.Id -Force -ErrorAction SilentlyContinue
  }
  Start-Sleep -Milliseconds 400
  Remove-Item -Recurse -Force $buildDir
}

Write-Step "cmake configure (Qt: $prefix)"
& cmake -S $NovusRoot -B $buildDir -G "Visual Studio 17 2022" -A x64 "-DCMAKE_PREFIX_PATH=$prefix"
if ($LASTEXITCODE -ne 0) { throw "cmake configure failed" }

Write-Step "cmake build ($Config)"
& cmake --build $buildDir --config $Config --parallel
if ($LASTEXITCODE -ne 0) {
  Write-Host "若 LNK1104 锁文件：先关掉正在跑的 NovusLab.exe 再编。" -ForegroundColor Yellow
  Write-Host "若 RC2135 LibraryLoader：脚本应已预编；检查 third_party/.../LibraryLoader/x64。" -ForegroundColor Yellow
  throw "cmake build failed"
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
  Write-Step "windeployqt"
  $windeploy = Join-Path $prefix "bin\windeployqt.exe"
  if (Test-Path $windeploy) {
    $wdArgs = @("--no-translations", $exe)
    if ($Config -eq "Debug") { $wdArgs = @("--debug", "--no-translations", $exe) }
    else { $wdArgs = @("--release", "--no-translations", $exe) }
    & $windeploy @wdArgs
    if ($LASTEXITCODE -ne 0) { Write-Warning "windeployqt returned $LASTEXITCODE" }
  } else {
    Write-Warning "未找到 windeployqt: $windeploy"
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
