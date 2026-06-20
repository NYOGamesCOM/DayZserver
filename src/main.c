#include "dayz_server.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

extern int run_command(const char *cmd);

static void print_usage(const char *prog)
{
    printf("DayZ Server Manager (C) — modded server with extra loot\n\n");
    printf("Usage:\n");
    printf("  %s init [root_path]          Create default config\n", prog);
    printf("  %s install                     Install SteamCMD + DayZ server + mods\n", prog);
    printf("  %s update                      Update server and mods\n", prog);
    printf("  %s mods                        List configured mods\n", prog);
    printf("  %s loot [multiplier]           Boost loot spawns (default from config)\n", prog);
    printf("  %s config                      Regenerate serverDZ.cfg and start script\n", prog);
    printf("  %s start                       Launch the server\n", prog);
    printf("  %s stop                        Stop the server\n", prog);
    printf("  %s status                      Show server status\n", prog);
    printf("\nDefault install root: C:\\workplace\\dayz\\server\n");
    printf("Edit config\\server.conf before install if you need Steam credentials.\n");
}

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
    ssize_t len = readlink("/proc/self/exe", buf, size - 1);
    if (len <= 0) {
        return NULL;
    }
    buf[len] = '\0';
    char *slash = strrchr(buf, '/');
    if (slash) {
        *slash = '\0';
    }
    return buf;
#endif
}

static int resolve_config_path(char *out, size_t out_size)
{
    char exe_dir[DAYZ_MAX_PATH];
    if (!get_executable_dir(exe_dir, sizeof(exe_dir))) {
        strncpy(out, "config\\server.conf", out_size - 1);
        return 0;
    }
    path_join(out, out_size, exe_dir, "config\\server.conf");
    return 0;
}

static int cmd_init(const char *root_override)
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

    config_apply_defaults(&cfg, default_root);
    ensure_directory("config");

    if (config_save(&cfg, config_path) != 0) {
        log_error("Failed to write %s", config_path);
        return 1;
    }

    log_info("Created %s", config_path);
    log_info("Server root: %s", cfg.root);
    log_info("Next: edit server.conf (Steam login optional), then run: dayz_server install");
    return 0;
}

static int load_runtime(ServerConfig *cfg, ModList *list, char *config_path, size_t config_path_size)
{
    resolve_config_path(config_path, config_path_size);

    if (config_load(cfg, config_path) != 0) {
        log_error("Config not found. Run: dayz_server init");
        return -1;
    }
    mods_load_defaults(list);
    return 0;
}

static int cmd_install(void)
{
    ServerConfig cfg;
    ModList list;
    char config_path[DAYZ_MAX_PATH];
    if (load_runtime(&cfg, &list, config_path, sizeof(config_path)) != 0) {
        return 1;
    }

    ensure_directory(cfg.root);

    if (steamcmd_install(&cfg) != 0) {
        return 1;
    }
    if (steamcmd_update_server(&cfg) != 0) {
        log_error("Server update failed — check Steam credentials in config\\server.conf");
        return 1;
    }
    if (mods_download(&cfg, &list) != 0) {
        return 1;
    }
    server_write_cfg(&cfg, &list);
    server_write_start_script(&cfg, &list);
    loot_apply_multiplier(&cfg, cfg.loot_multiplier);
    loot_patch_globals(&cfg, cfg.loot_multiplier);

    log_info("Install complete. Forward UDP ports %d-%d and %d on your router.", cfg.port, cfg.port + 3, cfg.steam_query_port);
    log_info("Run: dayz_server start");
    return 0;
}

static int cmd_update(void)
{
    ServerConfig cfg;
    ModList list;
    char config_path[DAYZ_MAX_PATH];
    if (load_runtime(&cfg, &list, config_path, sizeof(config_path)) != 0) {
        return 1;
    }

    steamcmd_update_server(&cfg);
    mods_download(&cfg, &list);
    server_write_cfg(&cfg, &list);
    server_write_start_script(&cfg, &list);
    log_info("Update complete");
    return 0;
}

static int cmd_mods(void)
{
    ModList list;
    mods_load_defaults(&list);
    printf("Configured mods (%d) — load order matters:\n\n", list.count);
    for (int i = 0; i < list.count; i++) {
        ModEntry *m = &list.entries[i];
        printf("  %2d. @%-24s  ID: %-12s  %s%s\n",
               i + 1,
               m->folder,
               m->workshop_id,
               m->description,
               m->required ? " [REQUIRED]" : "");
    }
    return 0;
}

static int cmd_loot(float multiplier_override)
{
    ServerConfig cfg;
    ModList list;
    char config_path[DAYZ_MAX_PATH];
    if (load_runtime(&cfg, &list, config_path, sizeof(config_path)) != 0) {
        return 1;
    }

    float mult = multiplier_override > 0.0f ? multiplier_override : cfg.loot_multiplier;
    if (loot_apply_multiplier(&cfg, mult) != 0) {
        return 1;
    }
    loot_patch_globals(&cfg, mult);
    return 0;
}

static int cmd_config(void)
{
    ServerConfig cfg;
    ModList list;
    char config_path[DAYZ_MAX_PATH];
    if (load_runtime(&cfg, &list, config_path, sizeof(config_path)) != 0) {
        return 1;
    }
    server_write_cfg(&cfg, &list);
    server_write_start_script(&cfg, &list);
    return 0;
}

static int cmd_status(const ServerConfig *cfg)
{
    printf("Server root:  %s\n", cfg->root);
    printf("Hostname:     %s\n", cfg->hostname);
    printf("Port:         %d\n", cfg->port);
    printf("Max players:  %d\n", cfg->max_players);
    printf("Loot mult:    %.1fx\n", cfg->loot_multiplier);
    printf("Running:      %s\n", server_is_running() ? "YES" : "NO");
    return 0;
}

int main(int argc, char *argv[])
{
    if (argc < 2) {
        print_usage(argv[0]);
        return 1;
    }

    const char *cmd = argv[1];

    if (strcmp(cmd, "init") == 0) {
        return cmd_init(argc > 2 ? argv[2] : NULL);
    }
    if (strcmp(cmd, "install") == 0) {
        return cmd_install();
    }
    if (strcmp(cmd, "update") == 0) {
        return cmd_update();
    }
    if (strcmp(cmd, "mods") == 0) {
        return cmd_mods();
    }
    if (strcmp(cmd, "loot") == 0) {
        float mult = 0.0f;
        if (argc > 2) {
            mult = (float)atof(argv[2]);
        }
        return cmd_loot(mult);
    }
    if (strcmp(cmd, "config") == 0) {
        return cmd_config();
    }
    if (strcmp(cmd, "start") == 0) {
        ServerConfig cfg;
        ModList list;
        char config_path[DAYZ_MAX_PATH];
        if (load_runtime(&cfg, &list, config_path, sizeof(config_path)) != 0) {
            return 1;
        }
        return server_start(&cfg) == 0 ? 0 : 1;
    }
    if (strcmp(cmd, "stop") == 0) {
        return server_stop() == 0 ? 0 : 1;
    }
    if (strcmp(cmd, "status") == 0) {
        ServerConfig cfg;
        ModList list;
        char config_path[DAYZ_MAX_PATH];
        if (load_runtime(&cfg, &list, config_path, sizeof(config_path)) != 0) {
            return 1;
        }
        return cmd_status(&cfg);
    }

    print_usage(argv[0]);
    return 1;
}
