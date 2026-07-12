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

static void add_mod(ModList *list, const char *folder, const char *workshop_id, const char *description, bool required)
{
    mods_add_entry(list, folder, workshop_id, description, required);
}

static void mods_sync_folder_name(ModEntry *entry)
{
    char name[128];
    if (mods_read_workshop_name(entry->workshop_id, name, sizeof(name)) == 0) {
        strncpy(entry->folder, name, sizeof(entry->folder) - 1);
        entry->folder[sizeof(entry->folder) - 1] = '\0';
    }
}

void mods_sync_enabled_folder_names(ModList *list)
{
    for (int i = 0; i < list->count; i++) {
        if (list->entries[i].enabled) {
            mods_sync_folder_name(&list->entries[i]);
        }
    }
}

int mods_add_entry(ModList *list, const char *folder, const char *workshop_id, const char *description, bool required)
{
    if (list->count >= DAYZ_MAX_MODS) {
        return -1;
    }
    ModEntry *entry = &list->entries[list->count++];
    strncpy(entry->folder, folder, sizeof(entry->folder) - 1);
    strncpy(entry->workshop_id, workshop_id, sizeof(entry->workshop_id) - 1);
    strncpy(entry->description, description, sizeof(entry->description) - 1);
    entry->required = required;
    entry->installed = false;
    entry->enabled = true;
    entry->custom = false;
    return 0;
}

int mods_load_defaults(ModList *list)
{
    list->count = 0;

    /* Framework mods — must load first */
    add_mod(list, "CF", "1559212036", "Community Framework (required dependency)", true);
    add_mod(list, "Dabs Framework", "2545327648", "Dabs modding framework", true);
    add_mod(list, "Community-Online-Tools", "1564026768", "Admin tools: teleport, weather, spawn", false);
    add_mod(list, "VPPAdminTools", "1828439124", "VPP admin suite", true);
    add_mod(list, "VanillaPlusPlusMap", "1623711988", "In-game map with position & markers (M key)", false);

    /* Building & security */
    add_mod(list, "BuilderItems", "1565871491", "Extra building parts", false);
    add_mod(list, "BaseBuildingPlus", "1710977250", "Advanced base building", false);
    add_mod(list, "Breachingcharge", "1827241477", "C4 raiding for bases & BBP walls", false);
    add_mod(list, "Code Lock", "1646187754", "Combination locks for doors/gates", false);

    /* Gameplay & QoL */
    add_mod(list, "SchanaModParty", "2075831381", "Party system with nametags", false);
    add_mod(list, "Airdrop-Upgraded", "1870524790", "Map-wide airdrop loot events", false);
    add_mod(list, "MoreFood V2", "3534507229", "100+ extra food items", false);
    add_mod(list, "gebsfish", "2757509117", "Expanded fishing system", false);
    add_mod(list, "Basic Ear Plugs", "2602208478", "Toggle gunshot deafness", false);

    return list->count;
}

static void mods_trim(char *s)
{
    if (!s) {
        return;
    }
    char *start = s;
    while (*start == ' ' || *start == '\t' || *start == '\r' || *start == '\n') {
        start++;
    }
    if (start != s) {
        memmove(s, start, strlen(start) + 1);
    }
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t' || s[len - 1] == '\r' || s[len - 1] == '\n')) {
        s[--len] = '\0';
    }
}

static int mods_copy_digit_run(const char *src, char *out, size_t out_size)
{
    if (!src || !out || out_size == 0) {
        return -1;
    }
    size_t j = 0;
    while (src[j] >= '0' && src[j] <= '9') {
        if (j + 1 >= out_size) {
            return -1;
        }
        out[j] = src[j];
        j++;
    }
    out[j] = '\0';
    return j > 0 ? 0 : -1;
}

int mods_parse_workshop_input(const char *input, char *out_id, size_t out_size)
{
    if (!input || !out_id || out_size < 2) {
        return -1;
    }

    char buf[512];
    strncpy(buf, input, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';
    mods_trim(buf);
    if (buf[0] == '\0') {
        return -1;
    }

    const char *keys[] = { "id=", "ID=", "publishedfileid=", "PublishedFileId=" };
    for (size_t k = 0; k < sizeof(keys) / sizeof(keys[0]); k++) {
        const char *hit = strstr(buf, keys[k]);
        if (hit) {
            return mods_copy_digit_run(hit + strlen(keys[k]), out_id, out_size);
        }
    }

    if (strstr(buf, "steam://") != NULL) {
        const char *slash = strrchr(buf, '/');
        if (slash && slash[1] != '\0') {
            return mods_copy_digit_run(slash + 1, out_id, out_size);
        }
    }

    for (size_t i = 0; buf[i] != '\0'; i++) {
        if (buf[i] < '0' || buf[i] > '9') {
            return -1;
        }
    }

    if (buf[0] == '\0') {
        return -1;
    }
    strncpy(out_id, buf, out_size - 1);
    out_id[out_size - 1] = '\0';
    return 0;
}

int mods_load_extra(const char *path, ModList *list)
{
    FILE *fp = fopen(path, "r");
    if (!fp) {
        return 0;
    }

    char line[DAYZ_MAX_LINE];
    while (fgets(line, sizeof(line), fp)) {
        if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') {
            continue;
        }
        char *nl = strchr(line, '\n');
        if (nl) {
            *nl = '\0';
        }

        char wid[32] = "";
        char folder[128] = "";
        char desc[256] = "Custom workshop mod";
        char req[8] = "0";

        if (sscanf(line, "%31[^|]|%127[^|]|%255[^|]|%7s", wid, folder, desc, req) < 2) {
            continue;
        }

        bool exists = false;
        for (int i = 0; i < list->count; i++) {
            if (strcmp(list->entries[i].workshop_id, wid) == 0) {
                exists = true;
                break;
            }
        }
        if (!exists) {
            mods_add_entry(list, folder, wid, desc, req[0] == '1');
            list->entries[list->count - 1].custom = true;
        }
    }
    fclose(fp);
    return 0;
}

int mods_load_disabled(const char *path, ModList *list)
{
    FILE *fp = fopen(path, "r");
    if (!fp) {
        return 0;
    }

    char line[64];
    while (fgets(line, sizeof(line), fp)) {
        if (line[0] == '#' || line[0] == '\n') {
            continue;
        }
        char *nl = strchr(line, '\n');
        if (nl) {
            *nl = '\0';
        }
        nl = strchr(line, '\r');
        if (nl) {
            *nl = '\0';
        }

        for (int i = 0; i < list->count; i++) {
            if (strcmp(list->entries[i].workshop_id, line) == 0) {
                list->entries[i].enabled = false;
            }
        }
    }
    fclose(fp);
    return 0;
}

int mods_save_disabled(const char *path, const ModList *list)
{
    FILE *fp = fopen(path, "w");
    if (!fp) {
        return -1;
    }
    fprintf(fp, "# Disabled workshop mod IDs (one per line)\n");
    for (int i = 0; i < list->count; i++) {
        if (!list->entries[i].enabled) {
            fprintf(fp, "%s\n", list->entries[i].workshop_id);
        }
    }
    fclose(fp);
    return 0;
}

int mods_save_extra(const char *path, const ModList *list)
{
    FILE *fp = fopen(path, "w");
    if (!fp) {
        return -1;
    }
    fprintf(fp, "# Custom workshop mods: workshop_id|folder|description|required(0/1)\n");
    for (int i = 0; i < list->count; i++) {
        const ModEntry *m = &list->entries[i];
        if (!m->custom) {
            continue;
        }
        fprintf(fp, "%s|%s|%s|%d\n", m->workshop_id, m->folder, m->description, m->required ? 1 : 0);
    }
    fclose(fp);
    return 0;
}

int mods_remove_entry(ModList *list, int index)
{
    if (index < 0 || index >= list->count) {
        return -1;
    }
    for (int i = index; i < list->count - 1; i++) {
        list->entries[i] = list->entries[i + 1];
    }
    list->count--;
    return 0;
}

int mods_load_hidden(const char *path, ModList *list)
{
    FILE *fp = fopen(path, "r");
    if (!fp) {
        return 0;
    }

    char line[64];
    while (fgets(line, sizeof(line), fp)) {
        if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') {
            continue;
        }
        char *nl = strchr(line, '\n');
        if (nl) {
            *nl = '\0';
        }
        nl = strchr(line, '\r');
        if (nl) {
            *nl = '\0';
        }

        for (int i = 0; i < list->count; i++) {
            if (strcmp(list->entries[i].workshop_id, line) == 0) {
                mods_remove_entry(list, i);
                break;
            }
        }
    }
    fclose(fp);
    return 0;
}

int mods_add_hidden(const char *path, const char *workshop_id)
{
    FILE *fp = fopen(path, "r");
    if (fp) {
        char line[64];
        while (fgets(line, sizeof(line), fp)) {
            if (line[0] == '#' || line[0] == '\n') {
                continue;
            }
            char *nl = strchr(line, '\n');
            if (nl) {
                *nl = '\0';
            }
            if (strcmp(line, workshop_id) == 0) {
                fclose(fp);
                return 0;
            }
        }
        fclose(fp);
    }

    fp = fopen(path, "a");
    if (!fp) {
        fp = fopen(path, "w");
        if (!fp) {
            return -1;
        }
        fprintf(fp, "# Hidden built-in mods (removed from manager list)\n");
    }
    fprintf(fp, "%s\n", workshop_id);
    fclose(fp);
    return 0;
}

int mods_unlink_one(const ServerConfig *cfg, const ModEntry *entry)
{
    char mod_folder[160];
    char mod_path[DAYZ_MAX_PATH];
    snprintf(mod_folder, sizeof(mod_folder), "@%s", entry->folder);
    path_join(mod_path, sizeof(mod_path), cfg->root, mod_folder);
#ifdef _WIN32
    if (GetFileAttributesA(mod_path) != INVALID_FILE_ATTRIBUTES) {
        if (win_remove_junction(mod_path) != 0) {
            log_error("Could not remove @%s", entry->folder);
            return -1;
        }
        log_info("Removed server link @%s", entry->folder);
    }
#else
    (void)mod_path;
#endif
    (void)entry;
    return 0;
}

int mods_read_workshop_name(const char *workshop_id, char *name, size_t name_size)
{
    char found[DAYZ_MAX_PATH];
    if (!steam_workshop_find_mod(workshop_id, found, sizeof(found))) {
        return -1;
    }

    char meta[DAYZ_MAX_PATH];
    path_join(meta, sizeof(meta), found, "meta.cpp");
    FILE *fp = fopen(meta, "r");
    if (!fp) {
        return -1;
    }

    char line[256];
    name[0] = '\0';
    while (fgets(line, sizeof(line), fp)) {
        char *eq = strstr(line, "name");
        if (!eq) {
            continue;
        }
        char *q1 = strchr(eq, '"');
        if (!q1) {
            continue;
        }
        q1++;
        char *q2 = strchr(q1, '"');
        if (!q2) {
            continue;
        }
        size_t len = (size_t)(q2 - q1);
        if (len >= name_size) {
            len = name_size - 1;
        }
        memcpy(name, q1, len);
        name[len] = '\0';
        break;
    }
    fclose(fp);
    return name[0] ? 0 : -1;
}

int mods_sync_one(const ServerConfig *cfg, ModList *list, int index)
{
    if (index < 0 || index >= list->count) {
        return -1;
    }
    ModEntry *m = &list->entries[index];
    if (!m->enabled) {
        return 0;
    }

    mods_sync_folder_name(m);

    if (steam_workshop_link_mod(cfg, m->workshop_id, m->folder) == 0) {
        m->installed = true;
        return 0;
    }

    steam_workshop_subscribe(m->workshop_id);
    Sleep(8000);
    if (steam_workshop_link_mod(cfg, m->workshop_id, m->folder) == 0) {
        m->installed = true;
        return 0;
    }
    return -1;
}

int mods_apply_config(const ServerConfig *cfg, ModList *list)
{
    for (int i = 0; i < list->count; i++) {
        if (list->entries[i].enabled) {
            mods_sync_folder_name(&list->entries[i]);
        }
    }
    mods_detect_installed(cfg, list);
    mods_copy_keys(cfg, list);
    server_write_cfg(cfg, list);
    server_write_start_script(cfg, list);
    server_write_join_reference(cfg, list);
    return 0;
}

int mods_detect_installed(const ServerConfig *cfg, ModList *list)
{
    int count = 0;
    for (int i = 0; i < list->count; i++) {
        char mod_path[DAYZ_MAX_PATH];
        char mod_folder[160];
        snprintf(mod_folder, sizeof(mod_folder), "@%s", list->entries[i].folder);
        path_join(mod_path, sizeof(mod_path), cfg->root, mod_folder);
#ifdef _WIN32
        list->entries[i].installed = GetFileAttributesA(mod_path) != INVALID_FILE_ATTRIBUTES;
#else
        list->entries[i].installed = access(mod_path, F_OK) == 0;
#endif
        if (list->entries[i].installed) {
            count++;
        }
    }
    return count;
}

static int mods_launch_priority(const ModEntry *entry)
{
    if (strcmp(entry->folder, "CF") == 0) {
        return 10;
    }
    if (strcmp(entry->folder, "PVEZ Reloaded") == 0) {
        return 14;
    }
    if (strcmp(entry->folder, "PVEZCarePackagePlugin") == 0) {
        return 15;
    }
    if (strcmp(entry->folder, "Zens Core Mod") == 0) {
        return 12;
    }
    if (strcmp(entry->folder, "Dabs Framework") == 0) {
        return 20;
    }
    if (strcmp(entry->folder, "Community-Online-Tools") == 0) {
        return 30;
    }
    if (strcmp(entry->folder, "VPPAdminTools") == 0) {
        return 40;
    }
    if (strcmp(entry->folder, "VanillaPlusPlusMap") == 0) {
        return 45;
    }
    if (strcmp(entry->folder, "DayZ-Expansion-Licensed") == 0) {
        return 50;
    }
    if (strcmp(entry->folder, "DayZ-Expansion-Core") == 0) {
        return 60;
    }
    if (strcmp(entry->folder, "DayZ-Expansion") == 0) {
        return 70;
    }
    if (strncmp(entry->folder, "DayZ-Expansion-", 15) == 0) {
        return 80;
    }
    if (strcmp(entry->folder, "RaG_Vehicle_Pack") == 0) {
        return 82;
    }
    if (strcmp(entry->folder, "FlipTransport") == 0) {
        return 83;
    }
    if (strcmp(entry->folder, "CarCover") == 0) {
        return 84;
    }
    if (strcmp(entry->folder, "Building Fortifications") == 0) {
        return 92;
    }
    if (strcmp(entry->folder, "BaseBuildingPlus") == 0) {
        return 93;
    }
    if (strcmp(entry->folder, "AgricultureCore") == 0) {
        return 90;
    }
    if (strcmp(entry->folder, "CannabisPlus") == 0) {
        return 91;
    }
    if (strcmp(entry->folder, "MarkSoft-RP-Loading") == 0) {
        return 999;
    }
    if (strcmp(entry->folder, "MarkSoft-TraderPos") == 0) {
        return 998;
    }
    return 500;
}

int mods_count_launch_ready(const ModList *list)
{
    int count = 0;
    for (int i = 0; i < list->count; i++) {
        if (list->entries[i].enabled && list->entries[i].installed) {
            count++;
        }
    }
    return count;
}

int mods_count_missing_enabled(const ModList *list)
{
    int count = 0;
    for (int i = 0; i < list->count; i++) {
        if (list->entries[i].enabled && !list->entries[i].installed) {
            count++;
        }
    }
    return count;
}

int mods_validate_launch(const ModList *list)
{
    bool has_expansion_core = false;
    bool has_expansion_submod = false;

    for (int i = 0; i < list->count; i++) {
        if (!list->entries[i].enabled || !list->entries[i].installed) {
            continue;
        }
        const char *folder = list->entries[i].folder;
        if (strcmp(folder, "DayZ-Expansion-Core") == 0 || strcmp(folder, "DayZ-Expansion-Licensed") == 0) {
            has_expansion_core = true;
        }
        if (strncmp(folder, "DayZ-Expansion-", 15) == 0 &&
            strcmp(folder, "DayZ-Expansion-Core") != 0 &&
            strcmp(folder, "DayZ-Expansion-Licensed") != 0) {
            has_expansion_submod = true;
        }
    }

    if (has_expansion_submod && !has_expansion_core) {
        log_error(
            "DayZ Expansion sub-mods are enabled without DayZ-Expansion-Core "
            "(server will crash on startup)");
        log_info("Add DayZ-Expansion-Core to your mod list, or disable all @DayZ-Expansion-* mods");
        return -1;
    }

    bool has_zen_core = false;
    bool has_zen_notes = false;
    for (int i = 0; i < list->count; i++) {
        if (!list->entries[i].enabled) {
            continue;
        }
        if (strcmp(list->entries[i].workshop_id, "3702420204") == 0) {
            has_zen_core = true;
        }
        if (strcmp(list->entries[i].workshop_id, "2857994912") == 0) {
            has_zen_notes = true;
        }
    }
    if (has_zen_notes && !has_zen_core) {
        log_error("Zens Notes requires Zens Core Mod (Steam workshop 3702420204)");
        log_info("Subscribe in Steam, then Workshop tab -> Link All Missing");
        return -1;
    }
    if (has_zen_notes && has_zen_core) {
        for (int i = 0; i < list->count; i++) {
            if (list->entries[i].enabled &&
                strcmp(list->entries[i].workshop_id, "3702420204") == 0 &&
                !list->entries[i].installed) {
                log_error("Zens Core Mod is not linked in the server folder");
                log_info("Workshop tab -> Link All Missing");
                return -1;
            }
        }
    }

    int missing = mods_count_missing_enabled(list);
    if (missing > 0) {
        log_error("%d enabled mod(s) are not linked in the server folder", missing);
        for (int i = 0; i < list->count; i++) {
            if (list->entries[i].enabled && !list->entries[i].installed) {
                log_error("  Missing: @%s (Steam %s)", list->entries[i].folder, list->entries[i].workshop_id);
            }
        }
        log_info("Workshop tab -> Link All Missing, then try Start again");
        return -1;
    }

    return 0;
}

int mods_build_launch_string(const ModList *list, char *out, size_t out_size)
{
    return mods_build_launch_string_with_root(list, NULL, out, out_size);
}

int mods_build_launch_string_with_root(
    const ModList *list,
    const char *root,
    char *out,
    size_t out_size)
{
    int order[DAYZ_MAX_MODS];
    int order_count = 0;

    for (int i = 0; i < list->count; i++) {
        if (!list->entries[i].enabled || !list->entries[i].installed) {
            continue;
        }
        order[order_count++] = i;
    }

    for (int a = 0; a < order_count; a++) {
        for (int b = a + 1; b < order_count; b++) {
            const ModEntry *ea = &list->entries[order[a]];
            const ModEntry *eb = &list->entries[order[b]];
            int pa = mods_launch_priority(ea);
            int pb = mods_launch_priority(eb);
            if (pb < pa || (pb == pa && strcmp(ea->folder, eb->folder) > 0)) {
                int tmp = order[a];
                order[a] = order[b];
                order[b] = tmp;
            }
        }
    }

    out[0] = '\0';
    for (int n = 0; n < order_count; n++) {
        const ModEntry *entry = &list->entries[order[n]];
        char token[DAYZ_MAX_PATH + 8];
        if (root && root[0] != '\0') {
            char folder_name[160];
            snprintf(folder_name, sizeof(folder_name), "@%s", entry->folder);
            path_join(token, sizeof(token), root, folder_name);
        } else {
            snprintf(token, sizeof(token), "@%s", entry->folder);
        }
        size_t cur = strlen(out);
        size_t add = strlen(token) + (cur > 0 ? 1 : 0);
        if (cur + add >= out_size) {
            log_error(
                "Mod -mod= string too long (%d mods). Disable some mods and try again.",
                order_count);
            out[0] = '\0';
            return -1;
        }
        if (out[0] != '\0') {
            strncat(out, ";", out_size - cur - 1);
            cur++;
        }
        strncat(out, token, out_size - strlen(out) - 1);
    }
    return 0;
}

bool mods_has_animation_conflict(const ModList *list)
{
    bool survivor = false;
    bool expansion_anim = false;

    for (int i = 0; i < list->count; i++) {
        if (!list->entries[i].enabled) {
            continue;
        }
        if (strcmp(list->entries[i].folder, "Survivor Animations") == 0) {
            survivor = true;
        }
        if (strcmp(list->entries[i].folder, "DayZ-Expansion-Animations") == 0) {
            expansion_anim = true;
        }
    }
    return survivor && expansion_anim;
}

bool mods_has_trader_conflict(const ModList *list)
{
    bool blr = false;
    bool traderplus = false;

    for (int i = 0; i < list->count; i++) {
        if (!list->entries[i].enabled) {
            continue;
        }
        if (strcmp(list->entries[i].workshop_id, "3733063830") == 0) {
            blr = true;
        }
        if (strcmp(list->entries[i].workshop_id, "2458896948") == 0) {
            traderplus = true;
        }
    }
    return blr && traderplus;
}

bool mods_has_admin_tools_conflict(const ModList *list)
{
    bool cot = false;
    bool vpp = false;

    for (int i = 0; i < list->count; i++) {
        if (!list->entries[i].enabled) {
            continue;
        }
        if (strcmp(list->entries[i].workshop_id, "1564026768") == 0) {
            cot = true;
        }
        if (strcmp(list->entries[i].workshop_id, "1828439124") == 0) {
            vpp = true;
        }
    }
    return cot && vpp;
}

static bool mods_has_expansion_core(const ModList *list)
{
    for (int i = 0; i < list->count; i++) {
        if (!list->entries[i].enabled) {
            continue;
        }
        if (strcmp(list->entries[i].workshop_id, "2291785308") == 0 ||
            strcmp(list->entries[i].folder, "DayZ-Expansion-Core") == 0) {
            return true;
        }
    }
    return false;
}

bool mods_has_builderitems_expansion_conflict(const ModList *list)
{
    bool builder = false;

    if (!mods_has_expansion_core(list)) {
        return false;
    }
    for (int i = 0; i < list->count; i++) {
        if (!list->entries[i].enabled) {
            continue;
        }
        if (strcmp(list->entries[i].workshop_id, "1565871491") == 0 ||
            strcmp(list->entries[i].folder, "BuilderItems") == 0) {
            builder = true;
            break;
        }
    }
    return builder;
}

int mods_resolve_conflicts(ModList *list)
{
    int fixes = 0;

    if (mods_has_animation_conflict(list)) {
        for (int i = 0; i < list->count; i++) {
            if (!list->entries[i].enabled) {
                continue;
            }
            if (strcmp(list->entries[i].folder, "DayZ-Expansion-Animations") == 0) {
                list->entries[i].enabled = false;
                log_error(
                    "Disabled @DayZ-Expansion-Animations: cannot run with Survivor Animations "
                    "(pick one animation mod)");
                fixes++;
                break;
            }
        }
    }

    if (mods_has_trader_conflict(list)) {
        for (int i = 0; i < list->count; i++) {
            if (!list->entries[i].enabled) {
                continue;
            }
            if (strcmp(list->entries[i].workshop_id, "2458896948") == 0 ||
                strcmp(list->entries[i].workshop_id, "3193711002") == 0) {
                log_error(
                    "Disabled @%s: cannot run TraderPlus alongside BLR Trader",
                    list->entries[i].folder);
                list->entries[i].enabled = false;
                fixes++;
            }
        }
    }

    if (mods_has_admin_tools_conflict(list)) {
        for (int i = 0; i < list->count; i++) {
            if (!list->entries[i].enabled) {
                continue;
            }
            if (strcmp(list->entries[i].workshop_id, "1564026768") == 0) {
                log_error(
                    "Disabled @%s: use VPPAdminTools only (duplicate admin suite)",
                    list->entries[i].folder);
                list->entries[i].enabled = false;
                fixes++;
                break;
            }
        }
    }

    if (mods_has_builderitems_expansion_conflict(list)) {
        for (int i = 0; i < list->count; i++) {
            if (!list->entries[i].enabled) {
                continue;
            }
            if (strcmp(list->entries[i].workshop_id, "1565871491") == 0 ||
                strcmp(list->entries[i].folder, "BuilderItems") == 0) {
                log_error(
                    "Disabled @%s: already bundled inside DayZ Expansion (duplicate map classes crash landscape load)",
                    list->entries[i].folder);
                list->entries[i].enabled = false;
                fixes++;
                break;
            }
        }
    }

    bool survivor = false;
    for (int i = 0; i < list->count; i++) {
        if (list->entries[i].enabled && strcmp(list->entries[i].folder, "Survivor Animations") == 0) {
            survivor = true;
            break;
        }
    }
    if (survivor) {
        for (int i = 0; i < list->count; i++) {
            if (!list->entries[i].enabled) {
                continue;
            }
            if (strcmp(list->entries[i].folder, "ViewInventoryAnimation") == 0) {
                list->entries[i].enabled = false;
                log_error(
                    "Disabled @ViewInventoryAnimation: conflicts with Survivor Animations");
                fixes++;
                break;
            }
        }
    }

    bool zen_core_ready = false;
    for (int i = 0; i < list->count; i++) {
        if (strcmp(list->entries[i].workshop_id, "3702420204") == 0 &&
            list->entries[i].enabled &&
            list->entries[i].installed) {
            zen_core_ready = true;
            break;
        }
    }
    for (int i = 0; i < list->count; i++) {
        if (strcmp(list->entries[i].workshop_id, "3702420204") != 0) {
            continue;
        }
        if (list->entries[i].enabled && !list->entries[i].installed) {
            list->entries[i].enabled = false;
            log_info(
                "Disabled Zens Core Mod — subscribe in Steam (3702420204) then Link All Missing");
            fixes++;
        }
        break;
    }
    for (int i = 0; i < list->count; i++) {
        if (!list->entries[i].enabled) {
            continue;
        }
        if (strcmp(list->entries[i].workshop_id, "2857994912") != 0) {
            continue;
        }
        if (!zen_core_ready) {
            list->entries[i].enabled = false;
            log_error(
                "Disabled @Zens Notes: subscribe and link Zens Core Mod (Steam 3702420204) first");
            fixes++;
        }
        break;
    }

    return fixes;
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
                if (CopyFileA(full, dst, TRUE)) {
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
        if (!list->entries[i].enabled || !list->entries[i].installed) {
            continue;
        }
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

int mods_download(const ServerConfig *cfg, ModList *list)
{
    log_info("Installing %d workshop mods from Steam library...", list->count);

    for (int i = 0; i < list->count; i++) {
        ModEntry *m = &list->entries[i];
        if (!m->enabled) {
            continue;
        }
        mods_sync_folder_name(m);
        log_info("[%d/%d] @%-24s (%s)", i + 1, list->count, m->folder, m->workshop_id);

        if (steam_workshop_link_mod(cfg, m->workshop_id, m->folder) == 0) {
            m->installed = true;
            continue;
        }

        log_info("  Not in Steam cache — requesting subscribe...");
        steam_workshop_subscribe(m->workshop_id);
        if (m->required) {
            Sleep(10000);
        } else {
            Sleep(2000);
        }

        if (steam_workshop_link_mod(cfg, m->workshop_id, m->folder) == 0) {
            m->installed = true;
            continue;
        }

        if (cfg->steam_username[0] != '\0') {
            log_info("  Trying SteamCMD download...");
            if (steamcmd_download_workshop_item(cfg, m->workshop_id, m->folder) == 0) {
                m->installed = true;
                continue;
            }
        }

        if (m->required) {
            log_error("Required mod failed: @%s (%s)", m->folder, m->workshop_id);
            log_info("Subscribe in Steam/DayZ Launcher, then re-run install");
            return -1;
        }
        log_info("  Skipping optional mod @%s", m->folder);
    }

    mods_copy_keys(cfg, list);

    int installed = 0;
    for (int i = 0; i < list->count; i++) {
        if (list->entries[i].installed) {
            installed++;
        }
    }
    log_info("Mods ready: %d / %d", installed, list->count);
    return installed > 0 ? 0 : -1;
}
