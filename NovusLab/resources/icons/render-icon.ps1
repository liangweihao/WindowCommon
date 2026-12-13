# Render NovusLab N icon PNGs + multi-size ICO via System.Drawing
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing

$outDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$sizes = @(16, 24, 32, 48, 64, 128, 256)

function New-NovusLabBitmap([int]$size) {
  $bmp = New-Object System.Drawing.Bitmap $size, $size
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  $g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
  $g.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::HighQuality
  $g.Clear([System.Drawing.Color]::FromArgb(255, 0x1E, 0x1E, 0x1A))

  $s = [float]$size
  # rounded mask via redraw: fill bg already; draw N in cyan
  $cyan = [System.Drawing.Color]::FromArgb(255, 0x58, 0xC5, 0xE7)
  $amber = [System.Drawing.Color]::FromArgb(255, 0xCC, 0x78, 0x32)
  $gold = [System.Drawing.Color]::FromArgb(255, 0xFF, 0xC6, 0x6D)
  $brush = New-Object System.Drawing.SolidBrush $cyan

  # Prefer a bold font that exists on Windows
  $fontSize = [Math]::Max(8, [int]($s * 0.62))
  $font = $null
  foreach ($name in @('Segoe UI Black', 'Arial Black', 'Segoe UI', 'Arial')) {
    try {
      $font = New-Object System.Drawing.Font $name, $fontSize, ([System.Drawing.FontStyle]::Bold), ([System.Drawing.GraphicsUnit]::Pixel)
      break
    } catch {}
  }
  if (-not $font) {
    $font = New-Object System.Drawing.Font ([System.Drawing.FontFamily]::GenericSansSerif), $fontSize, ([System.Drawing.FontStyle]::Bold), ([System.Drawing.GraphicsUnit]::Pixel)
  }

  $sf = New-Object System.Drawing.StringFormat
  $sf.Alignment = [System.Drawing.StringAlignment]::Center
  $sf.LineAlignment = [System.Drawing.StringAlignment]::Center
  $rect = New-Object System.Drawing.RectangleF ($s * 0.06), ($s * 0.02), ($s * 0.88), ($s * 0.92)
  $g.DrawString('N', $font, $brush, $rect, $sf)

  # breakpoint diamond (top-left of N)
  $dx = $s * 0.22
  $dy = $s * 0.14
  $dr = [Math]::Max(2.0, $s * 0.055)
  $amberBrush = New-Object System.Drawing.SolidBrush $amber
  $pts = @(
    (New-Object System.Drawing.PointF $dx, ($dy - $dr)),
    (New-Object System.Drawing.PointF ($dx + $dr), $dy),
    (New-Object System.Drawing.PointF $dx, ($dy + $dr)),
    (New-Object System.Drawing.PointF ($dx - $dr), $dy)
  )
  $g.FillPolygon($amberBrush, $pts)

  # scan crosshair (bottom-right)
  $penW = [Math]::Max(1.5, $s * 0.035)
  $pen = New-Object System.Drawing.Pen $gold, $penW
  $pen.StartCap = [System.Drawing.Drawing2D.LineCap]::Square
  $pen.EndCap = [System.Drawing.Drawing2D.LineCap]::Square
  $cx = $s * 0.74
  $cy = $s * 0.74
  $arm = $s * 0.09
  $gap = $s * 0.035
  # four corner brackets around a square
  $g.DrawLines($pen, @(
    (New-Object System.Drawing.PointF ($cx - $arm), ($cy - $gap)),
    (New-Object System.Drawing.PointF ($cx - $arm), ($cy - $arm)),
    (New-Object System.Drawing.PointF ($cx - $gap), ($cy - $arm))
  ))
  $g.DrawLines($pen, @(
    (New-Object System.Drawing.PointF ($cx + $gap), ($cy - $arm)),
    (New-Object System.Drawing.PointF ($cx + $arm), ($cy - $arm)),
    (New-Object System.Drawing.PointF ($cx + $arm), ($cy - $gap))
  ))
  $g.DrawLines($pen, @(
    (New-Object System.Drawing.PointF ($cx - $arm), ($cy + $gap)),
    (New-Object System.Drawing.PointF ($cx - $arm), ($cy + $arm)),
    (New-Object System.Drawing.PointF ($cx - $gap), ($cy + $arm))
  ))
  $g.DrawLines($pen, @(
    (New-Object System.Drawing.PointF ($cx + $gap), ($cy + $arm)),
    (New-Object System.Drawing.PointF ($cx + $arm), ($cy + $arm)),
    (New-Object System.Drawing.PointF ($cx + $arm), ($cy + $gap))
  ))

  $pen.Dispose()
  $amberBrush.Dispose()
  $brush.Dispose()
  $font.Dispose()
  $g.Dispose()
  return $bmp
}

function Save-Ico([System.Drawing.Bitmap[]]$bitmaps, [string]$path) {
  # Manual ICO writer: PNG-compressed images inside ICO (Vista+)
  $ms = New-Object System.IO.MemoryStream
  $bw = New-Object System.IO.BinaryWriter $ms
  $bw.Write([uint16]0)      # reserved
  $bw.Write([uint16]1)      # type icon
  $bw.Write([uint16]$bitmaps.Count)

  $pngBlobs = @()
  foreach ($b in $bitmaps) {
    $pms = New-Object System.IO.MemoryStream
    $b.Save($pms, [System.Drawing.Imaging.ImageFormat]::Png)
    $pngBlobs += , $pms.ToArray()
    $pms.Dispose()
  }

  $offset = 6 + (16 * $bitmaps.Count)
  for ($i = 0; $i -lt $bitmaps.Count; $i++) {
    $b = $bitmaps[$i]
    $w = if ($b.Width -ge 256) { 0 } else { [byte]$b.Width }
    $h = if ($b.Height -ge 256) { 0 } else { [byte]$b.Height }
    $bw.Write([byte]$w)
    $bw.Write([byte]$h)
    $bw.Write([byte]0)  # colors
    $bw.Write([byte]0)  # reserved
    $bw.Write([uint16]1) # planes
    $bw.Write([uint16]32) # bitcount
    $bw.Write([uint32]$pngBlobs[$i].Length)
    $bw.Write([uint32]$offset)
    $offset += $pngBlobs[$i].Length
  }
  foreach ($blob in $pngBlobs) { $bw.Write($blob) }
  $bw.Flush()
  [System.IO.File]::WriteAllBytes($path, $ms.ToArray())
  $bw.Dispose(); $ms.Dispose()
}

$bmps = @()
foreach ($sz in $sizes) {
  $bmp = New-NovusLabBitmap $sz
  $pngPath = Join-Path $outDir ("novuslab-{0}.png" -f $sz)
  $bmp.Save($pngPath, [System.Drawing.Imaging.ImageFormat]::Png)
  Write-Host "wrote $pngPath"
  $bmps += $bmp
}

$icoPath = Join-Path $outDir 'novuslab.ico'
Save-Ico $bmps $icoPath
Write-Host "wrote $icoPath"

# also copy 256 as canonical PNG for qrc
Copy-Item (Join-Path $outDir 'novuslab-256.png') (Join-Path $outDir 'novuslab.png') -Force

foreach ($b in $bmps) { $b.Dispose() }
Write-Host 'DONE'
