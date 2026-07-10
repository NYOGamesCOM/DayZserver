# Shared repo root for scripts under scripts/. Dot-source from other .ps1 files:
#   . (Join-Path $PSScriptRoot '_repo-root.ps1')
if (-not $RepoRoot) {
    $RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
}
