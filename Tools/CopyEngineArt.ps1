# LAST OUT: copies a few models that ship with Unreal's own templates into the project. Nothing is downloaded.
# Existing files are never overwritten, so replaced art is safe.
param([string]$Engine = 'D:\UE_5.8')
$ErrorActionPreference = 'Stop'
$from = Join-Path $Engine 'Templates\TemplateResources\Standard'
$content = Join-Path (Split-Path $PSScriptRoot -Parent) 'Content'
$sets = @(
    @('Vehicles\Content\SportsCar', 'Vehicles\SportsCar'),
    @('Vehicles\Content\OffroadCar', 'Vehicles\OffroadCar')
)
$copied = 0
foreach ($set in $sets) {
    $source = Join-Path $from $set[0]
    foreach ($file in Get-ChildItem $source -Recurse -File -Filter *.uasset) {
        $target = Join-Path (Join-Path $content $set[1]) $file.FullName.Substring($source.Length + 1)
        if (Test-Path $target) { continue }
        New-Item -ItemType Directory -Force (Split-Path $target -Parent) | Out-Null
        Copy-Item $file.FullName $target
        $copied++
    }
}
"copied $copied files"
