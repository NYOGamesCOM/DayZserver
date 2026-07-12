# Preflight: configs, deploy artifacts, and mod folders before starting the server.
param(
    [switch]$Strict
)

$ErrorActionPreference = 'Continue'
. (Join-Path $PSScriptRoot '_repo-root.ps1')
$root = $RepoRoot
$server = Join-Path $root 'server'
$mission = Join-Path $server 'mpmissions\dayzOffline.chernarusplus'
$config = Join-Path $root 'config'

$ok = 0
$warn = 0
$fail = 0

function Report-Check {
    param([string]$Level, [string]$Message)
    switch ($Level) {
        'OK'   { Write-Host "[OK]   $Message" -ForegroundColor Green; $script:ok++ }
        'WARN' { Write-Host "[WARN] $Message" -ForegroundColor Yellow; $script:warn++ }
        'FAIL' { Write-Host "[FAIL] $Message" -ForegroundColor Red; $script:fail++ }
    }
}

function Test-ModListed {
    param([string]$WorkshopId)
    $disabled = Join-Path $config 'mods_disabled.conf'
    if (Test-Path $disabled) {
        if (Get-Content $disabled | Where-Object { $_.Trim() -eq $WorkshopId }) { return $false }
    }
    $extra = Join-Path $config 'mods_extra.conf'
    if (-not (Test-Path $extra)) { return $false }
    return (Get-Content $extra | Where-Object { $_ -match "^\s*$WorkshopId\b" }).Count -gt 0
}

Write-Host 'MarkSoft DayZ - server readiness check'
Write-Host "Repo: $root"
Write-Host ''

# --- Repo config sources (disaster recovery) ---
$requiredConfig = @(
    'server.conf',
    'mods_extra.conf',
    'mods_disabled.conf',
    'roleplay\RULES.txt',
    'roleplay\expansion\AIPatrolSettings.json',
    'roleplay\expansion\MapSettings.json',
    'roleplay\airdrop\AirdropSettings.json',
    'roleplay\cj187-lootchest\Lootchest_types.xml',
    'roleplay\cj187-lootchest\LootChests_V106.json',
    'traderplus\TraderPlusPriceConfig.json',
    'traderplus\TraderPlusGeneralConfig.json',
    'traderplus\TraderPlusGarageConfig.json',
    'traderplus\TraderPlusSafeZoneConfig.json',
    'traderplus\TraderPlusVehiclesConfig.json',
    'roleplay\traderplus\TraderPlusIDsConfig.json',
    'vpp\SuperAdmins.txt',
    'pvez\PVEZ_Config.json',
    'pvez\PVEZ_Zones.json'
)
foreach ($rel in $requiredConfig) {
    $path = Join-Path $config $rel
    if (Test-Path $path) {
        Report-Check 'OK' "config\$rel"
    } else {
        Report-Check 'FAIL' "Missing config\$rel (not reproducible)"
    }
}

$dbBase = Join-Path $config 'traderplus\database\ID_0'
if (Test-Path $dbBase) {
    $n = (Get-ChildItem $dbBase -Filter '*.json' -ErrorAction SilentlyContinue).Count
    Report-Check 'OK' "TraderPlus database in repo (ID_0: $n categories)"
} else {
    Report-Check 'WARN' 'TraderPlus database not in config/traderplus/database - run scripts\export-traderplus-database.ps1'
}

# --- Server install ---
if (-not (Test-Path $server)) {
    Report-Check 'FAIL' 'server\ folder missing — install dedicated server first'
} else {
    Report-Check 'OK' 'server\ folder present'
}

$exe = Join-Path $server 'DayZServer_x64.exe'
if (Test-Path $exe) {
    Report-Check 'OK' 'DayZServer_x64.exe'
} else {
    Report-Check 'FAIL' 'DayZServer_x64.exe missing'
}

# serverDZ.cfg lock (server running?)
$dzCfg = Join-Path $server 'serverDZ.cfg'
if (Test-Path $dzCfg) {
    try {
        $fs = [System.IO.File]::Open($dzCfg, 'Open', 'ReadWrite', 'None')
        $fs.Close()
        Report-Check 'OK' 'serverDZ.cfg writable'
    } catch {
        Report-Check 'WARN' 'serverDZ.cfg locked - stop the server before deploy/replicate'
    }
} else {
    Report-Check 'WARN' 'serverDZ.cfg missing — run replicate-setup.ps1'
}

# --- Deployed mission / profiles ---
$deployChecks = @(
    @{ Path = Join-Path $mission 'expansion\settings\AIPatrolSettings.json'; Label = 'deployed AI patrols' }
    @{ Path = Join-Path $mission 'expansion\settings\MapSettings.json'; Label = 'deployed map markers' }
    @{ Path = Join-Path $server 'profiles\Airdrop\AirdropSettings.json'; Label = 'deployed airdrop settings' }
    @{ Path = Join-Path $server 'profiles\CJ_LootChests\LootChests_V106.json'; Label = 'deployed CJ187 loot chests' }
    @{ Path = Join-Path $mission 'mods_ce\cj187_lootchest_types.xml'; Label = 'CJ187 economy types' }
    @{ Path = Join-Path $server 'profiles\TraderPlus\TraderPlusConfig\TraderPlusPriceConfig.json'; Label = 'deployed TraderPlus price config' }
    @{ Path = Join-Path $server 'profiles\VPPAdminTools\Permissions\SuperAdmins\SuperAdmins.txt'; Label = 'deployed VPP superadmins' }
    @{ Path = Join-Path $server 'RULES.txt'; Label = 'deployed RULES.txt' }
)
foreach ($check in $deployChecks) {
    if (Test-Path $check.Path) {
        Report-Check 'OK' $check.Label
    } else {
        Report-Check 'WARN' "$($check.Label) missing - run replicate-setup.ps1"
    }
}

$ecoPath = Join-Path $mission 'cfgeconomycore.xml'
if (Test-Path $ecoPath) {
    $eco = Get-Content $ecoPath -Raw
    if ($eco -match 'cj187_lootchest_types') {
        Report-Check 'OK' 'cfgeconomycore.xml registers CJ187'
    } elseif (Test-ModListed '2345073965') {
        Report-Check 'WARN' 'CJ187 mod enabled but not registered in cfgeconomycore.xml'
    }
}

# --- Key mods on disk ---
$keyMods = @(
    @{ Id = '2345073965'; Folder = '@CJ187-LootChest'; Name = 'CJ187-LootChest' }
    @{ Id = '1828439124'; Folder = '@VPPAdminTools'; Name = 'VPPAdminTools' }
    @{ Id = '2792982069'; Folder = '@DayZ-Expansion-AI'; Name = 'Expansion AI' }
)
foreach ($mod in $keyMods) {
    if (-not (Test-ModListed $mod.Id)) { continue }
    $modPath = Join-Path $server $mod.Folder
    if (Test-Path $modPath) {
        Report-Check 'OK' "$($mod.Name) installed"
    } else {
        Report-Check 'WARN' "$($mod.Name) listed in mods_extra.conf but folder missing - Link mods in manager"
    }
}

# --- Pipeline scripts ---
$scripts = @(
    'replicate-setup.ps1',
    'deploy-roleplay-config.ps1',
    'generate-all-configs.ps1',
    'export-machine-setup.ps1',
    'export-traderplus-database.ps1',
    'export-roleplay-config.ps1',
    'verify-server-ready.ps1',
    'new-machine-setup.ps1'
)
foreach ($name in $scripts) {
    $path = Join-Path $root "scripts\$name"
    if (Test-Path $path) {
        Report-Check 'OK' "scripts\$name"
    } else {
        Report-Check 'FAIL' "Missing scripts\$name"
    }
}

Write-Host ''
Write-Host "Summary: $ok OK, $warn warnings, $fail failures"
if ($fail -gt 0) {
    Write-Host 'Not ready — fix FAIL items above.'
    exit 1
}
if ($Strict -and $warn -gt 0) {
    Write-Host 'Strict mode: warnings treated as failures.'
    exit 1
}
if ($warn -gt 0) {
    Write-Host 'Ready with warnings — review WARN items.'
    exit 0
}
Write-Host 'Ready to start.'
exit 0
