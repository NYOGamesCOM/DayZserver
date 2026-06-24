MarkSoft RP Loading Screen
==========================

Custom login queue, loading backgrounds, and RP tips for MarkSoft DayZ Roleplay.

Based on the official Expansion Community-Loading-Screen template:
https://github.com/salutesh/Community-Loading-Screen

Edit these files (version-controlled):
  config/roleplay/loading-screen/Hints.json         — rotating RP tips on load
  config/roleplay/loading-screen/LoadingImages.json — background slideshow paths

Replace art (optional):
  1. Add PNG/JPG to config/roleplay/loading-screen/ (e.g. logo_1024.png)
  2. Convert to .edds with DayZ Tools (right-click image -> Register Resource and Import)
  3. Copy .edds into mods/MarkSoft-RP-Loading/LoadingScreen/GUI/
  4. Update LoadingImages.json and mod.cpp logo paths if needed

Build & deploy:
  scripts/build-marksoft-loading-mod.ps1

This runs automatically from deploy-roleplay-config.ps1 when you start the server.
Requires DayZ Tools (Steam Library -> Tools -> DayZ Tools) to pack and sign PBOS.

The mod is listed in config/mods_extra.conf as a local mod (not on Workshop).
It loads last in the mod order so it overrides the default Expansion loading screen.

After building, restart the server and use PLAY_LOCAL.bat so the client loads @MarkSoft-RP-Loading.
