# First-run on a new machine: fix paths, import mod preset / setup bundle, replicate config.
param(
    [string]$ServerRoot = '',
    [string]$SteamCmdRoot = '',
    [string]$ModPreset = '',
    [string]$SetupBundle = '',
    [switch]$SkipReplicate
)

$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot '_repo-root.ps1')
$root = $RepoRoot
$config = Join-Path $root 'config'
$confPath = Join-Path $config 'server.conf'

if (-not $ServerRoot) {
    $ServerRoot = Join-Path $root 'server'
}
if (-not $SteamCmdRoot) {
    $SteamCmdRoot = Join-Path $root 'steamcmd'
}

function Set-ConfKey {
    param([string]$Path, [string]$Key, [string]$Value)
    $lines = Get-Content $Path
    $found = $false
    $out = foreach ($line in $lines) {
        if ($line -match "^\s*$([regex]::Escape($Key))\s*=") {
            $found = $true
            "$Key=$Value"
        } else {
            $line
        }
    }
    if (-not $found) {
        $out = @($out) + "$Key=$Value"
    }
    Set-Content -Path $Path -Value $out -Encoding UTF8
}

Write-Host "New machine setup"
Write-Host "Repo:       $root"
Write-Host "ServerRoot: $ServerRoot"
Write-Host "SteamCmd:   $SteamCmdRoot"
Write-Host ""

if (-not (Test-Path $confPath)) {
    throw "Missing $confPath"
}

if ($SetupBundle) {
    if (-not (Test-Path $SetupBundle)) {
        throw "Setup bundle not found: $SetupBundle"
    }
    Write-Host "Importing setup bundle from $SetupBundle"
    foreach ($file in @('server.conf', 'mods_extra.conf', 'mods_disabled.conf', 'mods_hidden.conf')) {
        $src = Join-Path $SetupBundle $file
        if (Test-Path $src) {
            Copy-Item $src (Join-Path $config $file) -Force
            Write-Host "  Copied $file"
        }
    }
    $bundlePreset = Get-ChildItem $SetupBundle -Filter '*.modpreset' | Select-Object -First 1
    if ($bundlePreset -and -not $ModPreset) {
        $ModPreset = $bundlePreset.FullName
    }
}

# Always normalize paths for this machine (bundle may contain old drive letters).
Set-ConfKey -Path $confPath -Key 'root' -Value $ServerRoot
Set-ConfKey -Path $confPath -Key 'steamcmd_root' -Value $SteamCmdRoot
Write-Host "Updated server.conf paths."

if ($ModPreset) {
    if (-not (Test-Path $ModPreset)) {
        throw "Mod preset not found: $ModPreset"
    }
    python (Join-Path $root 'scripts\mod-preset-cli.py') import --path $ModPreset
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

if (-not (Test-Path $ServerRoot)) {
    Write-Warning @"
Server folder does not exist yet: $ServerRoot

Install the DayZ server (DayZ Server Manager -> Install Server), then run:
  powershell -File scripts\replicate-setup.ps1
"@
    exit 0
}

if (-not $SkipReplicate) {
    & (Join-Path $PSScriptRoot 'replicate-setup.ps1')
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

Write-Host ''
Write-Host 'New machine setup finished.'
Write-Host 'If mods are not linked yet: DayZ Server Manager -> Install/Update Mods -> Link All Missing -> replicate-setup.ps1 again.'
