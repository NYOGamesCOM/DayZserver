# Full pipeline: generate configs, deploy to server/, apply server.conf settings.
param(
    [switch]$GenerateOnly,
    [switch]$SkipGenerate,
    [switch]$SkipDeploy,
    [switch]$SkipServerApply,
    [switch]$AllowMissingServer
)

$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot '_repo-root.ps1')
$root = $RepoRoot
$server = Join-Path $root 'server'

Write-Host 'MarkSoft DayZ - replicate setup'
Write-Host "Repo:   $root"
Write-Host "Server: $server"
Write-Host ""

if (-not $AllowMissingServer -and -not $GenerateOnly) {
    if (-not (Test-Path $server)) {
        Write-Error @"
Server folder not found: $server

Clone this repo, install the DayZ server into server/, then re-run:
  powershell -File scripts\new-machine-setup.ps1

Or pass -AllowMissingServer to generate configs only.
"@
    }
}

if (-not $SkipGenerate) {
    & (Join-Path $PSScriptRoot 'generate-all-configs.ps1')
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

if ($GenerateOnly) {
    Write-Host 'Generate-only complete (no deploy).'
    exit 0
}

if (-not $SkipDeploy) {
    & (Join-Path $PSScriptRoot 'deploy-roleplay-config.ps1')
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

if (-not $SkipServerApply) {
    $apply = Join-Path $PSScriptRoot 'apply-server-settings.py'
    if (-not (Test-Path $apply)) {
        throw ('Missing ' + $apply)
    }
    python $apply
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

Write-Host ''
Write-Host 'Replication complete.'
Write-Host 'Next: build DayZServerManager.exe (build.bat), Install/Update Mods, Link All Missing, start server.'

$verify = Join-Path $PSScriptRoot 'verify-server-ready.ps1'
if ((Test-Path $verify) -and -not $SkipServerApply) {
    & $verify
}
