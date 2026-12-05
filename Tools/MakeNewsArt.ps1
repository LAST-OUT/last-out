# LAST OUT: the main menu's news card pictures, cut from our own game renders (Tools/RunShots or the shot tour,
# kept in Saved/LastOut/Preview/Keep). Each card is 740x400: the shot is scaled to cover it and centred.
# Run: powershell -ExecutionPolicy Bypass -File Tools\MakeNewsArt.ps1
Add-Type -AssemblyName System.Drawing
$Root = Split-Path $PSScriptRoot -Parent
$Out = Join-Path $Root 'Content\Slate\LastOut'
$Cards = @{ 'News1' = 'RavensGate_street.png'; 'News2' = 'Outskirts_cars.png' }
foreach ($Name in $Cards.Keys) {
    $From = Join-Path $Root ('Saved\LastOut\Preview\Keep\' + $Cards[$Name])
    if (-not (Test-Path $From)) { Write-Warning "missing $From"; continue }
    $Src = [System.Drawing.Image]::FromFile($From)
    $W = 740; $H = 400
    $Scale = [Math]::Max($W / $Src.Width, $H / $Src.Height)
    $Dw = [int]($Src.Width * $Scale); $Dh = [int]($Src.Height * $Scale)
    $Pic = New-Object System.Drawing.Bitmap $W, $H
    $G = [System.Drawing.Graphics]::FromImage($Pic)
    $G.InterpolationMode = 'HighQualityBicubic'
    $G.DrawImage($Src, [int](($W - $Dw) / 2), [int](($H - $Dh) / 2), $Dw, $Dh)
    # A dark band at the top so the white title reads on any picture.
    $Fade = New-Object System.Drawing.Drawing2D.LinearGradientBrush (New-Object System.Drawing.Rectangle 0, 0, $W, 170), ([System.Drawing.Color]::FromArgb(150, 0, 0, 0)), ([System.Drawing.Color]::FromArgb(0, 0, 0, 0)), 90
    $G.FillRectangle($Fade, 0, 0, $W, 169)
    $G.Dispose(); $Src.Dispose()
    $Pic.Save((Join-Path $Out "$Name.png"), [System.Drawing.Imaging.ImageFormat]::Png); $Pic.Dispose()
    "made $Name"
}
