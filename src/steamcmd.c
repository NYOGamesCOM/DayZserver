#include "dayz_server.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#include <wininet.h>
#pragma comment(lib, "wininet.lib")
#endif

static int build_login_args(char *out, size_t out_size, const ServerConfig *cfg)
{
    if (cfg->steam_username[0] != '\0' && cfg->steam_password[0] != '\0') {
        return snprintf(out, out_size, "+login %s %s", cfg->steam_username, cfg->steam_password);
    }
    return snprintf(out, out_size, "+login anonymous");
}

static int run_steamcmd(const ServerConfig *cfg, const char *action_args)
{
    char steamcmd_exe[DAYZ_MAX_PATH];
    char login_args[256];
    char args[DAYZ_MAX_PATH * 3];

    path_join(steamcmd_exe, sizeof(steamcmd_exe), cfg->steamcmd_root, "steamcmd.exe");
    build_login_args(login_args, sizeof(login_args), cfg);

    snprintf(
        args,
        sizeof(args),
        "+force_install_dir \"%s\" %s %s",
        cfg->root,
        login_args,
        action_args);

    return run_process(steamcmd_exe, args, cfg->steamcmd_root);
}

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
    char steamcmd_exe[DAYZ_MAX_PATH];
    char zip_path[DAYZ_MAX_PATH];
    char legacy_dir[DAYZ_MAX_PATH];

    path_join(steamcmd_exe, sizeof(steamcmd_exe), cfg->steamcmd_root, "steamcmd.exe");
    path_join(zip_path, sizeof(zip_path), cfg->steamcmd_root, "steamcmd.zip");

    /* Older builds placed steamcmd inside server/ — warn if detected */
    path_join(legacy_dir, sizeof(legacy_dir), cfg->root, "steamcmd");
#ifdef _WIN32
    if (GetFileAttributesA(legacy_dir) != INVALID_FILE_ATTRIBUTES &&
        GetFileAttributesA(steamcmd_exe) == INVALID_FILE_ATTRIBUTES) {
        log_info("Found legacy steamcmd at %s", legacy_dir);
        log_info("Using separate steamcmd path: %s", cfg->steamcmd_root);
    }
#endif

    ensure_directory(cfg->steamcmd_root);

#ifdef _WIN32
    if (GetFileAttributesA(steamcmd_exe) == INVALID_FILE_ATTRIBUTES) {
        log_info("Downloading SteamCMD to %s ...", cfg->steamcmd_root);
        if (download_file("https://steamcdn-a.akamaihd.net/client/installer/steamcmd.zip", zip_path) != 0) {
            log_error("Could not download SteamCMD. Install manually to: %s", cfg->steamcmd_root);
            return -1;
        }

        char extract_cmd[DAYZ_MAX_PATH * 2];
        snprintf(
            extract_cmd,
            sizeof(extract_cmd),
            "powershell -NoProfile -Command \"Expand-Archive -Path '%s' -DestinationPath '%s' -Force\"",
            zip_path,
            cfg->steamcmd_root);
        if (run_command(extract_cmd) != 0) {
            log_error("Failed to extract SteamCMD");
            return -1;
        }
        log_info("SteamCMD installed to %s", cfg->steamcmd_root);
    } else {
        log_info("SteamCMD already present at %s", steamcmd_exe);
    }
#else
    log_error("Automatic SteamCMD install is Windows-only. Place steamcmd.sh in %s", cfg->steamcmd_root);
    return -1;
#endif

    return 0;
}

int steamcmd_update_server(const ServerConfig *cfg)
{
    char action[128];
    snprintf(action, sizeof(action), "+app_update %d validate +quit", DAYZ_APP_ID);

    log_info("Updating DayZ dedicated server (AppID %d)...", DAYZ_APP_ID);
    log_info("Server files -> %s", cfg->root);
    log_info("SteamCMD     -> %s", cfg->steamcmd_root);

    int rc = run_steamcmd(cfg, action);
    if (rc != 0) {
        log_info("Retrying SteamCMD (first run may self-update)...");
        rc = run_steamcmd(cfg, action);
    }
    if (rc != 0) {
        log_error("SteamCMD exited with code %d", rc);
        if (cfg->steam_username[0] == '\0') {
            log_error("Anonymous login cannot download the DayZ server.");
            log_error("Add steam_username and steam_password to config\\server.conf");
            log_error("The account must own DayZ on Steam (see README).");
        }
    }
    return rc;
}

int steamcmd_download_workshop_item(
    const ServerConfig *cfg,
    const char *workshop_id,
    const char *mod_folder)
{
    char action[256];
    char workshop_dir[DAYZ_MAX_PATH];
    char mod_dest[DAYZ_MAX_PATH];

    snprintf(
        action,
        sizeof(action),
        "+workshop_download_item %d %s validate +quit",
        DAYZ_WORKSHOP_APP,
        workshop_id);

    if (run_steamcmd(cfg, action) != 0) {
        log_error("Failed to download workshop item %s", workshop_id);
        return -1;
    }

    path_join(
        workshop_dir,
        sizeof(workshop_dir),
        cfg->root,
        "steamapps\\workshop\\content\\221100");
    ensure_directory(workshop_dir);

    char src[DAYZ_MAX_PATH];
    path_join(src, sizeof(src), workshop_dir, workshop_id);

#ifdef _WIN32
    if (GetFileAttributesA(src) == INVALID_FILE_ATTRIBUTES) {
        log_error("Workshop folder missing after download: %s", src);
        return -1;
    }
#endif

    snprintf(mod_dest, sizeof(mod_dest), "@%s", mod_folder);
    char dest[DAYZ_MAX_PATH];
    path_join(dest, sizeof(dest), cfg->root, mod_dest);

#ifdef _WIN32
    if (GetFileAttributesA(dest) != INVALID_FILE_ATTRIBUTES) {
        win_remove_junction(dest);
    }
    if (win_create_junction(dest, src) != 0) {
        log_error("Failed to link mod @%s -> %s", mod_folder, src);
        return -1;
    }
#else
    char link_cmd[DAYZ_MAX_PATH * 3];
    snprintf(link_cmd, sizeof(link_cmd), "ln -sfn \"%s\" \"%s\"", src, dest);
    if (run_command(link_cmd) != 0) {
        log_error("Failed to link mod @%s -> %s", mod_folder, src);
        return -1;
    }
#endif

    log_info("Linked @%s", mod_folder);
    return 0;
}
