# Seed BLR Trader item JSON and deploy mod vehicle catalogs (Cars / Boats / Aircraft).
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot '_repo-root.ps1')
$root = $RepoRoot
$server = Join-Path $root 'server'
$blrProfile = Join-Path $server 'profiles\BLR_Trader'
$itemsZip = Join-Path $server '@BLR Trader\Server_Files\Items.zip'
$englishItems = Join-Path $blrProfile 'Items\English\Items'
$legacyItems = Join-Path $blrProfile 'English\Items'
$generatedItems = Join-Path $root 'config\roleplay\blr-trader\items\English\Items'
$tradersSrc = Join-Path $root 'config\roleplay\blr-trader\Traders.json'
$tradersDst = Join-Path $blrProfile 'Traders\Traders.json'
$atmSrc = Join-Path $root 'config\roleplay\blr-trader\ATM_Config.json'
$atmDst = Join-Path $blrProfile 'ATM\ATM_Config.json'

function Write-Utf8NoBom {
    param([string]$Path, [string]$Content)
    $utf8 = New-Object System.Text.UTF8Encoding $false
    [System.IO.File]::WriteAllText($Path, $Content, $utf8)
}

if (-not (Test-Path $itemsZip)) {
    Write-Warning "BLR Items.zip not found at $itemsZip - install @BLR Trader on the server first."
    return
}

$existing = 0
if (Test-Path $englishItems) {
    $existing = (Get-ChildItem $englishItems -Filter '*.json' -ErrorAction SilentlyContinue).Count
}

if ($existing -lt 50) {
    Write-Host ('Seeding BLR Trader items from Items.zip (' + $existing + ' files present)...')
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $zip = [System.IO.Compression.ZipFile]::OpenRead($itemsZip)
    try {
        foreach ($entry in $zip.Entries) {
            if ($entry.FullName -notmatch '^Items/English/Items/.+\.json$') { continue }
            $rel = $entry.FullName -replace '/', '\'
            $dest = Join-Path $blrProfile $rel
            $dir = Split-Path $dest -Parent
            New-Item -ItemType Directory -Force -Path $dir | Out-Null
            $stream = $entry.Open()
            try {
                $reader = New-Object System.IO.StreamReader($stream)
                $text = $reader.ReadToEnd()
                Write-Utf8NoBom -Path $dest -Content $text
            } finally {
                $stream.Dispose()
            }
        }
    } finally {
        $zip.Dispose()
    }
    Write-Host 'Extracted BLR item definitions to Items\English\Items.'
} else {
    Write-Host ('BLR Trader items already seeded (' + $existing + ' files).')
}

# BLR first-run sometimes drops files in English\Items; migrate if the real folder is short.
if ((Test-Path $legacyItems) -and $existing -lt 50) {
    New-Item -ItemType Directory -Force -Path $englishItems | Out-Null
    Get-ChildItem $legacyItems -Filter '*.json' | ForEach-Object {
        $dst = Join-Path $englishItems $_.Name
        if (-not (Test-Path $dst)) {
            Copy-Item $_.FullName $dst -Force
        }
    }
}

$buildScript = Join-Path $root 'scripts\build-blr-vehicle-items.py'
if (-not (Test-Path $buildScript)) {
    throw "Missing $buildScript"
}
python $buildScript

New-Item -ItemType Directory -Force -Path $englishItems | Out-Null
foreach ($file in @('Boats.json', 'Aircraft.json')) {
    $src = Join-Path $generatedItems $file
    if (-not (Test-Path $src)) {
        throw "Missing generated vehicle file: $src"
    }
    Copy-Item $src (Join-Path $englishItems $file) -Force
    Write-Host "Deployed BLR vehicle catalog: $file"
}
Get-ChildItem $generatedItems -Filter 'Cars_*.json' | ForEach-Object {
    Copy-Item $_.FullName (Join-Path $englishItems $_.Name) -Force
    Write-Host "Deployed BLR vehicle catalog: $($_.Name)"
}
$legacyCars = Join-Path $englishItems 'Cars.json'
if (Test-Path $legacyCars) {
    Remove-Item $legacyCars -Force
    Write-Host 'Removed legacy monolithic Cars.json (categories replace it).'
}

if (Test-Path $tradersSrc) {
    New-Item -ItemType Directory -Force -Path (Split-Path $tradersDst -Parent) | Out-Null
    Copy-Item $tradersSrc $tradersDst -Force
    Write-Host 'Deployed BLR Traders.json.'
}

if (Test-Path $atmSrc) {
    New-Item -ItemType Directory -Force -Path (Split-Path $atmDst -Parent) | Out-Null
    Copy-Item $atmSrc $atmDst -Force
    Write-Host 'Deployed BLR ATM config (start currency).'
}

$finalCount = (Get-ChildItem $englishItems -Filter '*.json' -ErrorAction SilentlyContinue).Count
Write-Host ('BLR Trader item deploy complete: ' + $finalCount + ' category files in Items\English\Items.')
