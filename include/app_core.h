#ifndef APP_CORE_H
#define APP_CORE_H

#include "dayz_server.h"

typedef struct {
    bool installed;
    bool running;
    bool steam_local;
    char hostname[128];
    int port;
    int max_players;
    float loot_multiplier;
    char root[DAYZ_MAX_PATH];
} AppStatus;

int app_init_config(const char *root_override);
int app_load_config(ServerConfig *cfg, ModList *list, char *config_path, size_t config_path_size);
int app_install(void);
int app_start(void);
int app_stop(void);
int app_get_status(AppStatus *status);

#endif
