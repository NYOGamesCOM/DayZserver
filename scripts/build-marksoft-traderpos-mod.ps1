# Build @MarkSoft-TraderPos and deploy to the server folder.
# Requires DayZ Tools (Steam Library -> Tools -> DayZ Tools).
$ErrorActionPreference = 'Stop'

. (Join-Path $PSScriptRoot '_repo-root.ps1')
$root = $RepoRoot
$modSrc = Join-Path $root 'mods\MarkSoft-TraderPos'
$serverMod = Join-Path $root 'server\@MarkSoft-TraderPos'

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
    foreach ($libRoot in @(
        "${env:ProgramFiles(x86)}\Steam\steamapps\common",
        "${env:ProgramFiles}\Steam\steamapps\common"
    )) {
        if (-not (Test-Path $libRoot)) { continue }
        foreach ($name in @('DSSignFile.exe', 'DSUtils.exe')) {
            $hit = Get-ChildItem -Path $libRoot -Filter $name -Recurse -ErrorAction SilentlyContinue | Select-Object -First 1
            if ($hit) { return $hit.FullName }
        }
    }
    return $null
}

$addonBuilder = Find-DayZTools
if (-not $addonBuilder) {
    if (Test-Path $serverMod) {
        Remove-Item $serverMod -Recurse -Force -ErrorAction SilentlyContinue
    }
    New-Item -ItemType Directory -Force -Path $serverMod | Out-Null
    Copy-Item (Join-Path $modSrc 'mod.cpp') $serverMod -Force
    Copy-Item (Join-Path $modSrc 'meta.cpp') $serverMod -Force
    Copy-Item (Join-Path $modSrc 'README.txt') $serverMod -Force -ErrorAction SilentlyContinue
    Write-Warning @"
DayZ Tools not found — mod folder deployed but PBO is missing.

Install DayZ Tools from Steam, then run:
  scripts\build-marksoft-traderpos-mod.ps1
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
    $loadingKey = Join-Path $root 'mods\MarkSoft-RP-Loading\keys\MarkSoft.biprivatekey'
    if (Test-Path $loadingKey) {
        Copy-Item $loadingKey $privateKey -Force
        $loadingPub = Join-Path $root 'mods\MarkSoft-RP-Loading\keys\MarkSoft.bikey'
        if (Test-Path $loadingPub) {
            Copy-Item $loadingPub $publicKey -Force
        }
    } else {
        $dsCreate = Get-ChildItem -Path $toolsRoot -Filter 'DSCreateKey.exe' -Recurse -ErrorAction SilentlyContinue | Select-Object -First 1
        if ($dsCreate) {
            & $dsCreate.FullName $privateKey 'MarkSoft'
            Write-Host "Created signing key: $privateKey"
        }
    }
}

$buildRoot = Join-Path $env:TEMP 'marksoft-traderpos-build'
if (Test-Path $buildRoot) { Remove-Item $buildRoot -Recurse -Force }
New-Item -ItemType Directory -Force -Path (Join-Path $buildRoot 'addons') | Out-Null

$scriptsSrc = Join-Path $modSrc 'MarkSoftTraderPos\Scripts'
$scriptsOut = Join-Path $buildRoot 'addons\MarkSoft_TraderPos_Scripts.pbo'

$packArgs = @(
    $scriptsSrc,
    $scriptsOut,
    '-prefix=MarkSoftTraderPos/Scripts',
    '-include=*.c;*.cpp'
)
& $addonBuilder @packArgs
if ($LASTEXITCODE -ne 0) { throw "AddonBuilder failed (exit $LASTEXITCODE)" }

if ($dsSign -and (Test-Path $privateKey)) {
    & $dsSign $privateKey $scriptsOut
    if ($LASTEXITCODE -ne 0) { throw "DSSignFile failed for $scriptsOut" }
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
Write-Host "Built and deployed @MarkSoft-TraderPos to $serverMod"
