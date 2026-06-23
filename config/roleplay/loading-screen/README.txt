Custom loading screen (future)
==============================

DayZ loading screens are delivered through a mod (layout + textures), not server.cfg alone.

When you are ready for MarkSoft RP branding:
  1. Create a workshop mod or local folder, e.g. server\@MarkSoft-RP-Loading
  2. Add gui/layouts/day_z_connection.layout (or Expansion-compatible loading layout)
  3. Add your logo / art under the mod's data paths
  4. Add the mod ID to config/mods_extra.conf and link via Workshop -> Link All Missing
  5. Place source art in this folder (config/roleplay/loading-screen/) for version control

Placeholder assets to prepare:
  - logo_1024.png (server name)
  - background_1920x1080.jpg (Chernarus / faction art)
  - tips.txt (RP tips rotated on load)

The server manager deploy script does not patch the client loading screen yet — that ships with the mod.
