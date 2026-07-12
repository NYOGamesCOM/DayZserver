# Deploy CJ187-LootChest economy + server profile configs.
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot '_repo-root.ps1')
$root = $RepoRoot
$server = Join-Path $root 'server'
$mission = Join-Path $server 'mpmissions\dayzOffline.chernarusplus'
$cfgDir = Join-Path $root 'config\roleplay\cj187-lootchest'
$modsCe = Join-Path $mission 'mods_ce'
$profileDir = Join-Path $server 'profiles\CJ_LootChests'

function Test-ModEnabled {
    param([string]$WorkshopId)
    $disabledPath = Join-Path $root 'config\mods_disabled.conf'
    if (Test-Path $disabledPath) {
        $disabled = Get-Content $disabledPath | Where-Object { $_ -match '^\s*\d' -and $_.Trim() -eq $WorkshopId }
        if ($disabled) { return $false }
    }
    $extraPath = Join-Path $root 'config\mods_extra.conf'
    if (-not (Test-Path $extraPath)) { return $false }
    return (Get-Content $extraPath | Where-Object {
        $_ -match '^\s*(\d+)' -and $Matches[1] -eq $WorkshopId
    }).Count -gt 0
}

if (-not (Test-ModEnabled '2345073965')) {
    Write-Host 'CJ187-LootChest not enabled in mods_extra.conf - skipping deploy.'
    exit 0
}

$tune = Join-Path $root 'scripts\tune-cj187-lootchest-economy.py'
if (Test-Path $tune) {
    python $tune
}

if (-not (Test-Path $cfgDir)) {
    Write-Warning "Missing $cfgDir - run tune-cj187-lootchest-economy.py after installing the mod."
    exit 0
}

New-Item -ItemType Directory -Force -Path $modsCe | Out-Null
Copy-Item (Join-Path $cfgDir 'Lootchest_types.xml') (Join-Path $modsCe 'cj187_lootchest_types.xml') -Force
if (Test-Path (Join-Path $cfgDir 'Lootchest_cfgspawnabletypes.xml')) {
    Copy-Item (Join-Path $cfgDir 'Lootchest_cfgspawnabletypes.xml') (Join-Path $modsCe 'cj187_lootchest_cfgspawnabletypes.xml') -Force
}
Write-Host 'Copied CJ187 economy XML to mods_ce'

$ecoPath = Join-Path $mission 'cfgeconomycore.xml'
if (Test-Path $ecoPath) {
    $eco = Get-Content $ecoPath -Raw
    $entries = @(
        @{ File = 'cj187_lootchest_types.xml'; Type = 'types' }
        @{ File = 'cj187_lootchest_cfgspawnabletypes.xml'; Type = 'cfgspawnabletypes' }
    )
    foreach ($entry in $entries) {
        $dst = Join-Path $modsCe $entry.File
        if (-not (Test-Path $dst)) { continue }
        if ($eco -notmatch [regex]::Escape($entry.File)) {
            $line = "`t`t<file name=`"$($entry.File)`" type=`"$($entry.Type)`" />"
            $eco = [regex]::Replace($eco, '(<ce folder="mods_ce">\s*)', "`${1}`n$line", 1)
            Write-Host "Registered mods_ce\$($entry.File) in cfgeconomycore.xml"
        }
    }
    Set-Content $ecoPath $eco -Encoding UTF8
}

New-Item -ItemType Directory -Force -Path $profileDir | Out-Null
foreach ($name in @('LootChests_V106.json', 'LootChestsTools_V106.json')) {
    $src = Join-Path $cfgDir $name
    if (Test-Path $src) {
        Copy-Item $src (Join-Path $profileDir $name) -Force
        Write-Host "Deployed profile $name"
    }
}

Write-Host 'CJ187-LootChest deploy complete. Restart server. Red keycard classname: CJ_Key204'
