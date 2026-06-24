# Junction a DayZ Steam Workshop mod into server\@FolderName (same as manager Link).
param(
    [Parameter(Mandatory = $true)][string]$WorkshopId,
    [Parameter(Mandatory = $true)][string]$FolderName
)

$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$server = Join-Path $root 'server'
$steamRoot = Join-Path ${env:ProgramFiles(x86)} 'Steam\steamapps\workshop\content\221100'
$src = Join-Path $steamRoot $WorkshopId
$dest = Join-Path $server ('@' + $FolderName)

if (-not (Test-Path $src)) {
    throw "Workshop folder not found: $src - subscribe in Steam and wait for download."
}

if (Test-Path -LiteralPath $dest) {
    $item = Get-Item -LiteralPath $dest -Force
    if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) {
        Remove-Item -LiteralPath $dest -Force
    } else {
        Remove-Item -LiteralPath $dest -Recurse -Force
    }
}

New-Item -ItemType Directory -Force -Path $server | Out-Null
New-Item -ItemType Junction -Path $dest -Target $src | Out-Null

$keysDir = Join-Path $server 'keys'
New-Item -ItemType Directory -Force -Path $keysDir | Out-Null
$modKeys = Join-Path $src 'keys'
if (Test-Path $modKeys) {
    Get-ChildItem $modKeys -Filter '*.bikey' | ForEach-Object {
        Copy-Item $_.FullName (Join-Path $keysDir $_.Name) -Force
    }
}

Write-Host ('Linked @' + $FolderName + ' from ' + $src)
