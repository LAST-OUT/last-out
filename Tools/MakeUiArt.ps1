# LAST OUT - draws every 2D UI picture (panels, tiles, logo, icons) into Content/Slate/LastOut.
# Our own art, made from code. Fonts: the engine's Roboto (Apache 2.0). Run again to remake them all.
param([string]$Out = (Join-Path $PSScriptRoot '..\Content\Slate\LastOut'))
Add-Type -AssemblyName System.Drawing
$ErrorActionPreference = 'Stop'
New-Item -ItemType Directory -Force $Out | Out-Null
New-Item -ItemType Directory -Force (Join-Path $Out 'Icons') | Out-Null
$Fonts = New-Object System.Drawing.Text.PrivateFontCollection
$FontDir = 'D:\UE_5.8\Engine\Content\Slate\Fonts'
foreach ($f in 'Roboto-BlackItalic.ttf', 'Roboto-BoldCondensedItalic.ttf', 'Roboto-BoldCondensed.ttf') { $Fonts.AddFontFile((Join-Path $FontDir $f)) }
function Get-Family([string]$Name) { $Fonts.Families | Where-Object { $_.Name -eq $Name } | Select-Object -First 1 }
$Rand = New-Object System.Random 1987

function New-Pic([int]$W, [int]$H) {
    $b = New-Object System.Drawing.Bitmap $W, $H, ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [System.Drawing.Graphics]::FromImage($b)
    $g.SmoothingMode = 'AntiAlias'; $g.InterpolationMode = 'HighQualityBicubic'; $g.PixelOffsetMode = 'HighQuality'
    $g.TextRenderingHint = 'AntiAliasGridFit'
    $g.Clear([System.Drawing.Color]::Transparent)
    return @{ B = $b; G = $g }
}
function Save-Pic($P, [string]$Name) { $P.G.Dispose(); $P.B.Save((Join-Path $Out $Name), [System.Drawing.Imaging.ImageFormat]::Png); $P.B.Dispose() }
function C([int]$a, [int]$r, [int]$g, [int]$b) { [System.Drawing.Color]::FromArgb($a, $r, $g, $b) }
function Brush($c) { New-Object System.Drawing.SolidBrush $c }
function PenOf($c, [float]$w) { $p = New-Object System.Drawing.Pen $c, $w; $p.LineJoin = 'Round'; $p.StartCap = 'Round'; $p.EndCap = 'Round'; return $p }
function Pt([float]$x, [float]$y) { New-Object System.Drawing.PointF $x, $y }
function Poly($g, $brush, [float[]]$xy) { $pts = for ($i = 0; $i -lt $xy.Length; $i += 2) { Pt $xy[$i] $xy[$i + 1] }; $g.FillPolygon($brush, [System.Drawing.PointF[]]$pts) }

# ------------------------------------------------------------------ Surfaces (white based, tinted in game)

# Fine grime: near white grain, scratches and a few stains. Tiles.
$P = New-Pic 256 256
$bmp = $P.B
for ($y = 0; $y -lt 256; $y++) { for ($x = 0; $x -lt 256; $x++) { $v = 228 + $Rand.Next(-14, 15); $bmp.SetPixel($x, $y, (C 255 $v $v $v)) } }
for ($i = 0; $i -lt 26; $i++) {
    $x = $Rand.Next(0, 256); $y = $Rand.Next(0, 256); $l = $Rand.Next(10, 60); $a = $Rand.NextDouble() * 6.28
    $pen = PenOf (C ($Rand.Next(18, 40)) 255 255 255) 1
    foreach ($dx in -256, 0, 256) { foreach ($dy in -256, 0, 256) { $P.G.DrawLine($pen, $x + $dx, $y + $dy, $x + $dx + [Math]::Cos($a) * $l, $y + $dy + [Math]::Sin($a) * $l) } }
}
for ($i = 0; $i -lt 9; $i++) {
    $x = $Rand.Next(0, 256); $y = $Rand.Next(0, 256); $r = $Rand.Next(14, 46)
    $br = Brush (C 14 0 0 0)
    foreach ($dx in -256, 0, 256) { foreach ($dy in -256, 0, 256) { $P.G.FillEllipse($br, $x + $dx - $r, $y + $dy - $r, $r * 2, $r * 1.4) } }
}
Save-Pic $P 'Grime.png'

# Woodland camo in four greys. Tiles. Used faintly behind menus.
$P = New-Pic 512 512
$P.G.Clear((C 255 150 150 150))
foreach ($shade in @(@(205, 70), @(95, 60), @(40, 45))) {
    $br = Brush (C 255 $shade[0] $shade[0] $shade[0])
    for ($i = 0; $i -lt $shade[1]; $i++) {
        $cx = $Rand.Next(0, 512); $cy = $Rand.Next(0, 512); $n = 9; $pts = @()
        $rx = $Rand.Next(18, 60); $ry = $Rand.Next(10, 34); $rot = $Rand.NextDouble() * 3.14
        for ($k = 0; $k -lt $n; $k++) {
            $t = $k / $n * 6.283; $m = 0.6 + $Rand.NextDouble() * 0.6
            $px = [Math]::Cos($t) * $rx * $m; $py = [Math]::Sin($t) * $ry * $m
            $pts += Pt ($cx + $px * [Math]::Cos($rot) - $py * [Math]::Sin($rot)) ($cy + $px * [Math]::Sin($rot) + $py * [Math]::Cos($rot))
        }
        foreach ($dx in -512, 0, 512) { foreach ($dy in -512, 0, 512) {
            $moved = [System.Drawing.PointF[]]($pts | ForEach-Object { Pt ($_.X + $dx) ($_.Y + $dy) })
            $P.G.FillClosedCurve($br, $moved, 'Alternate', 0.6)
        } }
    }
}
Save-Pic $P 'Camo.png'

# Button / panel fill: flat white, darker at the bottom, a light top lip.
$P = New-Pic 64 64
$lg = New-Object System.Drawing.Drawing2D.LinearGradientBrush (New-Object System.Drawing.Rectangle 0, 0, 64, 64), (C 255 255 255 255), (C 255 200 200 200), 90
$P.G.FillRectangle($lg, 0, 0, 64, 64)
$P.G.FillRectangle((Brush (C 255 255 255 255)), 0, 0, 64, 2)
$P.G.FillRectangle((Brush (C 255 150 150 150)), 0, 62, 64, 2)
Save-Pic $P 'ButtonFill.png'

# Item tile: dark top, coloured light rising from the bottom, thin rim. Tinted by rarity.
$P = New-Pic 128 128
$lg = New-Object System.Drawing.Drawing2D.LinearGradientBrush (New-Object System.Drawing.Rectangle 0, 0, 128, 128), (C 255 70 70 70), (C 255 255 255 255), 90
$blend = New-Object System.Drawing.Drawing2D.Blend 3; $blend.Factors = [float[]](0, 0.25, 1); $blend.Positions = [float[]](0, 0.55, 1); $lg.Blend = $blend
$P.G.FillRectangle($lg, 0, 0, 128, 128)
$P.G.DrawRectangle((PenOf (C 255 255 255 255) 2), 1, 1, 126, 126)
Save-Pic $P 'Tile.png'

# Corner brackets, like a sight picture. Box brush, white.
$P = New-Pic 64 64
$pen = New-Object System.Drawing.Pen (C 255 255 255 255), 3
foreach ($c in @(@(1, 1, 1, 1), @(62, 1, -1, 1), @(1, 62, 1, -1), @(62, 62, -1, -1))) {
    $P.G.DrawLine($pen, $c[0], $c[1], $c[0] + 14 * $c[2], $c[1]); $P.G.DrawLine($pen, $c[0], $c[1], $c[0], $c[1] + 14 * $c[3])
}
Save-Pic $P 'Brackets.png'

# Black fade from the left edge, for menus that sit over a scene.
$P = New-Pic 1024 8
$lg = New-Object System.Drawing.Drawing2D.LinearGradientBrush (New-Object System.Drawing.Rectangle 0, 0, 1024, 8), (C 245 4 5 3), (C 0 4 5 3), 0
$blend = New-Object System.Drawing.Drawing2D.Blend 4; $blend.Factors = [float[]](0, 0.15, 0.6, 1); $blend.Positions = [float[]](0, 0.4, 0.75, 1); $lg.Blend = $blend
$P.G.FillRectangle($lg, 0, 0, 1024, 8)
Save-Pic $P 'FadeLeft.png'

# Same, top to bottom (for the bottom bar).
$P = New-Pic 8 256
$lg = New-Object System.Drawing.Drawing2D.LinearGradientBrush (New-Object System.Drawing.Rectangle 0, 0, 8, 256), (C 0 4 5 3), (C 235 4 5 3), 90
$P.G.FillRectangle($lg, 0, 0, 8, 256)
Save-Pic $P 'FadeUp.png'

# Round vignette.
$P = New-Pic 512 512
$path = New-Object System.Drawing.Drawing2D.GraphicsPath; $path.AddEllipse(-180, -140, 872, 792)
$pg = New-Object System.Drawing.Drawing2D.PathGradientBrush $path
$pg.CenterColor = C 0 0 0 0; $pg.SurroundColors = [System.Drawing.Color[]]@(C 230 0 0 0)
$blend = New-Object System.Drawing.Drawing2D.Blend 3; $blend.Factors = [float[]](0, 0.7, 1); $blend.Positions = [float[]](0, 0.45, 1); $pg.Blend = $blend
$P.G.Clear((C 230 0 0 0)); $P.G.CompositingMode = 'SourceCopy'; $P.G.FillPath($pg, $path)
Save-Pic $P 'Vignette.png'

# Hazard stripes (coloured, not tinted).
$P = New-Pic 64 16
$P.G.Clear((C 255 20 20 16))
for ($x = -32; $x -lt 96; $x += 16) { Poly $P.G (Brush (C 255 222 176 40)) @($x, 16, ($x + 8), 16, ($x + 24), 0, ($x + 16), 0) }
Save-Pic $P 'Hazard.png'

# Soft round glow (blips, chips).
$P = New-Pic 64 64
$path = New-Object System.Drawing.Drawing2D.GraphicsPath; $path.AddEllipse(0, 0, 64, 64)
$pg = New-Object System.Drawing.Drawing2D.PathGradientBrush $path; $pg.CenterColor = C 255 255 255 255; $pg.SurroundColors = [System.Drawing.Color[]]@(C 0 255 255 255)
$P.G.FillPath($pg, $path)
Save-Pic $P 'Glow.png'

# Filled circle with a hard edge (chips, dots).
$P = New-Pic 64 64
$P.G.FillEllipse((Brush (C 255 255 255 255)), 1, 1, 62, 62)
Save-Pic $P 'Disc.png'

# ------------------------------------------------------------------ Logo

$black = Get-Family 'Roboto Bk'
$P = New-Pic 1400 300
$P.G.TextRenderingHint = 'AntiAlias'
$fmt = New-Object System.Drawing.StringFormat
$font = New-Object System.Drawing.Font $black, 210, ([System.Drawing.FontStyle]::Italic), ([System.Drawing.GraphicsUnit]::Pixel)
$text = 'LAST OUT'
# Olive drop shadow, then sand face, then stencil cuts through both.
$shadow = New-Object System.Drawing.Drawing2D.GraphicsPath; $shadow.AddString($text, $black, [int][System.Drawing.FontStyle]::Italic, 210, (Pt 64 22), $fmt)
$face = New-Object System.Drawing.Drawing2D.GraphicsPath; $face.AddString($text, $black, [int][System.Drawing.FontStyle]::Italic, 210, (Pt 52 10), $fmt)
$P.G.FillPath((Brush (C 255 52 60 30)), $shadow)
$lg = New-Object System.Drawing.Drawing2D.LinearGradientBrush (New-Object System.Drawing.Rectangle 0, 40, 10, 200), (C 255 246 236 206), (C 255 206 186 128), 90
$P.G.FillPath($lg, $face)
$P.G.DrawPath((PenOf (C 255 30 32 20) 3), $face)
$P.G.CompositingMode = 'SourceCopy'
$clear = Brush (C 0 0 0 0)
foreach ($y in 118, 168) { $P.G.FillRectangle($clear, 0, $y, 1400, 7) }
$P.G.CompositingMode = 'SourceOver'
# A short rank bar under the word.
$P.G.FillRectangle((Brush (C 255 222 176 40)), 66, 262, 300, 10)
$P.G.FillRectangle((Brush (C 255 222 176 40)), 380, 262, 40, 10)
$P.G.FillRectangle((Brush (C 255 222 176 40)), 432, 262, 16, 10)
Save-Pic $P 'Logo.png'

# ------------------------------------------------------------------ Icons (white on clear, 128 px)

$W = Brush (C 255 255 255 255)
function Icon([string]$Name, [scriptblock]$Draw) {
    $P = New-Pic 128 128
    $g = $P.G
    & $Draw $g
    $P.G.Dispose(); $P.B.Save((Join-Path $Out "Icons\$Name.png"), [System.Drawing.Imaging.ImageFormat]::Png); $P.B.Dispose()
}
function Holes($g, [scriptblock]$Draw) { $g.CompositingMode = 'SourceCopy'; & $Draw (Brush (C 0 0 0 0)); $g.CompositingMode = 'SourceOver' }
function RRect($g, $brush, [float]$x, [float]$y, [float]$w, [float]$h, [float]$r) {
    $p = New-Object System.Drawing.Drawing2D.GraphicsPath
    $p.AddArc($x, $y, $r * 2, $r * 2, 180, 90); $p.AddArc($x + $w - $r * 2, $y, $r * 2, $r * 2, 270, 90)
    $p.AddArc($x + $w - $r * 2, $y + $h - $r * 2, $r * 2, $r * 2, 0, 90); $p.AddArc($x, $y + $h - $r * 2, $r * 2, $r * 2, 90, 90); $p.CloseFigure()
    $g.FillPath($brush, $p)
}
function Star($g, $brush, [float]$cx, [float]$cy, [float]$r) {
    $pts = for ($k = 0; $k -lt 10; $k++) { $rr = if ($k % 2) { $r * 0.42 } else { $r }; $a = -1.5708 + $k * 0.62832; Pt ($cx + [Math]::Cos($a) * $rr) ($cy + [Math]::Sin($a) * $rr) }
    $g.FillPolygon($brush, [System.Drawing.PointF[]]$pts)
}
function Cog($g, [float]$cx, [float]$cy, [float]$r, [int]$teeth) {
    $pts = for ($k = 0; $k -lt $teeth * 4; $k++) { $rr = if (($k % 4) -lt 2) { $r } else { $r * 0.78 }; $a = $k / ($teeth * 4) * 6.2832; Pt ($cx + [Math]::Cos($a) * $rr) ($cy + [Math]::Sin($a) * $rr) }
    $g.FillPolygon($W, [System.Drawing.PointF[]]$pts)
    Holes $g { param($c) $g.FillEllipse($c, $cx - $r * 0.32, $cy - $r * 0.32, $r * 0.64, $r * 0.64) }
}

Icon 'Cash' { param($g) RRect $g $W 10 34 108 60 6; Holes $g { param($c) $g.FillEllipse($c, 48, 48, 32, 32); $g.FillRectangle($c, 18, 42, 8, 8); $g.FillRectangle($c, 102, 76, 8, 8) }; $g.FillEllipse($W, 56, 56, 16, 16) }
Icon 'Notes' { param($g) foreach ($o in 0, 16, 32) { RRect $g $W (6 + $o) (70 - $o) 84 40 4; Holes $g { param($c) $g.FillEllipse($c, (38 + $o), (80 - $o), 20, 20); $g.FillRectangle($c, (4 + $o + 84), (66 - $o), 6, 48) } } }
Icon 'Infamy' { param($g) $g.FillEllipse($W, 22, 12, 84, 78); $g.FillRectangle($W, 40, 74, 48, 32); Holes $g { param($c) $g.FillEllipse($c, 36, 44, 22, 24); $g.FillEllipse($c, 70, 44, 22, 24); Poly $g $c @(64, 70, 57, 84, 71, 84); foreach ($x in 50, 62, 74) { $g.FillRectangle($c, $x, 94, 4, 14) } } }
Icon 'Crate' { param($g) $g.FillRectangle($W, 14, 20, 100, 90); Holes $g { param($c) $g.FillRectangle($c, 24, 30, 80, 70) }; $pen = PenOf (C 255 255 255 255) 10; $g.DrawLine($pen, 26, 32, 102, 98); $g.DrawLine($pen, 102, 32, 26, 98); $g.FillRectangle($W, 14, 58, 100, 12) }
Icon 'Bag' { param($g) RRect $g $W 12 46 104 64 14; $pen = PenOf (C 255 255 255 255) 9; $g.DrawArc($pen, 40, 18, 48, 50, 180, 180); Holes $g { param($c) $g.FillRectangle($c, 12, 70, 104, 4) } }
Icon 'Map' { param($g) Poly $g $W @(8, 30, 44, 18, 84, 30, 120, 18, 120, 98, 84, 110, 44, 98, 8, 110); Holes $g { param($c) $g.FillRectangle($c, 42, 22, 4, 82); $g.FillRectangle($c, 82, 26, 4, 82) }; Holes $g { param($c) $g.FillEllipse($c, 55, 38, 18, 18) } }
Icon 'Pin' { param($g) $g.FillEllipse($W, 30, 8, 68, 68); Poly $g $W @(36, 58, 92, 58, 64, 122); Holes $g { param($c) $g.FillEllipse($c, 50, 28, 28, 28) } }
Icon 'Backpack' { param($g) RRect $g $W 26 24 76 94 18; $pen = PenOf (C 255 255 255 255) 8; $g.DrawArc($pen, 46, 6, 36, 34, 180, 180); Holes $g { param($c) $g.FillRectangle($c, 36, 66, 56, 4) }; RRect $g $W 40 78 48 30 6 }
Icon 'Cog' { param($g) Cog $g 64 64 54 10 }
Icon 'Tick' { param($g) $pen = PenOf (C 255 255 255 255) 20; $g.DrawLines($pen, [System.Drawing.Point[]]@((New-Object System.Drawing.Point 18, 66), (New-Object System.Drawing.Point 50, 98), (New-Object System.Drawing.Point 110, 32))) }
Icon 'Party' { param($g) $g.FillEllipse($W, 70, 18, 34, 34); $g.FillPie($W, 56, 56, 62, 70, 180, 180); Holes $g { param($c) $g.FillEllipse($c, 16, 20, 48, 48); $g.FillPie($c, 2, 58, 76, 80, 180, 180) }; $g.FillEllipse($W, 22, 26, 36, 36); $g.FillPie($W, 8, 66, 64, 70, 180, 180) }
Icon 'Clan' { param($g) Poly $g $W @(64, 6, 114, 22, 110, 74, 64, 122, 18, 74, 14, 22); Holes $g { param($c) Poly $g $c @(34, 50, 64, 70, 94, 50, 94, 64, 64, 84, 34, 64) } }
Icon 'Deploy' { param($g) Poly $g $W @(14, 16, 50, 16, 98, 64, 50, 112, 14, 112, 62, 64); Poly $g $W @(62, 16, 80, 16, 128, 64, 80, 112, 62, 112, 110, 64) }
Icon 'Badge' { param($g) Poly $g $W @(64, 4, 116, 22, 108, 84, 64, 124, 20, 84, 12, 22); Holes $g { param($c) Star $g $c 64 60 36 } ; Star $g $W 64 60 24 }
Icon 'Mask' { param($g) $g.FillEllipse($W, 22, 6, 84, 116); Holes $g { param($c) RRect $g $c 32 44 64 20 9; $g.FillEllipse($c, 52, 86, 24, 16) } }
Icon 'House' { param($g) Poly $g $W @(64, 10, 122, 60, 106, 60, 106, 118, 22, 118, 22, 60, 6, 60); Holes $g { param($c) $g.FillRectangle($c, 52, 78, 24, 40) } }
Icon 'Tent' { param($g) Poly $g $W @(64, 14, 124, 112, 4, 112); Holes $g { param($c) Poly $g $c @(64, 54, 84, 112, 44, 112) } }
Icon 'Bunker' { param($g) $g.FillPie($W, 6, 30, 116, 150, 180, 180); $g.FillRectangle($W, 6, 104, 116, 10); Holes $g { param($c) $g.FillRectangle($c, 30, 70, 68, 10); $g.FillRectangle($c, 52, 86, 24, 20) } }
Icon 'Vehicle' { param($g) Poly $g $W @(6, 80, 14, 54, 46, 50, 60, 28, 98, 28, 108, 52, 122, 58, 122, 86, 6, 86); Holes $g { param($c) Poly $g $c @(66, 36, 94, 36, 100, 52, 62, 52); $g.FillEllipse($c, 18, 70, 34, 34); $g.FillEllipse($c, 84, 70, 34, 34) }; $g.FillEllipse($W, 23, 75, 24, 24); $g.FillEllipse($W, 89, 75, 24, 24) }
Icon 'Lock' { param($g) $pen = PenOf (C 255 255 255 255) 12; $g.DrawArc($pen, 36, 12, 56, 64, 180, 180); RRect $g $W 20 54 88 66 8; Holes $g { param($c) $g.FillEllipse($c, 54, 70, 20, 20); $g.FillRectangle($c, 60, 84, 8, 22) } }
Icon 'Rifle' { param($g) Poly $g $W @(2, 56, 18, 50, 76, 50, 80, 44, 112, 44, 112, 50, 126, 50, 126, 56, 80, 58, 76, 64, 66, 64, 62, 86, 50, 86, 52, 64, 34, 64, 26, 80, 6, 80, 10, 64, 2, 62); $g.FillRectangle($W, 40, 38, 24, 6) }
Icon 'Pistol' { param($g) Poly $g $W @(18, 34, 112, 34, 112, 54, 64, 54, 58, 62, 46, 62, 44, 70, 36, 104, 14, 104, 24, 62, 18, 54) }
Icon 'Shotgun' { param($g) Poly $g $W @(2, 58, 22, 52, 70, 52, 70, 46, 126, 46, 126, 54, 74, 58, 74, 62, 62, 62, 30, 66, 14, 82, 4, 76, 12, 64) ; $g.FillRectangle($W, 78, 58, 30, 8) }
Icon 'Vest' { param($g) Poly $g $W @(30, 8, 50, 8, 56, 26, 72, 26, 78, 8, 98, 8, 112, 40, 108, 118, 20, 118, 16, 40); Holes $g { param($c) foreach ($y in 58, 76, 94) { $g.FillRectangle($c, 30, $y, 68, 4) } } }
Icon 'Helmet' { param($g) $g.FillPie($W, 10, 22, 108, 120, 180, 180); Poly $g $W @(4, 82, 124, 82, 118, 94, 10, 94); Holes $g { param($c) $g.FillRectangle($c, 24, 58, 80, 4) } }
Icon 'Ammo' { param($g) foreach ($x in 18, 50, 82) { $g.FillPie($W, $x, 14, 28, 40, 180, 180); $g.FillRectangle($W, $x, 33, 28, 66); $g.FillRectangle($W, ($x - 2), 102, 32, 12); Holes $g { param($c) $g.FillRectangle($c, $x, 96, 28, 4) } } }
Icon 'Medkit' { param($g) RRect $g $W 8 26 112 84 10; $g.FillRectangle($W, 44, 14, 40, 16); Holes $g { param($c) $g.FillRectangle($c, 54, 44, 20, 50); $g.FillRectangle($c, 39, 59, 50, 20) } }
Icon 'Gem' { param($g) Poly $g $W @(30, 22, 98, 22, 122, 50, 64, 116, 6, 50); Holes $g { param($c) $pen = PenOf (C 0 0 0 0) 4; $g.DrawLine($pen, 6, 50, 122, 50); $g.DrawLine($pen, 46, 24, 64, 112); $g.DrawLine($pen, 82, 24, 64, 112) } }
Icon 'Gold' { param($g) Poly $g $W @(26, 40, 102, 40, 124, 96, 4, 96); Holes $g { param($c) Poly $g $c @(36, 50, 92, 50, 98, 64, 30, 64) } }
Icon 'Cell' { param($g) RRect $g $W 22 20 84 100 8; $g.FillRectangle($W, 46, 8, 36, 14); Holes $g { param($c) Poly $g $c @(70, 34, 44, 74, 62, 74, 56, 106, 86, 62, 68, 62) } }
Icon 'Radio' { param($g) RRect $g $W 20 40 88 80 8; $pen = PenOf (C 255 255 255 255) 6; $g.DrawLine($pen, 86, 40, 104, 6); Holes $g { param($c) $g.FillEllipse($c, 32, 56, 36, 36); $g.FillRectangle($c, 76, 56, 22, 6); $g.FillRectangle($c, 76, 70, 22, 6) } }
Icon 'Drill' { param($g) Poly $g $W @(10, 30, 90, 30, 90, 66, 66, 66, 58, 116, 30, 116, 38, 66, 10, 66); Poly $g $W @(90, 40, 124, 46, 124, 50, 90, 56) }
Icon 'Spool' { param($g) $g.FillEllipse($W, 8, 8, 112, 112); Holes $g { param($c) $g.FillEllipse($c, 44, 44, 40, 40); $pen = PenOf (C 0 0 0 0) 3; foreach ($r in 28, 38) { $g.DrawEllipse($pen, (64 - $r - 12), (64 - $r - 12), ($r * 2 + 24), ($r * 2 + 24)) } } }
Icon 'Jerrycan' { param($g) Poly $g $W @(20, 30, 70, 30, 82, 14, 108, 14, 108, 118, 20, 118); Holes $g { param($c) RRect $g $c 32 22 30 12 4; $pen = PenOf (C 0 0 0 0) 6; $g.DrawLine($pen, 34, 52, 94, 104); $g.DrawLine($pen, 94, 52, 34, 104) } }
Icon 'Tin' { param($g) $g.FillRectangle($W, 22, 30, 84, 74); $g.FillEllipse($W, 22, 18, 84, 26); $g.FillEllipse($W, 22, 90, 84, 26); Holes $g { param($c) $g.FillRectangle($c, 22, 56, 84, 4); $g.FillRectangle($c, 22, 78, 84, 4) } }
Icon 'Bottle' { param($g) $g.FillRectangle($W, 52, 4, 24, 14); Poly $g $W @(54, 18, 74, 18, 74, 40, 98, 60, 98, 122, 30, 122, 30, 60, 54, 40); Holes $g { param($c) $g.FillRectangle($c, 40, 74, 48, 30) } }
Icon 'Optics' { param($g) $g.FillEllipse($W, 6, 52, 52, 60); $g.FillEllipse($W, 70, 52, 52, 60); $g.FillRectangle($W, 14, 22, 36, 60); $g.FillRectangle($W, 78, 22, 36, 60); $g.FillRectangle($W, 50, 40, 28, 22); Holes $g { param($c) $g.FillEllipse($c, 18, 66, 28, 32); $g.FillEllipse($c, 82, 66, 28, 32) } }
Icon 'Parts' { param($g) Cog $g 48 72 40 8; Cog $g 96 34 26 7 }
Icon 'Decoder' { param($g) RRect $g $W 18 10 92 108 8; Holes $g { param($c) $g.FillRectangle($c, 30, 22, 68, 30); foreach ($y in 64, 82, 100) { foreach ($x in 30, 56, 82) { $g.FillRectangle($c, $x, $y, 16, 10) } } } }
Icon 'Barrier' { param($g) RRect $g $W 6 40 116 34 5; Holes $g { param($c) foreach ($k in 0..3) { Poly $g $c @((14 + $k * 28), 74, (30 + $k * 28), 40, (42 + $k * 28), 40, (26 + $k * 28), 74) } }; $g.FillRectangle($W, 18, 74, 10, 40); $g.FillRectangle($W, 100, 74, 10, 40); $g.FillRectangle($W, 10, 110, 26, 8); $g.FillRectangle($W, 92, 110, 26, 8) }
Icon 'Spikes' { param($g) $g.FillRectangle($W, 4, 88, 120, 16); foreach ($k in 0..5) { Poly $g $W @((6 + $k * 20), 88, (16 + $k * 20), 46, (26 + $k * 20), 88) } }
Icon 'Disc' { param($g) $g.FillEllipse($W, 4, 4, 120, 120) }
Icon 'Chip' { param($g) $g.FillEllipse($W, 6, 6, 116, 116); Holes $g { param($c) foreach ($k in 0..7) { $a = $k * 0.785; $g.FillRectangle($c, (64 + [Math]::Cos($a) * 50 - 6), (64 + [Math]::Sin($a) * 50 - 6), 12, 12) }; $g.FillEllipse($c, 30, 30, 68, 68) }; $g.FillEllipse($W, 40, 40, 48, 48) }
Icon 'Hanger' { param($g) $pen = PenOf (C 255 255 255 255) 9; $g.DrawArc($pen, 52, 10, 26, 26, 180, 250); $g.DrawLine($pen, 64, 36, 64, 46); $g.DrawLine($pen, 64, 46, 8, 96); $g.DrawLine($pen, 64, 46, 120, 96); $g.DrawLine($pen, 8, 96, 120, 96) }
Icon 'Washer' { param($g) RRect $g $W 14 6 100 116 8; Holes $g { param($c) $g.FillEllipse($c, 30, 38, 68, 68); $g.FillRectangle($c, 24, 16, 30, 8) }; $g.FillEllipse($W, 44, 52, 40, 40); Holes $g { param($c) $g.FillEllipse($c, 52, 60, 24, 24) } }
Icon 'Bank' { param($g) Poly $g $W @(64, 6, 122, 36, 6, 36); $g.FillRectangle($W, 6, 108, 116, 14); foreach ($x in 14, 40, 68, 94) { $g.FillRectangle($W, $x, 44, 20, 58) } }
Icon 'Atm' { param($g) RRect $g $W 16 6 96 116 8; Holes $g { param($c) $g.FillRectangle($c, 28, 18, 72, 40); $g.FillRectangle($c, 36, 76, 56, 6); foreach ($x in 30, 54, 78) { $g.FillRectangle($c, $x, 92, 18, 10) } } }
Icon 'Star' { param($g) Star $g $W 64 66 60 }
Icon 'Target' { param($g) $pen = PenOf (C 255 255 255 255) 9; $g.DrawEllipse($pen, 16, 16, 96, 96); $g.FillEllipse($W, 52, 52, 24, 24); foreach ($r in @(@(64, 0, 64, 26), @(64, 102, 64, 128), @(0, 64, 26, 64), @(102, 64, 128, 64))) { $g.DrawLine($pen, $r[0], $r[1], $r[2], $r[3]) } }
Icon 'Flag' { param($g) $g.FillRectangle($W, 18, 8, 10, 116); Poly $g $W @(28, 12, 116, 12, 96, 40, 116, 68, 28, 68) }
Icon 'Fence' { param($g) foreach ($x in 10, 46, 82) { RRect $g $W $x 40 36 76 6 }; Holes $g { param($c) foreach ($x in 46, 82) { $g.FillRectangle($c, ($x - 1), 40, 3, 76) }; $g.FillRectangle($c, 0, 76, 128, 3) }; $pen = PenOf (C 255 255 255 255) 4; for ($x = 8; $x -lt 124; $x += 16) { $g.DrawEllipse($pen, $x, 18, 16, 16) } }
Icon 'Board' { param($g) $g.FillRectangle($W, 8, 12, 112, 82); $g.FillRectangle($W, 22, 94, 8, 30); $g.FillRectangle($W, 98, 94, 8, 30); Holes $g { param($c) $g.FillRectangle($c, 16, 20, 96, 66) }; $pen = PenOf (C 255 255 255 255) 4; $g.DrawLine($pen, 28, 70, 54, 40); $g.DrawLine($pen, 54, 40, 76, 60); $g.DrawLine($pen, 76, 60, 100, 32); foreach ($p in @(@(28, 70), @(54, 40), @(76, 60), @(100, 32))) { $g.FillEllipse($W, ($p[0] - 6), ($p[1] - 6), 12, 12) } }
Icon 'Key' { param($g) $g.FillEllipse($W, 8, 30, 56, 56); $g.FillRectangle($W, 56, 52, 64, 12); $g.FillRectangle($W, 96, 62, 10, 20); $g.FillRectangle($W, 110, 62, 10, 14); Holes $g { param($c) $g.FillEllipse($c, 22, 44, 28, 28) } }
Icon 'Surrender' { param($g) $g.FillRectangle($W, 18, 8, 8, 116); Poly $g $W @(26, 12, 116, 18, 110, 46, 116, 70, 26, 66); Holes $g { param($c) $pen = PenOf (C 0 0 0 0) 3; $g.DrawLine($pen, 40, 26, 100, 30); $g.DrawLine($pen, 40, 52, 100, 56) } }
Icon 'Handcuffs' { param($g) $pen = PenOf (C 255 255 255 255) 12; $g.DrawEllipse($pen, 10, 50, 50, 50); $g.DrawEllipse($pen, 68, 50, 50, 50); $g.DrawLine((PenOf (C 255 255 255 255) 6), 46, 40, 82, 40); $g.FillRectangle($W, 34, 34, 14, 22); $g.FillRectangle($W, 80, 34, 14, 22) }
Icon 'Skull' { param($g) $g.FillEllipse($W, 22, 12, 84, 78); $g.FillRectangle($W, 40, 74, 48, 32); Holes $g { param($c) $g.FillEllipse($c, 36, 44, 22, 24); $g.FillEllipse($c, 70, 44, 22, 24) } }
Icon 'Roulette' { param($g) $g.FillEllipse($W, 6, 6, 116, 116); Holes $g { param($c) $g.FillEllipse($c, 20, 20, 88, 88) }; for ($k = 0; $k -lt 12; $k++) { $g.FillPie($W, 20, 20, 88, 88, ($k * 30), 15) }; Holes $g { param($c) $g.FillEllipse($c, 40, 40, 48, 48) }; $g.FillEllipse($W, 54, 54, 20, 20) }
Icon 'Door' { param($g) $g.FillRectangle($W, 24, 6, 80, 116); Holes $g { param($c) $g.FillRectangle($c, 34, 16, 60, 106) }; Poly $g $W @(34, 16, 82, 26, 82, 112, 34, 122); Holes $g { param($c) $g.FillEllipse($c, 68, 64, 8, 8) } }
Icon 'Person' { param($g) $g.FillEllipse($W, 40, 8, 48, 48); $g.FillPie($W, 16, 62, 96, 110, 180, 180) }
Icon 'Wrench' { param($g) $pen = PenOf (C 255 255 255 255) 18; $g.DrawLine($pen, 30, 98, 84, 44); $g.FillEllipse($W, 70, 10, 50, 50); Holes $g { param($c) Poly $g $c @(96, 8, 122, 8, 122, 34, 100, 40, 88, 28) } }
Icon 'Grid' { param($g) foreach ($y in 10, 46, 82) { foreach ($x in 10, 46, 82) { $g.FillRectangle($W, $x, $y, 34, 34) } } }

Icon 'Tablet' { param($g) RRect $g $W 8 20 112 88 10; Holes $g { param($c) $g.FillRectangle($c, 18, 30, 80, 68); $g.FillEllipse($c, 104, 58, 10, 10) }; $pen = PenOf (C 255 255 255 255) 4; $g.DrawLine($pen, 26, 44, 40, 44); $g.DrawLine($pen, 26, 56, 60, 56); $g.DrawLine($pen, 26, 68, 50, 68); $g.DrawLine($pen, 26, 80, 72, 80) }
Icon 'Charge' { param($g) Poly $g $W @(14, 40, 100, 40, 114, 64, 100, 88, 14, 88); $g.FillRectangle($W, 26, 30, 14, 10); $pen = PenOf (C 255 255 255 255) 5; $g.DrawBezier($pen, 32, 30, 34, 10, 60, 24, 70, 8); Holes $g { param($c) $g.FillRectangle($c, 28, 52, 48, 6); $g.FillRectangle($c, 28, 66, 30, 6) } }

Write-Host "UI art written to $Out"
