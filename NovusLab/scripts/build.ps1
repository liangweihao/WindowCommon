#Requires -Version 5.1
<#
.SYNOPSIS
  Configure + build NovusLab (Release x64). Loads .local/env.ps1 if present.

.PARAMETER Config
  CMake build config. Default Release.

.PARAMETER Clean
  Remove build/ before configure.

.PARAMETER Run
  Start NovusLab.exe after successful build (uses windeployqt if available).
#>
[CmdletBinding()]
param(
  [ValidateSet("Release", "Debug", "RelWithDebInfo")]
  [string]$Config = "Release",
  [switch]$Clean,
  [switch]$Run
)

$ErrorActionPreference = "Stop"
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$NovusRoot = Split-Path -Parent $ScriptDir
Set-Location $NovusRoot

$envPs1 = Join-Path $NovusRoot ".local\env.ps1"
if (Test-Path $envPs1) {
  . $envPs1
} elseif (-not $env:CMAKE_PREFIX_PATH) {
  Write-Host "Missing .local/env.ps1 and CMAKE_PREFIX_PATH. Run scripts/init-env.ps1 first." -ForegroundColor Red
  exit 1
}

$prefix = $env:NOVUSLAB_QT_PREFIX
if (-not $prefix) { $prefix = ($env:CMAKE_PREFIX_PATH -split ";")[0] }
if (-not (Test-Path $prefix)) {
  Write-Host "Qt prefix not found: $prefix" -ForegroundColor Red
  exit 1
}

$buildDir = Join-Path $NovusRoot "build"
if ($Clean -and (Test-Path $buildDir)) {
  Remove-Item -Recurse -Force $buildDir
}

Write-Host "==> cmake configure (Qt: $prefix)" -ForegroundColor Cyan
& cmake -S $NovusRoot -B $buildDir -G "Visual Studio 17 2022" -A x64 "-DCMAKE_PREFIX_PATH=$prefix"
if ($LASTEXITCODE -ne 0) { throw "cmake configure failed" }

Write-Host "==> cmake build ($Config)" -ForegroundColor Cyan
& cmake --build $buildDir --config $Config --parallel
if ($LASTEXITCODE -ne 0) { throw "cmake build failed" }

$exe = Join-Path $buildDir "$Config\NovusLab.exe"
if (-not (Test-Path $exe)) {
  # Ninja / single-config fallback
  $exe = Join-Path $buildDir "NovusLab.exe"
}
if (-not (Test-Path $exe)) { throw "NovusLab.exe not found under $buildDir" }

Write-Host "==> windeployqt (portable Qt DLLs next to exe)" -ForegroundColor Cyan
$windeploy = Join-Path $prefix "bin\windeployqt.exe"
if (Test-Path $windeploy) {
  & $windeploy --release --no-translations $exe
  if ($LASTEXITCODE -ne 0) { Write-Warning "windeployqt returned $LASTEXITCODE" }
} else {
  Write-Warning "windeployqt not found; set PATH to Qt bin before running"
}

Write-Host "OK: $exe" -ForegroundColor Green

if ($Run) {
  Start-Process $exe
}
