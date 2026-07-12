# Regenerate version-controlled config artifacts (no deploy to server/).
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot '_repo-root.ps1')
$root = $RepoRoot

function Test-ModDisabled {
    param([string]$WorkshopId)
    $disabledPath = Join-Path $root 'config\mods_disabled.conf'
    if (-not (Test-Path $disabledPath)) { return $false }
    return (Get-Content $disabledPath | Where-Object {
        $_ -match '^\s*\d' -and $_.Trim() -eq $WorkshopId
    }).Count -gt 0
}

function Test-ModEnabled {
    param([string]$WorkshopId)
    if (Test-ModDisabled $WorkshopId) { return $false }
    $extraPath = Join-Path $root 'config\mods_extra.conf'
    if (-not (Test-Path $extraPath)) { return $false }
    return (Get-Content $extraPath | Where-Object {
        $_ -match '^\s*(\d+)' -and $Matches[1] -eq $WorkshopId
    }).Count -gt 0
}

$useBlrTrader = Test-ModEnabled '3733063830'

Write-Host "Generating configs under $root ..."

$tuneAi = Join-Path $root 'scripts\tune-expansion-ai.py'
if (Test-Path $tuneAi) {
    python $tuneAi
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

$importBossk = Join-Path $root 'scripts\import-4kbossk-catalog.py'
if (Test-Path $importBossk) {
    python $importBossk
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

if ($useBlrTrader) {
    Write-Host 'BLR Trader active — generating BLR vehicle catalogs.'
    $enhance = Join-Path $root 'scripts\enhance-trader-catalog.py'
    if (Test-Path $enhance) {
        python $enhance
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    }
    $buildBlr = Join-Path $root 'scripts\build-blr-vehicle-items.py'
    if (Test-Path $buildBlr) {
        python $buildBlr
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    }
} else {
    Write-Host 'TraderPlus active — generating trader catalogs.'
    $buildVehicles = Join-Path $root 'scripts\build-vehicle-catalog.py'
    $enhance = Join-Path $root 'scripts\enhance-trader-catalog.py'
    $buildGeneral = Join-Path $root 'scripts\build-traderplus-general.ps1'
    $buildVehiclesCfg = Join-Path $root 'scripts\build-traderplus-vehicles-config.py'

    if (Test-Path $buildVehicles) {
        python $buildVehicles
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    }
    if (Test-Path $enhance) {
        python $enhance
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    }
    if (Test-Path $buildGeneral) {
        & $buildGeneral
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    }
    if (Test-Path $buildVehicles) {
        python $buildVehicles
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    }
    if (Test-Path $enhance) {
        python $enhance
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    }
    if (Test-Path $buildVehiclesCfg) {
        python $buildVehiclesCfg
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    }
}

$tuneCj187 = Join-Path $root 'scripts\tune-cj187-lootchest-economy.py'
if (Test-Path $tuneCj187) {
    python $tuneCj187
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

$tuneAirdrop = Join-Path $root 'scripts\tune-airdrop-settings.py'
if (Test-Path $tuneAirdrop) {
    python $tuneAirdrop
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

$mapTraders = Join-Path $root 'scripts\build-map-traders.py'
if (Test-Path $mapTraders) {
    python $mapTraders
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

Write-Host 'Config generation complete.'
