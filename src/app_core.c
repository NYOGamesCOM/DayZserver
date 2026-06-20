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

static int finish_server_setup(const ServerConfig *cfg, ModList *list)
{
    if (mods_download(cfg, list) != 0) {
        return 1;
    }
    server_write_cfg(cfg, list);
    server_write_start_script(cfg, list);
    loot_apply_multiplier(cfg, cfg->loot_multiplier);
    loot_patch_globals(cfg, cfg->loot_multiplier);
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

int app_init_config(const char *root_override)
{
    ServerConfig cfg;
    char config_path[DAYZ_MAX_PATH];
    resolve_config_path(config_path, sizeof(config_path));

    char default_root[DAYZ_MAX_PATH];
    if (root_override) {
        strncpy(default_root, root_override, sizeof(default_root) - 1);
    } else {
        strncpy(default_root, "C:\\workplace\\dayz\\server", sizeof(default_root) - 1);
    }
    default_root[sizeof(default_root) - 1] = '\0';

    config_apply_defaults(&cfg, default_root);
    ensure_directory("config");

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
    mods_load_defaults(list);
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
    mods_detect_installed(&cfg, &list);
    if (server_prepare(&cfg, &list) != 0) {
        return 1;
    }
    return server_start(&cfg, &list) == 0 ? 0 : 1;
}

int app_stop(void)
{
    return server_stop() == 0 ? 0 : 1;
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

    status->installed = server_is_installed(&cfg);
    status->running = server_is_running();
    status->steam_local = steam_local_is_available();
    strncpy(status->hostname, cfg.hostname, sizeof(status->hostname) - 1);
    status->port = cfg.port;
    status->max_players = cfg.max_players;
    status->loot_multiplier = cfg.loot_multiplier;
    strncpy(status->root, cfg.root, sizeof(status->root) - 1);
    return 0;
}
