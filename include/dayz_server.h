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
    int cleanup_lifetime_default;
    int cleanup_lifetime_limit;
    int cleanup_lifetime_dead_player;
    char mission_template[128];
    char server_time[64];
    float time_acceleration;
    float night_time_acceleration;
    int time_persistent;
    int cpu_count;
    int verify_signatures;
    int force_same_build;
    int disable_3rd_person;
    int disable_crosshair;
    int disable_von;
    int disable_personal_light;
    int von_codec_quality;
    int lighting_config;
    int storage_autofix;
    int show_server_console;
    int motd_interval;
    char motd_line1[128];
    char motd_line2[128];
    char motd_line3[128];
    char steam_username[128];
    char steam_password[128];
    int vpp_disable_password;
} ServerConfig;

typedef struct {
    char folder[128];
    char workshop_id[32];
    char description[256];
    bool required;
    bool installed;
    bool enabled;
    bool custom;
} ModEntry;

typedef struct {
    ModEntry entries[DAYZ_MAX_MODS];
    int count;
} ModList;

int config_load(ServerConfig *cfg, const char *path);
int config_save(const ServerConfig *cfg, const char *path);
void config_apply_defaults(ServerConfig *cfg, const char *root);
void config_default_root(char *out, size_t out_size);
void config_resolve_paths(ServerConfig *cfg);

int mods_load_defaults(ModList *list);
int mods_load_extra(const char *path, ModList *list);
int mods_load_disabled(const char *path, ModList *list);
int mods_load_hidden(const char *path, ModList *list);
int mods_save_disabled(const char *path, const ModList *list);
int mods_save_extra(const char *path, const ModList *list);
int mods_add_hidden(const char *path, const char *workshop_id);
int mods_remove_entry(ModList *list, int index);
int mods_unlink_one(const ServerConfig *cfg, const ModEntry *entry);
int mods_add_entry(ModList *list, const char *folder, const char *workshop_id, const char *description, bool required);
int mods_parse_workshop_input(const char *input, char *out_id, size_t out_size);
int mods_read_workshop_name(const char *workshop_id, char *name, size_t name_size);
int mods_sync_one(const ServerConfig *cfg, ModList *list, int index);
void mods_sync_enabled_folder_names(ModList *list);
int mods_apply_config(const ServerConfig *cfg, ModList *list);
int mods_detect_installed(const ServerConfig *cfg, ModList *list);
int mods_download(const ServerConfig *cfg, ModList *list);
int mods_copy_keys(const ServerConfig *cfg, const ModList *list);
int mods_build_launch_string(const ModList *list, char *out, size_t out_size);
int mods_build_launch_string_with_root(const ModList *list, const char *root, char *out, size_t out_size);
int mods_count_launch_ready(const ModList *list);
int mods_count_missing_enabled(const ModList *list);
int mods_validate_launch(const ModList *list);
bool mods_has_animation_conflict(const ModList *list);
bool mods_has_trader_conflict(const ModList *list);
bool mods_has_admin_tools_conflict(const ModList *list);
int mods_resolve_conflicts(ModList *list);

void mods_preset_default_dir(const char *config_path, char *out, size_t out_size);
void mods_preset_sanitize_filename(const char *input, char *out, size_t out_size);
int mods_export_preset(const char *config_path, const char *preset_path, const char *preset_name);
int mods_import_preset(const char *config_path, const char *preset_path);

int steamcmd_install(const ServerConfig *cfg);
int steamcmd_update_server(const ServerConfig *cfg);
int steamcmd_download_workshop_item(
    const ServerConfig *cfg,
    const char *workshop_id,
    const char *mod_folder
);

bool steam_local_find_dayz_server(char *found, size_t found_size);
bool steam_local_find_dayz_client(char *found, size_t found_size);
bool steam_local_is_available(void);
int steam_local_copy_server(const ServerConfig *cfg);
int steam_local_request_install(void);
int steam_local_wait_for_install(int timeout_seconds);

bool steam_workshop_find_mod(const char *workshop_id, char *found, size_t found_size);
int steam_workshop_subscribe(const char *workshop_id);
int steam_workshop_link_mod(const ServerConfig *cfg, const char *workshop_id, const char *mod_folder);

int loot_restore_types(const ServerConfig *cfg);
int loot_apply_multiplier(const ServerConfig *cfg, float multiplier);
int loot_patch_globals(const ServerConfig *cfg);
int loot_reapply(const ServerConfig *cfg);

int server_write_cfg(const ServerConfig *cfg, const ModList *list);
int server_write_start_script(const ServerConfig *cfg, const ModList *list);
int server_write_join_reference(const ServerConfig *cfg, const ModList *list);
int server_write_client_play_script(const ServerConfig *cfg, const ModList *list);
bool server_is_installed(const ServerConfig *cfg);
int server_prepare(const ServerConfig *cfg, const ModList *list);
int server_start(const ServerConfig *cfg, const ModList *list);
int server_stop(void);
bool server_is_running(void);
bool server_last_run_failed(const ServerConfig *cfg);
bool server_mission_ready(const ServerConfig *cfg);
bool server_save_load_stuck(const ServerConfig *cfg);
bool server_loading_slow(const ServerConfig *cfg);
bool server_fresh_world_loading(const ServerConfig *cfg);
int server_get_boot_phase(const ServerConfig *cfg, char *out, size_t out_size);
int server_boot_elapsed_minutes(const ServerConfig *cfg);
int server_reset_mission_storage(const ServerConfig *cfg);
bool server_has_start_blockers(void);
bool server_get_start_blocker(char *reason, size_t reason_size);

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

int net_get_local_ip(char *out, size_t out_size);
int net_get_public_ip(char *out, size_t out_size);
int server_query_players(int game_port, int query_port, int *players, int *max_players);

#endif
