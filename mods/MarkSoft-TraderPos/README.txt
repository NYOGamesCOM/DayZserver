MarkSoft-TraderPos — save TraderPlus NPC positions from in-game
==============================================================

Build (requires DayZ Tools from Steam):
  scripts\build-marksoft-traderpos-mod.ps1

In-game (VPP super-admin):
  1. Stand where the trader SHOULD be, facing the direction they should face.
  2. Chat:  !trader save krasno pablo
     Hubs: gm | krasno | berezino | nwaf | electro | stary
     Traders: marie | kevin | bob | john | pablo | atm
  3. Repeat for each bad NPC.

Apply (on PC, server can stay running until you restart):
  scripts\apply-trader-tweaks.ps1

Then stop and start the DayZ server so TraderPlus respawns NPCs.

VPP fallback (position only): press P to copy coords, then:
  scripts\import-vpp-trader-position.ps1 -Hub Krasnostav -Trader Pablo
