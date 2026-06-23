#include "dayz_server.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#endif

static bool path_has_dayz_server(const char *dir, char *found, size_t found_size)
{
    char exe[DAYZ_MAX_PATH];
    path_join(exe, sizeof(exe), dir, "DayZServer_x64.exe");
#ifdef _WIN32
    if (GetFileAttributesA(exe) != INVALID_FILE_ATTRIBUTES) {
        strncpy(found, dir, found_size - 1);
        found[found_size - 1] = '\0';
        path_normalize(found);
        return true;
    }
#else
    FILE *fp = fopen(exe, "r");
    if (fp) {
        fclose(fp);
        strncpy(found, dir, found_size - 1);
        found[found_size - 1] = '\0';
        return true;
    }
#endif
    return false;
}

static bool try_steam_library(const char *library_path, char *found, size_t found_size)
{
    char common[DAYZ_MAX_PATH];
    path_join(common, sizeof(common), library_path, "steamapps\\common\\DayZServer");
    return path_has_dayz_server(common, found, found_size);
}

#ifdef _WIN32
static void parse_libraryfolders_vdf(const char *vdf_path, char *found, size_t found_size)
{
    FILE *fp = fopen(vdf_path, "r");
    if (!fp) {
        return;
    }

    char line[DAYZ_MAX_LINE];
    while (fgets(line, sizeof(line), fp)) {
        char *path_key = strstr(line, "\"path\"");
        if (!path_key) {
            continue;
        }
        char *first_quote = strchr(path_key + 6, '"');
        if (!first_quote) {
            continue;
        }
        first_quote++;
        char *second_quote = strchr(first_quote, '"');
        if (!second_quote) {
            continue;
        }
        size_t len = (size_t)(second_quote - first_quote);
        if (len >= DAYZ_MAX_PATH) {
            continue;
        }

        char library[DAYZ_MAX_PATH];
        memcpy(library, first_quote, len);
        library[len] = '\0';
        path_normalize(library);

        if (try_steam_library(library, found, found_size)) {
            fclose(fp);
            return;
        }
    }
    fclose(fp);
}
#endif

static bool path_has_dayz_client(const char *dir, char *found, size_t found_size)
{
    char exe[DAYZ_MAX_PATH];
    path_join(exe, sizeof(exe), dir, "DayZ_x64.exe");
#ifdef _WIN32
    if (GetFileAttributesA(exe) != INVALID_FILE_ATTRIBUTES) {
        strncpy(found, dir, found_size - 1);
        found[found_size - 1] = '\0';
        path_normalize(found);
        return true;
    }
#else
    FILE *fp = fopen(exe, "r");
    if (fp) {
        fclose(fp);
        strncpy(found, dir, found_size - 1);
        found[found_size - 1] = '\0';
        return true;
    }
#endif
    return false;
}

static bool try_steam_library_client(const char *library_path, char *found, size_t found_size)
{
    char common[DAYZ_MAX_PATH];
    path_join(common, sizeof(common), library_path, "steamapps\\common\\DayZ");
    return path_has_dayz_client(common, found, found_size);
}

#ifdef _WIN32
static void parse_libraryfolders_vdf_client(const char *vdf_path, char *found, size_t found_size)
{
    FILE *fp = fopen(vdf_path, "r");
    if (!fp) {
        return;
    }

    char line[DAYZ_MAX_LINE];
    while (fgets(line, sizeof(line), fp)) {
        char *path_key = strstr(line, "\"path\"");
        if (!path_key) {
            continue;
        }
        char *first_quote = strchr(path_key + 6, '"');
        if (!first_quote) {
            continue;
        }
        first_quote++;
        char *second_quote = strchr(first_quote, '"');
        if (!second_quote) {
            continue;
        }
        size_t len = (size_t)(second_quote - first_quote);
        if (len >= DAYZ_MAX_PATH) {
            continue;
        }

        char library[DAYZ_MAX_PATH];
        memcpy(library, first_quote, len);
        library[len] = '\0';
        path_normalize(library);

        if (try_steam_library_client(library, found, found_size)) {
            fclose(fp);
            return;
        }
    }
    fclose(fp);
}
#endif

static bool steam_local_find_in_libraries(
    bool (*try_library)(const char *, char *, size_t),
    void (*parse_vdf)(const char *, char *, size_t),
    char *found,
    size_t found_size)
{
    found[0] = '\0';

    static const char *defaults[] = {
        "C:\\Program Files (x86)\\Steam",
        "C:\\Program Files\\Steam",
        "D:\\Steam",
        "E:\\SteamLibrary",
    };

    for (size_t i = 0; i < sizeof(defaults) / sizeof(defaults[0]); i++) {
        if (try_library(defaults[i], found, found_size)) {
            return true;
        }
    }

#ifdef _WIN32
    if (parse_vdf) {
        for (size_t i = 0; i < sizeof(defaults) / sizeof(defaults[0]); i++) {
            char vdf[DAYZ_MAX_PATH];
            path_join(vdf, sizeof(vdf), defaults[i], "steamapps\\libraryfolders.vdf");
            parse_vdf(vdf, found, found_size);
            if (found[0] != '\0') {
                return true;
            }
        }
    }
#endif

    return false;
}

bool steam_local_find_dayz_server(char *found, size_t found_size)
{
    return steam_local_find_in_libraries(try_steam_library, parse_libraryfolders_vdf, found, found_size);
}

bool steam_local_find_dayz_client(char *found, size_t found_size)
{
    return steam_local_find_in_libraries(
        try_steam_library_client,
        parse_libraryfolders_vdf_client,
        found,
        found_size);
}

int steam_local_copy_server(const ServerConfig *cfg)
{
    char source[DAYZ_MAX_PATH];
    if (!steam_local_find_dayz_server(source, sizeof(source))) {
        log_error("DayZ Server not found in your Steam library.");
        log_info("In Steam: Library -> Tools -> search \"DayZ Server\" -> Install");
        log_info("Then run: dayz_server install-local");
        log_info("Or set steam_username/steam_password in config\\server.conf and run: dayz_server install");
        return -1;
    }

    log_info("Found DayZ Server at: %s", source);
    log_info("Copying to: %s (this may take several minutes)...", cfg->root);
    ensure_directory(cfg->root);

    char cmd[DAYZ_MAX_PATH * 3];
#ifdef _WIN32
    snprintf(
        cmd,
        sizeof(cmd),
        "robocopy \"%s\" \"%s\" /E /NFL /NDL /NJH /NJS /nc /ns /np /R:2 /W:2",
        source,
        cfg->root);
    int rc = run_command(cmd);
    if (rc >= 8) {
        log_error("robocopy failed with code %d", rc);
        return -1;
    }
#else
    snprintf(cmd, sizeof(cmd), "cp -a \"%s/.\" \"%s/\"", source, cfg->root);
    if (run_command(cmd) != 0) {
        return -1;
    }
#endif

    if (!server_is_installed(cfg)) {
        log_error("Copy finished but DayZServer_x64.exe is missing in %s", cfg->root);
        return -1;
    }

    log_info("DayZ server files copied successfully");
    return 0;
}

bool steam_local_is_available(void)
{
    char found[DAYZ_MAX_PATH];
    return steam_local_find_dayz_server(found, sizeof(found));
}

static bool steam_manifest_is_complete(const char *vdf_path)
{
    FILE *fp = fopen(vdf_path, "r");
    if (!fp) {
        return false;
    }

    bool has_flags = false;
    bool installed = false;
    char line[DAYZ_MAX_LINE];
    while (fgets(line, sizeof(line), fp)) {
        if (strstr(line, "\"StateFlags\"")) {
            has_flags = true;
            if (strstr(line, "\"4\"")) {
                installed = true;
            }
        }
    }
    fclose(fp);
    return has_flags && installed;
}

int steam_local_request_install(void)
{
#ifdef _WIN32
    const char *steam_exe = "C:\\Program Files (x86)\\Steam\\steam.exe";
    if (GetFileAttributesA(steam_exe) == INVALID_FILE_ATTRIBUTES) {
        log_error("Steam client not found at %s", steam_exe);
        return -1;
    }

    log_info("Opening Steam to install DayZ Server (AppID %d)...", DAYZ_APP_ID);
    ShellExecuteA(NULL, "open", steam_exe, "steam://install/223350", NULL, SW_SHOW);
    return 0;
#else
    log_error("Steam client install trigger is Windows-only");
    return -1;
#endif
}

int steam_local_wait_for_install(int timeout_seconds)
{
    char vdf[DAYZ_MAX_PATH];
    path_join(vdf, sizeof(vdf), "C:\\Program Files (x86)\\Steam", "steamapps\\appmanifest_223350.acf");

    log_info("Waiting for Steam to finish installing DayZ Server (timeout %ds)...", timeout_seconds);

    for (int elapsed = 0; elapsed < timeout_seconds; elapsed += 5) {
        if (steam_local_is_available()) {
            log_info("DayZ Server is ready in Steam library");
            return 0;
        }
        if (steam_manifest_is_complete(vdf)) {
            /* Manifest says installed — rescan paths */
            if (steam_local_is_available()) {
                return 0;
            }
        }
        Sleep(5000);
    }

    log_error("Timed out waiting for DayZ Server install in Steam");
    log_info("In Steam: Library -> Tools -> finish installing \"DayZ Server\"");
    return -1;
}

static bool workshop_id_exists(const char *workshop_root, const char *workshop_id, char *found, size_t found_size)
{
    char candidate[DAYZ_MAX_PATH];
    path_join(candidate, sizeof(candidate), workshop_root, workshop_id);
    path_join(candidate, sizeof(candidate), candidate, "meta.cpp");

#ifdef _WIN32
    if (GetFileAttributesA(candidate) != INVALID_FILE_ATTRIBUTES) {
        path_join(found, found_size, workshop_root, workshop_id);
        path_normalize(found);
        return true;
    }
#else
    FILE *fp = fopen(candidate, "r");
    if (fp) {
        fclose(fp);
        path_join(found, found_size, workshop_root, workshop_id);
        return true;
    }
#endif
    return false;
}

static void parse_workshop_libraries(const char *vdf_path, const char *workshop_id, char *found, size_t found_size)
{
    FILE *fp = fopen(vdf_path, "r");
    if (!fp) {
        return;
    }

    char line[DAYZ_MAX_LINE];
    while (fgets(line, sizeof(line), fp)) {
        char *path_key = strstr(line, "\"path\"");
        if (!path_key) {
            continue;
        }
        char *first_quote = strchr(path_key + 6, '"');
        if (!first_quote) {
            continue;
        }
        first_quote++;
        char *second_quote = strchr(first_quote, '"');
        if (!second_quote) {
            continue;
        }
        size_t len = (size_t)(second_quote - first_quote);
        if (len >= DAYZ_MAX_PATH) {
            continue;
        }

        char library[DAYZ_MAX_PATH];
        memcpy(library, first_quote, len);
        library[len] = '\0';
        path_normalize(library);

        char workshop_root[DAYZ_MAX_PATH];
        path_join(workshop_root, sizeof(workshop_root), library, "steamapps\\workshop\\content\\221100");
        if (workshop_id_exists(workshop_root, workshop_id, found, found_size)) {
            fclose(fp);
            return;
        }
    }
    fclose(fp);
}

bool steam_workshop_find_mod(const char *workshop_id, char *found, size_t found_size)
{
    found[0] = '\0';

    static const char *defaults[] = {
        "C:\\Program Files (x86)\\Steam",
        "C:\\Program Files\\Steam",
        "D:\\Steam",
        "E:\\SteamLibrary",
    };

    for (size_t i = 0; i < sizeof(defaults) / sizeof(defaults[0]); i++) {
        char workshop_root[DAYZ_MAX_PATH];
        path_join(workshop_root, sizeof(workshop_root), defaults[i], "steamapps\\workshop\\content\\221100");
        if (workshop_id_exists(workshop_root, workshop_id, found, found_size)) {
            return true;
        }

        char vdf[DAYZ_MAX_PATH];
        path_join(vdf, sizeof(vdf), defaults[i], "steamapps\\libraryfolders.vdf");
        parse_workshop_libraries(vdf, workshop_id, found, found_size);
        if (found[0] != '\0') {
            return true;
        }
    }
    return false;
}

int steam_workshop_subscribe(const char *workshop_id)
{
#ifdef _WIN32
    char url[128];
    snprintf(url, sizeof(url), "steam://subscribe/%s", workshop_id);
    ShellExecuteA(NULL, "open", url, NULL, NULL, SW_SHOW);
    return 0;
#else
    (void)workshop_id;
    return -1;
#endif
}

int steam_workshop_link_mod(const ServerConfig *cfg, const char *workshop_id, const char *mod_folder)
{
    char src[DAYZ_MAX_PATH];
    if (!steam_workshop_find_mod(workshop_id, src, sizeof(src))) {
        return -1;
    }

    char folder_name[128];
    const char *use_folder = mod_folder;
    if (mods_read_workshop_name(workshop_id, folder_name, sizeof(folder_name)) == 0) {
        use_folder = folder_name;
    }

    char dest_name[160];
    snprintf(dest_name, sizeof(dest_name), "@%s", use_folder);
    char dest[DAYZ_MAX_PATH];
    path_join(dest, sizeof(dest), cfg->root, dest_name);

#ifdef _WIN32
    if (GetFileAttributesA(dest) != INVALID_FILE_ATTRIBUTES) {
        win_remove_junction(dest);
    }
#endif

#ifdef _WIN32
    if (win_create_junction(dest, src) != 0) {
        return -1;
    }
#else
    char link_cmd[DAYZ_MAX_PATH * 3];
    snprintf(link_cmd, sizeof(link_cmd), "ln -sfn \"%s\" \"%s\"", src, dest);
    if (run_command(link_cmd) != 0) {
        return -1;
    }
#endif

    log_info("  Linked @%s", use_folder);
    return 0;
}
