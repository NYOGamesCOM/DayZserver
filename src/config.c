#include "dayz_server.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#endif

static void trim(char *s)
{
    char *start = s;
    while (*start && isspace((unsigned char)*start)) {
        start++;
    }
    if (start != s) {
        memmove(s, start, strlen(start) + 1);
    }
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) {
        s[--len] = '\0';
    }
}

static int parse_key_value(const char *line, char *key, size_t key_size, char *value, size_t value_size)
{
    const char *eq = strchr(line, '=');
    if (!eq) {
        return -1;
    }
    size_t key_len = (size_t)(eq - line);
    if (key_len >= key_size) {
        return -1;
    }
    memcpy(key, line, key_len);
    key[key_len] = '\0';
    trim(key);

    strncpy(value, eq + 1, value_size - 1);
    value[value_size - 1] = '\0';
    trim(value);
    return 0;
}

static int parse_bool(const char *value)
{
    return (strcmp(value, "1") == 0 || strcmp(value, "true") == 0 || strcmp(value, "yes") == 0) ? 1 : 0;
}

void config_resolve_paths(ServerConfig *cfg)
{
    path_normalize(cfg->root);

    if (cfg->steamcmd_root[0] == '\0') {
        char parent[DAYZ_MAX_PATH];
        strncpy(parent, cfg->root, sizeof(parent) - 1);
        parent[sizeof(parent) - 1] = '\0';

        char *slash = strrchr(parent, '\\');
        if (!slash) {
            slash = strrchr(parent, '/');
        }
        if (slash) {
            *slash = '\0';
        }
        path_join(cfg->steamcmd_root, sizeof(cfg->steamcmd_root), parent, "steamcmd");
    } else {
        path_normalize(cfg->steamcmd_root);
    }
}

void config_apply_defaults(ServerConfig *cfg, const char *root)
{
    strncpy(cfg->root, root, sizeof(cfg->root) - 1);
    cfg->root[sizeof(cfg->root) - 1] = '\0';
    cfg->steamcmd_root[0] = '\0';
    config_resolve_paths(cfg);
    strncpy(cfg->hostname, "MarkSoft DayZ Modded Server", sizeof(cfg->hostname) - 1);
    cfg->password[0] = '\0';
    strncpy(cfg->admin_password, "changeme", sizeof(cfg->admin_password) - 1);
    cfg->max_players = 60;
    cfg->port = 2302;
    cfg->steam_query_port = 0;
    cfg->loot_multiplier = 5.0f;
    cfg->cleanup_lifetime_default = 30;
    cfg->cleanup_lifetime_limit = 3600;
    cfg->cleanup_lifetime_dead_player = 7200;
    strncpy(cfg->mission_template, "dayzOffline.chernarusplus", sizeof(cfg->mission_template) - 1);
    strncpy(cfg->server_time, "SystemTime", sizeof(cfg->server_time) - 1);
    cfg->time_acceleration = 6.0f;
    cfg->night_time_acceleration = 4.0f;
    cfg->time_persistent = 0;
    cfg->cpu_count = 4;
    cfg->verify_signatures = 2;
    cfg->force_same_build = 1;
    cfg->disable_3rd_person = 1;
    cfg->disable_crosshair = 0;
    cfg->disable_von = 0;
    cfg->disable_personal_light = 0;
    cfg->von_codec_quality = 20;
    cfg->lighting_config = 0;
    cfg->storage_autofix = 1;
    cfg->show_server_console = 1;
    cfg->motd_interval = 1;
    strncpy(cfg->motd_line1, "Welcome to MarkSoft DayZ Modded Server", sizeof(cfg->motd_line1) - 1);
    strncpy(cfg->motd_line2, "Subscribe to all workshop mods to join", sizeof(cfg->motd_line2) - 1);
    strncpy(cfg->motd_line3, "Extra loot enabled across Chernarus", sizeof(cfg->motd_line3) - 1);
    cfg->steam_username[0] = '\0';
    cfg->steam_password[0] = '\0';
    cfg->vpp_disable_password = 0;
}

void config_default_root(char *out, size_t out_size)
{
    if (!out || out_size == 0) {
        return;
    }
#ifdef _WIN32
    char exe[DAYZ_MAX_PATH];
    DWORD n = GetModuleFileNameA(NULL, exe, (DWORD)sizeof(exe));
    if (n > 0 && n < sizeof(exe)) {
        for (int i = (int)n - 1; i >= 0; i--) {
            if (exe[i] == '\\' || exe[i] == '/') {
                exe[i] = '\0';
                break;
            }
        }
        path_join(out, out_size, exe, "server");
        return;
    }
#endif
    strncpy(out, "server", out_size - 1);
    out[out_size - 1] = '\0';
}

int config_load(ServerConfig *cfg, const char *path)
{
    char root[DAYZ_MAX_PATH];
    config_default_root(root, sizeof(root));
    memset(cfg, 0, sizeof(*cfg));
    config_apply_defaults(cfg, root);

    FILE *fp = fopen(path, "r");
    if (!fp) {
        return -1;
    }

    char line[DAYZ_MAX_LINE];
    char key[128];
    char value[DAYZ_MAX_PATH];

    while (fgets(line, sizeof(line), fp)) {
        trim(line);
        if (line[0] == '\0' || line[0] == '#') {
            continue;
        }
        if (parse_key_value(line, key, sizeof(key), value, sizeof(value)) != 0) {
            continue;
        }

        if (strcmp(key, "root") == 0) {
            strncpy(cfg->root, value, sizeof(cfg->root) - 1);
        } else if (strcmp(key, "steamcmd_root") == 0) {
            strncpy(cfg->steamcmd_root, value, sizeof(cfg->steamcmd_root) - 1);
        } else if (strcmp(key, "hostname") == 0) {
            strncpy(cfg->hostname, value, sizeof(cfg->hostname) - 1);
        } else if (strcmp(key, "password") == 0) {
            strncpy(cfg->password, value, sizeof(cfg->password) - 1);
        } else if (strcmp(key, "admin_password") == 0) {
            strncpy(cfg->admin_password, value, sizeof(cfg->admin_password) - 1);
        } else if (strcmp(key, "max_players") == 0) {
            cfg->max_players = atoi(value);
        } else if (strcmp(key, "port") == 0) {
            cfg->port = atoi(value);
        } else if (strcmp(key, "steam_query_port") == 0) {
            cfg->steam_query_port = atoi(value);
        } else if (strcmp(key, "loot_multiplier") == 0) {
            cfg->loot_multiplier = (float)atof(value);
        } else if (strcmp(key, "cleanup_lifetime_default") == 0) {
            cfg->cleanup_lifetime_default = atoi(value);
        } else if (strcmp(key, "cleanup_lifetime_limit") == 0) {
            cfg->cleanup_lifetime_limit = atoi(value);
        } else if (strcmp(key, "cleanup_lifetime_dead_player") == 0) {
            cfg->cleanup_lifetime_dead_player = atoi(value);
        } else if (strcmp(key, "mission_template") == 0) {
            strncpy(cfg->mission_template, value, sizeof(cfg->mission_template) - 1);
        } else if (strcmp(key, "server_time") == 0) {
            strncpy(cfg->server_time, value, sizeof(cfg->server_time) - 1);
        } else if (strcmp(key, "time_acceleration") == 0) {
            cfg->time_acceleration = (float)atof(value);
        } else if (strcmp(key, "night_time_acceleration") == 0) {
            cfg->night_time_acceleration = (float)atof(value);
        } else if (strcmp(key, "time_persistent") == 0) {
            cfg->time_persistent = parse_bool(value);
        } else if (strcmp(key, "cpu_count") == 0) {
            cfg->cpu_count = atoi(value);
        } else if (strcmp(key, "verify_signatures") == 0) {
            cfg->verify_signatures = atoi(value);
        } else if (strcmp(key, "force_same_build") == 0) {
            cfg->force_same_build = parse_bool(value);
        } else if (strcmp(key, "disable_3rd_person") == 0) {
            cfg->disable_3rd_person = parse_bool(value);
        } else if (strcmp(key, "disable_crosshair") == 0) {
            cfg->disable_crosshair = parse_bool(value);
        } else if (strcmp(key, "disable_von") == 0) {
            cfg->disable_von = parse_bool(value);
        } else if (strcmp(key, "disable_personal_light") == 0) {
            cfg->disable_personal_light = parse_bool(value);
        } else if (strcmp(key, "von_codec_quality") == 0) {
            cfg->von_codec_quality = atoi(value);
        } else if (strcmp(key, "lighting_config") == 0) {
            cfg->lighting_config = atoi(value);
        } else if (strcmp(key, "storage_autofix") == 0) {
            cfg->storage_autofix = parse_bool(value);
        } else if (strcmp(key, "show_server_console") == 0) {
            cfg->show_server_console = parse_bool(value);
        } else if (strcmp(key, "motd_interval") == 0) {
            cfg->motd_interval = atoi(value);
        } else if (strcmp(key, "motd_line1") == 0) {
            strncpy(cfg->motd_line1, value, sizeof(cfg->motd_line1) - 1);
        } else if (strcmp(key, "motd_line2") == 0) {
            strncpy(cfg->motd_line2, value, sizeof(cfg->motd_line2) - 1);
        } else if (strcmp(key, "motd_line3") == 0) {
            strncpy(cfg->motd_line3, value, sizeof(cfg->motd_line3) - 1);
        } else if (strcmp(key, "steam_username") == 0) {
            strncpy(cfg->steam_username, value, sizeof(cfg->steam_username) - 1);
        } else if (strcmp(key, "steam_password") == 0) {
            strncpy(cfg->steam_password, value, sizeof(cfg->steam_password) - 1);
        } else if (strcmp(key, "vpp_disable_password") == 0) {
            cfg->vpp_disable_password = parse_bool(value);
        }
    }

    fclose(fp);
    config_resolve_paths(cfg);

    if (cfg->max_players < 1) {
        cfg->max_players = 1;
    }
    if (cfg->max_players > 100) {
        cfg->max_players = 100;
    }
    if (cfg->port < 1) {
        cfg->port = 2302;
    }
    if (cfg->steam_query_port < 1) {
        cfg->steam_query_port = cfg->port + 3;
    }
    if (cfg->loot_multiplier < 0.1f) {
        cfg->loot_multiplier = 0.1f;
    }
    if (cfg->loot_multiplier > 10.0f) {
        cfg->loot_multiplier = 10.0f;
    }
    if (cfg->cpu_count < 1) {
        cfg->cpu_count = 1;
    }
    if (cfg->cpu_count > 32) {
        cfg->cpu_count = 32;
    }
    if (cfg->verify_signatures < 0) {
        cfg->verify_signatures = 0;
    }
    if (cfg->verify_signatures > 2) {
        cfg->verify_signatures = 2;
    }
    if (cfg->time_acceleration < 0.1f) {
        cfg->time_acceleration = 0.1f;
    }
    if (cfg->night_time_acceleration < 0.1f) {
        cfg->night_time_acceleration = 0.1f;
    }

    return 0;
}

int config_save(const ServerConfig *cfg, const char *path)
{
    FILE *fp = fopen(path, "w");
    if (!fp) {
        return -1;
    }

    fprintf(fp, "# DayZ Server Manager configuration\n");
    fprintf(fp, "root=%s\n", cfg->root);
    fprintf(fp, "steamcmd_root=%s\n", cfg->steamcmd_root);
    fprintf(fp, "hostname=%s\n", cfg->hostname);
    fprintf(fp, "password=%s\n", cfg->password);
    fprintf(fp, "admin_password=%s\n", cfg->admin_password);
    fprintf(fp, "max_players=%d\n", cfg->max_players);
    fprintf(fp, "port=%d\n", cfg->port);
    fprintf(fp, "steam_query_port=%d\n", cfg->steam_query_port);
    fprintf(fp, "loot_multiplier=%.2f\n", cfg->loot_multiplier);
    fprintf(fp, "cleanup_lifetime_default=%d\n", cfg->cleanup_lifetime_default);
    fprintf(fp, "cleanup_lifetime_limit=%d\n", cfg->cleanup_lifetime_limit);
    fprintf(fp, "cleanup_lifetime_dead_player=%d\n", cfg->cleanup_lifetime_dead_player);
    fprintf(fp, "mission_template=%s\n", cfg->mission_template);
    fprintf(fp, "server_time=%s\n", cfg->server_time);
    fprintf(fp, "time_acceleration=%.1f\n", cfg->time_acceleration);
    fprintf(fp, "night_time_acceleration=%.1f\n", cfg->night_time_acceleration);
    fprintf(fp, "time_persistent=%d\n", cfg->time_persistent);
    fprintf(fp, "cpu_count=%d\n", cfg->cpu_count);
    fprintf(fp, "verify_signatures=%d\n", cfg->verify_signatures);
    fprintf(fp, "force_same_build=%d\n", cfg->force_same_build);
    fprintf(fp, "disable_3rd_person=%d\n", cfg->disable_3rd_person);
    fprintf(fp, "disable_crosshair=%d\n", cfg->disable_crosshair);
    fprintf(fp, "disable_von=%d\n", cfg->disable_von);
    fprintf(fp, "disable_personal_light=%d\n", cfg->disable_personal_light);
    fprintf(fp, "von_codec_quality=%d\n", cfg->von_codec_quality);
    fprintf(fp, "lighting_config=%d\n", cfg->lighting_config);
    fprintf(fp, "storage_autofix=%d\n", cfg->storage_autofix);
    fprintf(fp, "show_server_console=%d\n", cfg->show_server_console);
    fprintf(fp, "motd_interval=%d\n", cfg->motd_interval);
    fprintf(fp, "motd_line1=%s\n", cfg->motd_line1);
    fprintf(fp, "motd_line2=%s\n", cfg->motd_line2);
    fprintf(fp, "motd_line3=%s\n", cfg->motd_line3);
    fprintf(fp, "steam_username=%s\n", cfg->steam_username);
    fprintf(fp, "steam_password=%s\n", cfg->steam_password);
    fprintf(fp, "vpp_disable_password=%d\n", cfg->vpp_disable_password);

    fclose(fp);
    return 0;
}
