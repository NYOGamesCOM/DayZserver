# Deploy roleplay economy, mission CE, TraderPlus, and server rules.
$ErrorActionPreference = 'Stop'
$root = 'c:\workplace\dayz'
$rp = Join-Path $root 'config\roleplay'
$server = Join-Path $root 'server'
$mission = Join-Path $server 'mpmissions\dayzOffline.chernarusplus'
$tpCfg = Join-Path $server 'profiles\TraderPlus\TraderPlusConfig'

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

# --- Expansion map markers (TraderPlus hub is Green Mountain only) ---
$expMapDir = Join-Path $mission 'expansion\settings'
New-Item -ItemType Directory -Force -Path $expMapDir | Out-Null
Copy-Item (Join-Path $rp 'expansion\MapSettings.json') (Join-Path $expMapDir 'MapSettings.json') -Force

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
if (Test-Path $traderPosScript) {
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

# --- RP vehicle world spawns (no free RaG loot; scarce vanilla + Expansion) ---
Copy-Item (Join-Path $rp 'mission\expansion_events.xml') (Join-Path $mission 'expansion_ce\expansion_events.xml') -Force

# Remove streamer Humvee spawn block if present (RP: buy at Pablo)
$spawnPath = Join-Path $mission 'cfgeventspawns.xml'
$spawns = Get-Content $spawnPath -Raw
if ($spawns -match '(?s)\s*<!-- MarkSoft.*?-->\s*<event name="VehicleRaG_Humvee">.*?</event>') {
    $spawns = $spawns -replace '(?s)\s*<!-- MarkSoft.*?-->\s*<event name="VehicleRaG_Humvee">.*?</event>', ''
    Set-Content $spawnPath $spawns -Encoding UTF8
}

# --- TraderPlus (never use Set-Content/ConvertTo-Json with BOM — breaks DayZ JSON loader) ---
$enhanceCatalog = Join-Path $root 'scripts\enhance-trader-catalog.py'
if (Test-Path $enhanceCatalog) {
    python $enhanceCatalog
}

$buildGeneral = Join-Path $root 'scripts\build-traderplus-general.ps1'
if (Test-Path $buildGeneral) {
    & $buildGeneral
}
New-Item -ItemType Directory -Force -Path $tpCfg | Out-Null
Copy-TraderPlusJson (Join-Path $rp 'traderplus\TraderPlusIDsConfig.json') (Join-Path $tpCfg 'TraderPlusIDsConfig.json')
Copy-TraderPlusJson (Join-Path $rp 'traderplus\TraderPlusBankingConfig.json') (Join-Path $tpCfg 'TraderPlusBankingConfig.json')
Copy-TraderPlusJson (Join-Path $root 'config\traderplus\TraderPlusGeneralConfig.json') (Join-Path $tpCfg 'TraderPlusGeneralConfig.json')
Copy-TraderPlusJson (Join-Path $root 'config\traderplus\TraderPlusSafeZoneConfig.json') (Join-Path $tpCfg 'TraderPlusSafeZoneConfig.json')
Copy-TraderPlusJson (Join-Path $root 'config\traderplus\TraderPlusGarageConfig.json') (Join-Path $tpCfg 'TraderPlusGarageConfig.json')

$pricePath = Join-Path $tpCfg 'TraderPlusPriceConfig.json'
$price = Get-Content (Join-Path $root 'config\traderplus\TraderPlusPriceConfig.json') -Raw | ConvertFrom-Json

$licenceProducts = @(
    'Admin Licence,1,-1,1,1,0'
)

$ragProducts = @(
    'rag_atv_blue,1,-1,1,65000,22000','rag_atv_red,1,-1,1,65000,22000','rag_atv_green,1,-1,1,65000,22000',
    'rag_atv_pink,1,-1,1,65000,22000','rag_atv_white,1,-1,1,65000,22000','rag_atv_black,1,-1,1,65000,22000',
    'rag_baja,1,-1,1,145000,60000','rag_baja_green,1,-1,1,145000,60000','rag_baja_ryg,1,-1,1,145000,60000','rag_baja_camo,1,-1,1,145000,60000',
    'rag_gaz69,1,-1,1,85000,35000','rag_jeep_willys,1,-1,1,85000,35000',
    'rag_landrover_110,1,-1,1,125000,50000','rag_landrover_110_olive,1,-1,1,125000,50000','rag_landrover_110_grey,1,-1,1,125000,50000',
    'rag_landrover_110_red,1,-1,1,125000,50000','rag_landrover_110_un,1,-1,1,125000,50000','rag_landrover_110_black,1,-1,1,125000,50000','rag_landrover_110_pink,1,-1,1,125000,50000',
    'rag_hummer_Armored,1,-1,1,250000,120000','rag_hummer_olive_Armored,1,-1,1,250000,120000','rag_hummer_tan_Armored,1,-1,1,250000,120000',
    'rag_hummer_camo_Armored,1,-1,1,250000,120000','rag_hummer_purple_Armored,1,-1,1,250000,120000','rag_hummer_red_Armored,1,-1,1,250000,120000',
    'rag_hummer_winter_Armored,1,-1,1,250000,120000','rag_hummer_anarchy_Armored,1,-1,1,250000,120000',
    'rag_mtvr,1,-1,1,275000,140000','rag_mtvr_snow,1,-1,1,275000,140000','rag_zil_130,1,-1,1,275000,140000',
    'rag_schoolbus,1,-1,1,185000,80000','rag_schoolbus_czech,1,-1,1,185000,80000',
    'rag_derby_car,1,-1,1,210000,90000','rag_derby_car_green,1,-1,1,210000,90000','rag_derby_car_red,1,-1,1,210000,90000','rag_derby_car_yellow,1,-1,1,210000,90000'
)

$expProducts = @(
    'ExpansionUAZ,1,-1,1,95000,38000','ExpansionUAZ_Black,1,-1,1,95000,38000','ExpansionUAZ_LightGreen,1,-1,1,95000,38000',
    'Expansion_Landrover,1,-1,1,140000,55000','Expansion_Landrover_Yellow,1,-1,1,140000,55000','Expansion_Landrover_Red,1,-1,1,140000,55000',
    'Expansion_Landrover_Green,1,-1,1,140000,55000','Expansion_Landrover_Grey,1,-1,1,140000,55000','Expansion_Landrover_Orange,1,-1,1,140000,55000',
    'Expansion_Landrover_Blue,1,-1,1,140000,55000',
    'ExpansionBus,1,-1,1,165000,70000','ExpansionBus_Weeb,1,-1,1,165000,70000','ExpansionBus_Red,1,-1,1,165000,70000',
    'ExpansionVodnik,1,-1,1,275000,125000','ExpansionTractor,1,-1,1,55000,20000','ExpansionTractor_Blue,1,-1,1,55000,20000','ExpansionTractor_Green,1,-1,1,55000,20000',
    'ExpansionZodiacBoat,1,-1,1,60000,24000','ExpansionZodiacBoat_Black,1,-1,1,60000,24000','ExpansionZodiacBoat_Green,1,-1,1,60000,24000',
    'ExpansionUtilityBoat,1,-1,1,110000,45000',
    'ExpansionMh6,1,-1,1,450000,200000','ExpansionMh6_Wasp,1,-1,1,450000,200000','ExpansionMh6_Sheriff,1,-1,1,450000,200000',
    'ExpansionUh1h,1,-1,1,520000,230000','ExpansionUh1h_Medical,1,-1,1,520000,230000',
    'ExpansionMerlin,1,-1,1,650000,290000','ExpansionGyrocopter,1,-1,1,155000,65000'
)

$vehCat = $price.TraderCategories | Where-Object { $_.CategoryName -eq 'Vehicles' }
if ($vehCat) {
    foreach ($p in @('OffroadHatchback,1,-1,1,18000,9000','Hatchback_02,1,-1,1,22000,11000','CivilianSedan,1,-1,1,28000,14000','Truck_01_Covered,1,-1,1,55000,28000')) {
        $name = $p.Split(',')[0]
        $vehCat.Products = @($vehCat.Products | Where-Object { $_ -notmatch "^$name," }) + $p
    }
}

$licCat = $price.TraderCategories | Where-Object { $_.CategoryName -eq 'Licences' }
if (-not $licCat) {
    $price.TraderCategories = @([pscustomobject]@{ CategoryName = 'Licences'; Products = $licenceProducts }) + @($price.TraderCategories)
} else {
    $licCat.Products = $licenceProducts
}

$price.TraderCategories = @($price.TraderCategories | Where-Object {
    $_.CategoryName -notin @('RaG Vehicles', 'Expansion Vehicles')
})
$price.TraderCategories += [pscustomobject]@{ CategoryName = 'RaG Vehicles'; Products = $ragProducts }
$price.TraderCategories += [pscustomobject]@{ CategoryName = 'Expansion Vehicles'; Products = $expProducts }
Write-Utf8NoBom -Path $pricePath -Content ($price | ConvertTo-Json -Depth 20 -Compress)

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
$modCategories = @(
    'Cannabis Supplies', 'Cannabis Products', 'Drugs', 'Agriculture',
    'More Food', 'More Drinks', 'Advanced Optics', 'Fishing', 'Building & Security',
    'Base Building Plus', 'Building Fortifications', 'Containers & Storage', 'Delta Force Medical'
)
$id0 = Join-Path $tpDb 'ID_0'
New-Item -ItemType Directory -Force -Path $id0 | Out-Null
foreach ($cat in $modCategories) {
    $stubPath = Join-Path $id0 "$cat.json"
    if (-not (Test-Path $stubPath)) {
        Write-Utf8NoBom -Path $stubPath -Content "{`"CategoryName`": `"$cat`", `"Products`": []}"
    }
}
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

Write-Host 'Roleplay config deployed successfully.'
