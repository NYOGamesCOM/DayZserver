#include "dayz_server.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#include <wininet.h>
#pragma comment(lib, "wininet.lib")
#endif

extern int run_command(const char *cmd);

#ifdef _WIN32
static int download_file(const char *url, const char *dest)
{
    HINTERNET internet = InternetOpenA("DayZServerManager/1.0", INTERNET_OPEN_TYPE_PRECONFIG, NULL, NULL, 0);
    if (!internet) {
        return -1;
    }

    HINTERNET url_handle = InternetOpenUrlA(internet, url, NULL, 0, INTERNET_FLAG_RELOAD, 0);
    if (!url_handle) {
        InternetCloseHandle(internet);
        return -1;
    }

    FILE *fp = fopen(dest, "wb");
    if (!fp) {
        InternetCloseHandle(url_handle);
        InternetCloseHandle(internet);
        return -1;
    }

    char buffer[8192];
    DWORD bytes_read = 0;
    while (InternetReadFile(url_handle, buffer, sizeof(buffer), &bytes_read) && bytes_read > 0) {
        fwrite(buffer, 1, bytes_read, fp);
    }

    fclose(fp);
    InternetCloseHandle(url_handle);
    InternetCloseHandle(internet);
    return 0;
}
#endif

int steamcmd_install(const ServerConfig *cfg)
{
    char steamcmd_dir[DAYZ_MAX_PATH];
    char steamcmd_exe[DAYZ_MAX_PATH];
    char zip_path[DAYZ_MAX_PATH];

    path_join(steamcmd_dir, sizeof(steamcmd_dir), cfg->root, "steamcmd");
    ensure_directory(steamcmd_dir);
    path_join(steamcmd_exe, sizeof(steamcmd_exe), steamcmd_dir, "steamcmd.exe");
    path_join(zip_path, sizeof(zip_path), steamcmd_dir, "steamcmd.zip");

#ifdef _WIN32
    if (GetFileAttributesA(steamcmd_exe) == INVALID_FILE_ATTRIBUTES) {
        log_info("Downloading SteamCMD...");
        if (download_file("https://steamcdn-a.akamaihd.net/client/installer/steamcmd.zip", zip_path) != 0) {
            log_error("Could not download SteamCMD. Install manually to: %s", steamcmd_dir);
            return -1;
        }

        char extract_cmd[DAYZ_MAX_PATH * 2];
        snprintf(
            extract_cmd,
            sizeof(extract_cmd),
            "powershell -NoProfile -Command \"Expand-Archive -Path '%s' -DestinationPath '%s' -Force\"",
            zip_path,
            steamcmd_dir);
        if (run_command(extract_cmd) != 0) {
            log_error("Failed to extract SteamCMD");
            return -1;
        }
        log_info("SteamCMD installed to %s", steamcmd_dir);
    } else {
        log_info("SteamCMD already present at %s", steamcmd_exe);
    }
#else
    log_error("Automatic SteamCMD install is Windows-only. Place steamcmd.sh in %s", steamcmd_dir);
    return -1;
#endif

    return 0;
}

int steamcmd_update_server(const ServerConfig *cfg)
{
    char steamcmd[DAYZ_MAX_PATH];
    char cmd[DAYZ_MAX_PATH * 4];

    path_join(steamcmd, sizeof(steamcmd), cfg->root, "steamcmd\\steamcmd.exe");

    snprintf(
        cmd,
        sizeof(cmd),
        "\"%s\" +force_install_dir \"%s\" +login %s %s +app_update %d validate +quit",
        steamcmd,
        cfg->root,
        cfg->steam_username[0] ? cfg->steam_username : "anonymous",
        cfg->steam_password[0] ? cfg->steam_password : "",
        DAYZ_APP_ID);

    log_info("Updating DayZ dedicated server (AppID %d)...", DAYZ_APP_ID);
    return run_command(cmd);
}
