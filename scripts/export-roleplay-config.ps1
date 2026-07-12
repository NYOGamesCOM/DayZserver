# Pull live server-specific state back into config/ for git + disaster recovery.
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot '_repo-root.ps1')
$root = $RepoRoot

Write-Host 'Exporting roleplay config back to repo...'

& (Join-Path $PSScriptRoot 'export-traderplus-database.ps1')
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

& (Join-Path $PSScriptRoot 'export-machine-setup.ps1') -Name 'MarkSoft-Hardcore'
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host ''
Write-Host 'Export complete. Commit config/ changes to git for full disaster recovery.'
