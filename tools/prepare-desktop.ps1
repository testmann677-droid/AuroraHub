# Prepares the Windows runner desktop for the real-window screenshots:
# sets a visible plain wallpaper, tries to raise the screen resolution, minimizes other windows.
$ErrorActionPreference = 'Continue'
Add-Type -AssemblyName System.Drawing
Add-Type -AssemblyName System.Windows.Forms

Add-Type @"
using System;
using System.Runtime.InteropServices;
public class DeskNative {
    [DllImport("user32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
    public static extern bool SystemParametersInfo(uint action, uint param, string vparam, uint winini);
    [DllImport("user32.dll")]
    public static extern bool SetThreadExecutionState(uint flags);
    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
    public struct DEVMODE {
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string dmDeviceName;
        public short dmSpecVersion; public short dmDriverVersion; public short dmSize; public short dmDriverExtra; public int dmFields;
        public int dmPositionX; public int dmPositionY; public int dmDisplayOrientation; public int dmDisplayFixedOutput;
        public short dmColor; public short dmDuplex; public short dmYResolution; public short dmTTOption; public short dmCollate;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string dmFormName;
        public short dmLogPixels; public int dmBitsPerPel; public int dmPelsWidth; public int dmPelsHeight; public int dmDisplayFlags; public int dmDisplayFrequency;
        public int dmICMMethod; public int dmICMIntent; public int dmMediaType; public int dmDitherType; public int dmReserved1; public int dmReserved2; public int dmPanningWidth; public int dmPanningHeight;
    }
    [DllImport("user32.dll", CharSet = CharSet.Ansi)]
    public static extern bool EnumDisplaySettingsA(string device, int modeNum, ref DEVMODE dm);
    [DllImport("user32.dll", CharSet = CharSet.Ansi)]
    public static extern int ChangeDisplaySettingsA(ref DEVMODE dm, int flags);
}
"@

[void][DeskNative]::SetThreadExecutionState(0x80000000 -bor 0x00000001) # keep display awake

# 1. Try to raise the resolution so the app window fits with desktop around it.
$chosen = $null
try {
    $modes = @()
    $dm = New-Object DeskNative+DEVMODE
    $dm.dmSize = [short][System.Runtime.InteropServices.Marshal]::SizeOf($dm)
    for ($i = 0; [DeskNative]::EnumDisplaySettingsA($null, $i, [ref]$dm); $i++) {
        if ($dm.dmBitsPerPel -ge 32 -and $dm.dmPelsWidth -ge 1024) {
            $modes += [pscustomobject]@{ W = $dm.dmPelsWidth; H = $dm.dmPelsHeight; Hz = $dm.dmDisplayFrequency }
        }
    }
    $want = @( @(1920,1080), @(1600,900), @(1680,1050), @(1440,900), @(1366,768) )
    foreach ($w in $want) {
        $m = $modes | Where-Object { $_.W -eq $w[0] -and $_.H -eq $w[1] } | Sort-Object Hz -Descending | Select-Object -First 1
        if ($m) { $chosen = $m; break }
    }
    if ($chosen) {
        $cur = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
        if ($cur.Width -ne $chosen.W -or $cur.Height -ne $chosen.H) {
            $d2 = New-Object DeskNative+DEVMODE
            $d2.dmSize = [short][System.Runtime.InteropServices.Marshal]::SizeOf($d2)
            for ($i = 0; [DeskNative]::EnumDisplaySettingsA($null, $i, [ref]$d2); $i++) {
                if ($d2.dmPelsWidth -eq $chosen.W -and $d2.dmPelsHeight -eq $chosen.H -and $d2.dmBitsPerPel -ge 32) { break }
            }
            $r = [DeskNative]::ChangeDisplaySettingsA([ref]$d2, 0)
            Write-Host "ChangeDisplaySettings to $($chosen.W)x$($chosen.H) -> result $r"
        }
    } else {
        Write-Host "No larger display mode offered; keeping current resolution."
    }
} catch {
    Write-Host "Resolution change skipped: $_"
}
Start-Sleep -Seconds 1

# 2. Draw a plain wallpaper (diagonal gradient with soft rings and a label) so the desktop is clearly visible.
try {
    $sw = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds.Width
    $sh = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds.Height
    $bmp = New-Object System.Drawing.Bitmap $sw, $sh
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $rect = New-Object System.Drawing.Rectangle 0, 0, $sw, $sh
    $c1 = [System.Drawing.Color]::FromArgb(18, 44, 70)
    $c2 = [System.Drawing.Color]::FromArgb(96, 48, 108)
    $br = New-Object System.Drawing.Drawing2D.LinearGradientBrush $rect, $c1, $c2, 35.0
    $g.FillRectangle($br, $rect)
    $g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $pen = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(55, 255, 255, 255)), 3
    for ($i = 0; $i -lt 9; $i++) { $g.DrawEllipse($pen, 120 + $i * 190, 90 + ($i % 3) * 240, 240, 240) }
    $pen2 = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(40, 255, 255, 255)), 2
    $g.DrawRectangle($pen2, 18, 18, $sw - 36, $sh - 36)
    $font = New-Object System.Drawing.Font 'Segoe UI', 48, ([System.Drawing.FontStyle]::Bold)
    $brush = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(185, 255, 255, 255))
    $g.DrawString('Infinity desktop test', $font, $brush, 80, ($sh - 200))
    $g.Dispose()
    $wp = Join-Path $env:RUNNER_TEMP 'infinity_wallpaper.bmp'
    $bmp.Save($wp, [System.Drawing.Imaging.ImageFormat]::Bmp)
    $bmp.Dispose()
    $ok = [DeskNative]::SystemParametersInfo(20, 0, $wp, 3)
    Write-Host "Wallpaper set: $wp (SystemParametersInfo=$ok)"
} catch {
    Write-Host "Wallpaper setup failed: $_"
}

# 3. Minimize other windows so the app window sits on plain desktop.
try {
    $sh = New-Object -ComObject Shell.Application
    $sh.MinimizeAll()
} catch { Write-Host "MinimizeAll skipped: $_" }
Start-Sleep -Seconds 2

$b = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
$sess = (Get-Process -Id $PID).SessionId
Write-Host "Desktop ready: screen $($b.Width)x$($b.Height), session $sess, user $env:USERNAME"
