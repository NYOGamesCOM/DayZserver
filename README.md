# DayZ Modded Server Manager (C)

A **C language** server manager that installs a DayZ dedicated server on Windows with popular Steam Workshop mods and boosted loot across Chernarus.

**Download:** [Latest release](https://github.com/NYOGamesCOM/DayZserver/releases/latest) · **Source:** [github.com/NYOGamesCOM/DayZserver](https://github.com/NYOGamesCOM/DayZserver) · **Landing page:** enable GitHub Pages from the `landing/` folder (see below)

Install location: `C:\workplace\dayz\server` (default when run from the repo)

## Quick Start

Double-click **`DayZServerManager.exe`** (or `dayz_server.exe`) — no command line needed.

1. Click **Install / Update** (first time only)
2. Click **Start Server**
3. Join in DayZ Launcher: Direct Connect → `127.0.0.1:2302`

Use **Settings** to edit hostname, port, and loot multiplier in `config\server.conf`.

## Releases

Tagged pushes to GitHub build a Windows zip automatically:

```bat
git tag v1.0.0
git push origin v1.0.0
```

The [Release workflow](.github/workflows/release.yml) uploads `DayZServerManager-win64.zip` (exe + sample config + quick start).

You can also trigger a release manually from **Actions → Release → Run workflow**.

## GitHub Pages (landing site)

The marketing site lives in [`landing/`](landing/). On push to `main`, [`.github/workflows/pages.yml`](.github/workflows/pages.yml) deploys it to GitHub Pages.

One-time repo setup: **Settings → Pages → Build and deployment → GitHub Actions**.

## Screenshots

Real UI captures (also in [`landing/assets/`](landing/assets/)):

| Dashboard | Workshop |
|-----------|----------|
| ![Dashboard](landing/assets/screenshot-dashboard.png) | ![Workshop](landing/assets/screenshot-workshop.png) |

| Settings | Activity Log |
|----------|----------------|
| ![Settings](landing/assets/screenshot-settings.png) | ![Activity Log](landing/assets/screenshot-activity-log.png) |

Full gallery and download links: open [`landing/index.html`](landing/index.html) locally or the GitHub Pages site after deploy.

## Commands

| Command | Description |
|---------|-------------|
| `init [path]` | Create default config |
| `install` | Download SteamCMD, DayZ server, mods, apply loot boost |
| `update` | Update server files and mods |
| `mods` | List configured workshop mods |
| `loot [mult]` | Re-apply loot multiplier (default from config) |
| `config` | Regenerate `serverDZ.cfg` and `start_server.bat` |
| `start` | Launch the server |
| `stop` | Stop the server |
| `status` | Show config and running state |

## Included Mods (load order)

| # | Mod | Workshop ID | Purpose |
|---|-----|-------------|---------|
| 1 | CF | 1559212036 | Community Framework (required) |
| 2 | Dabs Framework | 2545327648 | Modding framework |
| 3 | Community-Online-Tools | 1564026768 | Optional — disabled by default (use VPP instead) |
| 4 | VPPAdminTools | 1828439124 | Full admin suite |
| 5 | BuilderItems | 1566911165 | Extra building parts |
| 6 | BaseBuildingPlus | 1710977250 | Advanced base building |
| 7 | BreachingchargeBaseBuildingPlus | 1920610398 | Raiding / breaching |
| 8 | Code Lock | 1646187754 | Combination locks |
| 9 | SchanaModParty | 2075831381 | Party + nametags |
| 10 | Airdrop-Upgraded | 1870524790 | Map-wide airdrop events |
| 11 | MoreFood V2 | 3534507229 | 100+ food items |
| 12 | gebsfish | 2757509117 | Fishing expansion |
| 13 | Basic Ear Plugs | 2602208478 | Gunshot hearing protection |

Players must subscribe to **all** of these mods in the DayZ Launcher to connect.

## Extra Loot

On install, the manager:

1. Backs up `mpmissions/dayzOffline.chernarusplus/db/types.xml`
2. Multiplies all `<nominal>` and `<min>` values by `loot_multiplier` (default **2.5x**)
3. Speeds up `<restock>` timers
4. Extends item cleanup lifetime in `globals.xml`

Change multiplier in `config\server.conf` or run:

```bat
dayz_server.exe loot 3.0
```

## Network / Firewall

Forward these **UDP** ports on your router:

- Game: `2302`–`2305` (default port from config)
- Steam query: `27016`

Allow `DayZServer_x64.exe` through Windows Firewall.

## Admin Setup

After first start:

- **VPP Admin Tools**: Super-admin Steam64 IDs live in `config\vpp\SuperAdmins.txt` (deployed on roleplay deploy). VPP login password is `vpp_admin_password` in `config\server.conf` (defaults to the same value as `admin_password`).

Community Online Tools is disabled on this server (overlaps with VPP). In-game each session: **End** → VPP password → **Home**. If keys fail, check **Controls → VPP Admin Tools** (PgUp/PgDn on some layouts). Reset password: `powershell -File scripts\deploy-vpp-admin.ps1` then restart the server.

Get your Steam64 ID at https://steamid.io/

## Requirements

- Windows 10/11 x64
- **Steam account that owns DayZ** (for downloading server files via SteamCMD)
- ~30 GB free disk space
- Visual Studio Build Tools, CMake, or MinGW to compile
- Internet connection for SteamCMD downloads

### Steam login for install

Edit `config\server.conf`:

```
steam_username=your_steam_login
steam_password=your_steam_password
```

If Steam Guard is enabled, use a [Steam game server login token](https://steamcommunity.com/dev/managegameservers) as the password, or run SteamCMD once manually to complete the guard prompt.

## Project Layout

```
dayz/
├── include/dayz_server.h   # Shared headers
├── src/                    # C source (main, config, mods, loot, steamcmd, server)
├── config/server.conf      # Server settings
├── landing/assets/         # App screenshots (PNG) for README + GitHub Pages
├── build.bat               # Build script
├── CLAUDE.md               # Guide for Claude Code / AI assistants
├── dayz_server.exe         # Built manager (after build.bat)
├── steamcmd/               # SteamCMD (gitignored, created by install)
└── server/                 # DayZ server files (gitignored, created by install)
    ├── DayZServer_x64.exe
    ├── @CF/ @BaseBuildingPlus/ ... (mods)
    ├── start_server.bat
    └── serverDZ.cfg
```

## Building from Source

```bat
build.bat
```

Or with CMake manually:

```bat
mkdir build && cd build
cmake .. -G "Visual Studio 17 2022" -A x64
cmake --build . --config Release
```

## Notes

- First `install` downloads the full DayZ server (~5 GB) plus mods — allow 20–40 minutes.
- Set `admin_password` in config before going public.
- For DayZ Expansion (helicopters, traders, missions), add Expansion modules manually — they require a custom mission template (`Expansion.ChernarusPlus`).

## Credits

| | |
|---|---|
| **Author** | [MarkSoft](https://github.com/NYOGamesCOM) |
| **Code helper** | [Claude Code](https://claude.ai/code) — AI-assisted development (manager features, roleplay deploy, landing page, docs) |
| **License** | See repository license; not affiliated with Bohemia Interactive |
