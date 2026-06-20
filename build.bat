@echo off
setlocal
cd /d "%~dp0"

if not exist build mkdir build
cd build

where cmake >nul 2>&1
if errorlevel 1 (
    echo CMake not found. Trying direct MSVC/cl build...
    cd ..
    if exist "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" (
        call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
    )
    cl /nologo /O2 /I include src\main.c src\config.c src\util.c src\mods.c src\steamcmd.c src\loot.c src\server.c /Fe:dayz_server.exe wininet.lib
    if errorlevel 1 exit /b 1
    echo Built: dayz_server.exe
    exit /b 0
)

cmake .. -G "Visual Studio 17 2022" -A x64 2>nul
if errorlevel 1 cmake .. -G "MinGW Makefiles"
cmake --build . --config Release

if exist Release\dayz_server.exe (
    copy /Y Release\dayz_server.exe ..\dayz_server.exe
    echo Built: dayz_server.exe
) else if exist dayz_server.exe (
    copy /Y dayz_server.exe ..\dayz_server.exe
    echo Built: dayz_server.exe
) else (
    echo Build finished — check build\ for output
)
