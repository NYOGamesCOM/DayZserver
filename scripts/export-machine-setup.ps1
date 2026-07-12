# Export machine-specific settings for moving to another PC (mod list + server.conf paths).
param(
    [string]$Name = 'MarkSoft-Hardcore',
    [string]$OutDir = ''
)

$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot '_repo-root.ps1')
$root = $RepoRoot
$config = Join-Path $root 'config'

if (-not $OutDir) {
    $stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
    $OutDir = Join-Path $config "setup-export\$stamp"
}
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
Write-Host "Exporting setup bundle to $OutDir"

$latestDir = Join-Path $config 'setup-export\latest'

$filesToCopy = @(
    'server.conf',
    'mods_extra.conf',
    'mods_disabled.conf',
    'mods_hidden.conf'
)
foreach ($file in $filesToCopy) {
    $src = Join-Path $config $file
    if (Test-Path $src) {
        Copy-Item $src (Join-Path $OutDir $file) -Force
    }
}

$presetPath = Join-Path $OutDir "$Name.modpreset"
python (Join-Path $root 'scripts\mod-preset-cli.py') export --name $Name --out $presetPath
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

$gitCommit = ''
try {
    $gitCommit = (git -C $root rev-parse HEAD 2>$null)
} catch {
    $gitCommit = ''
}

$manifest = @{
    exported   = (Get-Date -Format 'o')
    name       = $Name
    git_commit = $gitCommit
    repo_root  = $root
    files      = @($filesToCopy + (Split-Path $presetPath -Leaf))
    steps      = @(
        'Clone or copy this repo to the new machine',
        'powershell -File scripts\new-machine-setup.ps1 -SetupBundle (path to this folder)',
        'build.bat && DayZServerManager.exe -> Install/Update Mods -> Link All Missing',
        'powershell -File scripts\replicate-setup.ps1',
        'Start server from manager'
    )
}
$manifest | ConvertTo-Json -Depth 5 | Set-Content (Join-Path $OutDir 'manifest.json') -Encoding UTF8

$readme = @"
MarkSoft DayZ setup export ($Name)
Exported: $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')

On the NEW machine:
  1. Clone/copy the dayz repo (same branch/commit if possible).
  2. Install DayZ dedicated server into server\ and SteamCMD into steamcmd\.
  3. Run:
       powershell -File scripts\new-machine-setup.ps1 -SetupBundle "$OutDir"
  4. Open DayZ Server Manager -> Install/Update Mods -> Link All Missing.
  5. Run:
       powershell -File scripts\replicate-setup.ps1
  6. Start the server.

Workshop mods are NOT included — Steam will download them after step 4.
BLR Trader requires @BLR Trader in server\ (from Steam workshop).
4KBOSSK vehicle types are fetched automatically by sync-mod-economy.ps1 during deploy.

All roleplay settings live under config\ (git-tracked). Key paths:
  config\server.conf              — hostname, loot, time, VPP password, paths
  config\mods_*.conf              — workshop mod list
  config\traderplus\              — TraderPlus prices, traders, garage, vehicles
  config\traderplus\database\     — per-trader category stock (ID_0..ID_4)
  config\roleplay\expansion\      — AI patrols, map markers
  config\roleplay\airdrop\        — airdrop timing + loot themes
  config\roleplay\cj187-lootchest\ — key spawns + loot chest rooms
  config\roleplay\RULES.txt       — in-game rules
  config\vpp\                     — VPP superadmins
  config\pvez\                    — PvE zones (if PVEZ mod enabled)
  config\mission\                 — rag_ce types, loot boosts, expansion events

Before moving machines, export latest state:
  powershell -File scripts\export-roleplay-config.ps1

Verify before start:
  powershell -File scripts\verify-server-ready.ps1

Optional: DayZ Tools (Steam) to rebuild @MarkSoft-RP-Loading PBOs.
"@
Set-Content (Join-Path $OutDir 'SETUP.txt') -Value $readme -Encoding UTF8

if (Test-Path $latestDir) {
    Remove-Item $latestDir -Recurse -Force
}
Copy-Item $OutDir $latestDir -Recurse -Force

Write-Host "Export complete: $OutDir"
Write-Host "Also copied to config\setup-export\latest"
