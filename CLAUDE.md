# Claude Code — project guide

Native Windows C app: **DayZ Modded Server Manager** (`DayZServerManager.exe`).

## Build

```bat
build.bat
```

Output: `DayZServerManager.exe` at repo root. Requires Visual Studio 2022 (or Build Tools) with MSVC on PATH, or CMake.

## Layout

| Path | Purpose |
|------|---------|
| `src/` | C sources — GUI (`gui.c`), server lifecycle (`server.c`), mods (`mods.c`), Steam (`steam_*.c`) |
| `include/dayz_server.h` | Shared types and declarations |
| `config/` | `server.conf`, `mods_extra.conf`, `mods_disabled.conf`, roleplay/trader templates |
| `scripts/` | PowerShell deploy scripts (`deploy-roleplay-config.ps1`, `build-marksoft-loading-mod.ps1`) |
| `landing/` | Static marketing site + `assets/*.png` screenshots (GitHub Pages) |
| `mods/MarkSoft-RP-Loading/` | Custom loading-screen mod source (needs DayZ Tools to pack) |
| `server/` | **gitignored** — live DayZ server install |
| `steamcmd/` | **gitignored** — SteamCMD download |

## Conventions

- Minimize diff scope; match existing C style in `src/`.
- Do not commit `server/`, `steamcmd/`, `*.exe`, or private mod keys (`*.biprivatekey`).
- Mod list: defaults in `mods.c` + extras in `config/mods_extra.conf`.
- Server prep runs `scripts/deploy-roleplay-config.ps1` from `server_prepare()` in `server.c`.
- Landing screenshots live in `landing/assets/` — reference them from README and `landing/index.html`.

## Common tasks

- **Regenerate server scripts:** run manager or `server_write_*` via app after config/mods change.
- **Roleplay deploy:** `powershell -File scripts\deploy-roleplay-config.ps1`
- **Full replicate (configs + deploy + server.conf):** `powershell -File scripts\replicate-setup.ps1`
- **Export before switching PCs:** `powershell -File scripts\export-machine-setup.ps1`
- **New machine:** clone repo → install server → `powershell -File scripts\new-machine-setup.ps1 -SetupBundle config\setup-export\latest`
- **Loading screen build:** `powershell -File scripts\build-marksoft-loading-mod.ps1` (DayZ Tools required)

## Disaster recovery (new machine)

All tunable settings live under `config/` and deploy via scripts (not hand-editing `server/`).

**Before a machine move:** commit the repo, then run:

```powershell
powershell -File scripts\export-roleplay-config.ps1
```

**On the new machine:**

```powershell
powershell -File scripts\new-machine-setup.ps1 -SetupBundle config\setup-export\latest
# Manager: Install Server + Install/Update Mods + Link All Missing
powershell -File scripts\replicate-setup.ps1
powershell -File scripts\verify-server-ready.ps1
```

Key tracked paths: `config/server.conf`, `config/mods_*.conf`, `config/traderplus/` (incl. `database/ID_*`), `config/roleplay/` (AI, airdrop, CJ187, RULES), `config/vpp/`, `config/pvez/`, `config/mission/`.

`server/` and `steamcmd/` are **not** in git — Steam reinstalls them via the manager.


- Rebuild with `build.bat`, run `DayZServerManager.exe`.
- Local join: `PLAY_LOCAL.bat` (generated next to manager) — not Launcher Direct Connect for heavy mod lists.

## Credits

Human author: **MarkSoft**. This file helps [Claude Code](https://claude.ai/code) and other AI assistants work in the repo consistently.
