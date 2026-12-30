# Fetches the Inter fonts (Regular + Medium) and draws the app icon.
# The original app embeds Inter Regular/Medium (RCDATA 101/102) and a dark rounded icon with the accent infinity mark.
$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Drawing

$root = Split-Path -Parent $PSScriptRoot
$assets = Join-Path $root "src\assets"
$fonts = Join-Path $assets "fonts"
New-Item -ItemType Directory -Force $fonts | Out-Null

$tmp = Join-Path $env:RUNNER_TEMP "inter-4.1"
if (-not (Test-Path (Join-Path $tmp "extras\ttf\Inter-Regular.ttf"))) {
    $zip = Join-Path $env:RUNNER_TEMP "inter-4.1.zip"
    Write-Host "Downloading Inter 4.1..."
    Invoke-WebRequest -Uri "https://github.com/rsms/inter/releases/download/v4.1/Inter-4.1.zip" -OutFile $zip -UseBasicParsing
    Expand-Archive -Path $zip -DestinationPath $tmp -Force
}
Copy-Item (Join-Path $tmp "extras\ttf\Inter-Regular.ttf") (Join-Path $fonts "Inter-Regular.ttf") -Force
Copy-Item (Join-Path $tmp "extras\ttf\Inter-Medium.ttf") (Join-Path $fonts "Inter-Medium.ttf") -Force
Write-Host "Fonts ready:"
Get-ChildItem $fonts | Select-Object Name, Length

function New-IconPng([int]$s) {
    $bmp = [System.Drawing.Bitmap]::new($s, $s)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $g.Clear([System.Drawing.Color]::Transparent)
    $pad = [float]($s * 0.05)
    $w = [float]($s - 2 * $pad)
    $r = [float]($s * 0.24)
    $d = $r * 2
    $path = [System.Drawing.Drawing2D.GraphicsPath]::new()
    $path.AddArc($pad, $pad, $d, $d, 180, 90)
    $path.AddArc($pad + $w - $d, $pad, $d, $d, 270, 90)
    $path.AddArc($pad + $w - $d, $pad + $w - $d, $d, $d, 0, 90)
    $path.AddArc($pad, $pad + $w - $d, $d, $d, 90, 90)
    $path.CloseFigure()
    $bg = [System.Drawing.SolidBrush]::new([System.Drawing.Color]::FromArgb(255, 16, 17, 21))
    $g.FillPath($bg, $path)
    $th = [float]([Math]::Max(1.15, $s * 0.072))
    $pen = [System.Drawing.Pen]::new([System.Drawing.Color]::FromArgb(255, 242, 169, 126), $th)
    $pen.StartCap = [System.Drawing.Drawing2D.LineCap]::Round
    $pen.EndCap = [System.Drawing.Drawing2D.LineCap]::Round
    $rr = [float]($s * 0.185)
    $dx = [float]($s * 0.150)
    $cx = [float]($s * 0.5)
    $cy = [float]($s * 0.5)
    $g.DrawEllipse($pen, $cx - $dx - $rr, $cy - $rr, 2 * $rr, 2 * $rr)
    $g.DrawEllipse($pen, $cx + $dx - $rr, $cy - $rr, 2 * $rr, 2 * $rr)
    $g.Dispose()
    $ms = [System.IO.MemoryStream]::new()
    $bmp.Save($ms, [System.Drawing.Imaging.ImageFormat]::Png)
    $bmp.Dispose()
    return $ms.ToArray()
}

$png = New-IconPng 256
[System.IO.File]::WriteAllBytes((Join-Path $assets "app_icon.png"), $png)

$sizes = 16, 24, 32, 48, 64, 128, 256
$imgs = @()
foreach ($sz in $sizes) { $imgs += , (New-IconPng $sz) }
$fs = [System.IO.File]::Create((Join-Path $assets "app.ico"))
$bw = [System.IO.BinaryWriter]::new($fs)
$bw.Write([uint16]0)
$bw.Write([uint16]1)
$bw.Write([uint16]$sizes.Count)
$offset = 6 + 16 * $sizes.Count
for ($i = 0; $i -lt $sizes.Count; $i++) {
    $sz = $sizes[$i]
    $data = $imgs[$i]
    $b = if ($sz -ge 256) { [byte]0 } else { [byte]$sz }
    $bw.Write($b); $bw.Write($b); $bw.Write([byte]0); $bw.Write([byte]0)
    $bw.Write([uint16]1); $bw.Write([uint16]32)
    $bw.Write([uint32]$data.Length); $bw.Write([uint32]$offset)
    $offset += $data.Length
}
for ($i = 0; $i -lt $sizes.Count; $i++) { $bw.Write($imgs[$i]) }
$bw.Close()
$fs.Close()
Write-Host "Icon written: $((Get-Item (Join-Path $assets 'app.ico')).Length) bytes"
