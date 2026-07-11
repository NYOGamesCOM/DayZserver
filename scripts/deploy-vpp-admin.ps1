# Sync VPP admin permissions from config/vpp and apply serverDZ.cfg / credentials.
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot '_repo-root.ps1')
$root = $RepoRoot
$server = Join-Path $root 'server'
$vppSrc = Join-Path $root 'config\vpp'
$vppDst = Join-Path $server 'profiles\VPPAdminTools\Permissions'
$serverConf = Join-Path $root 'config\server.conf'

function Read-ServerConf {
    param([string]$Path)
    $data = @{}
    if (-not (Test-Path $Path)) { return $data }
    Get-Content $Path | ForEach-Object {
        $line = $_.Trim()
        if (-not $line -or $line.StartsWith('#')) { return }
        $idx = $line.IndexOf('=')
        if ($idx -lt 1) { return }
        $key = $line.Substring(0, $idx).Trim()
        $val = $line.Substring($idx + 1).Trim()
        $data[$key] = $val
    }
    return $data
}

if (-not (Test-Path $vppSrc)) {
    Write-Warning 'config\vpp not found — skipping VPP deploy.'
    exit 0
}

New-Item -ItemType Directory -Force -Path (Join-Path $vppDst 'SuperAdmins') | Out-Null

$superSrc = Join-Path $vppSrc 'SuperAdmins.txt'
if (Test-Path $superSrc) {
    Copy-Item $superSrc (Join-Path $vppDst 'SuperAdmins\SuperAdmins.txt') -Force
    Write-Host 'VPP: deployed SuperAdmins.txt'
}

$cfg = Read-ServerConf $serverConf
$disablePw = ($cfg['vpp_disable_password'] -eq '1')
$vppPw = $cfg['vpp_admin_password']
if (-not $vppPw) { $vppPw = $cfg['admin_password'] }
if (-not $vppPw) { $vppPw = 'admin' }

if (-not $disablePw) {
    $credPath = Join-Path $vppDst 'credentials.txt'
    $credBody = @(
        $vppPw
        '//* VPP admin login password (line 1). Server restart hashes this automatically. *//'
        '//* Set vpp_admin_password in config/server.conf, then re-run this script. *//'
    ) -join "`r`n"
    $utf8 = New-Object System.Text.UTF8Encoding $false
    [System.IO.File]::WriteAllText($credPath, $credBody + "`r`n", $utf8)
    Write-Host "VPP: reset credentials.txt (plaintext until next server restart)"
}

$apply = Join-Path $root 'scripts\apply-server-settings.py'
if (Test-Path $apply) {
    python $apply
} else {
    Write-Warning 'apply-server-settings.py not found — serverDZ.cfg not updated.'
}

if ($disablePw) {
    Write-Host 'VPP deploy complete. Restart server, then in-game: End (activate) -> Home (menu).'
} else {
    Write-Host "VPP deploy complete. Restart server, then in-game: End -> password ($vppPw) -> Home."
}
