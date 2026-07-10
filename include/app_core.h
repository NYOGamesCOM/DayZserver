#ifndef APP_CORE_H
#define APP_CORE_H

#include "dayz_server.h"

typedef struct {
    bool installed;
    bool running;
    bool mission_ready;
    bool save_load_stuck;
    bool loading_slow;
    bool fresh_world_loading;
    char boot_phase[64];
    int boot_elapsed_min;
    bool steam_local;
    char hostname[128];
    char local_ip[64];
    char public_ip[64];
    char connect_local[96];
    char connect_lan[96];
    char connect_public[96];
    int port;
    int query_port;
    int max_players;
    int players_online;
    int mods_total;
    int mods_linked;
    int mods_enabled;
    int mods_launch_ready;
    int mods_missing_enabled;
    float loot_multiplier;
    char root[DAYZ_MAX_PATH];
    char config_path[DAYZ_MAX_PATH];
    char mods_extra_path[DAYZ_MAX_PATH];
    char mods_disabled_path[DAYZ_MAX_PATH];
} AppStatus;

int app_init_config(const char *root_override);
int app_get_config_path(char *out, size_t out_size);
int app_load_config(ServerConfig *cfg, ModList *list, char *config_path, size_t config_path_size);
int app_load_mods(ServerConfig *cfg, ModList *list, const char *config_path);
int app_install(void);
int app_start(void);
int app_stop(void);
int app_get_status(AppStatus *status);
int app_apply_mods(void);
int app_add_workshop_mod(const char *workshop_id, const char *folder_override);
int app_remove_workshop_mod(int mod_index);
int app_remove_workshop_mods(const int *indices, int count, int *removed_count, int *failed_count);
int app_sync_workshop_mod(int mod_index);
int app_set_mod_enabled(int mod_index, bool enabled);
int app_save_mod_enabled_state(const ModList *list, const char *config_path);
int app_export_mod_preset(const char *preset_path, const char *preset_name);
int app_import_mod_preset(const char *preset_path);
int app_apply_settings(const ServerConfig *cfg);
int app_reapply_loot(void);
int app_reset_world_storage(void);
int app_fix_high_loot_boot(void);
int app_repair_and_start(void);

#endif
