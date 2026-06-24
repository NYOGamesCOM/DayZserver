# Merge Green Mountain traders into the mod's default GeneralConfig (Python preserves DayZ-safe JSON).
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$py = Join-Path $root 'scripts\build-traderplus-general.py'
python $py
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
