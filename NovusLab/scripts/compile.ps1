#Requires -Version 5.1
# 别名：与 build.ps1 相同（方便说「编译脚本」）。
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
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$forward = @{
  Config = $Config
  Verbosity = $Verbosity
  HeartbeatSec = $HeartbeatSec
}
if ($Clean) { $forward.Clean = $true }
if ($Smoke) { $forward.Smoke = $true }
if ($NoDeploy) { $forward.NoDeploy = $true }
if ($Run) { $forward.Run = $true }
& (Join-Path $here "build.ps1") @forward
exit $LASTEXITCODE
