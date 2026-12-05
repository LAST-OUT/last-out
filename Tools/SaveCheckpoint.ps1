# LAST OUT: zips everything needed to carry on (source, config, content, tools, notes). Never deletes older checkpoints.
param([string]$Note = 'checkpoint')
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$folder = Join-Path (Split-Path $root -Parent) 'Checkpoints'
New-Item -ItemType Directory -Force $folder | Out-Null
$zip = Join-Path $folder ("LASTOUT_{0}_{1}.zip" -f (Get-Date -Format 'yyyyMMdd_HHmm'), ($Note -replace '[^A-Za-z0-9_-]', '_'))
$parts = 'Source', 'Config', 'Content', 'Tools', 'SourceArt', 'LAST_OUT.uproject', 'LAST_OUT_PROGRESS.md', 'LAST_OUT_ROBRUN_REFERENCE.md' |
    ForEach-Object { Join-Path $root $_ } | Where-Object { Test-Path $_ }
Compress-Archive -Path $parts -DestinationPath $zip
Add-Type -AssemblyName System.IO.Compression.FileSystem
$archive = [IO.Compression.ZipFile]::OpenRead($zip)
try { "{0}  {1} files  {2:N1} MB" -f $zip, $archive.Entries.Count, ((Get-Item $zip).Length / 1MB) } finally { $archive.Dispose() }
