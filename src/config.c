#include "dayz_server.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
    cfg->steamcmd_root[0] = '\0';
    config_resolve_paths(cfg);
    strncpy(cfg->hostname, "MarkSoft DayZ Modded Server", sizeof(cfg->hostname) - 1);
    cfg->password[0] = '\0';
    strncpy(cfg->admin_password, "changeme", sizeof(cfg->admin_password) - 1);
    cfg->max_players = 60;
    cfg->port = 2302;
    cfg->steam_query_port = 27016;
    cfg->loot_multiplier = 2.5f;
    cfg->steam_username[0] = '\0';
    cfg->steam_password[0] = '\0';
}

int config_load(ServerConfig *cfg, const char *path)
{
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
        } else if (strcmp(key, "steam_username") == 0) {
            strncpy(cfg->steam_username, value, sizeof(cfg->steam_username) - 1);
        } else if (strcmp(key, "steam_password") == 0) {
            strncpy(cfg->steam_password, value, sizeof(cfg->steam_password) - 1);
        }
    }

    fclose(fp);
    config_resolve_paths(cfg);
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
    fprintf(fp, "steam_username=%s\n", cfg->steam_username);
    fprintf(fp, "steam_password=%s\n", cfg->steam_password);

    fclose(fp);
    return 0;
}
