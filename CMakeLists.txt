cmake_minimum_required(VERSION 3.16)
project(dayz_server_manager C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

include_directories(${CMAKE_SOURCE_DIR}/include)

set(SOURCES
    src/gui.c
    src/app_core.c
    src/config.c
    src/util.c
    src/mods.c
    src/steamcmd.c
    src/steam_local.c
    src/steam_workshop.c
    src/workshop_preview.c
    src/config_browser.c
    src/config_options.c
    src/loot.c
    src/server.c
    src/netinfo.c
    src/query.c
    src/version.c
    src/mod_preset.c
)

add_custom_target(generate_version ALL
    COMMAND powershell -NoProfile -ExecutionPolicy Bypass -File "${CMAKE_SOURCE_DIR}/scripts/generate-version.ps1"
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    COMMENT "Generating manager_version.h"
)

add_executable(DayZServerManager WIN32 ${SOURCES})
add_dependencies(DayZServerManager generate_version)

if(WIN32)
    target_link_libraries(DayZServerManager wininet shell32 comctl32 comdlg32 user32 gdi32 ws2_32 iphlpapi uxtheme dwmapi windowscodecs ole32)
endif()

install(TARGETS DayZServerManager RUNTIME DESTINATION bin)
