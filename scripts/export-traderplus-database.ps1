# Export live TraderPlus category databases (ID_0..ID_4) into version-controlled config.
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot '_repo-root.ps1')
$root = $RepoRoot
$serverDb = Join-Path $root 'server\profiles\TraderPlus\TraderPlusDatabase'
$outRoot = Join-Path $root 'config\traderplus\database'

if (-not (Test-Path $serverDb)) {
    Write-Warning "TraderPlus database not found: $serverDb"
    exit 1
}

New-Item -ItemType Directory -Force -Path $outRoot | Out-Null
$exported = 0
foreach ($id in 0..4) {
    $srcDir = Join-Path $serverDb "ID_$id"
    if (-not (Test-Path $srcDir)) {
        Write-Warning "Skipping ID_$id (missing)"
        continue
    }
    $dstDir = Join-Path $outRoot "ID_$id"
    if (Test-Path $dstDir) {
        Remove-Item $dstDir -Recurse -Force
    }
    Copy-Item $srcDir $dstDir -Recurse -Force
    $count = (Get-ChildItem $dstDir -Filter '*.json').Count
    Write-Host "Exported ID_$id ($count categories) -> config\traderplus\database\ID_$id"
    $exported++
}

if ($exported -eq 0) {
    Write-Error 'No TraderPlus ID folders exported.'
}
Write-Host "TraderPlus database export complete ($exported hub base(s))."
