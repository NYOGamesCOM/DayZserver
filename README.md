# DayZ Modded Server Manager (C)

A **C language** server manager that installs a DayZ dedicated server on Windows with popular Steam Workshop mods and boosted loot across Chernarus.

Install location: `C:\workplace\dayz\server`

## Quick Start

Double-click **`DayZServerManager.exe`** (or `dayz_server.exe`) — no command line needed.

1. Click **Install / Update** (first time only)
2. Click **Start Server**
3. Join in DayZ Launcher: Direct Connect → `127.0.0.1:2302`

Use **Settings** to edit hostname, port, and loot multiplier in `config\server.conf`.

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
| 3 | Community-Online-Tools | 1564026768 | Admin teleport, weather, spawn |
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

- **VPP Admin Tools**: Add your Steam64 ID to `server\profiles\VPPAdminTools\Permissions\SuperAdmins\SuperAdmins.txt`
- **Community Online Tools**: Create a JSON file in `server\profiles\PermissionsFramework\Players\` with your Steam ID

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
├── build.bat               # Build script
├── dayz_server.exe         # Built manager (after build.bat)
├── steamcmd/               # SteamCMD (separate from server files)
└── server/                 # DayZ server files (created by install)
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
