# Deploy roleplay economy, mission CE, TraderPlus, and server rules.
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot '_repo-root.ps1')
$root = $RepoRoot
$rp = Join-Path $root 'config\roleplay'
$server = Join-Path $root 'server'
$mission = Join-Path $server 'mpmissions\dayzOffline.chernarusplus'
$tpCfg = Join-Path $server 'profiles\TraderPlus\TraderPlusConfig'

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

function Write-Utf8NoBom {
    param([string]$Path, [string]$Content)
    $utf8 = New-Object System.Text.UTF8Encoding $false
    [System.IO.File]::WriteAllText($Path, $Content, $utf8)
}

function Copy-TraderPlusJson {
    param([string]$Source, [string]$Dest)
    $text = [System.IO.File]::ReadAllText($Source)
    if ($text.Length -gt 0 -and [int][char]$text[0] -eq 0xFEFF) {
        $text = $text.Substring(1)
    }
    Write-Utf8NoBom -Path $Dest -Content $text
}

# --- Server rules ---
Copy-Item (Join-Path $rp 'RULES.txt') (Join-Path $server 'RULES.txt') -Force

# --- Expansion map markers (traders; airdrop zones are NOT static map pins) ---
$expMapDir = Join-Path $mission 'expansion\settings'
New-Item -ItemType Directory -Force -Path $expMapDir | Out-Null

$tuneAi = Join-Path $root 'scripts\tune-expansion-ai.py'
if (Test-Path $tuneAi) {
    python $tuneAi
}
$aiPatrolSrc = Join-Path $rp 'expansion\AIPatrolSettings.json'
if (Test-Path $aiPatrolSrc) {
    Copy-Item $aiPatrolSrc (Join-Path $expMapDir 'AIPatrolSettings.json') -Force
}

# MapSettings copied after trader/airdrop marker sync (see end of TraderPlus deploy block).

# --- Custom login / loading screen mod (optional; must not block trader deploy) ---
$loadingScript = Join-Path $root 'scripts\build-marksoft-loading-mod.ps1'
if (Test-Path $loadingScript) {
    try {
        & $loadingScript
        if ($LASTEXITCODE -eq 2) {
            Write-Host 'Loading screen: JSON synced — install DayZ Tools and re-run deploy to build signed PBOS.'
        }
    } catch {
        Write-Warning "Loading screen deploy skipped: $($_.Exception.Message)"
    }
}

$traderPosScript = Join-Path $root 'scripts\build-marksoft-traderpos-mod.ps1'
if ((Test-Path $traderPosScript) -and (-not $useBlrTrader)) {
    try {
        & $traderPosScript
        if ($LASTEXITCODE -eq 2) {
            Write-Host 'TraderPos: source synced — install DayZ Tools and re-run deploy to build PBO.'
        }
    } catch {
        Write-Warning "TraderPos mod build skipped: $($_.Exception.Message)"
    }
}

# --- RaG CE types (trader/garage only; world spawns use RP expansion_events) ---
$ragSrc = Join-Path $root 'config\mission\rag_ce'
$ragDst = Join-Path $mission 'rag_ce'
New-Item -ItemType Directory -Force -Path $ragDst | Out-Null
Get-ChildItem (Join-Path $ragSrc '*.xml') | Where-Object { $_.Name -ne 'cfgeconomycore_rag_snippet.xml' } | Copy-Item -Destination $ragDst -Force
Remove-Item (Join-Path $ragDst 'cfgeconomycore_rag_snippet.xml') -ErrorAction SilentlyContinue

$ecoPath = Join-Path $mission 'cfgeconomycore.xml'
$eco = Get-Content $ecoPath -Raw
if ($eco -notmatch 'folder="rag_ce"') {
    $snippet = Get-Content (Join-Path $ragSrc 'cfgeconomycore_rag_snippet.xml') -Raw
    $eco = $eco -replace '</economycore>', ($snippet + "`n</economycore>")
    Set-Content $ecoPath $eco -Encoding UTF8
}

# --- Register installed item-mod types (SNAFU, CannabisPlus, DrugsPLUS, AgricultureCore,
#     Advanced Weapon Scopes, Delta Force Medical, MoreFood, MMG, BaseBuildingPlus, DayZ-Dog)
#     so TraderPlus can actually spawn the items it is configured to sell. ---
& (Join-Path $root 'scripts\sync-mod-economy.ps1')

$cj187Deploy = Join-Path $root 'scripts\deploy-cj187-lootchest.ps1'
if (Test-Path $cj187Deploy) {
    & $cj187Deploy
}

$importBossk = Join-Path $root 'scripts\import-4kbossk-catalog.py'
if (Test-Path $importBossk) {
    python $importBossk
}

# --- Vehicle world spawns (buy at traders; no free mod vehicle loot) ---
Copy-Item (Join-Path $rp 'mission\expansion_events.xml') (Join-Path $mission 'expansion_ce\expansion_events.xml') -Force

# Remove streamer Humvee spawn block if present (RP: buy at Pablo)
$spawnPath = Join-Path $mission 'cfgeventspawns.xml'
$spawns = Get-Content $spawnPath -Raw
if ($spawns -match '(?s)\s*<!-- MarkSoft.*?-->\s*<event name="VehicleRaG_Humvee">.*?</event>') {
    $spawns = $spawns -replace '(?s)\s*<!-- MarkSoft.*?-->\s*<event name="VehicleRaG_Humvee">.*?</event>', ''
    Set-Content $spawnPath $spawns -Encoding UTF8
}

# --- TraderPlus (skip when BLR Trader is the active economy mod) ---
if (-not $useBlrTrader) {
$tpDb = Join-Path $server 'profiles\TraderPlus\TraderPlusDatabase'
$tpDbSrc = Join-Path $root 'config\traderplus\database'

# Seed base trader stock from version-controlled database (ID_0..ID_4).
if (Test-Path $tpDbSrc) {
    New-Item -ItemType Directory -Force -Path $tpDb | Out-Null
    foreach ($id in 0..4) {
        $srcDir = Join-Path $tpDbSrc "ID_$id"
        if (-not (Test-Path $srcDir)) { continue }
        $dstDir = Join-Path $tpDb "ID_$id"
        if (Test-Path $dstDir) { Remove-Item $dstDir -Recurse -Force }
        Copy-Item $srcDir $dstDir -Recurse -Force
    }
    Write-Host 'Deployed TraderPlus database ID_0..ID_4 from config\traderplus\database'
}

$buildVehiclesCfg = Join-Path $root 'scripts\build-traderplus-vehicles-config.py'
$buildVehicles = Join-Path $root 'scripts\build-vehicle-catalog.py'

if (Test-Path $buildVehicles) {
    python $buildVehicles
}

$enhanceCatalog = Join-Path $root 'scripts\enhance-trader-catalog.py'
if (Test-Path $enhanceCatalog) {
    python $enhanceCatalog
}

$buildGeneral = Join-Path $root 'scripts\build-traderplus-general.ps1'
if (Test-Path $buildGeneral) {
    & $buildGeneral
}

# build-map-traders rewrites IDs; re-sync categories + vehicle catalog
if (Test-Path $buildVehicles) {
    python $buildVehicles
}
if (Test-Path $enhanceCatalog) {
    python $enhanceCatalog
}
if (Test-Path $buildVehiclesCfg) {
    python $buildVehiclesCfg
}
New-Item -ItemType Directory -Force -Path $tpCfg | Out-Null
Copy-TraderPlusJson (Join-Path $rp 'traderplus\TraderPlusIDsConfig.json') (Join-Path $tpCfg 'TraderPlusIDsConfig.json')
Copy-TraderPlusJson (Join-Path $rp 'traderplus\TraderPlusBankingConfig.json') (Join-Path $tpCfg 'TraderPlusBankingConfig.json')
Copy-TraderPlusJson (Join-Path $root 'config\traderplus\TraderPlusGeneralConfig.json') (Join-Path $tpCfg 'TraderPlusGeneralConfig.json')
Copy-TraderPlusJson (Join-Path $root 'config\traderplus\TraderPlusSafeZoneConfig.json') (Join-Path $tpCfg 'TraderPlusSafeZoneConfig.json')
Copy-TraderPlusJson (Join-Path $root 'config\traderplus\TraderPlusGarageConfig.json') (Join-Path $tpCfg 'TraderPlusGarageConfig.json')

$patchGarage = Join-Path $root 'scripts\patch-traderplus-garage-mode.py'
if (Test-Path $patchGarage) {
    python $patchGarage
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

$pricePath = Join-Path $tpCfg 'TraderPlusPriceConfig.json'
$price = Get-Content (Join-Path $root 'config\traderplus\TraderPlusPriceConfig.json') -Raw | ConvertFrom-Json

$licenceProducts = @(
    'Admin Licence,1,-1,1,1,0'
)

$price.TraderCategories = @($price.TraderCategories | Where-Object {
    $_.CategoryName -notin @('RaG Vehicles', 'Expansion Vehicles', 'Money Exchange')
})

$licCat = $price.TraderCategories | Where-Object { $_.CategoryName -eq 'Licences' }
if (-not $licCat) {
    $price.TraderCategories = @([pscustomobject]@{ CategoryName = 'Licences'; Products = $licenceProducts }) + @($price.TraderCategories)
} else {
    $licCat.Products = $licenceProducts
}

# TraderPlus crashes when the same classname appears in multiple categories.
$globalSeen = @{}
foreach ($cat in $price.TraderCategories) {
    $deduped = [System.Collections.Generic.List[string]]::new()
    foreach ($p in $cat.Products) {
        $name = ($p -split ',', 2)[0]
        if (-not $globalSeen.ContainsKey($name)) {
            $globalSeen[$name] = $true
            [void]$deduped.Add($p)
        }
    }
    $cat.Products = $deduped.ToArray()
}

$writePrice = Join-Path $root 'scripts\write-traderplus-price.py'
if (-not (Test-Path $writePrice)) {
    throw "Missing $writePrice"
}
$priceTmp = Join-Path $env:TEMP "TraderPlusPriceConfig.deploy.json"
$price | ConvertTo-Json -Depth 20 | Set-Content -Path $priceTmp -Encoding UTF8
python $writePrice $priceTmp $pricePath
Remove-Item $priceTmp -Force -ErrorAction SilentlyContinue

# Pre-merged vanilla + RaG parts list (do not re-merge on deploy — duplicates crash TraderPlus loader).
Copy-TraderPlusJson (Join-Path $root 'config\traderplus\TraderPlusVehiclesConfig.json') (Join-Path $tpCfg 'TraderPlusVehiclesConfig.json')

# --- Satellite trader databases (each new trader Id needs matching TraderPlusDatabase/ID_* folders) ---
$tpDb = Join-Path $server 'profiles\TraderPlus\TraderPlusDatabase'

function Sync-TraderDbSubset {
    param([string]$DestId, [string]$SrcId, [string[]]$Categories)
    $destDir = Join-Path $tpDb $DestId
    New-Item -ItemType Directory -Force -Path $destDir | Out-Null
    foreach ($cat in $Categories) {
        $file = "$cat.json"
        $src = Join-Path (Join-Path $tpDb $SrcId) $file
        $dst = Join-Path $destDir $file
        if (Test-Path $src) {
            Copy-Item $src $dst -Force
        } else {
            $stub = "{`"CategoryName`": `"$cat`", `"Products`": []}"
            Write-Utf8NoBom -Path $dst -Content $stub
        }
    }
}

function Sync-TraderDbFull {
    param([string]$DestId, [string]$SrcId)
    $srcDir = Join-Path $tpDb $SrcId
    $destDir = Join-Path $tpDb $DestId
    New-Item -ItemType Directory -Force -Path $destDir | Out-Null
    if (Test-Path $srcDir) {
        Get-ChildItem $srcDir -Filter '*.json' | Copy-Item -Destination $destDir -Force
    }
}

# Ensure new trader category stubs exist before syncing satellite hubs.
$modCategories = @{
    # ID 0
    'Cannabis Products' = 0
    'Drugs' = 0
    'More Food' = 0
    'More Drinks' = 0
    'Fishing' = 0
    'Delta Force Medical' = 0
    
    # ID 1
    'Advanced Optics' = 1
    'SNAFU Weapons 1' = 1
    'SNAFU Weapons 2' = 1
    'SNAFU Magazines' = 1
    'SNAFU Scopes' = 1
    'SNAFU HandGuards' = 1
    'SNAFU Stocks' = 1
    'SNAFU Suppressors' = 1
    'SNAFU Bipods' = 1
    'SNAFU Attachments' = 1
    'SNAFU Ammo' = 1
    'SNAFU Grips' = 1
    
    # ID 2
    'Building & Security' = 2
    'Base Building Plus' = 2
    'Building Fortifications' = 2
    'Containers & Storage' = 2
    'Cannabis Supplies' = 2
    'Agriculture' = 2
    'MMG Case' = 2
    'MMG Crafts' = 2
    'MMG Weapon Racks and Lockers' = 2
    'MMG Safe' = 2
    'MMG Various' = 2
    'MMG Gardening' = 2
    
    # ID 3
    'TLS Ghillies' = 3
}

foreach ($pair in $modCategories.GetEnumerator()) {
    $cat = $pair.Key
    $off = $pair.Value
    $idDir = Join-Path $tpDb "ID_$off"
    New-Item -ItemType Directory -Force -Path $idDir | Out-Null
    $stubPath = Join-Path $idDir "$cat.json"
    if (-not (Test-Path $stubPath)) {
        Write-Utf8NoBom -Path $stubPath -Content "{`"CategoryName`": `"$cat`", `"Products`": []}"
    }
}
$id0 = Join-Path $tpDb 'ID_0'
$toolAliases = @{
    'Tools (small)' = 'Tools.json'
    'Tools (big)'   = 'Heavy Tools.json'
}
foreach ($pair in $toolAliases.GetEnumerator()) {
    $dst = Join-Path $id0 ($pair.Key + '.json')
    $src = Join-Path $id0 $pair.Value
    if ((Test-Path $src) -and -not (Test-Path $dst)) {
        Copy-Item $src $dst -Force
    } elseif (-not (Test-Path $dst)) {
        Write-Utf8NoBom -Path $dst -Content "{`"CategoryName`": `"$($pair.Key)`", `"Products`": []}"
    }
}

# Each map hub uses id_base + 0..4 mirroring the Green Mountain stock categories.
$hubBases = @(10, 20, 30, 40, 50)
foreach ($base in $hubBases) {
    for ($off = 0; $off -le 4; $off++) {
        Sync-TraderDbFull "ID_$($base + $off)" "ID_$off"
    }
}

$tuneAirdrop = Join-Path $root 'scripts\tune-airdrop-settings.py'
if (Test-Path $tuneAirdrop) {
    python $tuneAirdrop --deploy
}
$stripAirdropMarkers = Join-Path $root 'scripts\sync-airdrop-map-markers.py'
if (Test-Path $stripAirdropMarkers) {
    python $stripAirdropMarkers
}

Copy-Item (Join-Path $rp 'expansion\MapSettings.json') (Join-Path $expMapDir 'MapSettings.json') -Force
Write-Host 'Deployed Expansion MapSettings.json (traders only — airdrops announced in-game).'

} else {
    Write-Host 'BLR Trader is active — skipping TraderPlus deploy.'
    Write-Host 'Organized TraderPlus catalog kept in config/traderplus for reference.'
    python (Join-Path $root 'scripts\enhance-trader-catalog.py')
    & (Join-Path $root 'scripts\deploy-blr-trader-items.ps1')
}

Write-Host 'Server config deployed successfully.'

$vppDeploy = Join-Path $root 'scripts\deploy-vpp-admin.ps1'
if (Test-Path $vppDeploy) {
    & $vppDeploy
}

# PVEZ: always sync from config/pvez (manager only copies on first run).
$pvezSrc = Join-Path $root 'config\pvez'
$pvezDst = Join-Path $server 'profiles\PVEZ_Config'
if (Test-Path $pvezSrc) {
    New-Item -ItemType Directory -Force -Path $pvezDst | Out-Null
    foreach ($name in @('PVEZ_Config.json', 'PVEZ_Zones.json', 'Admins.txt')) {
        $src = Join-Path $pvezSrc $name
        if (Test-Path $src) {
            Copy-Item $src (Join-Path $pvezDst $name) -Force
        }
    }
    Write-Host 'Deployed PVEZ config from config\pvez'
}

$verify = Join-Path $root 'scripts\verify-server-ready.ps1'
if (Test-Path $verify) {
    & $verify
}
