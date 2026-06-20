#ifndef DAYZ_SERVER_H
#define DAYZ_SERVER_H

#include <stdbool.h>
#include <stddef.h>

#define DAYZ_MAX_PATH 512
#define DAYZ_MAX_LINE 2048
#define DAYZ_MAX_MODS 64
#define DAYZ_APP_ID 223350
#define DAYZ_WORKSHOP_APP 221100

typedef struct {
    char root[DAYZ_MAX_PATH];
    char steamcmd_root[DAYZ_MAX_PATH];
    char hostname[128];
    char password[64];
    char admin_password[64];
    int max_players;
    int port;
    int steam_query_port;
    float loot_multiplier;
    char steam_username[128];
    char steam_password[128];
} ServerConfig;

typedef struct {
    char folder[128];
    char workshop_id[32];
    char description[256];
    bool required;
    bool installed;
} ModEntry;

typedef struct {
    ModEntry entries[DAYZ_MAX_MODS];
    int count;
} ModList;

int config_load(ServerConfig *cfg, const char *path);
int config_save(const ServerConfig *cfg, const char *path);
void config_apply_defaults(ServerConfig *cfg, const char *root);
void config_resolve_paths(ServerConfig *cfg);

int mods_load_defaults(ModList *list);
int mods_detect_installed(const ServerConfig *cfg, ModList *list);
int mods_download(const ServerConfig *cfg, ModList *list);
int mods_copy_keys(const ServerConfig *cfg, const ModList *list);
int mods_build_launch_string(const ModList *list, char *out, size_t out_size);

int steamcmd_install(const ServerConfig *cfg);
int steamcmd_update_server(const ServerConfig *cfg);
int steamcmd_download_workshop_item(
    const ServerConfig *cfg,
    const char *workshop_id,
    const char *mod_folder
);

bool steam_local_find_dayz_server(char *found, size_t found_size);
bool steam_local_is_available(void);
int steam_local_copy_server(const ServerConfig *cfg);
int steam_local_request_install(void);
int steam_local_wait_for_install(int timeout_seconds);

bool steam_workshop_find_mod(const char *workshop_id, char *found, size_t found_size);
int steam_workshop_subscribe(const char *workshop_id);
int steam_workshop_link_mod(const ServerConfig *cfg, const char *workshop_id, const char *mod_folder);

int loot_apply_multiplier(const ServerConfig *cfg, float multiplier);
int loot_patch_globals(const ServerConfig *cfg, float multiplier);

int server_write_cfg(const ServerConfig *cfg, const ModList *list);
int server_write_start_script(const ServerConfig *cfg, const ModList *list);
bool server_is_installed(const ServerConfig *cfg);
int server_prepare(const ServerConfig *cfg, const ModList *list);
int server_start(const ServerConfig *cfg, const ModList *list);
int server_stop(void);
bool server_is_running(void);

void path_join(char *out, size_t out_size, const char *a, const char *b);
void path_normalize(char *path);
int ensure_directory(const char *path);
void log_info(const char *fmt, ...);
void log_error(const char *fmt, ...);
void app_set_log_callback(void (*fn)(const char *line, int is_error, void *userdata), void *userdata);
int run_command(const char *cmd);
int run_process(const char *exe, const char *args, const char *work_dir);
int win_create_junction(const char *junction, const char *target);
int win_remove_junction(const char *path);
bool win_process_running(const char *exe_name);

#endif
