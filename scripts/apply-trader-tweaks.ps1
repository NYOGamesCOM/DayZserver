# One-shot: pull in-game saves, rebuild TraderPlus config, deploy to server.
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot '_repo-root.ps1')
$root = $RepoRoot

python (Join-Path $root 'scripts\pull-ingame-trader-positions.py')
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

python (Join-Path $root 'scripts\build-traderplus-general.py')
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $root 'scripts\deploy-roleplay-config.ps1')
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host ''
Write-Host 'Done. Stop the DayZ server and start it again so traders respawn at the new spots.'
