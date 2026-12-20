# Sparse-fetch Apache-2.0 Ghidra decompiler subset (via Fathom's trimmed tree + MSVC stoull fix).
# Usage: pwsh -File fetch-ghidra.ps1
$ErrorActionPreference = "Stop"
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$dest = Join-Path $here "ghidra"
$tmp = Join-Path $env:TEMP ("fathom-ghidra-sparse-" + [guid]::NewGuid().ToString("n"))
try {
  git clone --depth 1 --filter=blob:none --sparse https://github.com/EGKrb/Fathom.git $tmp
  Push-Location $tmp
  git sparse-checkout set --cone decompiler/third_party/ghidra
  $commit = (git rev-parse HEAD).Trim()
  Pop-Location
  if (Test-Path $dest) { Remove-Item -Recurse -Force $dest }
  Copy-Item -Recurse (Join-Path $tmp "decompiler\third_party\ghidra") $dest
  @"
source=https://github.com/EGKrb/Fathom
path=decompiler/third_party/ghidra
commit=$commit
date=$(Get-Date -Format yyyy-MM-dd)
note=Apache-2.0 Ghidra decompiler+zlib+x86 languages subset (FATHOM.md). Lab adapter is original; no Fathom GPL plugin.
msvc_fix=slghscan stoull (documented in FATHOM.md)
"@ | Set-Content -Encoding utf8 (Join-Path $here "VENDOR_SOURCE.txt")
  Write-Host "OK -> $dest (commit $commit)"
}
finally {
  if (Test-Path $tmp) { Remove-Item -Recurse -Force $tmp -ErrorAction SilentlyContinue }
}
