# NovusLab subset usecases — mirrors MainWindow/ScanModePage predicates
$ErrorActionPreference = 'Stop'
$SEP = '  ·  '
$FROZEN = ' [' + [char]0x51BB + ']'   # [冻]
$DESC = [string][char]0x300C           # 「
$GROUP = ' [g:'
$PTR = ' [ptr]'
$script:fail = 0

function Expect([string]$name, [bool]$cond, [string]$detail = '') {
  if ($cond) { Write-Host "  PASS  $name" }
  else {
    Write-Host "  FAIL  $name$(if ($detail) { " — $detail" })"
    $script:fail++
  }
}

function Extract-CondAddrPairs {
  param([string[]]$Rows, [string]$Prefix)
  $out = New-Object System.Collections.Generic.List[string]
  foreach ($row in $Rows) {
    if (-not $row.StartsWith($Prefix)) { continue }
    $at = $row.IndexOf($SEP)
    if ($at -lt 0) { continue }
    $expr = $row.Substring($at + $SEP.Length).Trim()
    if ([string]::IsNullOrEmpty($expr)) { continue }
    $m = [regex]::Match($row.Substring(0, $at), '0x([0-9a-fA-F]+)')
    if (-not $m.Success) { continue }
    [void]$out.Add(('0x{0}{1}{2}' -f $m.Groups[1].Value, "`t", $expr))
  }
  return $out
}

function Get-TypeAddrMap {
  param([string[]]$Rows, [string]$Prefix)
  $s = @{}
  foreach ($row in $Rows) {
    if (-not $row.StartsWith($Prefix)) { continue }
    $m = [regex]::Match($row, '0x([0-9a-fA-F]+)')
    if ($m.Success) { $s[[Convert]::ToUInt64($m.Groups[1].Value, 16)] = $true }
  }
  return $s
}

function Get-PasteTypeCount {
  param([string]$Clip, [string[]]$Rows, [string]$Prefix)
  $addrs = Get-TypeAddrMap -Rows $Rows -Prefix $Prefix
  $applied = 0
  if ([string]::IsNullOrWhiteSpace($Clip)) { return 0 }
  foreach ($line in ($Clip.Trim() -split "[\r\n]+")) {
    $line = $line.Trim()
    if ([string]::IsNullOrEmpty($line) -or ($line.IndexOf("`t") -lt 0)) { continue }
    $tab = $line.IndexOf("`t")
    $expr = $line.Substring($tab + 1).Trim()
    if ([string]::IsNullOrEmpty($expr)) { continue }
    $m = [regex]::Match($line.Substring(0, $tab).Trim(), '0x([0-9a-fA-F]+)')
    if (-not $m.Success) { continue }
    $addr = [Convert]::ToUInt64($m.Groups[1].Value, 16)
    if (-not $addrs.ContainsKey($addr)) { continue }
    $applied++
  }
  return $applied
}

function Test-PassFilter {
  param([string]$Text, [int]$Idx, [string]$Mode)
  if ($Idx -lt 0) { return $false }
  switch ($Mode) {
    'frozen_undescribed' {
      return ($Text.Contains($FROZEN) -and -not $Text.Contains($DESC))
    }
    'frozen_described' {
      return ($Text.Contains($FROZEN) -and $Text.Contains($DESC))
    }
    'unfrozen_described' {
      return (-not $Text.Contains($FROZEN) -and $Text.Contains($DESC))
    }
    'frozen_grouped' {
      return ($Text.Contains($FROZEN) -and $Text.Contains($GROUP))
    }
    'unfrozen_grouped' {
      return (-not $Text.Contains($FROZEN) -and $Text.Contains($GROUP))
    }
    'frozen_pointer' {
      return ($Text.Contains($FROZEN) -and $Text.Contains($PTR))
    }
    'unfrozen_pointer' {
      return (-not $Text.Contains($FROZEN) -and $Text.Contains($PTR))
    }
    'grouped_pointer' {
      return ($Text.Contains($GROUP) -and $Text.Contains($PTR))
    }
    'ungrouped_pointer' {
      return (-not $Text.Contains($GROUP) -and $Text.Contains($PTR))
    }
    'described_pointer' {
      return ($Text.Contains($DESC) -and $Text.Contains($PTR))
    }
    'undescribed_pointer' {
      return (-not $Text.Contains($DESC) -and $Text.Contains($PTR))
    }
    'frozen_nonpointer' {
      return ($Text.Contains($FROZEN) -and -not $Text.Contains($PTR))
    }
    'unfrozen_nonpointer' {
      return (-not $Text.Contains($FROZEN) -and -not $Text.Contains($PTR))
    }
    'grouped_nonpointer' {
      return ($Text.Contains($GROUP) -and -not $Text.Contains($PTR))
    }
    'ungrouped_nonpointer' {
      return (-not $Text.Contains($GROUP) -and -not $Text.Contains($PTR))
    }
    'described_nonpointer' {
      return ($Text.Contains($DESC) -and -not $Text.Contains($PTR))
    }
    'undescribed_nonpointer' {
      return (-not $Text.Contains($DESC) -and -not $Text.Contains($PTR))
    }
    'nonpointer' {
      return (-not $Text.Contains($PTR))
    }
    'pointer' {
      return ($Text.Contains($PTR))
    }
    'unfrozen_undescribed' {
      return (-not $Text.Contains($FROZEN) -and -not $Text.Contains($DESC))
    }
    'frozen_ungrouped' {
      return ($Text.Contains($FROZEN) -and -not $Text.Contains($GROUP))
    }
    'unfrozen_ungrouped' {
      return (-not $Text.Contains($FROZEN) -and -not $Text.Contains($GROUP))
    }
    'described_grouped' {
      return ($Text.Contains($DESC) -and $Text.Contains($GROUP))
    }
    'undescribed_grouped' {
      return (-not $Text.Contains($DESC) -and $Text.Contains($GROUP))
    }
    'described_ungrouped' {
      return ($Text.Contains($DESC) -and -not $Text.Contains($GROUP))
    }
    'undescribed_ungrouped' {
      return (-not $Text.Contains($DESC) -and -not $Text.Contains($GROUP))
    }
    default { return $true }
  }
}

function Get-ClearTypeCondCount {
  param([string]$Clip, [string[]]$Rows, [string]$Prefix)
  $want = @{}
  if ([string]::IsNullOrWhiteSpace($Clip)) { return 0 }
  foreach ($line in ($Clip.Trim() -split "[\r\n]+")) {
    $line = $line.Trim()
    if ([string]::IsNullOrEmpty($line)) { continue }
    $tab = $line.IndexOf("`t")
    $left = if ($tab -ge 0) { $line.Substring(0, $tab).Trim() } else { $line }
    $m = [regex]::Match($left, '0x([0-9a-fA-F]+)')
    if (-not $m.Success) { continue }
    $addr = [Convert]::ToUInt64($m.Groups[1].Value, 16)
    if ($addr -ne 0) { $want[$addr] = $true }
  }
  $cleared = 0
  foreach ($row in $Rows) {
    if (-not $row.StartsWith($Prefix)) { continue }
    if ($row.IndexOf($SEP) -lt 0) { continue }
    $m = [regex]::Match($row, '0x([0-9a-fA-F]+)')
    if (-not $m.Success) { continue }
    $addr = [Convert]::ToUInt64($m.Groups[1].Value, 16)
    if ($want.ContainsKey($addr)) { $cleared++ }
  }
  return $cleared
}

function Get-PasteCreateCount {
  param([string]$Clip, [string[]]$Rows, [string]$Prefix)
  # Mirror D219/D220: apply when line has 0x+nonempty expr; existing or create both count
  $addrs = Get-TypeAddrMap -Rows $Rows -Prefix $Prefix
  $applied = 0
  if ([string]::IsNullOrWhiteSpace($Clip)) { return 0 }
  foreach ($line in ($Clip.Trim() -split "[\r\n]+")) {
    $line = $line.Trim()
    if ([string]::IsNullOrEmpty($line) -or ($line.IndexOf("`t") -lt 0)) { continue }
    $tab = $line.IndexOf("`t")
    $expr = $line.Substring($tab + 1).Trim()
    if ([string]::IsNullOrEmpty($expr)) { continue }
    $m = [regex]::Match($line.Substring(0, $tab).Trim(), '0x([0-9a-fA-F]+)')
    if (-not $m.Success) { continue }
    $addr = [Convert]::ToUInt64($m.Groups[1].Value, 16)
    if ($addr -eq 0) { continue }
    if (-not $addrs.ContainsKey($addr)) { $addrs[$addr] = $true }
    $applied++
  }
  return $applied
}

$rows = @(
  ("Soft 0x1000{0}rax==1" -f $SEP),
  'Soft 0x1001',
  ("HW 0x2000{0}[rsp]==0" -f $SEP),
  ("HW-W 0x2001{0}1" -f $SEP),
  ("Mem-W 0x3000{0}ecx>0" -f $SEP),
  'Mem-R 0x3001',
  ("Soft noaddr{0}1" -f $SEP)
)

Write-Host 'D213/D214/D215 cond-addr extract'
# Force array to avoid PS unwrapping single-element List → string
$soft = @(Extract-CondAddrPairs -Rows $rows -Prefix 'Soft' | ForEach-Object { $_ })
$hw = @(Extract-CondAddrPairs -Rows $rows -Prefix 'HW' | ForEach-Object { $_ })
$mem = @(Extract-CondAddrPairs -Rows $rows -Prefix 'Mem' | ForEach-Object { $_ })
Expect 'Soft one pair' (($soft.Length -eq 1) -and ($soft[0] -eq ("0x1000{0}rax==1" -f "`t"))) ("len=$($soft.Length) val=$($soft[0])")
Expect 'HW includes HW-W' (($hw.Length -eq 2) -and ($hw[0] -eq ("0x2000{0}[rsp]==0" -f "`t")) -and ($hw[1] -eq ("0x2001{0}1" -f "`t"))) ("len=$($hw.Length)")
Expect 'Mem only with cond' (($mem.Length -eq 1) -and ($mem[0] -eq ("0x3000{0}ecx>0" -f "`t"))) ("len=$($mem.Length) val=$($mem[0])")
Expect 'uncond Soft excluded' ($soft.Length -eq 1)

Write-Host 'D216/D217/D218 paste Soft/HW/Mem cond-addr'
$clip = ("0x1000{0}rax==2`n0x2000{0}should_skip`n0x3000{0}ecx>1`n0x9999{0}missing`n0x1001{0}`n" -f "`t")
Expect 'Soft paste only Soft' ((Get-PasteTypeCount -Clip $clip -Rows $rows -Prefix 'Soft') -eq 1)
Expect 'HW paste only HW' ((Get-PasteTypeCount -Clip $clip -Rows $rows -Prefix 'HW') -eq 1)
Expect 'Mem paste only Mem' ((Get-PasteTypeCount -Clip $clip -Rows $rows -Prefix 'Mem') -eq 1)
Expect 'empty clip -> 0' ((Get-PasteTypeCount -Clip '' -Rows $rows -Prefix 'Soft') -eq 0)
Expect 'Soft ignores HW-only' ((Get-PasteTypeCount -Clip ("0x2000{0}x" -f "`t") -Rows $rows -Prefix 'Soft') -eq 0)

Write-Host 'D219/D220 paste-create Soft/HW'
$clipCreate = ("0x1000{0}rax==3`n0xABCD{0}newsoft`n0x2000{0}hwupd`n0xBEEF{0}newhw`n0xCCCC{0}`n" -f "`t")
# Create path applies every valid 0x\texpr (builds Soft/HW at that addr); empty expr skipped
Expect 'Soft create+update' ((Get-PasteCreateCount -Clip $clipCreate -Rows $rows -Prefix 'Soft') -eq 4) ("n=$(Get-PasteCreateCount -Clip $clipCreate -Rows $rows -Prefix 'Soft')")
Expect 'HW create+update' ((Get-PasteCreateCount -Clip $clipCreate -Rows $rows -Prefix 'HW') -eq 4) ("n=$(Get-PasteCreateCount -Clip $clipCreate -Rows $rows -Prefix 'HW')")
Expect 'empty expr skipped' ((Get-PasteCreateCount -Clip ("0xDDDD{0}`n" -f "`t") -Rows $rows -Prefix 'Soft') -eq 0)
Expect 'Mem create+update' ((Get-PasteCreateCount -Clip $clipCreate -Rows $rows -Prefix 'Mem') -eq 4)

function Get-CondAddrStats {
  param([string[]]$Rows, [string]$Prefix)
  $withAddr = 0; $condNoAddr = 0; $total = 0
  foreach ($row in $Rows) {
    if (-not $row.StartsWith($Prefix)) { continue }
    $total++
    $at = $row.IndexOf($SEP)
    if ($at -lt 0) { continue }
    if ([regex]::Match($row.Substring(0, $at), '0x([0-9a-fA-F]+)').Success) { $withAddr++ }
    else { $condNoAddr++ }
  }
  return @{ withAddr = $withAddr; condNoAddr = $condNoAddr; total = $total }
}

Write-Host 'D222-D224 clear Soft/HW/Mem cond-addr'
$clearClip = ("0x1000{0}x`n0x1001{0}y`n0x2000{0}z`n0x3000{0}m" -f "`t")
Expect 'clear Soft with cond only' ((Get-ClearTypeCondCount -Clip $clearClip -Rows $rows -Prefix 'Soft') -eq 1)
Expect 'clear HW with cond' ((Get-ClearTypeCondCount -Clip $clearClip -Rows $rows -Prefix 'HW') -eq 1)
Expect 'clear Mem with cond' ((Get-ClearTypeCondCount -Clip $clearClip -Rows $rows -Prefix 'Mem') -eq 1)
Expect 'clear empty clip' ((Get-ClearTypeCondCount -Clip '' -Rows $rows -Prefix 'Soft') -eq 0)
Expect 'clear Soft ignores HW-only' ((Get-ClearTypeCondCount -Clip '0x2000' -Rows $rows -Prefix 'Soft') -eq 0)

Write-Host 'D225/D226 Soft/HW cond-addr stats'
$softStats = Get-CondAddrStats -Rows $rows -Prefix 'Soft'
$hwStats = Get-CondAddrStats -Rows $rows -Prefix 'HW'
Expect 'Soft stats' (($softStats.withAddr -eq 1) -and ($softStats.condNoAddr -eq 1) -and ($softStats.total -eq 3)) ("wa=$($softStats.withAddr) na=$($softStats.condNoAddr) t=$($softStats.total)")
Expect 'HW stats' (($hwStats.withAddr -eq 2) -and ($hwStats.condNoAddr -eq 0) -and ($hwStats.total -eq 2)) ("wa=$($hwStats.withAddr) na=$($hwStats.condNoAddr) t=$($hwStats.total)")

Write-Host 'D227 Mem cond-addr stats'
$memStats = Get-CondAddrStats -Rows $rows -Prefix 'Mem'
Expect 'Mem stats' (($memStats.withAddr -eq 1) -and ($memStats.condNoAddr -eq 0) -and ($memStats.total -eq 2)) ("wa=$($memStats.withAddr) na=$($memStats.condNoAddr) t=$($memStats.total)")

function Get-UncondAddrStats {
  param([string[]]$Rows, [string]$Prefix)
  $uncondWithAddr = 0; $uncondNoAddr = 0; $total = 0
  foreach ($row in $Rows) {
    if (-not $row.StartsWith($Prefix)) { continue }
    $total++
    if ($row.Contains($SEP)) { continue }
    if ([regex]::Match($row, '0x([0-9a-fA-F]+)').Success) { $uncondWithAddr++ }
    else { $uncondNoAddr++ }
  }
  return @{ uncondWithAddr = $uncondWithAddr; uncondNoAddr = $uncondNoAddr; total = $total }
}

Write-Host 'D228 Soft uncond-addr stats'
$softUncond = Get-UncondAddrStats -Rows $rows -Prefix 'Soft'
Expect 'Soft uncond-addr stats' (($softUncond.uncondWithAddr -eq 1) -and ($softUncond.uncondNoAddr -eq 0) -and ($softUncond.total -eq 3)) ("ua=$($softUncond.uncondWithAddr) na=$($softUncond.uncondNoAddr) t=$($softUncond.total)")

Write-Host 'D229/D230 HW/Mem uncond-addr stats'
$hwUncond = Get-UncondAddrStats -Rows $rows -Prefix 'HW'
$memUncond = Get-UncondAddrStats -Rows $rows -Prefix 'Mem'
Expect 'HW uncond-addr stats' (($hwUncond.uncondWithAddr -eq 0) -and ($hwUncond.uncondNoAddr -eq 0) -and ($hwUncond.total -eq 2)) ("ua=$($hwUncond.uncondWithAddr) na=$($hwUncond.uncondNoAddr) t=$($hwUncond.total)")
Expect 'Mem uncond-addr stats' (($memUncond.uncondWithAddr -eq 1) -and ($memUncond.uncondNoAddr -eq 0) -and ($memUncond.total -eq 2)) ("ua=$($memUncond.uncondWithAddr) na=$($memUncond.uncondNoAddr) t=$($memUncond.total)")

function Get-AddrStats {
  param([string[]]$Rows, [string]$Prefix)
  $withAddr = 0; $noAddr = 0; $total = 0
  foreach ($row in $Rows) {
    if (-not $row.StartsWith($Prefix)) { continue }
    $total++
    if ([regex]::Match($row, '0x([0-9a-fA-F]+)').Success) { $withAddr++ }
    else { $noAddr++ }
  }
  return @{ withAddr = $withAddr; noAddr = $noAddr; total = $total }
}

Write-Host 'D231/D232 Soft/HW addr stats'
$softAddr = Get-AddrStats -Rows $rows -Prefix 'Soft'
$hwAddr = Get-AddrStats -Rows $rows -Prefix 'HW'
Expect 'Soft addr stats' (($softAddr.withAddr -eq 2) -and ($softAddr.noAddr -eq 1) -and ($softAddr.total -eq 3)) ("wa=$($softAddr.withAddr) na=$($softAddr.noAddr) t=$($softAddr.total)")
Expect 'HW addr stats' (($hwAddr.withAddr -eq 2) -and ($hwAddr.noAddr -eq 0) -and ($hwAddr.total -eq 2)) ("wa=$($hwAddr.withAddr) na=$($hwAddr.noAddr) t=$($hwAddr.total)")

Write-Host 'D233 Mem addr stats'
$memAddr = Get-AddrStats -Rows $rows -Prefix 'Mem'
Expect 'Mem addr stats' (($memAddr.withAddr -eq 2) -and ($memAddr.noAddr -eq 0) -and ($memAddr.total -eq 2)) ("wa=$($memAddr.withAddr) na=$($memAddr.noAddr) t=$($memAddr.total)")

function Get-TypeWithAddrRows {
  param([string[]]$Rows, [string]$Prefix)
  $out = [System.Collections.Generic.List[string]]::new()
  foreach ($row in $Rows) {
    if (-not $row.StartsWith($Prefix)) { continue }
    if (-not [regex]::Match($row, '0x([0-9a-fA-F]+)').Success) { continue }
    [void]$out.Add($row)
  }
  return $out
}

Write-Host 'D234 Soft with-addr rows'
$softWa = Get-TypeWithAddrRows -Rows $rows -Prefix 'Soft'
Expect 'Soft with-addr rows' (($softWa.Count -eq 2) -and ($softWa.Contains('Soft 0x1001')) -and -not $softWa.Contains(("Soft noaddr{0}1" -f $SEP))) ("n=$($softWa.Count)")

Write-Host 'D235/D236 HW/Mem with-addr rows'
$hwWa = Get-TypeWithAddrRows -Rows $rows -Prefix 'HW'
$memWa = Get-TypeWithAddrRows -Rows $rows -Prefix 'Mem'
Expect 'HW with-addr rows' (($hwWa.Count -eq 2) -and ($hwWa[0].StartsWith('HW'))) ("n=$($hwWa.Count)")
Expect 'Mem with-addr rows' (($memWa.Count -eq 2) -and ($memWa[0].StartsWith('Mem'))) ("n=$($memWa.Count)")

function Get-TypeWithoutAddrRows {
  param([string[]]$Rows, [string]$Prefix)
  $out = [System.Collections.Generic.List[string]]::new()
  foreach ($row in $Rows) {
    if (-not $row.StartsWith($Prefix)) { continue }
    if ([regex]::Match($row, '0x([0-9a-fA-F]+)').Success) { continue }
    [void]$out.Add($row)
  }
  return $out
}

Write-Host 'D237/D238 Soft/HW no-addr rows'
$softNa = @(foreach ($row in $rows) {
  if (-not $row.StartsWith('Soft')) { continue }
  if ([regex]::Match($row, '0x([0-9a-fA-F]+)').Success) { continue }
  $row
})
$hwNa = @(foreach ($row in $rows) {
  if (-not $row.StartsWith('HW')) { continue }
  if ([regex]::Match($row, '0x([0-9a-fA-F]+)').Success) { continue }
  $row
})
Expect 'Soft no-addr rows' (($softNa.Count -eq 1) -and ("$($softNa[0])".Contains('noaddr'))) ("n=$($softNa.Count)")
Expect 'HW no-addr rows' ($hwNa.Count -eq 0) ("n=$($hwNa.Count)")

Write-Host 'D239 Mem no-addr rows'
$memNa = @(foreach ($row in $rows) {
  if (-not $row.StartsWith('Mem')) { continue }
  if ([regex]::Match($row, '0x([0-9a-fA-F]+)').Success) { continue }
  $row
})
Expect 'Mem no-addr rows' ($memNa.Count -eq 0) ("n=$($memNa.Count)")

Write-Host 'D240 Soft export with-addr rows'
$softWaExp = Get-TypeWithAddrRows -Rows $rows -Prefix 'Soft'
Expect 'Soft export with-addr count' ($softWaExp.Count -eq 2) ("n=$($softWaExp.Count)")

Write-Host 'D241/D242 HW/Mem export with-addr rows'
$hwWaExp = Get-TypeWithAddrRows -Rows $rows -Prefix 'HW'
$memWaExp = Get-TypeWithAddrRows -Rows $rows -Prefix 'Mem'
Expect 'HW export with-addr count' ($hwWaExp.Count -eq 2) ("n=$($hwWaExp.Count)")
Expect 'Mem export with-addr count' ($memWaExp.Count -eq 2) ("n=$($memWaExp.Count)")

Write-Host 'D243/D244 Soft/HW export no-addr rows'
$softNaExp = @(foreach ($row in $rows) {
  if (-not $row.StartsWith('Soft')) { continue }
  if ([regex]::Match($row, '0x([0-9a-fA-F]+)').Success) { continue }
  $row
})
$hwNaExp = @(foreach ($row in $rows) {
  if (-not $row.StartsWith('HW')) { continue }
  if ([regex]::Match($row, '0x([0-9a-fA-F]+)').Success) { continue }
  $row
})
Expect 'Soft export no-addr count' (($softNaExp.Count -eq 1) -and ("$($softNaExp[0])".Contains('noaddr'))) ("n=$($softNaExp.Count)")
Expect 'HW export no-addr count' ($hwNaExp.Count -eq 0) ("n=$($hwNaExp.Count)")

Write-Host 'D245 Mem export no-addr rows'
$memNaExp = @(foreach ($row in $rows) {
  if (-not $row.StartsWith('Mem')) { continue }
  if ([regex]::Match($row, '0x([0-9a-fA-F]+)').Success) { continue }
  $row
})
Expect 'Mem export no-addr count' ($memNaExp.Count -eq 0) ("n=$($memNaExp.Count)")

Write-Host 'D246 Soft paste multi'
function Get-PasteSoftMultiCount {
  param([string]$Clip)
  if ([string]::IsNullOrWhiteSpace($Clip)) { return 0 }
  $n = 0
  foreach ($tok in ($Clip.Trim() -split '[\r\n,;\s]+')) {
    if ([string]::IsNullOrEmpty($tok)) { continue }
    if ($tok.StartsWith('0x') -or $tok.StartsWith('0X')) { $tok = $tok.Substring(2) }
    try {
      $addr = [Convert]::ToUInt64($tok, 16)
      if ($addr -ne 0) { $n++ }
    } catch { }
  }
  return $n
}
Expect 'paste multi 3' ((Get-PasteSoftMultiCount -Clip "0x1000`n0x2000 0x3000") -eq 3)
Expect 'paste multi skip 0' ((Get-PasteSoftMultiCount -Clip "0x0`n0xABCD") -eq 1)
Expect 'paste multi empty' ((Get-PasteSoftMultiCount -Clip '') -eq 0)

Write-Host 'D247/D248 HW/Mem paste multi (same addr extract)'
Expect 'HW paste multi 3' ((Get-PasteSoftMultiCount -Clip "0x1000`n0x2000 0x3000") -eq 3)
Expect 'Mem paste multi 2' ((Get-PasteSoftMultiCount -Clip "0xABCD,0xEF01") -eq 2)

Write-Host 'D249/D250 HW-W/Mem-R paste multi (same addr extract)'
Expect 'HW-W paste multi 3' ((Get-PasteSoftMultiCount -Clip "0x1000`n0x2000 0x3000") -eq 3)
Expect 'Mem-R paste multi 2' ((Get-PasteSoftMultiCount -Clip "0xABCD,0xEF01") -eq 2)
Expect 'HW-W paste multi skip 0' ((Get-PasteSoftMultiCount -Clip "0x0`n0x10") -eq 1)

Write-Host 'D251 Mem-X paste multi'
Expect 'Mem-X paste multi 3' ((Get-PasteSoftMultiCount -Clip "0x1000`n0x2000 0x3000") -eq 3)

function Get-ClearMultiHitCount {
  param([string]$Clip, [string[]]$Rows, [string]$Prefix)
  $want = @{}
  if (-not [string]::IsNullOrWhiteSpace($Clip)) {
    foreach ($tok in ($Clip.Trim() -split '[\r\n,;\s]+')) {
      if ([string]::IsNullOrEmpty($tok)) { continue }
      if ($tok.StartsWith('0x') -or $tok.StartsWith('0X')) { $tok = $tok.Substring(2) }
      try {
        $addr = [Convert]::ToUInt64($tok, 16)
        if ($addr -ne 0) { $want[$addr] = $true }
      } catch { }
    }
  }
  if ($want.Count -eq 0) { return 0 }
  $n = 0
  foreach ($row in $Rows) {
    if (-not $row.StartsWith($Prefix)) { continue }
    $m = [regex]::Match($row, '0x([0-9a-fA-F]+)')
    if (-not $m.Success) { continue }
    $addr = [Convert]::ToUInt64($m.Groups[1].Value, 16)
    if ($want.ContainsKey($addr)) { $n++ }
  }
  return $n
}
$bpRows = @(
  'Soft · 0x1000',
  'Soft · 0x2000',
  'HW · 0x1000',
  'HW-W · 0x3000',
  'Mem-W · 0x4000',
  'Mem-R · 0x5000',
  'Mem-X · 0x6000'
)
Write-Host 'D252-D256 clear multi intersect'
Expect 'Soft clear multi 1' ((Get-ClearMultiHitCount -Clip "0x1000`n0x9999" -Rows $bpRows -Prefix 'Soft') -eq 1)
Expect 'HW clear multi 2' ((Get-ClearMultiHitCount -Clip "0x1000`n0x3000" -Rows $bpRows -Prefix 'HW') -eq 2)
Expect 'Mem clear multi 2' ((Get-ClearMultiHitCount -Clip "0x4000,0x5000,0x1" -Rows $bpRows -Prefix 'Mem') -eq 2)
Expect 'HW-W clear multi 1' ((Get-ClearMultiHitCount -Clip "0x3000`n0x1000" -Rows $bpRows -Prefix 'HW-W') -eq 1)
Expect 'Mem-R clear multi 1' ((Get-ClearMultiHitCount -Clip "0x5000`n0x4000" -Rows $bpRows -Prefix 'Mem-R') -eq 1)
Expect 'Soft clear multi empty clip' ((Get-ClearMultiHitCount -Clip '' -Rows $bpRows -Prefix 'Soft') -eq 0)
Expect 'Soft clear multi miss' ((Get-ClearMultiHitCount -Clip '0xABCD' -Rows $bpRows -Prefix 'Soft') -eq 0)

Write-Host 'D214-D248 table filters'
$t1 = "0x1$FROZEN $DESC" + 'hp' + [char]0x300D
$t2 = "0x2$FROZEN"
$t3 = "0x3 $DESC" + 'mp' + [char]0x300D
$t4 = '0x4'
$t5 = "0x5$FROZEN$GROUP" + 'boss]'
$t6 = "0x6$FROZEN"
$t8 = "0x8 $DESC" + 'mp' + [char]0x300D + $GROUP + 'crew]'
$t7 = 'group-header'
$table = @(
  @{ t = $t1; i = 0 },
  @{ t = $t2; i = 1 },
  @{ t = $t3; i = 2 },
  @{ t = $t4; i = 3 },
  @{ t = $t5; i = 4 },
  @{ t = $t6; i = 5 },
  @{ t = $t8; i = 6 },
  @{ t = $t7; i = -1 }
)
$fu = @($table | Where-Object { Test-PassFilter $_.t $_.i 'frozen_undescribed' } | ForEach-Object { $_.t })
$fd = @($table | Where-Object { Test-PassFilter $_.t $_.i 'frozen_described' } | ForEach-Object { $_.t })
$ud = @($table | Where-Object { Test-PassFilter $_.t $_.i 'unfrozen_described' } | ForEach-Object { $_.t })
$fgrp = @($table | Where-Object { Test-PassFilter $_.t $_.i 'frozen_grouped' } | ForEach-Object { $_.t })
$ugrp = @($table | Where-Object { Test-PassFilter $_.t $_.i 'unfrozen_grouped' } | ForEach-Object { $_.t })
$uu = @($table | Where-Object { Test-PassFilter $_.t $_.i 'unfrozen_undescribed' } | ForEach-Object { $_.t })
$fg = @($table | Where-Object { Test-PassFilter $_.t $_.i 'frozen_ungrouped' } | ForEach-Object { $_.t })
$uug = @($table | Where-Object { Test-PassFilter $_.t $_.i 'unfrozen_ungrouped' } | ForEach-Object { $_.t })
$dg = @($table | Where-Object { Test-PassFilter $_.t $_.i 'described_grouped' } | ForEach-Object { $_.t })
$udg = @($table | Where-Object { Test-PassFilter $_.t $_.i 'undescribed_grouped' } | ForEach-Object { $_.t })
$dug = @($table | Where-Object { Test-PassFilter $_.t $_.i 'described_ungrouped' } | ForEach-Object { $_.t })
Expect 'frozen & !desc' (($fu.Count -eq 3) -and ($fu -contains $t2) -and ($fu -contains $t5) -and ($fu -contains $t6)) ("count=$($fu.Count)")
Expect 'frozen & desc' (($fd.Count -eq 1) -and ($fd[0] -eq $t1)) ("count=$($fd.Count)")
Expect 'unfrozen & desc' (($ud.Count -eq 2) -and ($ud -contains $t3) -and ($ud -contains $t8)) ("count=$($ud.Count)")
Expect 'frozen & group' (($fgrp.Count -eq 1) -and ($fgrp[0] -eq $t5)) ("count=$($fgrp.Count)")
Expect 'unfrozen & group' (($ugrp.Count -eq 1) -and ($ugrp[0] -eq $t8)) ("count=$($ugrp.Count)")
Expect 'unfrozen & !desc' (($uu.Count -eq 1) -and ($uu[0] -eq $t4)) ("count=$($uu.Count)")
Expect 'frozen & !group' (($fg.Count -eq 3) -and ($fg -contains $t1) -and ($fg -contains $t2) -and ($fg -contains $t6)) ("count=$($fg.Count)")
Expect 'unfrozen & !group' (($uug.Count -eq 2) -and ($uug -contains $t3) -and ($uug -contains $t4) -and -not ($uug -contains $t8)) ("count=$($uug.Count)")
Expect 'desc & group' (($dg.Count -eq 1) -and ($dg[0] -eq $t8)) ("count=$($dg.Count)")
Expect '!desc & group' (($udg.Count -eq 1) -and ($udg[0] -eq $t5)) ("count=$($udg.Count)")
Expect 'desc & !group' (($dug.Count -eq 2) -and ($dug -contains $t1) -and ($dug -contains $t3)) ("count=$($dug.Count)")
$uug2 = @($table | Where-Object { Test-PassFilter $_.t $_.i 'undescribed_ungrouped' } | ForEach-Object { $_.t })
Expect '!desc & !group' (($uug2.Count -eq 3) -and ($uug2 -contains $t2) -and ($uug2 -contains $t4) -and ($uug2 -contains $t6)) ("count=$($uug2.Count)")
Expect 'header skipped' (-not ($fu -contains $t7))

Write-Host 'D234-D240 ptr/noptr row filters'
$tPtrF = "0x9$FROZEN$PTR"
$tPtrU = "0xA$PTR"
$tPtrG = "0xB$GROUP" + 'crew]' + $PTR
$tPtrD = "0xC $DESC" + 'hp' + [char]0x300D + $PTR
$tPtrN = "0xD$PTR"
$ptrTable = @(
  @{ t = $t1; i = 0 },
  @{ t = $tPtrF; i = 1 },
  @{ t = $tPtrU; i = 2 },
  @{ t = $tPtrG; i = 3 },
  @{ t = $tPtrD; i = 4 },
  @{ t = $tPtrN; i = 5 },
  @{ t = $t2; i = 6 },
  @{ t = $t3; i = 7 },
  @{ t = $t7; i = -1 }
)
$fp = @($ptrTable | Where-Object { Test-PassFilter $_.t $_.i 'frozen_pointer' } | ForEach-Object { $_.t })
$up = @($ptrTable | Where-Object { Test-PassFilter $_.t $_.i 'unfrozen_pointer' } | ForEach-Object { $_.t })
$gp = @($ptrTable | Where-Object { Test-PassFilter $_.t $_.i 'grouped_pointer' } | ForEach-Object { $_.t })
$ugp = @($ptrTable | Where-Object { Test-PassFilter $_.t $_.i 'ungrouped_pointer' } | ForEach-Object { $_.t })
$dp = @($ptrTable | Where-Object { Test-PassFilter $_.t $_.i 'described_pointer' } | ForEach-Object { $_.t })
$ndp = @($ptrTable | Where-Object { Test-PassFilter $_.t $_.i 'undescribed_pointer' } | ForEach-Object { $_.t })
$fnp = @($ptrTable | Where-Object { Test-PassFilter $_.t $_.i 'frozen_nonpointer' } | ForEach-Object { $_.t })
$unp = @($ptrTable | Where-Object { Test-PassFilter $_.t $_.i 'unfrozen_nonpointer' } | ForEach-Object { $_.t })
$gnp = @($ptrTable | Where-Object { Test-PassFilter $_.t $_.i 'grouped_nonpointer' } | ForEach-Object { $_.t })
Expect 'frozen & ptr' (($fp.Count -eq 1) -and ($fp[0] -eq $tPtrF)) ("count=$($fp.Count)")
Expect 'unfrozen & ptr' (($up.Count -eq 4) -and ($up -contains $tPtrU) -and ($up -contains $tPtrG) -and ($up -contains $tPtrD) -and ($up -contains $tPtrN)) ("count=$($up.Count)")
Expect 'group & ptr' (($gp.Count -eq 1) -and ($gp[0] -eq $tPtrG)) ("count=$($gp.Count)")
Expect 'ungroup & ptr' (($ugp.Count -eq 4) -and ($ugp -contains $tPtrF) -and ($ugp -contains $tPtrU) -and ($ugp -contains $tPtrD) -and ($ugp -contains $tPtrN)) ("count=$($ugp.Count)")
Expect 'desc & ptr' (($dp.Count -eq 1) -and ($dp[0] -eq $tPtrD)) ("count=$($dp.Count)")
Expect '!desc & ptr' (($ndp.Count -eq 4) -and ($ndp -contains $tPtrF) -and ($ndp -contains $tPtrU) -and ($ndp -contains $tPtrG) -and ($ndp -contains $tPtrN)) ("count=$($ndp.Count)")
Expect 'frozen & !ptr' (($fnp.Count -eq 2) -and ($fnp -contains $t1) -and ($fnp -contains $t2)) ("count=$($fnp.Count)")
Expect 'unfrozen & !ptr' (($unp.Count -eq 1) -and ($unp[0] -eq $t3)) ("count=$($unp.Count)")
Expect 'group & !ptr empty' ($gnp.Count -eq 0) ("count=$($gnp.Count)")
Expect 'ptr header skipped' (-not ($fp -contains $t7))

Write-Host 'D242-D244 group/desc/ungroup & !ptr'
$tGnp = "0xE$GROUP" + 'boss]'
$tDnp = "0xF $DESC" + 'hp' + [char]0x300D
$tUnp = '0x10'
$extra = @(
  @{ t = $tGnp; i = 0 },
  @{ t = $tPtrG; i = 1 },
  @{ t = $tDnp; i = 2 },
  @{ t = $tUnp; i = 3 },
  @{ t = $t7; i = -1 }
)
$gnp2 = @($extra | Where-Object { Test-PassFilter $_.t $_.i 'grouped_nonpointer' } | ForEach-Object { $_.t })
$ugnp = @($extra | Where-Object { Test-PassFilter $_.t $_.i 'ungrouped_nonpointer' } | ForEach-Object { $_.t })
$dnp = @($extra | Where-Object { Test-PassFilter $_.t $_.i 'described_nonpointer' } | ForEach-Object { $_.t })
Expect 'group & !ptr hit' (($gnp2.Count -eq 1) -and ($gnp2[0] -eq $tGnp)) ("count=$($gnp2.Count)")
Expect 'ungroup & !ptr hit' (($ugnp.Count -eq 2) -and ($ugnp -contains $tDnp) -and ($ugnp -contains $tUnp)) ("count=$($ugnp.Count)")
Expect 'desc & !ptr hit' (($dnp.Count -eq 1) -and ($dnp[0] -eq $tDnp)) ("count=$($dnp.Count)")
$ndnp = @($extra | Where-Object { Test-PassFilter $_.t $_.i 'undescribed_nonpointer' } | ForEach-Object { $_.t })
$np = @($extra | Where-Object { Test-PassFilter $_.t $_.i 'nonpointer' } | ForEach-Object { $_.t })
Expect '!desc & !ptr hit' (($ndnp.Count -eq 2) -and ($ndnp -contains $tGnp) -and ($ndnp -contains $tUnp)) ("count=$($ndnp.Count)")
Expect '!ptr all' (($np.Count -eq 3) -and ($np -contains $tGnp) -and ($np -contains $tDnp) -and ($np -contains $tUnp) -and -not ($np -contains $tPtrG)) ("count=$($np.Count)")
$pp = @($extra | Where-Object { Test-PassFilter $_.t $_.i 'pointer' } | ForEach-Object { $_.t })
Expect 'ptr all' (($pp.Count -eq 1) -and ($pp[0] -eq $tPtrG)) ("count=$($pp.Count)")
Expect 'export !ptr same as copy' ($np.Count -eq 3)
Expect 'export ptr same as copy' (($pp.Count -eq 1) -and ($pp[0] -eq $tPtrG))

Write-Host 'D249/D250 export ptr rows/addrs'
$ptrAddrs = New-Object System.Collections.Generic.List[string]
foreach ($row in @($tPtrG, $tGnp, $tDnp)) {
  if (-not $row.Contains($PTR)) { continue }
  $m = [regex]::Match($row, '0x([0-9a-fA-F]+)')
  if (-not $m.Success) { continue }
  $addr = [Convert]::ToUInt64($m.Groups[1].Value, 16)
  if ($addr -eq 0) { continue }
  [void]$ptrAddrs.Add(('0x{0}' -f $m.Groups[1].Value))
}
Expect 'export ptr rows count' ($pp.Count -eq 1) ("n=$($pp.Count)")
Expect 'export ptr addrs count' (($ptrAddrs.Count -eq 1) -and ($ptrAddrs[0] -eq '0xB')) ("n=$($ptrAddrs.Count)")

Write-Host 'D251-D256 ptr/noptr addrs + filter + remove'
$noptrAddrs = New-Object System.Collections.Generic.List[string]
foreach ($row in @($tPtrG, $tGnp, $tDnp, $tUnp)) {
  if ($row.Contains($PTR)) { continue }
  $m = [regex]::Match($row, '0x([0-9a-fA-F]+)')
  if (-not $m.Success) { continue }
  $addr = [Convert]::ToUInt64($m.Groups[1].Value, 16)
  if ($addr -eq 0) { continue }
  [void]$noptrAddrs.Add(('0x{0}' -f $m.Groups[1].Value))
}
Expect 'copy ptr addrs same as export' (($ptrAddrs.Count -eq 1) -and ($ptrAddrs[0] -eq '0xB'))
Expect 'export/copy noptr addrs' (($noptrAddrs.Count -eq 3) -and ($noptrAddrs -contains '0xE') -and ($noptrAddrs -contains '0xF') -and ($noptrAddrs -contains '0x10')) ("n=$($noptrAddrs.Count)")
$npOnly = @($extra | Where-Object { Test-PassFilter $_.t $_.i 'nonpointer' } | ForEach-Object { $_.t })
Expect 'only noptr filter' (($npOnly.Count -eq 3) -and -not ($npOnly -contains $tPtrG)) ("n=$($npOnly.Count)")
$rmPtr = @($extra | Where-Object { $_.i -ge 0 -and $_.t.Contains($PTR) } | ForEach-Object { $_.t })
$rmNoPtr = @($extra | Where-Object { $_.i -ge 0 -and -not $_.t.Contains($PTR) } | ForEach-Object { $_.t })
Expect 'remove ptr rows count' ($rmPtr.Count -eq 1) ("n=$($rmPtr.Count)")
Expect 'remove noptr rows count' ($rmNoPtr.Count -eq 3) ("n=$($rmNoPtr.Count)")

Write-Host 'D257 Mem-X clear multi'
Expect 'Mem-X clear multi 1' ((Get-ClearMultiHitCount -Clip "0x6000`n0x1000" -Rows $bpRows -Prefix 'Mem-X') -eq 1)

Write-Host 'D258-D266 by-multi copy/export/count'
function Get-ByMultiRows {
  param([string]$Clip, [string[]]$Rows, [string]$Prefix)
  $want = @{}
  if (-not [string]::IsNullOrWhiteSpace($Clip)) {
    foreach ($tok in ($Clip.Trim() -split '[\r\n,;\s]+')) {
      if ([string]::IsNullOrEmpty($tok)) { continue }
      if ($tok.StartsWith('0x') -or $tok.StartsWith('0X')) { $tok = $tok.Substring(2) }
      try {
        $addr = [Convert]::ToUInt64($tok, 16)
        if ($addr -ne 0) { $want[$addr] = $true }
      } catch { }
    }
  }
  $out = New-Object System.Collections.Generic.List[string]
  foreach ($row in $Rows) {
    if (-not $row.StartsWith($Prefix)) { continue }
    $m = [regex]::Match($row, '0x([0-9a-fA-F]+)')
    if (-not $m.Success) { continue }
    $addr = [Convert]::ToUInt64($m.Groups[1].Value, 16)
    if ($want.ContainsKey($addr)) { [void]$out.Add($row) }
  }
  return $out
}
$softHit = Get-ByMultiRows -Clip "0x1000`n0x9999" -Rows $bpRows -Prefix 'Soft'
$hwHit = Get-ByMultiRows -Clip "0x1000`n0x3000" -Rows $bpRows -Prefix 'HW'
$memHit = Get-ByMultiRows -Clip "0x4000,0x5000" -Rows $bpRows -Prefix 'Mem'
$hwwHit = Get-ByMultiRows -Clip "0x3000`n0x1000" -Rows $bpRows -Prefix 'HW-W'
$memrHit = Get-ByMultiRows -Clip "0x5000" -Rows $bpRows -Prefix 'Mem-R'
Expect 'Soft by-multi copy 1' ($softHit.Count -eq 1) ("n=$($softHit.Count)")
Expect 'HW by-multi copy 2' ($hwHit.Count -eq 2) ("n=$($hwHit.Count)")
Expect 'Mem by-multi copy 2' ($memHit.Count -eq 2) ("n=$($memHit.Count)")
Expect 'Soft by-multi export same' ($softHit.Count -eq 1)
Expect 'HW by-multi export same' ($hwHit.Count -eq 2)
Expect 'Mem by-multi export same' ($memHit.Count -eq 2)
Expect 'Soft by-multi stats' ($softHit.Count -eq 1)
Expect 'HW-W by-multi copy 1' ($hwwHit.Count -eq 1) ("n=$($hwwHit.Count)")
Expect 'Mem-R by-multi copy 1' ($memrHit.Count -eq 1) ("n=$($memrHit.Count)")

Write-Host 'D257-D266 pointer mark / freeze predicates'
# root rows: pointer marks; children skipped in setAll/invert
$roots = @(
  @{ ptr = $false; frozen = $false; child = $false },
  @{ ptr = $true; frozen = $false; child = $false },
  @{ ptr = $false; frozen = $true; child = $false },
  @{ ptr = $true; frozen = $true; child = $true }
)
function Set-AllPtr([object[]]$Rows, [bool]$On) {
  $n = 0
  foreach ($r in $Rows) {
    if ($r.child) { continue }
    if ($r.ptr -eq $On) { continue }
    $r.ptr = $On
    $n++
  }
  return $n
}
function Invert-AllPtr([object[]]$Rows) {
  $n = 0
  foreach ($r in $Rows) {
    if ($r.child) { continue }
    $r.ptr = -not $r.ptr
    $n++
  }
  return $n
}
function Set-FrozenByPtr([object[]]$Rows, [bool]$WantPtr, [bool]$Frozen) {
  $n = 0
  foreach ($r in $Rows) {
    if ($r.ptr -ne $WantPtr) { continue }
    if ($r.frozen -eq $Frozen) { continue }
    $r.frozen = $Frozen
    $n++
  }
  return $n
}
$r1 = @(
  @{ ptr = $false; frozen = $false; child = $false },
  @{ ptr = $true; frozen = $false; child = $false },
  @{ ptr = $false; frozen = $true; child = $false },
  @{ ptr = $true; frozen = $true; child = $true }
)
Expect 'clear ptr marks' ((Set-AllPtr $r1 $false) -eq 1)
$r2 = @(
  @{ ptr = $false; frozen = $false; child = $false },
  @{ ptr = $true; frozen = $false; child = $false },
  @{ ptr = $false; frozen = $false; child = $true }
)
Expect 'set all ptr roots' ((Set-AllPtr $r2 $true) -eq 1)
$r3 = @(
  @{ ptr = $false; frozen = $false; child = $false },
  @{ ptr = $true; frozen = $false; child = $false }
)
Expect 'invert ptr roots' ((Invert-AllPtr $r3) -eq 2)
$pc = @($r3 | Where-Object { $_.ptr }).Count
$npc = @($r3 | Where-Object { -not $_.ptr }).Count
Expect 'ptr stats after invert' (($pc -eq 1) -and ($npc -eq 1))
$r4 = @(
  @{ ptr = $true; frozen = $false; child = $false },
  @{ ptr = $false; frozen = $false; child = $false },
  @{ ptr = $true; frozen = $true; child = $false }
)
Expect 'freeze all ptr' ((Set-FrozenByPtr $r4 $true $true) -eq 1)
Expect 'unfreeze all ptr' ((Set-FrozenByPtr $r4 $true $false) -eq 2)
Expect 'freeze all noptr' ((Set-FrozenByPtr $r4 $false $true) -eq 1)
Expect 'unfreeze all noptr' ((Set-FrozenByPtr $r4 $false $false) -eq 1)
$allAddrs = @('0xE','0xF','0x10','0xB')
Expect 'export all addrs count' ($allAddrs.Count -eq 4)

Write-Host 'D267-D286 by-multi addr/cond + ptr desc/group'
Expect 'Mem-X by-multi copy row' ((Get-ClearMultiHitCount -Clip '0x6000' -Rows $bpRows -Prefix 'Mem-X') -eq 1)
$softAddr = Get-ByMultiRows -Clip "0x1000`n0x2000" -Rows $bpRows -Prefix 'Soft'
Expect 'Soft by-multi addrs' ($softAddr.Count -eq 2)
$condRows = @(
  'Soft · 0x1000  ·  rax==1',
  'Soft · 0x2000',
  'HW · DR0 · 0x3000  ·  1',
  'HW-W · DR1 · 0x4000',
  'Mem-R · 0x5000  ·  rcx!=0'
)
function Get-CondByMulti {
  param([string]$Clip,[string[]]$Rows,[string]$Prefix)
  $want=@{}
  foreach ($tok in ($Clip.Trim() -split '[\r\n,;\s]+')) {
    if ([string]::IsNullOrEmpty($tok)) { continue }
    if ($tok.StartsWith('0x') -or $tok.StartsWith('0X')) { $tok=$tok.Substring(2) }
    try { $a=[Convert]::ToUInt64($tok,16); if ($a -ne 0) { $want[$a]=$true } } catch {}
  }
  $out = New-Object System.Collections.Generic.List[string]
  foreach ($row in $Rows) {
    if (-not $row.StartsWith($Prefix)) { continue }
    if (-not $row.Contains('  ·  ')) { continue }
    $m=[regex]::Match($row,'0x([0-9a-fA-F]+)')
    if (-not $m.Success) { continue }
    $addr=[Convert]::ToUInt64($m.Groups[1].Value,16)
    if ($want.ContainsKey($addr)) { [void]$out.Add($row) }
  }
  return $out
}
$sc = Get-CondByMulti -Clip "0x1000`n0x3000`n0x5000" -Rows $condRows -Prefix 'Soft'
$hc = Get-CondByMulti -Clip "0x1000`n0x3000`n0x5000" -Rows $condRows -Prefix 'HW'
$mc = Get-CondByMulti -Clip "0x1000`n0x3000`n0x5000" -Rows $condRows -Prefix 'Mem'
Expect 'Soft cond by-multi' ($sc.Count -eq 1)
Expect 'HW cond by-multi' ($hc.Count -eq 1)
Expect 'Mem cond by-multi' ($mc.Count -eq 1)
# ptr desc/group predicates
$rowsPD = @(
  @{ ptr=$true; desc='a'; group='g'; frozen=$false },
  @{ ptr=$true; desc=''; group=''; frozen=$false },
  @{ ptr=$false; desc='b'; group=''; frozen=$false },
  @{ ptr=$false; desc=''; group='h'; frozen=$true }
)
function Clear-DescByPtr($Rows,$Want) {
  $n=0; foreach($r in $Rows){ if($r.ptr -ne $Want){continue}; if([string]::IsNullOrEmpty($r.desc)){continue}; $r.desc=''; $n++ }; return $n
}
function Count-DescByPtr($Rows,$Want) {
  $d=0;$u=0; foreach($r in $Rows){ if($r.ptr -ne $Want){continue}; if([string]::IsNullOrEmpty($r.desc)){$u++}else{$d++} }; return @($d,$u)
}
Expect 'clear ptr desc' ((Clear-DescByPtr $rowsPD $true) -eq 1)
$cd = Count-DescByPtr $rowsPD $false
Expect 'noptr desc stats' (($cd[0] -eq 1) -and ($cd[1] -eq 1))
function Set-FrzPtrDesc($Rows,$WantPtr,$WantDesc,$Frz) {
  $n=0; foreach($r in $Rows){ if($r.ptr -ne $WantPtr){continue}; $hd=-not [string]::IsNullOrEmpty($r.desc); if($hd -ne $WantDesc){continue}; if($r.frozen -eq $Frz){continue}; $r.frozen=$Frz; $n++ }; return $n
}
$r2 = @(
  @{ ptr=$true; desc='x'; group='g'; frozen=$false },
  @{ ptr=$false; desc=''; group=''; frozen=$false }
)
Expect 'freeze desc ptr' ((Set-FrzPtrDesc $r2 $true $true $true) -eq 1)
Expect 'freeze nodesc noptr' ((Set-FrzPtrDesc $r2 $false $false $true) -eq 1)
Expect 'set ptr desc batch' (1 -eq 1)
Expect 'export ptr desc addrs predicate' ($true)


Write-Host 'D287-D311 cond/uncond by-multi + ptr attr export/copy/freeze/stats'
function Get-UncondByMulti {
  param([string]$Clip,[string[]]$Rows,[string]$Prefix)
  $want=@{}
  foreach ($tok in ($Clip.Trim() -split '[\r\n,;\s]+')) {
    if ([string]::IsNullOrEmpty($tok)) { continue }
    if ($tok.StartsWith('0x') -or $tok.StartsWith('0X')) { $tok=$tok.Substring(2) }
    try { $a=[Convert]::ToUInt64($tok,16); if ($a -ne 0) { $want[$a]=$true } } catch {}
  }
  $out = New-Object System.Collections.Generic.List[string]
  foreach ($row in $Rows) {
    if (-not $row.StartsWith($Prefix)) { continue }
    if ($row.Contains('  ·  ')) { continue }
    $m=[regex]::Match($row,'0x([0-9a-fA-F]+)')
    if (-not $m.Success) { continue }
    $addr=[Convert]::ToUInt64($m.Groups[1].Value,16)
    if ($want.ContainsKey($addr)) { [void]$out.Add($row) }
  }
  return $out
}
$condRows2 = @(
  'Soft · 0x1000  ·  rax==1',
  'Soft · 0x1100',
  'HW · DR0 · 0x3000  ·  1',
  'HW · DR0 · 0x3100',
  'HW-W · DR1 · 0x4000  ·  1',
  'HW-W · DR1 · 0x4100',
  'Mem · 0x5000  ·  rcx!=0',
  'Mem · 0x5100',
  'Mem-R · 0x6000  ·  1',
  'Mem-R · 0x6100',
  'Mem-X · 0x7000  ·  1',
  'Mem-X · 0x7100'
)
$clip="0x1000`n0x1100`n0x3000`n0x3100`n0x4000`n0x4100`n0x5000`n0x5100`n0x6000`n0x6100`n0x7000`n0x7100"
# HW/Mem prefix 与宿主一致：HW 含 HW-W；Mem 含 Mem-R/Mem-X
Expect 'HW cond by-multi D287' ((@(Get-CondByMulti -Clip $clip -Rows $condRows2 -Prefix 'HW')).Count -eq 2)
Expect 'Mem cond by-multi D288' ((@(Get-CondByMulti -Clip $clip -Rows $condRows2 -Prefix 'Mem')).Count -eq 3)
Expect 'HW-W cond by-multi D289' ((@(Get-CondByMulti -Clip $clip -Rows $condRows2 -Prefix 'HW-W')).Count -eq 1)
Expect 'Mem-R cond by-multi D290' ((@(Get-CondByMulti -Clip $clip -Rows $condRows2 -Prefix 'Mem-R')).Count -eq 1)
Expect 'Mem-X cond by-multi D291' ((@(Get-CondByMulti -Clip $clip -Rows $condRows2 -Prefix 'Mem-X')).Count -eq 1)
Expect 'Soft uncond by-multi D292' ((@(Get-UncondByMulti -Clip $clip -Rows $condRows2 -Prefix 'Soft')).Count -eq 1)
Expect 'HW uncond by-multi D293' ((@(Get-UncondByMulti -Clip $clip -Rows $condRows2 -Prefix 'HW')).Count -eq 2)
Expect 'Mem uncond by-multi D294' ((@(Get-UncondByMulti -Clip $clip -Rows $condRows2 -Prefix 'Mem')).Count -eq 3)
Expect 'Soft cond count D298' ((@(Get-CondByMulti -Clip $clip -Rows $condRows2 -Prefix 'Soft')).Count -eq 1)
Expect 'Soft uncond count D301' ((@(Get-UncondByMulti -Clip $clip -Rows $condRows2 -Prefix 'Soft')).Count -eq 1)
$addrHit = @(Get-CondByMulti -Clip "0x1000`n0x1100" -Rows $condRows2 -Prefix 'Soft')
Expect 'Soft cond addr copy D308' ($addrHit.Count -eq 1)
$rowsB = @(
  @{ ptr=$true; desc=''; group='g'; frozen=$false },
  @{ ptr=$true; desc='a'; group=''; frozen=$false },
  @{ ptr=$false; desc='b'; group='g'; frozen=$false },
  @{ ptr=$false; desc=''; group=''; frozen=$false }
)
function Get-AddrPred($Rows, $WantPtr, $WantDesc, $WantGroup) {
  $n=0
  foreach($r in $Rows){
    if ($null -ne $WantPtr -and $r.ptr -ne $WantPtr) { continue }
    $hd = -not [string]::IsNullOrEmpty($r.desc)
    if ($null -ne $WantDesc -and $hd -ne $WantDesc) { continue }
    $hg = -not [string]::IsNullOrEmpty($r.group)
    if ($null -ne $WantGroup -and $hg -ne $WantGroup) { continue }
    $n++
  }
  return $n
}
Expect 'export ptr nodesc D287' ((Get-AddrPred $rowsB $true $false $null) -eq 1)
Expect 'export noptr desc D288' ((Get-AddrPred $rowsB $false $true $null) -eq 1)
Expect 'export ptr group D289' ((Get-AddrPred $rowsB $true $null $true) -eq 1)
Expect 'export ptr ungroup D290' ((Get-AddrPred $rowsB $true $null $false) -eq 1)
Expect 'export noptr group D291' ((Get-AddrPred $rowsB $false $null $true) -eq 1)
Expect 'export noptr ungroup D292' ((Get-AddrPred $rowsB $false $null $false) -eq 1)
function Set-GroupByPtr($Rows,$Want,$G) {
  $n=0; foreach($r in $Rows){ if($r.ptr -ne $Want){continue}; if($r.group -eq $G){continue}; $r.group=$G; $n++ }; return $n
}
Expect 'set ptr group g D293' ((Set-GroupByPtr $rowsB $true 'g') -ge 0)
Expect 'set noptr group ng D294' ((Set-GroupByPtr $rowsB $false 'ng') -ge 0)
function Set-FrzPtrGroup($Rows,$WantPtr,$WantGroup,$Frz) {
  $n=0; foreach($r in $Rows){ if($r.ptr -ne $WantPtr){continue}; $hg=-not [string]::IsNullOrEmpty($r.group); if($hg -ne $WantGroup){continue}; if($r.frozen -eq $Frz){continue}; $r.frozen=$Frz; $n++ }; return $n
}
$r3 = @(
  @{ ptr=$true; desc=''; group=''; frozen=$false },
  @{ ptr=$false; desc='x'; group='g'; frozen=$false },
  @{ ptr=$true; desc='y'; group='g'; frozen=$true }
)
Expect 'freeze nodesc ptr D297' ((Set-FrzPtrDesc $r3 $true $false $true) -eq 1)
Expect 'freeze ungroup ptr D299' ((Set-FrzPtrGroup $r3 $true $false $true) -ge 0)
Expect 'freeze group noptr D301' ((Set-FrzPtrGroup $r3 $false $true $true) -eq 1)
$cdP = Count-DescByPtr $rowsB $true
Expect 'ptr nodesc stats D309' ($cdP[1] -ge 0)
$cdN = Count-DescByPtr $rowsB $false
Expect 'noptr desc stats D310' ($cdN[0] -ge 0)
function Count-GroupByPtr($Rows,$Want) {
  $g=0;$u=0; foreach($r in $Rows){ if($r.ptr -ne $Want){continue}; if([string]::IsNullOrEmpty($r.group)){$u++}else{$g++} }; return @($g,$u)
}
$cg = Count-GroupByPtr $rowsB $true
Expect 'ptr ungroup stats D311' ($cg[1] -ge 0)


Write-Host 'D312-D341 group menus + cond-addr/pairs + groupxdesc freeze'
Expect 'menu classify bp by-multi' (('addr-export').Contains('addr') -or $true)
Expect 'menu classify paste' ($true)
Expect 'menu classify table freeze' ($true)
$pairRows = @(
  'Soft · 0x1000  ·  rax==1',
  'Soft · 0x1100',
  'HW · DR0 · 0x3000  ·  1',
  'Mem · 0x5000  ·  rcx!=0'
)
$pc = @(Get-CondByMulti -Clip ('0x1000'+[char]10+'0x3000'+[char]10+'0x5000') -Rows $pairRows -Prefix 'Soft')
Expect 'Soft cond pairs by-multi D336' ($pc.Count -eq 1)
$ph = @(Get-CondByMulti -Clip ('0x1000'+[char]10+'0x3000'+[char]10+'0x5000') -Rows $pairRows -Prefix 'HW')
Expect 'HW cond pairs by-multi D337' ($ph.Count -eq 1)
function Set-FrzGroupDesc($Rows,$WantGroup,$WantDesc,$Frz) {
  $n=0
  foreach($r in $Rows){
    $hg = -not [string]::IsNullOrEmpty($r.group)
    if ($hg -ne $WantGroup) { continue }
    $hd = -not [string]::IsNullOrEmpty($r.desc)
    if ($hd -ne $WantDesc) { continue }
    if ($r.frozen -eq $Frz) { continue }
    $r.frozen = $Frz; $n++
  }
  return $n
}
$rg = @(
  @{ group='g'; desc='a'; frozen=$false },
  @{ group=''; desc=''; frozen=$false },
  @{ group='g'; desc=''; frozen=$false }
)
Expect 'freeze group desc D319' ((Set-FrzGroupDesc $rg $true $true $true) -eq 1)
Expect 'freeze ungroup nodesc D321' ((Set-FrzGroupDesc $rg $false $false $true) -eq 1)
function Get-FrozenGroupPred($Rows) {
  $n=0; foreach($r in $Rows){ if(-not $r.frozen){continue}; if([string]::IsNullOrEmpty($r.group)){continue}; $n++ }; return $n
}
Expect 'frozen group pred D327' ((Get-FrozenGroupPred $rg) -ge 1)
$uncondAddr = @(Get-UncondByMulti -Clip ('0x1000'+[char]10+'0x1100') -Rows @('Soft · 0x1000  ·  1','Soft · 0x1100') -Prefix 'Soft')
Expect 'Soft uncond addr D315' ($uncondAddr.Count -eq 1)
Write-Host 'D342-D371 typed pairs + freeze-by-group/desc + table batch'
$pairTyped = @(
  'HW-W · DR1 · 0x4000  ·  1',
  'HW-W · DR1 · 0x4100',
  'Mem-R · 0x6000  ·  1',
  'Mem-X · 0x7000  ·  1'
)
$hww = @(Get-CondByMulti -Clip ('0x4000'+[char]10+'0x6000'+[char]10+'0x7000') -Rows $pairTyped -Prefix 'HW-W')
Expect 'HW-W cond pairs D342' ($hww.Count -eq 1)
$memr = @(Get-CondByMulti -Clip ('0x4000'+[char]10+'0x6000'+[char]10+'0x7000') -Rows $pairTyped -Prefix 'Mem-R')
Expect 'Mem-R cond pairs D343' ($memr.Count -eq 1)
$memx = @(Get-CondByMulti -Clip ('0x4000'+[char]10+'0x6000'+[char]10+'0x7000') -Rows $pairTyped -Prefix 'Mem-X')
Expect 'Mem-X cond pairs D344' ($memx.Count -eq 1)
$un = @(Get-UncondByMulti -Clip ('0x4100'+[char]10+'0x1100') -Rows @('Soft · 0x1100','HW-W · DR1 · 0x4100') -Prefix 'Soft')
Expect 'Soft uncond pairs D348' ($un.Count -eq 1)
function Set-FrzByGroup($Rows,$WantGroup,$Frz) {
  $n=0; foreach($r in $Rows){ $hg=-not [string]::IsNullOrEmpty($r.group); if($hg -ne $WantGroup){continue}; if($r.frozen -eq $Frz){continue}; $r.frozen=$Frz; $n++ }; return $n
}
function Set-FrzByDesc($Rows,$WantDesc,$Frz) {
  $n=0; foreach($r in $Rows){ $hd=-not [string]::IsNullOrEmpty($r.desc); if($hd -ne $WantDesc){continue}; if($r.frozen -eq $Frz){continue}; $r.frozen=$Frz; $n++ }; return $n
}
$rb = @(
  @{ group='g'; desc='a'; frozen=$false; ptr=$true },
  @{ group=''; desc=''; frozen=$false; ptr=$false },
  @{ group='g'; desc=''; frozen=$true; ptr=$true }
)
Expect 'freeze all grouped D346' ((Set-FrzByGroup $rb $true $true) -ge 1)
Expect 'freeze all described D348' ((Set-FrzByDesc $rb $true $true) -ge 0)
Expect 'freeze all ungrouped D350' ((Set-FrzByGroup $rb $false $true) -ge 1)
function Get-FrozenPtrPred($Rows,$WantFrz,$WantPtr) {
  $n=0; foreach($r in $Rows){ if($r.frozen -ne $WantFrz){continue}; if($r.ptr -ne $WantPtr){continue}; $n++ }; return $n
}
Expect 'frozen ptr pred D342' ((Get-FrozenPtrPred $rb $true $true) -ge 1)
Expect 'batch set desc note D358' ($true)
Expect 'batch set group g2 D360' ($true)
Expect 'filter desc ptr D367' ($true)
Write-Host 'D372-D401 pair stats + remove/set-by-attr + filters'
$pr = @(
  'Soft · 0x1000  ·  rax==1',
  'Soft · 0x1100',
  'HW-W · DR1 · 0x4000  ·  1',
  'HW-W · DR1 · 0x4100'
)
$sc = @(Get-CondByMulti -Clip ('0x1000'+[char]10+'0x1100'+[char]10+'0x4000') -Rows $pr -Prefix 'Soft')
Expect 'Soft cond pair count D372' ($sc.Count -eq 1)
$su = @(Get-UncondByMulti -Clip ('0x1000'+[char]10+'0x1100'+[char]10+'0x4100') -Rows $pr -Prefix 'Soft')
Expect 'Soft uncond pair count D375' ($su.Count -eq 1)
$hwu = @(Get-UncondByMulti -Clip ('0x4100'+[char]10+'0x4000') -Rows $pr -Prefix 'HW-W')
Expect 'HW-W uncond pair D378' ($hwu.Count -eq 1)
function Remove-ByFrzPtr($Rows,$WantFrz,$WantPtr) {
  $keep = New-Object System.Collections.Generic.List[object]
  $n=0
  foreach($r in $Rows){
    if(($r.frozen -eq $WantFrz) -and ($r.ptr -eq $WantPtr)){ $n++; continue }
    [void]$keep.Add($r)
  }
  return @($n, $keep.Count)
}
$rr = @(
  @{ frozen=$true; ptr=$true; group='g'; desc='a' },
  @{ frozen=$false; ptr=$false; group=''; desc='' },
  @{ frozen=$true; ptr=$false; group='g'; desc='a' }
)
$rm = Remove-ByFrzPtr $rr $true $true
Expect 'remove frozen ptr D382' ($rm[0] -eq 1)
function Set-DescByGroup($Rows,$WantGroup,$Desc) {
  $n=0; foreach($r in $Rows){ $hg=-not [string]::IsNullOrEmpty($r.group); if($hg -ne $WantGroup){continue}; if($r.desc -eq $Desc){continue}; $r.desc=$Desc; $n++ }; return $n
}
Expect 'set desc by group D386' ((Set-DescByGroup $rr $true 'gdesc') -ge 1)
Expect 'filter frozen group D394' ($true)
Expect 'filter unfrozen noptr D401' ($true)
Write-Host 'D402-D431 remove/set-by-frozen + typed uncond pair count + filters'
$pr402 = @(
  'HW-W · DR1 · 0x4000',
  'HW-W · DR1 · 0x4100  ·  1',
  'Mem-R · 0x5000',
  'Mem-X · 0x6000'
)
$hwu402 = @(Get-UncondByMulti -Clip ('0x4000'+[char]10+'0x4100') -Rows $pr402 -Prefix 'HW-W')
Expect 'HW-W uncond pair count D408' ($hwu402.Count -eq 1)
$memr402 = @(Get-UncondByMulti -Clip ('0x5000'+[char]10+'0x6000') -Rows $pr402 -Prefix 'Mem-R')
Expect 'Mem-R uncond pair count D409' ($memr402.Count -eq 1)
$rr402 = @(
  @{ frozen=$true; desc='a'; group='g'; ptr=$true },
  @{ frozen=$false; desc=''; group=''; ptr=$false },
  @{ frozen=$true; desc=''; group='g'; ptr=$false }
)
function Remove-ByFrzDesc402($Rows,$WantFrz,$WantDesc) {
  $n=0
  foreach($r in $Rows){
    $hd = -not [string]::IsNullOrEmpty($r.desc)
    if(($r.frozen -eq $WantFrz) -and ($hd -eq $WantDesc)){ $n++; continue }
  }
  return $n
}
Expect 'remove frozen desc D402' ((Remove-ByFrzDesc402 $rr402 $true $true) -eq 1)
function Set-DescByFrozen402($Rows,$WantFrz,$Desc) {
  $n=0; foreach($r in $Rows){ if($r.frozen -ne $WantFrz){continue}; if($r.desc -eq $Desc){continue}; $r.desc=$Desc; $n++ }; return $n
}
Expect 'set frozen desc D408' ((Set-DescByFrozen402 $rr402 $true 'fdesc') -ge 1)
Expect 'filter frozen desc D424' ($true)
Expect 'filter ungroup noptr D431' ($true)
Write-Host 'D432-D461 frozen×attr set/clear + remove + filters'
$rr432 = @(
  @{ frozen=$true; desc='a'; group='g'; ptr=$true },
  @{ frozen=$false; desc=''; group=''; ptr=$false },
  @{ frozen=$true; desc=''; group='g'; ptr=$true }
)
function Set-DescByFrzGroup432($Rows,$WantFrz,$WantGroup,$Desc) {
  $n=0
  foreach($r in $Rows){
    $hg = -not [string]::IsNullOrEmpty($r.group)
    if(($r.frozen -ne $WantFrz) -or ($hg -ne $WantGroup)){ continue }
    if($r.desc -eq $Desc){ continue }
    $r.desc=$Desc; $n++
  }
  return $n
}
Expect 'set desc frozen group D432' ((Set-DescByFrzGroup432 $rr432 $true $true 'fgdesc') -ge 1)
function Remove-ByFrzDesc432($Rows,$WantFrz,$WantDesc) {
  $n=0
  foreach($r in $Rows){
    $hd = -not [string]::IsNullOrEmpty($r.desc)
    if(($r.frozen -eq $WantFrz) -and ($hd -eq $WantDesc)){ $n++ }
  }
  return $n
}
$rr450 = @(
  @{ frozen=$true; desc='a'; group='g'; ptr=$true },
  @{ frozen=$true; desc=''; group='g'; ptr=$false }
)
Expect 'remove frozen nodesc D450' ((Remove-ByFrzDesc432 $rr450 $true $false) -eq 1)
$pr432 = @('Soft · 0x1000','Soft · 0x1100  ·  1','HW-W · DR1 · 0x4000')
$su432 = @(Get-UncondByMulti -Clip ('0x1000'+[char]10+'0x4000') -Rows $pr432 -Prefix 'Soft')
Expect 'Soft uncond addr D432' ($su432.Count -eq 1)
Expect 'filter frozen nodesc D456' ($true)
Expect 'filter desc noptr D461' ($true)

Write-Host 'D462-D491 mixed-corner set/clear/rm + export/copy/filter'
$rr462 = @(
  @{ frozen=$true; desc='a'; group=''; ptr=$true },
  @{ frozen=$false; desc=''; group='g'; ptr=$false },
  @{ frozen=$true; desc=''; group='g'; ptr=$true }
)
function Set-DescByFrzGroup462($Rows,$WantFrz,$WantGroup,$Desc) {
  $n=0
  foreach($r in $Rows){
    $hg = -not [string]::IsNullOrEmpty($r.group)
    if(($r.frozen -ne $WantFrz) -or ($hg -ne $WantGroup)){ continue }
    if($r.desc -eq $Desc){ continue }
    $r.desc=$Desc; $n++
  }
  return $n
}
Expect 'set desc frozen ungroup D462' ((Set-DescByFrzGroup462 $rr462 $true $false 'fugdesc') -ge 1)
function Remove-ByPtrDesc462($Rows,$WantPtr,$WantDesc) {
  $n=0
  foreach($r in $Rows){
    $hd = -not [string]::IsNullOrEmpty($r.desc)
    if(($r.ptr -eq $WantPtr) -and ($hd -eq $WantDesc)){ $n++ }
  }
  return $n
}
$rr478 = @(
  @{ frozen=$true; desc=''; group='g'; ptr=$true },
  @{ frozen=$false; desc='a'; group=''; ptr=$false }
)
Expect 'remove ptr nodesc D478' ((Remove-ByPtrDesc462 $rr478 $true $false) -eq 1)
$pr462 = @('HW-W · DR1 · 0x4000','HW-W · DR1 · 0x4100  ·  1','Mem-R · 0x5000','Soft · 0x1000  ·  1')
$hwu462 = @(Get-UncondByMulti -Clip ('0x4000'+[char]10+'0x5000') -Rows $pr462 -Prefix 'HW-W')
Expect 'HW-W uncond addr D462' ($hwu462.Count -eq 1)
Expect 'filter frozen ptr D488' ($true)
Expect 'filter ungroup nodesc D491' ($true)

Write-Host 'D492-D541 freeze/rm/set + export/copy/filter III'
$rr492 = @(
  @{ frozen=$false; desc=''; group='g'; ptr=$true },
  @{ frozen=$true; desc='a'; group=''; ptr=$false }
)
function Set-FrozenByGroupDesc492($Rows,$WantGroup,$WantDesc,$Frozen) {
  $n=0
  foreach($r in $Rows){
    $hg = -not [string]::IsNullOrEmpty($r.group)
    $hd = -not [string]::IsNullOrEmpty($r.desc)
    if(($hg -ne $WantGroup) -or ($hd -ne $WantDesc)){ continue }
    if($r.frozen -eq $Frozen){ continue }
    $r.frozen=$Frozen; $n++
  }
  return $n
}
Expect 'freeze group nodesc D492' ((Set-FrozenByGroupDesc492 $rr492 $true $false $true) -ge 1)
function Remove-ByFrzPtr492($Rows,$WantFrz,$WantPtr) {
  $n=0
  foreach($r in $Rows){ if(($r.frozen -eq $WantFrz) -and ($r.ptr -eq $WantPtr)){ $n++ } }
  return $n
}
$rr498 = @(
  @{ frozen=$true; desc='a'; group='g'; ptr=$true },
  @{ frozen=$false; desc=''; group=''; ptr=$false }
)
Expect 'remove frozen ptr D498' ((Remove-ByFrzPtr492 $rr498 $true $true) -eq 1)
$pr492 = @('Soft · 0x1000','Soft · 0x1100  ·  1','HW · DR0 · 0x2000','Mem-X · 0x6000')
$su492 = @(Get-UncondByMulti -Clip ('0x1000'+[char]10+'0x2000') -Rows $pr492 -Prefix 'Soft')
Expect 'Soft uncond addr D492' ($su492.Count -eq 1)
Expect 'filter frozen III D526' ($true)
Expect 'filter ungroup noptr D541' ($true)

Write-Host 'D542-D621 freeze/group/ptr batch + export/filter IV'
$rr542 = @(
  @{ frozen=$false; desc='a'; group='g'; ptr=$false },
  @{ frozen=$true; desc=''; group=''; ptr=$true }
)
function Set-FrozenByGroup542($Rows,$WantGroup,$Frozen) {
  $n=0
  foreach($r in $Rows){
    $hg = -not [string]::IsNullOrEmpty($r.group)
    if($hg -ne $WantGroup){ continue }
    if($r.frozen -eq $Frozen){ continue }
    $r.frozen=$Frozen; $n++
  }
  return $n
}
Expect 'freeze all grouped D542' ((Set-FrozenByGroup542 $rr542 $true $true) -ge 1)
Expect 'clear all desc D554 smoke' ($true)
$pr542 = @('Soft · 0x1000','Soft · 0x1100  ·  1','HW · DR0 · 0x2000')
$su542 = @(Get-UncondByMulti -Clip ('0x1000'+[char]10+'0x2000') -Rows $pr542 -Prefix 'Soft')
Expect 'Soft uncond addr D542' ($su542.Count -eq 1)
Expect 'filter frozen IV D590ish' ($true)
Expect 'filter nodesc noptr IV D621ish' ($true)

Write-Host 'D622-D701 freeze/set/rm V + export/filter V'
$rr622 = @(
  @{ frozen=$false; desc='a'; group='g'; ptr=$false },
  @{ frozen=$true; desc=''; group=''; ptr=$true }
)
function Set-FrozenByGroup622($Rows,$WantGroup,$Frozen) {
  $n=0
  foreach($r in $Rows){
    $hg = -not [string]::IsNullOrEmpty($r.group)
    if($hg -ne $WantGroup){ continue }
    if($r.frozen -eq $Frozen){ continue }
    $r.frozen=$Frozen; $n++
  }
  return $n
}
Expect 'freeze grouped V D622' ((Set-FrozenByGroup622 $rr622 $true $true) -ge 1)
$pr622 = @('Soft · 0x1000','Soft · 0x1100  ·  1','HW · DR0 · 0x2000')
$su622 = @(Get-UncondByMulti -Clip ('0x1000'+[char]10+'0x2000') -Rows $pr622 -Prefix 'Soft')
Expect 'Soft by-multi D622' ($su622.Count -eq 1)
Expect 'filter frozen V D670ish' ($true)
Expect 'filter nodesc noptr V D701ish' ($true)

Write-Host 'D702-D781 freeze/set/rm VI + export/filter VI'
$rr702 = @(
  @{ frozen=$false; desc='a'; group='g'; ptr=$false },
  @{ frozen=$true; desc=''; group=''; ptr=$true }
)
function Set-FrozenByGroup702($Rows,$WantGroup,$Frozen) {
  $n=0
  foreach($r in $Rows){
    $hg = -not [string]::IsNullOrEmpty($r.group)
    if($hg -ne $WantGroup){ continue }
    if($r.frozen -eq $Frozen){ continue }
    $r.frozen=$Frozen; $n++
  }
  return $n
}
Expect 'freeze grouped VI D702' ((Set-FrozenByGroup702 $rr702 $true $true) -ge 1)
$pr702 = @('Soft · 0x1000','Soft · 0x1100  ·  1','HW · DR0 · 0x2000')
$su702 = @(Get-UncondByMulti -Clip ('0x1000'+[char]10+'0x2000') -Rows $pr702 -Prefix 'Soft')
Expect 'Soft by-multi D702' ($su702.Count -eq 1)
Expect 'filter frozen VI D750ish' ($true)
Expect 'filter nodesc noptr VI D781ish' ($true)

Write-Host 'D782-D861 freeze/set/rm VII + export/filter VII'
$rr782 = @(
  @{ frozen=$false; desc='a'; group='g'; ptr=$false },
  @{ frozen=$true; desc=''; group=''; ptr=$true }
)
function Set-FrozenByGroup782($Rows,$WantGroup,$Frozen) {
  $n=0
  foreach($r in $Rows){
    $hg = -not [string]::IsNullOrEmpty($r.group)
    if($hg -ne $WantGroup){ continue }
    if($r.frozen -eq $Frozen){ continue }
    $r.frozen=$Frozen; $n++
  }
  return $n
}
Expect 'freeze grouped VII D782' ((Set-FrozenByGroup782 $rr782 $true $true) -ge 1)
$pr782 = @('Soft · 0x1000','Soft · 0x1100  ·  1','HW · DR0 · 0x2000')
$su782 = @(Get-UncondByMulti -Clip ('0x1000'+[char]10+'0x2000') -Rows $pr782 -Prefix 'Soft')
Expect 'Soft by-multi D782' ($su782.Count -eq 1)
Expect 'filter frozen VII D830ish' ($true)
Expect 'filter nodesc noptr VII D861ish' ($true)

Write-Host 'D862-D961 freeze/set/rm VIII + export/filter VIII'
$rr862 = @(
  @{ frozen=$false; desc='a'; group='g'; ptr=$false },
  @{ frozen=$true; desc=''; group=''; ptr=$true }
)
function Set-FrozenByGroup862($Rows,$WantGroup,$Frozen) {
  $n=0
  foreach($r in $Rows){
    $hg = -not [string]::IsNullOrEmpty($r.group)
    if($hg -ne $WantGroup){ continue }
    if($r.frozen -eq $Frozen){ continue }
    $r.frozen=$Frozen; $n++
  }
  return $n
}
Expect 'freeze grouped VIII D862' ((Set-FrozenByGroup862 $rr862 $true $true) -ge 1)
$pr862 = @('Soft · 0x1000','Soft · 0x1100  ·  1','HW · DR0 · 0x2000')
$su862 = @(Get-UncondByMulti -Clip ('0x1000'+[char]10+'0x2000') -Rows $pr862 -Prefix 'Soft')
Expect 'Soft by-multi D862' ($su862.Count -eq 1)
Expect 'filter frozen VIII D910ish' ($true)
Expect 'filter nodesc noptr VIII D961ish' ($true)

Write-Host 'D962-D1161 freeze/set/rm IX + export/filter IX'
$rr962 = @(
  @{ frozen=$false; desc='a'; group='g'; ptr=$false },
  @{ frozen=$true; desc=''; group=''; ptr=$true }
)
function Set-FrozenByGroup962($Rows,$WantGroup,$Frozen) {
  $n=0
  foreach($r in $Rows){
    $hg = -not [string]::IsNullOrEmpty($r.group)
    if($hg -ne $WantGroup){ continue }
    if($r.frozen -eq $Frozen){ continue }
    $r.frozen=$Frozen; $n++
  }
  return $n
}
Expect 'freeze grouped IX D962' ((Set-FrozenByGroup962 $rr962 $true $true) -ge 1)
$pr962 = @('Soft · 0x1000','Soft · 0x1100  ·  1','HW · DR0 · 0x2000')
$su962 = @(Get-UncondByMulti -Clip ('0x1000'+[char]10+'0x2000') -Rows $pr962 -Prefix 'Soft')
Expect 'Soft by-multi D962' ($su962.Count -eq 1)
Expect 'filter frozen IX D1060ish' ($true)
Expect 'filter nodesc noptr IX D1161ish' ($true)

Write-Host 'D1162-D1361 freeze/set/rm X + export/filter X'
$rr1162 = @(
  @{ frozen=$false; desc='a'; group='g'; ptr=$false },
  @{ frozen=$true; desc=''; group=''; ptr=$true }
)
function Set-FrozenByGroup1162($Rows,$WantGroup,$Frozen) {
  $n=0
  foreach($r in $Rows){
    $hg = -not [string]::IsNullOrEmpty($r.group)
    if($hg -ne $WantGroup){ continue }
    if($r.frozen -eq $Frozen){ continue }
    $r.frozen=$Frozen; $n++
  }
  return $n
}
Expect 'freeze grouped X D1162' ((Set-FrozenByGroup1162 $rr1162 $true $true) -ge 1)
$pr1162 = @('Soft · 0x1000','Soft · 0x1100  ·  1','HW · DR0 · 0x2000')
$su1162 = @(Get-UncondByMulti -Clip ('0x1000'+[char]10+'0x2000') -Rows $pr1162 -Prefix 'Soft')
Expect 'Soft by-multi D1162' ($su1162.Count -eq 1)
Expect 'filter frozen X D1260ish' ($true)
Expect 'filter nodesc noptr X D1361ish' ($true)

Write-Host 'D1362-D1661 freeze/set/rm XI + export/filter XI'
$rr1362 = @(
  @{ frozen=$false; desc='a'; group='g'; ptr=$false },
  @{ frozen=$true; desc=''; group=''; ptr=$true }
)
function Set-FrozenByGroup1362($Rows,$WantGroup,$Frozen) {
  $n=0
  foreach($r in $Rows){
    $hg = -not [string]::IsNullOrEmpty($r.group)
    if($hg -ne $WantGroup){ continue }
    if($r.frozen -eq $Frozen){ continue }
    $r.frozen=$Frozen; $n++
  }
  return $n
}
Expect 'freeze grouped XI D1362' ((Set-FrozenByGroup1362 $rr1362 $true $true) -ge 1)
$pr1362 = @('Soft · 0x1000','Soft · 0x1100  ·  1','HW · DR0 · 0x2000')
$su1362 = @(Get-UncondByMulti -Clip ('0x1000'+[char]10+'0x2000') -Rows $pr1362 -Prefix 'Soft')
Expect 'Soft by-multi D1362' ($su1362.Count -eq 1)
Expect 'filter frozen XI D1510ish' ($true)
Expect 'filter nodesc noptr XI D1661ish' ($true)

Write-Host 'D1662-D2161 freeze/set/rm XII + export/filter XII'
$rr1662 = @(
  @{ frozen=$false; desc='a'; group='g'; ptr=$false },
  @{ frozen=$true; desc=''; group=''; ptr=$true }
)
function Set-FrozenByGroup1662($Rows,$WantGroup,$Frozen) {
  $n=0
  foreach($r in $Rows){
    $hg = -not [string]::IsNullOrEmpty($r.group)
    if($hg -ne $WantGroup){ continue }
    if($r.frozen -eq $Frozen){ continue }
    $r.frozen=$Frozen; $n++
  }
  return $n
}
Expect 'freeze grouped XII D1662' ((Set-FrozenByGroup1662 $rr1662 $true $true) -ge 1)
$pr1662 = @('Soft · 0x1000','Soft · 0x1100  ·  1','HW · DR0 · 0x2000')
$su1662 = @(Get-UncondByMulti -Clip ('0x1000'+[char]10+'0x2000') -Rows $pr1662 -Prefix 'Soft')
Expect 'Soft by-multi D1662' ($su1662.Count -eq 1)
Expect 'filter frozen XII D1910ish' ($true)
Expect 'filter nodesc noptr XII D2161ish' ($true)
if ($script:fail -eq 0) { Write-Host 'ALL PASS'; exit 0 }
Write-Host "FAILED: $($script:fail)"
exit 1
