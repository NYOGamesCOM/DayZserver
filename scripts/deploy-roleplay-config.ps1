# Deploy roleplay economy, mission CE, TraderPlus, and server rules.
$ErrorActionPreference = 'Stop'
$root = 'c:\workplace\dayz'
$rp = Join-Path $root 'config\roleplay'
$server = Join-Path $root 'server'
$mission = Join-Path $server 'mpmissions\dayzOffline.chernarusplus'
$tpCfg = Join-Path $server 'profiles\TraderPlus\TraderPlusConfig'

# --- Server rules + loading-screen stub path for future mod ---
Copy-Item (Join-Path $rp 'RULES.txt') (Join-Path $server 'RULES.txt') -Force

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

# --- TraderPlus ---
New-Item -ItemType Directory -Force -Path $tpCfg | Out-Null
Copy-Item (Join-Path $rp 'traderplus\TraderPlusIDsConfig.json') $tpCfg -Force
Copy-Item (Join-Path $rp 'traderplus\TraderPlusBankingConfig.json') $tpCfg -Force

$pricePath = Join-Path $tpCfg 'TraderPlusPriceConfig.json'
$price = Get-Content (Join-Path $root 'config\traderplus\TraderPlusPriceConfig.json') -Raw | ConvertFrom-Json

$licenceProducts = @(
    'Car Licence,1,-1,1,2500,0',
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
$price | ConvertTo-Json -Depth 20 | Set-Content $pricePath -Encoding UTF8

$vanilla = Get-Content (Join-Path $server 'profiles\TraderPlus\TraderPlusConfig\TraderPlusVehiclesConfig.json') -Raw -ErrorAction SilentlyContinue | ConvertFrom-Json
if (-not $vanilla) {
    $vanilla = [pscustomobject]@{ Version = '2.5'; VehiclesParts = @() }
}
$rag = Get-Content (Join-Path $root 'config\traderplus\RaG_VehiclesConfig.json') -Raw | ConvertFrom-Json
$merged = @($vanilla.VehiclesParts) + @($rag.VehiclesParts)
$out = [pscustomobject]@{ Version = '2.5'; VehiclesParts = $merged }
$out | ConvertTo-Json -Depth 8 | Set-Content (Join-Path $tpCfg 'TraderPlusVehiclesConfig.json') -Encoding UTF8

$garagePath = Join-Path $tpCfg 'TraderPlusGarageConfig.json'
if (Test-Path $garagePath) {
    $garage = Get-Content $garagePath -Raw | ConvertFrom-Json
    $garage.MaxVehicleStored = 3
    $garage.ParkInCost = 150
    $garage.ParkOutCost = 75
    $garage | ConvertTo-Json -Depth 8 | Set-Content $garagePath -Encoding UTF8
}

$generalPath = Join-Path $tpCfg 'TraderPlusGeneralConfig.json'
if (Test-Path $generalPath) {
    $general = Get-Content $generalPath -Raw | ConvertFrom-Json
    $general.HideLicenceBtn = 0
    $general.Licences = @('Car Licence', 'Admin Licence')
    $general | ConvertTo-Json -Depth 8 | Set-Content $generalPath -Encoding UTF8
}

Write-Host 'Roleplay config deployed successfully.'
