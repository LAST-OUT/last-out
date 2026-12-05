# One-time setup for each clone: turn on the LAST OUT Git hooks (AGENTS.md, rule 5).
# Run from the repository root:  powershell -ExecutionPolicy Bypass -File Tools\install_hooks.ps1
$ErrorActionPreference = 'Stop'
$root = git rev-parse --show-toplevel
Set-Location $root
git config core.hooksPath .githooks
git lfs install --local | Out-Null
# Pulls only fast-forward (no stray local merge commits on shared branches); merges you make yourself
# (test into your dev branch) still get a merge commit.
git config pull.ff only
git config merge.ff false
Write-Host "Hooks on (core.hooksPath=.githooks), Git LFS on. Commit messages are now checked by Tools/check_commit_message.py."
