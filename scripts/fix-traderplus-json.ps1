# Rewrite TraderPlus JSON without UTF-8 BOM (BOM breaks DayZ JsonLoadFile).
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot '_repo-root.ps1')
$root = $RepoRoot
$tpCfg = Join-Path $root 'server\profiles\TraderPlus\TraderPlusConfig'

function Write-Utf8NoBom {
    param([string]$Path, [string]$Content)
    $utf8 = New-Object System.Text.UTF8Encoding $false
    [System.IO.File]::WriteAllText($Path, $Content, $utf8)
}

function Strip-BomFile {
    param([string]$Path)
    if (-not (Test-Path $Path)) { return }
    $text = [System.IO.File]::ReadAllText($Path)
    if ($text.Length -gt 0 -and [int][char]$text[0] -eq 0xFEFF) {
        $text = $text.Substring(1)
    }
    Write-Utf8NoBom -Path $Path -Content $text
}

$src = Join-Path $root 'config\traderplus'
$files = @(
    'TraderPlusGeneralConfig.json',
    'TraderPlusSafeZoneConfig.json',
    'TraderPlusGarageConfig.json',
    'TraderPlusPriceConfig.json',
    'TraderPlusVehiclesConfig.json'
)

New-Item -ItemType Directory -Force -Path $tpCfg | Out-Null
foreach ($name in $files) {
  $from = Join-Path $src $name
  if (Test-Path $from) {
    Copy-Item $from (Join-Path $tpCfg $name) -Force
    Strip-BomFile (Join-Path $tpCfg $name)
    Write-Host "Fixed $name"
  }
}

# IDs + banking from roleplay templates
$rp = Join-Path $root 'config\roleplay\traderplus'
Copy-Item (Join-Path $rp 'TraderPlusIDsConfig.json') (Join-Path $tpCfg 'TraderPlusIDsConfig.json') -Force
Copy-Item (Join-Path $rp 'TraderPlusBankingConfig.json') (Join-Path $tpCfg 'TraderPlusBankingConfig.json') -Force
Strip-BomFile (Join-Path $tpCfg 'TraderPlusIDsConfig.json')
Strip-BomFile (Join-Path $tpCfg 'TraderPlusBankingConfig.json')

Write-Host 'TraderPlus configs rewritten without BOM. Restart the server for traders to spawn.'
