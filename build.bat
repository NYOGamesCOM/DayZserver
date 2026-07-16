@echo off
setlocal
cd /d "%~dp0"

powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0scripts\generate-version.ps1"
if errorlevel 1 exit /b 1

if not exist build mkdir build
cd build

where cmake >nul 2>&1
if errorlevel 1 (
    echo CMake not found. Trying direct MSVC/cl build...
    cd ..
    if exist "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" (
        call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
    )
    cl /nologo /O2 /utf-8 /I include src\gui.c src\app_core.c src\config.c src\util.c src\mods.c src\mod_preset.c src\steamcmd.c src\steam_local.c src\steam_workshop.c src\workshop_preview.c src\config_browser.c src\config_options.c src\loot.c src\server.c src\netinfo.c src\query.c src\version.c /Fe:DayZServerManager.exe /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib comctl32.lib comdlg32.lib shell32.lib wininet.lib ws2_32.lib iphlpapi.lib uxtheme.lib dwmapi.lib windowscodecs.lib ole32.lib
    if errorlevel 1 exit /b 1
    copy /Y DayZServerManager.exe ..\DayZServerManager.exe >nul
    copy /Y DayZServerManager.exe ..\dayz_server.exe >nul
    echo Built: DayZServerManager.exe
    exit /b 0
)

cmake .. -G "Visual Studio 17 2022" -A x64 2>nul
if errorlevel 1 cmake .. -G "MinGW Makefiles"
cmake --build . --config Release

if exist Release\DayZServerManager.exe (
    copy /Y Release\DayZServerManager.exe ..\DayZServerManager.exe
    copy /Y Release\DayZServerManager.exe ..\dayz_server.exe
    echo Built: DayZServerManager.exe
) else if exist DayZServerManager.exe (
    copy /Y DayZServerManager.exe ..\DayZServerManager.exe
    copy /Y DayZServerManager.exe ..\dayz_server.exe
)
