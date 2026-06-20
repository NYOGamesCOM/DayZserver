cmake_minimum_required(VERSION 3.16)
project(dayz_server_manager C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

include_directories(${CMAKE_SOURCE_DIR}/include)

set(SOURCES
    src/main.c
    src/config.c
    src/util.c
    src/mods.c
    src/steamcmd.c
    src/loot.c
    src/server.c
)

add_executable(dayz_server ${SOURCES})

if(WIN32)
    target_link_libraries(dayz_server wininet)
endif()

install(TARGETS dayz_server RUNTIME DESTINATION bin)
