# Build @MarkSoft-RP-Loading and deploy to the server folder.
# Requires DayZ Tools (Steam Library -> Tools -> DayZ Tools).
$ErrorActionPreference = 'Stop'

. (Join-Path $PSScriptRoot '_repo-root.ps1')
$root = $RepoRoot
$modSrc = Join-Path $root 'mods\MarkSoft-RP-Loading'
$serverMod = Join-Path $root 'server\@MarkSoft-RP-Loading'
$rpData = Join-Path $root 'config\roleplay\loading-screen'

# Sync editable JSON from config (version-controlled RP copy).
Copy-Item (Join-Path $rpData 'Hints.json') (Join-Path $modSrc 'LoadingScreen\Scripts\Data\Hints.json') -Force
Copy-Item (Join-Path $rpData 'LoadingImages.json') (Join-Path $modSrc 'LoadingScreen\Scripts\Data\LoadingImages.json') -Force

function Find-DayZTools {
    $candidates = @(
        "${env:ProgramFiles(x86)}\Steam\steamapps\common\DayZ Tools\Bin\AddonBuilder\AddonBuilder.exe",
        "${env:ProgramFiles}\Steam\steamapps\common\DayZ Tools\Bin\AddonBuilder\AddonBuilder.exe"
    )
    foreach ($libRoot in @(
        "${env:ProgramFiles(x86)}\Steam\steamapps\common",
        "${env:ProgramFiles}\Steam\steamapps\common"
    )) {
        if (Test-Path $libRoot) {
            $hit = Get-ChildItem -Path $libRoot -Filter 'AddonBuilder.exe' -Recurse -ErrorAction SilentlyContinue | Select-Object -First 1
            if ($hit) { return $hit.FullName }
        }
    }
    foreach ($path in $candidates) {
        if (Test-Path $path) { return $path }
    }
    return $null
}

function Find-DSSignFile {
    $names = @('DSSignFile.exe', 'DSUtils.exe')
    foreach ($libRoot in @(
        "${env:ProgramFiles(x86)}\Steam\steamapps\common",
        "${env:ProgramFiles}\Steam\steamapps\common"
    )) {
        if (-not (Test-Path $libRoot)) { continue }
        foreach ($name in $names) {
            $hit = Get-ChildItem -Path $libRoot -Filter $name -Recurse -ErrorAction SilentlyContinue | Select-Object -First 1
            if ($hit) { return $hit.FullName }
        }
    }
    return $null
}

$addonBuilder = Find-DayZTools
if (-not $addonBuilder) {
    # Still sync JSON into mod source and deploy a stub so the manager sees the folder.
    if (Test-Path $serverMod) {
        Remove-Item $serverMod -Recurse -Force -ErrorAction SilentlyContinue
    }
    New-Item -ItemType Directory -Force -Path $serverMod | Out-Null
    Copy-Item (Join-Path $modSrc 'mod.cpp') $serverMod -Force
    Copy-Item (Join-Path $modSrc 'meta.cpp') $serverMod -Force
    Copy-Item (Join-Path $modSrc 'README.txt') $serverMod -Force -ErrorAction SilentlyContinue
    Write-Warning @"
DayZ Tools not found — mod folder deployed but PBOS are missing.

Install DayZ Tools from Steam (Library -> Tools -> DayZ Tools), then run:
  scripts\build-marksoft-loading-mod.ps1

Until PBOS are built and signed, disable @MarkSoft-RP-Loading or set verifySignatures=0 for local testing.
"@
    exit 2
}

$toolsRoot = Split-Path (Split-Path $addonBuilder -Parent) -Parent
$dsSign = Find-DSSignFile
$keyDir = Join-Path $modSrc 'keys'
$privateKey = Join-Path $keyDir 'MarkSoft.biprivatekey'
$publicKey = Join-Path $keyDir 'MarkSoft.bikey'
New-Item -ItemType Directory -Force -Path $keyDir | Out-Null

if (-not (Test-Path $privateKey)) {
    $dsCreate = Get-ChildItem -Path $toolsRoot -Filter 'DSCreateKey.exe' -Recurse -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($dsCreate) {
        & $dsCreate.FullName $privateKey 'MarkSoft'
        Write-Host "Created signing key: $privateKey"
    } else {
        Write-Warning 'DSCreateKey.exe not found — build will produce unsigned PBOS.'
    }
}

$buildRoot = Join-Path $env:TEMP 'marksoft-loading-build'
if (Test-Path $buildRoot) { Remove-Item $buildRoot -Recurse -Force }
New-Item -ItemType Directory -Force -Path (Join-Path $buildRoot 'addons') | Out-Null

$guiSrc = Join-Path $modSrc 'LoadingScreen\GUI'
$scriptsSrc = Join-Path $modSrc 'LoadingScreen\Scripts'
$guiOut = Join-Path $buildRoot 'addons\MarkSoft_RP_Loading_GUI.pbo'
$scriptsOut = Join-Path $buildRoot 'addons\MarkSoft_RP_Loading_Scripts.pbo'

$packArgs = @(
    $guiSrc,
    $guiOut,
    '-prefix=LoadingScreen\GUI',
    '-include=*.json;*.edds;*.layout;*.emat;*.imageset;*.c;*.cpp'
)
& $addonBuilder @packArgs
if ($LASTEXITCODE -ne 0) { throw "AddonBuilder failed for GUI (exit $LASTEXITCODE)" }

$packArgs = @(
    $scriptsSrc,
    $scriptsOut,
    '-prefix=LoadingScreen\Scripts',
    '-include=*.json;*.edds;*.layout;*.emat;*.imageset;*.c;*.cpp'
)
& $addonBuilder @packArgs
if ($LASTEXITCODE -ne 0) { throw "AddonBuilder failed for Scripts (exit $LASTEXITCODE)" }

if ($dsSign -and (Test-Path $privateKey)) {
    foreach ($pbo in @($guiOut, $scriptsOut)) {
        & $dsSign $privateKey $pbo
        if ($LASTEXITCODE -ne 0) { throw "DSSignFile failed for $pbo" }
    }
}

if (Test-Path $serverMod) { Remove-Item $serverMod -Recurse -Force }
New-Item -ItemType Directory -Force -Path (Join-Path $serverMod 'addons') | Out-Null
New-Item -ItemType Directory -Force -Path (Join-Path $serverMod 'keys') | Out-Null
Copy-Item (Join-Path $modSrc 'mod.cpp') $serverMod -Force
Copy-Item (Join-Path $modSrc 'meta.cpp') $serverMod -Force
Copy-Item (Join-Path $buildRoot 'addons\*') (Join-Path $serverMod 'addons') -Force
if (Test-Path $publicKey) {
    Copy-Item $publicKey (Join-Path $root 'server\keys') -Force
    Copy-Item $publicKey (Join-Path $serverMod 'keys') -Force
}

Remove-Item $buildRoot -Recurse -Force -ErrorAction SilentlyContinue
Write-Host "Built and deployed @MarkSoft-RP-Loading to $serverMod"
