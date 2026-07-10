# Import VPP clipboard position (press P in-game) into trader-position-overrides.json.
param(
    [Parameter(Mandatory = $true)]
    [string]$Hub,

    [Parameter(Mandatory = $true)]
    [string]$Trader,

    [double]$Yaw = 0.0
)

$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot '_repo-root.ps1')
$root = $RepoRoot
$overrides = Join-Path $root 'config\traderplus\trader-position-overrides.json'

$clip = Get-Clipboard -Raw
if (-not $clip) {
    throw 'Clipboard is empty. In-game: look at the ground, press P (VPP), then run this script.'
}

$m = [regex]::Match($clip, '<\s*([-\d.]+)\s*,\s*([-\d.]+)\s*,\s*([-\d.]+)\s*>')
if (-not $m.Success) {
    throw "Clipboard does not look like VPP coords. Got: $clip"
}

$x = [double]$m.Groups[1].Value
$y = [double]$m.Groups[2].Value
$z = [double]$m.Groups[3].Value

$data = @{}
if (Test-Path $overrides) {
    $data = Get-Content $overrides -Raw | ConvertFrom-Json -AsHashtable
}
if (-not $data.ContainsKey($Hub)) {
    $data[$Hub] = @{}
}
$data[$Hub][$Trader] = @{
    Position    = @($x, $y, $z)
    Orientation = @($Yaw, 0.0, 0.0)
}

$json = $data | ConvertTo-Json -Depth 6
[System.IO.File]::WriteAllText($overrides, $json + "`n", (New-Object System.Text.UTF8Encoding $false))
Write-Host "Saved $Hub / $Trader -> $x, $y, $z (yaw $Yaw)"
Write-Host 'Next: scripts\apply-trader-tweaks.ps1 (or build-traderplus-general + deploy)'
