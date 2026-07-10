#include "app_core.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#endif

static char *get_executable_dir(char *buf, size_t size)
{
#ifdef _WIN32
    DWORD len = GetModuleFileNameA(NULL, buf, (DWORD)size);
    if (len == 0 || len >= size) {
        return NULL;
    }
    for (int i = (int)len - 1; i >= 0; i--) {
        if (buf[i] == '\\' || buf[i] == '/') {
            buf[i] = '\0';
            break;
        }
    }
    return buf;
#else
    (void)size;
    return NULL;
#endif
}

static int resolve_config_path(char *out, size_t out_size)
{
    char exe_dir[DAYZ_MAX_PATH];
    if (!get_executable_dir(exe_dir, sizeof(exe_dir))) {
        strncpy(out, "config\\server.conf", out_size - 1);
        out[out_size - 1] = '\0';
        return 0;
    }
    path_join(out, out_size, exe_dir, "config\\server.conf");
    return 0;
}

static void resolve_mod_paths(const char *config_path, char *extra, size_t extra_size, char *disabled, size_t disabled_size)
{
    char dir[DAYZ_MAX_PATH];
    strncpy(dir, config_path, sizeof(dir) - 1);
    dir[sizeof(dir) - 1] = '\0';
    char *slash = strrchr(dir, '\\');
    if (!slash) {
        slash = strrchr(dir, '/');
    }
    if (slash) {
        *slash = '\0';
    }
    path_join(extra, extra_size, dir, "mods_extra.conf");
    path_join(disabled, disabled_size, dir, "mods_disabled.conf");
}

static void resolve_hidden_path(const char *config_path, char *hidden, size_t hidden_size)
{
    char dir[DAYZ_MAX_PATH];
    strncpy(dir, config_path, sizeof(dir) - 1);
    dir[sizeof(dir) - 1] = '\0';
    char *slash = strrchr(dir, '\\');
    if (!slash) {
        slash = strrchr(dir, '/');
    }
    if (slash) {
        *slash = '\0';
    }
    path_join(hidden, hidden_size, dir, "mods_hidden.conf");
}

static int finish_server_setup(const ServerConfig *cfg, ModList *list)
{
    if (mods_download(cfg, list) != 0) {
        return 1;
    }
    mods_apply_config(cfg, list);
    loot_reapply(cfg);
    log_info("Setup complete. Forward UDP ports %d-%d and %d on your router.", cfg->port, cfg->port + 3, cfg->steam_query_port);
    return 0;
}

static int install_server_files(ServerConfig *cfg)
{
    if (server_is_installed(cfg)) {
        log_info("DayZ server already installed at %s", cfg->root);
        return 0;
    }

    if (cfg->steam_username[0] == '\0') {
        log_info("Checking local Steam install...");
        if (steam_local_copy_server(cfg) == 0) {
            return 0;
        }

        log_info("Requesting DayZ Server install in Steam...");
        if (steam_local_request_install() == 0) {
            if (steam_local_wait_for_install(600) == 0 && steam_local_copy_server(cfg) == 0) {
                return 0;
            }
        }

        log_error("Install DayZ Server from Steam: Library -> Tools -> DayZ Server");
        return 1;
    }

    if (steamcmd_install(cfg) != 0) {
        return 1;
    }
    if (steamcmd_update_server(cfg) != 0) {
        return 1;
    }
    if (!server_is_installed(cfg)) {
        log_error("DayZServer_x64.exe was not found after install");
        return 1;
    }
    return 0;
}

int app_get_config_path(char *out, size_t out_size)
{
    resolve_config_path(out, out_size);
    return 0;
}

int app_init_config(const char *root_override)
{
    ServerConfig cfg;
    char config_path[DAYZ_MAX_PATH];
    char default_root[DAYZ_MAX_PATH];
    resolve_config_path(config_path, sizeof(config_path));
    if (root_override) {
        strncpy(default_root, root_override, sizeof(default_root) - 1);
        default_root[sizeof(default_root) - 1] = '\0';
    } else {
        config_default_root(default_root, sizeof(default_root));
    }

    config_apply_defaults(&cfg, default_root);

    char config_dir[DAYZ_MAX_PATH];
    strncpy(config_dir, config_path, sizeof(config_dir) - 1);
    config_dir[sizeof(config_dir) - 1] = '\0';
    char *slash = strrchr(config_dir, '\\');
    if (!slash) {
        slash = strrchr(config_dir, '/');
    }
    if (slash) {
        *slash = '\0';
    }
    ensure_directory(config_dir);

    if (config_save(&cfg, config_path) != 0) {
        log_error("Failed to write %s", config_path);
        return 1;
    }
    log_info("Config ready: %s", config_path);
    return 0;
}

int app_load_config(ServerConfig *cfg, ModList *list, char *config_path, size_t config_path_size)
{
    resolve_config_path(config_path, config_path_size);

    if (config_load(cfg, config_path) != 0) {
        log_info("Creating default config...");
        if (app_init_config(NULL) != 0) {
            return -1;
        }
        if (config_load(cfg, config_path) != 0) {
            log_error("Could not load config");
            return -1;
        }
    }
    return app_load_mods(cfg, list, config_path);
}

int app_load_mods(ServerConfig *cfg, ModList *list, const char *config_path)
{
    char extra[DAYZ_MAX_PATH];
    char disabled[DAYZ_MAX_PATH];
    char hidden[DAYZ_MAX_PATH];
    resolve_mod_paths(config_path, extra, sizeof(extra), disabled, sizeof(disabled));
    resolve_hidden_path(config_path, hidden, sizeof(hidden));

    mods_load_defaults(list);
    mods_load_extra(extra, list);
    mods_load_hidden(hidden, list);
    mods_load_disabled(disabled, list);
    mods_detect_installed(cfg, list);
    int fixes = mods_resolve_conflicts(list);
    if (fixes > 0) {
        mods_save_disabled(disabled, list);
        log_info("Auto-resolved %d mod conflict(s) in mod list", fixes);
    }
    return 0;
}

int app_save_mod_enabled_state(const ModList *list, const char *config_path)
{
    char disabled[DAYZ_MAX_PATH];
    char extra[DAYZ_MAX_PATH];
    resolve_mod_paths(config_path, extra, sizeof(extra), disabled, sizeof(disabled));
    (void)extra;
    return mods_save_disabled(disabled, list);
}

int app_export_mod_preset(const char *preset_path, const char *preset_name)
{
    char config_path[DAYZ_MAX_PATH];
    resolve_config_path(config_path, sizeof(config_path));
    if (!preset_path || !preset_path[0]) {
        return 1;
    }
    return mods_export_preset(config_path, preset_path, preset_name) == 0 ? 0 : 1;
}

int app_import_mod_preset(const char *preset_path)
{
    ServerConfig cfg;
    ModList list;
    char config_path[DAYZ_MAX_PATH];

    if (!preset_path || !preset_path[0]) {
        return 1;
    }

    resolve_config_path(config_path, sizeof(config_path));
    if (mods_import_preset(config_path, preset_path) != 0) {
        return 1;
    }

    if (app_load_config(&cfg, &list, config_path, sizeof(config_path)) != 0) {
        return 1;
    }

    mods_copy_keys(&cfg, &list);
    mods_apply_config(&cfg, &list);
    log_info("Mod list reloaded (%d mods, %d launch-ready)", list.count, mods_count_launch_ready(&list));
    log_info("On a new machine: Install/Update Mods, then Link All Missing");
    return 0;
}

int app_install(void)
{
    ServerConfig cfg;
    ModList list;
    char config_path[DAYZ_MAX_PATH];

    if (app_load_config(&cfg, &list, config_path, sizeof(config_path)) != 0) {
        return 1;
    }

    config_resolve_paths(&cfg);
    ensure_directory(cfg.root);

    if (install_server_files(&cfg) != 0) {
        if (!server_is_installed(&cfg)) {
            return 1;
        }
        log_info("Using existing server files");
    }

    if (steamcmd_install(&cfg) != 0) {
        return 1;
    }

    return finish_server_setup(&cfg, &list);
}

int app_start(void)
{
    ServerConfig cfg;
    ModList list;
    char config_path[DAYZ_MAX_PATH];

    if (app_load_config(&cfg, &list, config_path, sizeof(config_path)) != 0) {
        return 1;
    }

    ensure_directory(cfg.root);
    mods_sync_enabled_folder_names(&list);
    mods_detect_installed(&cfg, &list);

    if (mods_validate_launch(&list) != 0) {
        return 1;
    }

    if (server_prepare(&cfg, &list) != 0) {
        return 1;
    }

    if (cfg.loot_multiplier > 5.0f) {
        log_info("Clamping loot multiplier from x%.1f to x5.0 (values above x5 make first boot take hours)", cfg.loot_multiplier);
        cfg.loot_multiplier = 5.0f;
        config_save(&cfg, config_path);
        loot_reapply(&cfg);
    }

    log_info("Launching with %d linked mod(s)", mods_count_launch_ready(&list));
    return server_start(&cfg, &list) == 0 ? 0 : 1;
}

int app_stop(void)
{
    return server_stop() == 0 ? 0 : 1;
}

int app_apply_mods(void)
{
    ServerConfig cfg;
    ModList list;
    char config_path[DAYZ_MAX_PATH];

    if (app_load_config(&cfg, &list, config_path, sizeof(config_path)) != 0) {
        return 1;
    }
    mods_copy_keys(&cfg, &list);
    mods_apply_config(&cfg, &list);
    log_info("Server config updated with current mod list");
    return 0;
}

int app_sync_workshop_mod(int mod_index)
{
    ServerConfig cfg;
    ModList list;
    char config_path[DAYZ_MAX_PATH];

    if (app_load_config(&cfg, &list, config_path, sizeof(config_path)) != 0) {
        return 1;
    }
    if (mods_sync_one(&cfg, &list, mod_index) != 0) {
        return 1;
    }
    mods_copy_keys(&cfg, &list);
    mods_apply_config(&cfg, &list);
    return 0;
}

int app_add_workshop_mod(const char *workshop_id, const char *folder_override)
{
    ServerConfig cfg;
    ModList list;
    char config_path[DAYZ_MAX_PATH];
    char extra[DAYZ_MAX_PATH];
    char disabled[DAYZ_MAX_PATH];
    char parsed_id[32];

    if (mods_parse_workshop_input(workshop_id, parsed_id, sizeof(parsed_id)) != 0) {
        log_error("Invalid workshop ID or URL — paste the numeric ID or a Steam Workshop link");
        return 1;
    }
    workshop_id = parsed_id;

    if (app_load_config(&cfg, &list, config_path, sizeof(config_path)) != 0) {
        return 1;
    }
    resolve_mod_paths(config_path, extra, sizeof(extra), disabled, sizeof(disabled));

    for (int i = 0; i < list.count; i++) {
        if (strcmp(list.entries[i].workshop_id, workshop_id) == 0) {
            log_info("Mod already in list: %s", workshop_id);
            return mods_sync_one(&cfg, &list, i);
        }
    }

    char folder[128];
    if (folder_override && folder_override[0]) {
        strncpy(folder, folder_override, sizeof(folder) - 1);
    } else {
        if (mods_read_workshop_name(workshop_id, folder, sizeof(folder)) != 0) {
            snprintf(folder, sizeof(folder), "Workshop_%s", workshop_id);
        }
    }

    mods_add_entry(&list, folder, workshop_id, "Custom workshop mod", false);
    list.entries[list.count - 1].custom = true;

    if (mods_save_extra(extra, &list) != 0) {
        log_error("Could not save %s", extra);
        return 1;
    }

    int idx = list.count - 1;
    if (mods_sync_one(&cfg, &list, idx) != 0) {
        log_error("Could not link mod %s — subscribe in Steam first", workshop_id);
        return 1;
    }

    mods_copy_keys(&cfg, &list);
    mods_apply_config(&cfg, &list);
    log_info("Added workshop mod @%s", folder);
    return 0;
}

int app_remove_workshop_mod(int mod_index)
{
    int removed = 0;
    int failed = 0;
    return app_remove_workshop_mods(&mod_index, 1, &removed, &failed);
}

int app_remove_workshop_mods(const int *indices, int count, int *removed_count, int *failed_count)
{
    ServerConfig cfg;
    ModList list;
    char config_path[DAYZ_MAX_PATH];
    char extra[DAYZ_MAX_PATH];
    char disabled[DAYZ_MAX_PATH];
    char hidden[DAYZ_MAX_PATH];

    int ok = 0;
    int fail = 0;

    if (removed_count) {
        *removed_count = 0;
    }
    if (failed_count) {
        *failed_count = 0;
    }
    if (!indices || count <= 0) {
        return 1;
    }

    if (app_load_config(&cfg, &list, config_path, sizeof(config_path)) != 0) {
        return 1;
    }

    resolve_mod_paths(config_path, extra, sizeof(extra), disabled, sizeof(disabled));
    resolve_hidden_path(config_path, hidden, sizeof(hidden));

    int order[DAYZ_MAX_MODS];
    int order_count = 0;
    for (int i = 0; i < count && order_count < DAYZ_MAX_MODS; i++) {
        int idx = indices[i];
        if (idx < 0 || idx >= list.count) {
            fail++;
            continue;
        }
        bool dup = false;
        for (int j = 0; j < order_count; j++) {
            if (order[j] == idx) {
                dup = true;
                break;
            }
        }
        if (!dup) {
            order[order_count++] = idx;
        }
    }

    for (int a = 0; a < order_count; a++) {
        for (int b = a + 1; b < order_count; b++) {
            if (order[b] > order[a]) {
                int tmp = order[a];
                order[a] = order[b];
                order[b] = tmp;
            }
        }
    }

    for (int i = 0; i < order_count; i++) {
        int idx = order[i];
        if (idx < 0 || idx >= list.count) {
            fail++;
            continue;
        }

        ModEntry removed = list.entries[idx];
        if (removed.required) {
            log_error("Cannot remove required mod @%s", removed.folder);
            fail++;
            continue;
        }

        if (mods_unlink_one(&cfg, &removed) != 0) {
            fail++;
            continue;
        }

        if (removed.custom) {
            mods_remove_entry(&list, idx);
        } else {
            if (mods_add_hidden(hidden, removed.workshop_id) != 0) {
                fail++;
                continue;
            }
            mods_remove_entry(&list, idx);
        }

        ok++;
        log_info("Removed mod @%s from server", removed.folder);
    }

    if (ok > 0) {
        if (mods_save_extra(extra, &list) != 0) {
            if (removed_count) {
                *removed_count = ok;
            }
            if (failed_count) {
                *failed_count = fail + 1;
            }
            return 1;
        }
        if (mods_save_disabled(disabled, &list) != 0) {
            if (removed_count) {
                *removed_count = ok;
            }
            if (failed_count) {
                *failed_count = fail + 1;
            }
            return 1;
        }
        mods_apply_config(&cfg, &list);
    }

    if (removed_count) {
        *removed_count = ok;
    }
    if (failed_count) {
        *failed_count = fail;
    }
    return ok > 0 ? 0 : 1;
}

int app_set_mod_enabled(int mod_index, bool enabled)
{
    ServerConfig cfg;
    ModList list;
    char config_path[DAYZ_MAX_PATH];
    char extra[DAYZ_MAX_PATH];
    char disabled[DAYZ_MAX_PATH];

    if (app_load_config(&cfg, &list, config_path, sizeof(config_path)) != 0) {
        return 1;
    }
    if (mod_index < 0 || mod_index >= list.count) {
        return 1;
    }

    ModEntry *m = &list.entries[mod_index];
    if (m->required && !enabled) {
        log_error("@%s is required and cannot be disabled", m->folder);
        return 1;
    }

    m->enabled = enabled;
    resolve_mod_paths(config_path, extra, sizeof(extra), disabled, sizeof(disabled));
    if (mods_save_disabled(disabled, &list) != 0) {
        return 1;
    }
    mods_apply_config(&cfg, &list);
    return 0;
}

int app_get_status(AppStatus *status)
{
    ServerConfig cfg;
    ModList list;
    char config_path[DAYZ_MAX_PATH];

    memset(status, 0, sizeof(*status));
    if (app_load_config(&cfg, &list, config_path, sizeof(config_path)) != 0) {
        return 1;
    }

    resolve_mod_paths(config_path, status->mods_extra_path, sizeof(status->mods_extra_path),
                      status->mods_disabled_path, sizeof(status->mods_disabled_path));
    strncpy(status->config_path, config_path, sizeof(status->config_path) - 1);

    status->installed = server_is_installed(&cfg);
    status->running = server_is_running();
    status->steam_local = steam_local_is_available();
    strncpy(status->hostname, cfg.hostname, sizeof(status->hostname) - 1);
    status->port = cfg.port;
    status->query_port = cfg.steam_query_port;
    status->max_players = cfg.max_players;
    status->loot_multiplier = cfg.loot_multiplier;
    strncpy(status->root, cfg.root, sizeof(status->root) - 1);

    net_get_local_ip(status->local_ip, sizeof(status->local_ip));
    if (net_get_public_ip(status->public_ip, sizeof(status->public_ip)) != 0) {
        strncpy(status->public_ip, "—", sizeof(status->public_ip) - 1);
    }

    snprintf(status->connect_local, sizeof(status->connect_local), "127.0.0.1:%d", cfg.port);
    snprintf(status->connect_lan, sizeof(status->connect_lan), "%s:%d", status->local_ip, cfg.port);
  if (strcmp(status->public_ip, "—") != 0) {
        snprintf(status->connect_public, sizeof(status->connect_public), "%s:%d", status->public_ip, cfg.port);
    } else {
        strncpy(status->connect_public, "—", sizeof(status->connect_public) - 1);
    }

    status->mods_total = list.count;
    status->mods_linked = mods_detect_installed(&cfg, &list);
    status->mods_launch_ready = mods_count_launch_ready(&list);
    for (int i = 0; i < list.count; i++) {
        if (list.entries[i].enabled) {
            status->mods_enabled++;
            if (!list.entries[i].installed) {
                status->mods_missing_enabled++;
            }
        }
    }

    status->players_online = 0;
    status->mission_ready = false;
    status->save_load_stuck = false;
    status->loading_slow = false;
    status->fresh_world_loading = false;
    strncpy(status->boot_phase, "offline", sizeof(status->boot_phase) - 1);
    status->boot_phase[sizeof(status->boot_phase) - 1] = '\0';
    status->boot_elapsed_min = 0;
    if (status->running) {
        status->save_load_stuck = server_save_load_stuck(&cfg);
        status->mission_ready = !status->save_load_stuck && server_mission_ready(&cfg);
        status->loading_slow = !status->mission_ready && !status->save_load_stuck && server_loading_slow(&cfg);
        status->fresh_world_loading =
            !status->mission_ready && !status->save_load_stuck && server_fresh_world_loading(&cfg);
        server_get_boot_phase(&cfg, status->boot_phase, sizeof(status->boot_phase));
        status->boot_elapsed_min = server_boot_elapsed_minutes(&cfg);
        int online = 0;
        int max_q = 0;
        if (server_query_players(cfg.port, cfg.steam_query_port, &online, &max_q) == 0) {
            status->players_online = online;
            if (max_q > 0) {
                status->max_players = max_q;
            }
        }
    }

    return 0;
}

int app_apply_settings(const ServerConfig *cfg_in)
{
    ServerConfig cfg;
    ModList list;
    char config_path[DAYZ_MAX_PATH];

    if (!cfg_in) {
        return 1;
    }

    resolve_config_path(config_path, sizeof(config_path));
    cfg = *cfg_in;
    config_resolve_paths(&cfg);

    if (config_save(&cfg, config_path) != 0) {
        log_error("Failed to save config");
        return 1;
    }

    app_load_mods(&cfg, &list, config_path);
    mods_apply_config(&cfg, &list);
    if (loot_reapply(&cfg) != 0) {
        log_info("Loot settings saved; run Install/Update if types.xml is missing");
    }

    log_info("Server settings saved and applied to serverDZ.cfg");
    if (server_is_running()) {
        log_info("Restart the server for all changes to take effect");
    }
    return 0;
}

int app_reset_world_storage(void)
{
    ServerConfig cfg;
    ModList list;
    char config_path[DAYZ_MAX_PATH];

    if (app_load_config(&cfg, &list, config_path, sizeof(config_path)) != 0) {
        return 1;
    }

    return server_reset_mission_storage(&cfg) == 0 ? 0 : 1;
}

int app_reapply_loot(void)
{
    ServerConfig cfg;
    ModList list;
    char config_path[DAYZ_MAX_PATH];

    if (app_load_config(&cfg, &list, config_path, sizeof(config_path)) != 0) {
        return 1;
    }
    if (loot_reapply(&cfg) != 0) {
        return 1;
    }
    log_info("Loot multiplier x%.1f applied to types.xml", cfg.loot_multiplier);
    return 0;
}

int app_fix_high_loot_boot(void)
{
    ServerConfig cfg;
    ModList list;
    char config_path[DAYZ_MAX_PATH];

    server_stop();

    if (app_load_config(&cfg, &list, config_path, sizeof(config_path)) != 0) {
        return 1;
    }

    if (cfg.loot_multiplier > 5.0f) {
        log_info("Reducing loot_multiplier from x%.1f to x5.0 for faster first boot", cfg.loot_multiplier);
        cfg.loot_multiplier = 5.0f;
        if (config_save(&cfg, config_path) != 0) {
            log_error("Failed to save config");
            return 1;
        }
    }

    if (loot_reapply(&cfg) != 0) {
        log_error("Failed to re-apply loot settings to types.xml");
        return 1;
    }

    if (server_reset_mission_storage(&cfg) != 0) {
        log_error("Failed to reset world storage");
        return 1;
    }

    log_info("High-loot fix complete — click Start Server once and wait ~10-20 min for JOINABLE");
    return 0;
}

int app_repair_and_start(void)
{
    ServerConfig cfg;
    ModList list;
    char config_path[DAYZ_MAX_PATH];

    log_info("Repairing corrupted world storage and starting server...");
    server_stop();

    if (app_load_config(&cfg, &list, config_path, sizeof(config_path)) != 0) {
        return 1;
    }

    if (cfg.loot_multiplier > 5.0f) {
        cfg.loot_multiplier = 5.0f;
        config_save(&cfg, config_path);
    }

    if (loot_reapply(&cfg) != 0) {
        log_error("Failed to re-apply loot settings");
        return 1;
    }

    if (server_reset_mission_storage(&cfg) != 0) {
        log_error("Failed to reset world storage");
        return 1;
    }

    log_info("Starting server — first boot after repair can take 60-90 minutes. Do not force-stop.");
    return app_start();
}
