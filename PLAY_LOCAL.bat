@echo off
title Join MarkSoft DayZ Roleplay
cd /d "C:\Program Files (x86)\Steam\steamapps\common\DayZ"
echo.
echo Connecting to 127.0.0.1:2302 with 30 server mods...
echo Close DayZ completely before continuing (check system tray).
echo.
pause
start "" "C:\Program Files (x86)\Steam\steamapps\common\DayZ\DayZ_BE.exe" 0 1 1 -exe DayZ_x64.exe "-mod=C:\workplace\dayz\server\@CF;C:\workplace\dayz\server\@Dabs Framework;C:\workplace\dayz\server\@Community-Online-Tools;C:\workplace\dayz\server\@VPPAdminTools;C:\workplace\dayz\server\@DayZ-Expansion-Licensed;C:\workplace\dayz\server\@DayZ-Expansion-Core;C:\workplace\dayz\server\@DayZ-Expansion;C:\workplace\dayz\server\@DayZ-Expansion-Groups;C:\workplace\dayz\server\@DayZ-Expansion-Missions;C:\workplace\dayz\server\@DayZ-Expansion-Navigation;C:\workplace\dayz\server\@DayZ-Expansion-Vehicles;C:\workplace\dayz\server\@RaG_Vehicle_Pack;C:\workplace\dayz\server\@FlipTransport;C:\workplace\dayz\server\@CarCover;C:\workplace\dayz\server\@AgricultureCore;C:\workplace\dayz\server\@CannabisPlus;C:\workplace\dayz\server\@Building Fortifications;C:\workplace\dayz\server\@BaseBuildingPlus;C:\workplace\dayz\server\@Advanced Weapon Scopes;C:\workplace\dayz\server\@Airdrop-Upgraded;C:\workplace\dayz\server\@Breachingcharge;C:\workplace\dayz\server\@Care Packages V2;C:\workplace\dayz\server\@Code Lock;C:\workplace\dayz\server\@Custom UI Icon's;C:\workplace\dayz\server\@DayZ-Dog;C:\workplace\dayz\server\@DrugsPLUS;C:\workplace\dayz\server\@Ear-Plugs;C:\workplace\dayz\server\@MoreFood V2;C:\workplace\dayz\server\@TraderPlus;C:\workplace\dayz\server\@MarkSoft-TraderPos" -connect=127.0.0.1 -port=2302
