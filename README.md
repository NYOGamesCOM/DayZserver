# DayZ Modded Server Manager (C)

A **native Windows C** server manager that installs a DayZ dedicated server with Steam Workshop mods, roleplay configs, and a modern dark UI — no command line required.

**Download:** [Latest release](https://github.com/NYOGamesCOM/DayZserver/releases/latest) · **Source:** [github.com/NYOGamesCOM/DayZserver](https://github.com/NYOGamesCOM/DayZserver) · **Landing:** enable GitHub Pages from [`landing/`](landing/) (see below)

Default install path: `server\` next to the manager (e.g. `C:\workplace\dayz\server`).

## Quick Start

Double-click **`DayZServerManager.exe`** (or `dayz_server.exe`).

1. **Install / Update** (first time only)
2. **Start Server**
3. Join with **Play Local** on the Dashboard (or run `PLAY_LOCAL.bat`) — not DayZ Launcher Direct Connect for heavy mod lists

## Manager UI

| Tab | What it does |
|-----|----------------|
| **Dashboard** | Large ONLINE/OFFLINE status, players/mods/loot, Local/LAN/Public connect + Copy, Play Local |
| **Workshop** | Enable/link mods, Steam preview pane, Browse & Add dialog with search + library + previews |
| **Server Settings** | Hostname, ports, loot, time, gameplay toggles, MOTD — save applies into `config\server.conf` |
| **Configs** | Browse every tracked file under `config/`; edit **options** (filter, value field, sliders for numbers); Save then **Deploy to Server** |
| **Activity Log** | Install / sync / deploy output |

Toolbar: Install / Update · Start · Stop · Open Folder · Configs (jumps to the Configs tab).

**Local join:** prefer **Play Local** / `PLAY_LOCAL.bat` so the full `-mod=` list is passed correctly.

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

Captures in [`landing/assets/`](landing/assets/) (also used by the GitHub Pages landing site):

| Dashboard | Workshop |
|-----------|----------|
| ![Dashboard](landing/assets/screenshot-dashboard.png) | ![Workshop](landing/assets/screenshot-workshop.png) |

| Server Settings | Activity Log |
|-----------------|----------------|
| ![Settings](landing/assets/screenshot-settings.png) | ![Activity Log](landing/assets/screenshot-activity-log.png) |

Full gallery: [`landing/index.html`](landing/index.html) or the Pages site after deploy.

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
├── include/                # Public headers (dayz_server, workshop, config browser/options)
├── src/                    # C sources — GUI, server lifecycle, mods, Steam, config tools
├── config/                 # Tracked server + roleplay/mod configs (deployed into server/)
│   ├── server.conf
│   ├── mods_extra.conf / mods_disabled.conf
│   ├── roleplay/ traderplus/ vpp/ pvez/ mission/ ...
│   └── mod-presets/
├── scripts/                # Deploy, replicate, loading-screen build, tuning helpers
├── landing/                # Marketing site + screenshots (GitHub Pages)
├── mods/MarkSoft-RP-Loading/  # Custom loading screen (pack with DayZ Tools)
├── build.bat / CMakeLists.txt
├── CLAUDE.md / AGENTS.md   # Notes for AI assistants
├── DayZServerManager.exe   # Built manager (after build.bat; not committed)
├── steamcmd/               # gitignored — SteamCMD
└── server/                 # gitignored — live DayZ install + @mods
```

Tracked configs are edited in the **Configs** tab (or under `config/`), then pushed live with **Deploy to Server** (`scripts/deploy-roleplay-config.ps1`).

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

- First **Install / Update** downloads the DayZ server (~5 GB) plus mods — allow 20–40 minutes.
- Set `admin_password` (and VPP password if used) in config before going public — do not commit real credentials.
- Heavy mod lists: always join via **Play Local** / `PLAY_LOCAL.bat`, not Launcher Direct Connect.
- New machine / disaster recovery: see [`CLAUDE.md`](CLAUDE.md) (`export-roleplay-config.ps1`, `new-machine-setup.ps1`, `replicate-setup.ps1`).

## Credits

| | |
|---|---|
| **Author** | [MarkSoft](https://github.com/NYOGamesCOM) |
| **Code helper** | [Claude Code](https://claude.ai/code) / Cursor — AI-assisted development |
| **License** | See repository license; not affiliated with Bohemia Interactive |
