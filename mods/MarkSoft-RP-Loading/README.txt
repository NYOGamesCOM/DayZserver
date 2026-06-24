MarkSoft RP Loading Screen — server mod folder
==============================================

If you see this file without an addons/ folder, PBOS were not built yet.

Run from the repo root:
  powershell -ExecutionPolicy Bypass -File scripts\build-marksoft-loading-mod.ps1

Requires DayZ Tools from Steam. The script creates signing keys under mods/MarkSoft-RP-Loading/keys/
and copies MarkSoft.bikey to server/keys/.
