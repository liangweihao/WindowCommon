#Requires -Version 5.1
<#
.SYNOPSIS
  From WindowCommon repo root: one-shot NovusLab build (forwards to NovusLab/scripts/build.ps1).

.EXAMPLE
  .\scripts\build-novuslab.ps1
  .\scripts\build-novuslab.ps1 -Clean -Smoke
  .\scripts\build-novuslab.ps1 -Run
  .\scripts\build-novuslab.ps1 -Verbosity n -HeartbeatSec 3
#>
[CmdletBinding()]
param(
  [ValidateSet("Release", "Debug", "RelWithDebInfo")]
  [string]$Config = "Release",
  [switch]$Clean,
  [switch]$Smoke,
  [switch]$NoDeploy,
  [switch]$Run,
  [ValidateSet("q", "m", "n", "d", "diag")]
  [string]$Verbosity = "m",
  [ValidateRange(2, 60)]
  [int]$HeartbeatSec = 5
)

$ErrorActionPreference = "Stop"
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$WcRoot = Split-Path -Parent $ScriptDir
$target = Join-Path $WcRoot "NovusLab\scripts\build.ps1"
if (-not (Test-Path $target)) {
  throw "Missing $target"
}

$forward = @{
  Config = $Config
  Verbosity = $Verbosity
  HeartbeatSec = $HeartbeatSec
}
if ($Clean) { $forward.Clean = $true }
if ($Smoke) { $forward.Smoke = $true }
if ($NoDeploy) { $forward.NoDeploy = $true }
if ($Run) { $forward.Run = $true }

& $target @forward
exit $LASTEXITCODE
