# Register installed item-mod types into the mission economy (cfgeconomycore.xml).
#
# TraderPlus (and DayZ in general) can only spawn items whose classname is present in a
# types.xml that the mission economy loads. The PriceConfig / IDsConfig can list a mod item
# all they want, but if the type is never registered the trader cannot create it -> the item
# never appears. Only expansion_ce and rag_ce are wired in by default, so every other item
# mod (SNAFU, CannabisPlus, DrugsPLUS, AgricultureCore, Advanced Weapon Scopes, Delta Force
# Medical, MoreFood, MMG, BaseBuildingPlus, DayZ-Dog) must be added here.
#
# Items are registered with nominal=0 / min=0 so they are part of the economy (tradeable) but
# do not flood world loot. Bump nominal in the generated files if world spawns are wanted.
$ErrorActionPreference = 'Stop'
$root = 'c:\workplace\dayz'
$server = Join-Path $root 'server'
$mission = Join-Path $server 'mpmissions\dayzOffline.chernarusplus'
$ceFolder = 'mods_ce'
$dstDir = Join-Path $mission $ceFolder

# Mod folder -> source types.xml (relative to server/<Mod>) -> target file name in mission/mods_ce
$mapping = @(
    @{ Target = 'snafu_types.xml';                   Mod = '@SNAFU Weapons';           Source = 'XML_and_Clasnames\SNAFU_types.xml' }
    @{ Target = 'cannabisplus_types.xml';            Mod = '@CannabisPlus';           Source = 'info\CP_sample_cannabisplus_types.xml' }
    @{ Target = 'drugsplus_types.xml';               Mod = '@DrugsPLUS';              Source = 'info\DP_sample_drugsplus_types.xml' }
    @{ Target = 'agriculturecore_types.xml';         Mod = '@AgricultureCore';        Source = 'info\AC_sample_agriculturecore_types.xml' }
    @{ Target = 'advanced_weapon_scopes_types.xml';  Mod = '@Advanced Weapon Scopes'; Source = 'XMLs\types.xml' }
    @{ Target = 'delta_force_medical_types.xml';     Mod = '@My Delta Force Medical'; Source = 'files\types.xml' }
    @{ Target = 'morefood_types.xml';                Mod = '@MoreFood V2';            Source = 'types\types.xml' }
    @{ Target = 'mmg_storage_types.xml';             Mod = '@MMG Base Storage';       Source = 'files\MMG_Storage_Types.xml' }
    @{ Target = 'bbp_crafted_types.xml';             Mod = '@BaseBuildingPlus';       Source = 'info\Central Economy Setup\BBP_ce\BBP_Crafted_Types.xml' }
    @{ Target = 'bbp_loot_types.xml';                Mod = '@BaseBuildingPlus';       Source = 'info\Central Economy Setup\BBP_ce\BBP_Loot_Types.xml' }
    @{ Target = 'dayz_dog_types.xml';                Mod = '@DayZ-Dog';              Source = 'types.xml' }
)

function Set-ZeroStock {
    param([string]$Text)
    # Register the type but keep it out of world loot. Leave quant*/flags/category/usage intact.
    $Text = [regex]::Replace($Text, '(?i)<nominal>\s*\d+\s*</nominal>', '<nominal>0</nominal>')
    $Text = [regex]::Replace($Text, '(?i)<min>\s*\d+\s*</min>', '<min>0</min>')
    return $Text
}

New-Item -ItemType Directory -Force -Path $dstDir | Out-Null

$copied = 0
foreach ($m in $mapping) {
    $src = Join-Path (Join-Path $server $m.Mod) $m.Source
    $dst = Join-Path $dstDir $m.Target
    if (-not (Test-Path $src)) {
        Write-Warning "Skipping $($m.Target): mod source not found at $src"
        continue
    }
    $text = [System.IO.File]::ReadAllText($src)
    # Advanced Weapon Scopes ships a bare <type> fragment without a <types> wrapper.
    if ($text -notmatch '<types') {
        $text = "<types>`n$text`n</types>`n"
    }
    $text = Set-ZeroStock $text
    [System.IO.File]::WriteAllText($dst, $text, (New-Object System.Text.UTF8Encoding $false))
    $copied++
    Write-Host "Copied $($m.Mod) -> mods_ce\$($m.Target)"
}

# Wire the folder into cfgeconomycore.xml (idempotent, after rag_ce so mod defs win on overlap).
$ecoPath = Join-Path $mission 'cfgeconomycore.xml'
$eco = Get-Content $ecoPath -Raw
if ($eco -notmatch 'folder="mods_ce"') {
    $files = ($mapping | ForEach-Object { "		<file name=`"$($_.Target)`" type=`"types`" />" }) -join "`n"
    $block = "`n	<ce folder=`"mods_ce`">`n$files`n	</ce>`n"
    $eco = $eco -replace '</economycore>', ($block + "</economycore>")
    Set-Content $ecoPath $eco -Encoding UTF8
    Write-Host "Added <ce folder=`"mods_ce`"> include to cfgeconomycore.xml"
} else {
    Write-Host "cfgeconomycore.xml already includes mods_ce"
}

Write-Host "Mod economy sync complete ($copied type file(s) registered)."
