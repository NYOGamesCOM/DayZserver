#include "dayz_server.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#include <io.h>
#include <windows.h>
#else
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

extern int run_command(const char *cmd);

static void add_mod(ModList *list, const char *folder, const char *workshop_id, const char *description, bool required)
{
    if (list->count >= DAYZ_MAX_MODS) {
        return;
    }
    ModEntry *entry = &list->entries[list->count++];
    strncpy(entry->folder, folder, sizeof(entry->folder) - 1);
    strncpy(entry->workshop_id, workshop_id, sizeof(entry->workshop_id) - 1);
    strncpy(entry->description, description, sizeof(entry->description) - 1);
    entry->required = required;
}

int mods_load_defaults(ModList *list)
{
    list->count = 0;

    /* Framework mods — must load first */
    add_mod(list, "CF", "1559212036", "Community Framework (required dependency)", true);
    add_mod(list, "Dabs Framework", "2545327648", "Dabs modding framework", true);
    add_mod(list, "Community-Online-Tools", "1564026768", "Admin tools: teleport, weather, spawn", true);
    add_mod(list, "VPPAdminTools", "1828439124", "VPP admin suite", true);

    /* Building & security */
    add_mod(list, "BuilderItems", "1566911165", "Extra building parts", false);
    add_mod(list, "BaseBuildingPlus", "1710977250", "Advanced base building", false);
    add_mod(list, "BreachingchargeBaseBuildingPlus", "1920610398", "Breaching charges for BBP bases", false);
    add_mod(list, "Code Lock", "1646187754", "Combination locks for doors/gates", false);

    /* Gameplay & QoL */
    add_mod(list, "SchanaModParty", "2075831381", "Party system with nametags", false);
    add_mod(list, "Airdrop-Upgraded", "1870524790", "Map-wide airdrop loot events", false);
    add_mod(list, "MoreFood V2", "3534507229", "100+ extra food items", false);
    add_mod(list, "gebsfish", "2757509117", "Expanded fishing system", false);
    add_mod(list, "Basic Ear Plugs", "2602208478", "Toggle gunshot deafness", false);

    return list->count;
}

int mods_build_launch_string(const ModList *list, char *out, size_t out_size)
{
    out[0] = '\0';
    for (int i = 0; i < list->count; i++) {
        char token[160];
        snprintf(token, sizeof(token), "@%s", list->entries[i].folder);
        if (out[0] != '\0') {
            strncat(out, ";", out_size - strlen(out) - 1);
        }
        strncat(out, token, out_size - strlen(out) - 1);
    }
    return 0;
}

#ifdef _WIN32
static int copy_file(const char *src, const char *dst)
{
    return CopyFileA(src, dst, FALSE) ? 0 : -1;
}

static void copy_keys_recursive(const char *dir, const char *keys_dir)
{
    char search[DAYZ_MAX_PATH];
    path_join(search, DAYZ_MAX_PATH, dir, "*");

    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(search, &fd);
    if (h == INVALID_HANDLE_VALUE) {
        return;
    }

    do {
        if (strcmp(fd.cFileName, ".") == 0 || strcmp(fd.cFileName, "..") == 0) {
            continue;
        }

        char full[DAYZ_MAX_PATH];
        path_join(full, sizeof(full), dir, fd.cFileName);

        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            copy_keys_recursive(full, keys_dir);
        } else {
            size_t len = strlen(fd.cFileName);
            if (len > 6 && _stricmp(fd.cFileName + len - 6, ".bikey") == 0) {
                char dst[DAYZ_MAX_PATH];
                path_join(dst, sizeof(dst), keys_dir, fd.cFileName);
                if (copy_file(full, dst) == 0) {
                    log_info("Copied key: %s", fd.cFileName);
                }
            }
        }
    } while (FindNextFileA(h, &fd));

    FindClose(h);
}
#else
static int copy_file(const char *src, const char *dst)
{
    FILE *in = fopen(src, "rb");
    if (!in) {
        return -1;
    }
    FILE *out = fopen(dst, "wb");
    if (!out) {
        fclose(in);
        return -1;
    }
    char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), in)) > 0) {
        fwrite(buf, 1, n, out);
    }
    fclose(in);
    fclose(out);
    return 0;
}

static void copy_keys_recursive(const char *dir, const char *keys_dir)
{
    DIR *d = opendir(dir);
    if (!d) {
        return;
    }
    struct dirent *ent;
    while ((ent = readdir(d)) != NULL) {
        if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) {
            continue;
        }
        char full[DAYZ_MAX_PATH];
        path_join(full, sizeof(full), dir, ent->d_name);

        struct stat st;
        if (stat(full, &st) != 0) {
            continue;
        }
        if (S_ISDIR(st.st_mode)) {
            copy_keys_recursive(full, keys_dir);
        } else {
            size_t len = strlen(ent->d_name);
#ifdef _WIN32
            if (len > 6 && _stricmp(ent->d_name + len - 6, ".bikey") == 0) {
#else
            if (len > 6 && strcasecmp(ent->d_name + len - 6, ".bikey") == 0) {
#endif
                char dst[DAYZ_MAX_PATH];
                path_join(dst, sizeof(dst), keys_dir, ent->d_name);
                if (copy_file(full, dst) == 0) {
                    log_info("Copied key: %s", ent->d_name);
                }
            }
        }
    }
    closedir(d);
}
#endif

int mods_copy_keys(const ServerConfig *cfg, const ModList *list)
{
    char keys_dir[DAYZ_MAX_PATH];
    path_join(keys_dir, sizeof(keys_dir), cfg->root, "keys");
    ensure_directory(keys_dir);

    for (int i = 0; i < list->count; i++) {
        char mod_path[DAYZ_MAX_PATH];
        char mod_folder[160];
        snprintf(mod_folder, sizeof(mod_folder), "@%s", list->entries[i].folder);
        path_join(mod_path, sizeof(mod_path), cfg->root, mod_folder);

        char keys_sub[DAYZ_MAX_PATH];
        path_join(keys_sub, sizeof(keys_sub), mod_path, "keys");
        copy_keys_recursive(keys_sub, keys_dir);
        copy_keys_recursive(mod_path, keys_dir);
    }
    return 0;
}

int steamcmd_download_workshop_item(
    const ServerConfig *cfg,
    const char *workshop_id,
    const char *mod_folder)
{
    char steamcmd[DAYZ_MAX_PATH];
    char workshop_dir[DAYZ_MAX_PATH];
    char mod_dest[DAYZ_MAX_PATH];
    char cmd[DAYZ_MAX_PATH * 4];

    path_join(steamcmd, sizeof(steamcmd), cfg->root, "steamcmd\\steamcmd.exe");
    path_join(workshop_dir, sizeof(workshop_dir), cfg->root, "steamcmd\\steamapps\\workshop\\content\\221100");
    ensure_directory(workshop_dir);

    snprintf(
        cmd,
        sizeof(cmd),
        "\"%s\" +force_install_dir \"%s\" +login %s %s +workshop_download_item %d %s validate +quit",
        steamcmd,
        cfg->root,
        cfg->steam_username[0] ? cfg->steam_username : "anonymous",
        cfg->steam_password[0] ? cfg->steam_password : "",
        DAYZ_WORKSHOP_APP,
        workshop_id);

    if (run_command(cmd) != 0) {
        log_error("Failed to download workshop item %s", workshop_id);
        return -1;
    }

    char src[DAYZ_MAX_PATH];
    path_join(src, sizeof(src), workshop_dir, workshop_id);

    snprintf(mod_dest, sizeof(mod_dest), "@%s", mod_folder);
    char dest[DAYZ_MAX_PATH];
    path_join(dest, sizeof(dest), cfg->root, mod_dest);

    char link_cmd[DAYZ_MAX_PATH * 3];
#ifdef _WIN32
    snprintf(link_cmd, sizeof(link_cmd), "mklink /J \"%s\" \"%s\"", dest, src);
#else
    snprintf(link_cmd, sizeof(link_cmd), "ln -sfn \"%s\" \"%s\"", src, dest);
#endif
    run_command(link_cmd);
    return 0;
}

int mods_download(const ServerConfig *cfg, const ModList *list)
{
    log_info("Downloading %d workshop mods...", list->count);
    for (int i = 0; i < list->count; i++) {
        const ModEntry *m = &list->entries[i];
        log_info("[%d/%d] %s (%s) — %s", i + 1, list->count, m->folder, m->workshop_id, m->description);
        if (steamcmd_download_workshop_item(cfg, m->workshop_id, m->folder) != 0 && m->required) {
            log_error("Required mod failed: %s", m->folder);
            return -1;
        }
    }
    mods_copy_keys(cfg, list);
    return 0;
}
