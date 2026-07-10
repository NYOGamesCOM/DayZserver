#include "dayz_server.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MOD_PRESET_VERSION 1
#define MOD_PRESET_MAGIC "# DayZ Server Manager mod preset"

typedef enum {
    PRESET_SEC_NONE = 0,
    PRESET_SEC_EXTRA,
    PRESET_SEC_DISABLED,
    PRESET_SEC_HIDDEN,
} PresetSection;

static void preset_config_dir(const char *config_path, char *dir, size_t dir_size)
{
    strncpy(dir, config_path, dir_size - 1);
    dir[dir_size - 1] = '\0';
    char *slash = strrchr(dir, '\\');
    if (!slash) {
        slash = strrchr(dir, '/');
    }
    if (slash) {
        *slash = '\0';
    }
}

static void preset_trim(char *s)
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

static PresetSection preset_section_from_line(const char *line)
{
    char buf[64];
    strncpy(buf, line, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';
    preset_trim(buf);
    if (buf[0] != '[') {
        return PRESET_SEC_NONE;
    }
    char *end = strchr(buf, ']');
    if (!end) {
        return PRESET_SEC_NONE;
    }
    *end = '\0';
    const char *name = buf + 1;
    if (_stricmp(name, "extra") == 0) {
        return PRESET_SEC_EXTRA;
    }
    if (_stricmp(name, "disabled") == 0) {
        return PRESET_SEC_DISABLED;
    }
    if (_stricmp(name, "hidden") == 0) {
        return PRESET_SEC_HIDDEN;
    }
    return PRESET_SEC_NONE;
}

static int preset_copy_section(FILE *out, const char *path, const char *section)
{
    fprintf(out, "[%s]\n", section);
    FILE *fp = fopen(path, "r");
    if (!fp) {
        fprintf(out, "\n");
        return 0;
    }

    char line[DAYZ_MAX_LINE];
    while (fgets(line, sizeof(line), fp)) {
        if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') {
            continue;
        }
        fputs(line, out);
    }
    fclose(fp);
    fprintf(out, "\n");
    return 0;
}

static int preset_write_header_file(const char *path, const char *header, FILE *section_fp)
{
    FILE *out = fopen(path, "w");
    if (!out) {
        return -1;
    }
    if (header) {
        fputs(header, out);
    }
    if (section_fp) {
        char line[DAYZ_MAX_LINE];
        rewind(section_fp);
        while (fgets(line, sizeof(line), section_fp)) {
            preset_trim(line);
            if (line[0] == '\0' || line[0] == '#') {
                continue;
            }
            fprintf(out, "%s\n", line);
        }
    }
    fclose(out);
    return 0;
}

void mods_preset_default_dir(const char *config_path, char *out, size_t out_size)
{
    char dir[DAYZ_MAX_PATH];
    preset_config_dir(config_path, dir, sizeof(dir));
    path_join(out, out_size, dir, "mod-presets");
}

void mods_preset_sanitize_filename(const char *input, char *out, size_t out_size)
{
    size_t j = 0;
    if (!input || !out || out_size < 2) {
        if (out && out_size > 0) {
            out[0] = '\0';
        }
        return;
    }
    for (size_t i = 0; input[i] != '\0' && j + 1 < out_size; i++) {
        char c = input[i];
        if (c == '\\' || c == '/' || c == ':' || c == '*' || c == '?' || c == '"' || c == '<' || c == '>' || c == '|') {
            c = '-';
        }
        if (c == ' ') {
            c = '-';
        }
        if (j == 0 && c == '-') {
            continue;
        }
        out[j++] = c;
    }
    while (j > 0 && out[j - 1] == '-') {
        j--;
    }
    if (j == 0) {
        strncpy(out, "server-mods", out_size - 1);
        out[out_size - 1] = '\0';
        return;
    }
    out[j] = '\0';
}

int mods_export_preset(const char *config_path, const char *preset_path, const char *preset_name)
{
    char dir[DAYZ_MAX_PATH];
    char extra[DAYZ_MAX_PATH];
    char disabled[DAYZ_MAX_PATH];
    char hidden[DAYZ_MAX_PATH];
    char name[128];

    if (!config_path || !preset_path) {
        return -1;
    }

    preset_config_dir(config_path, dir, sizeof(dir));
    path_join(extra, sizeof(extra), dir, "mods_extra.conf");
    path_join(disabled, sizeof(disabled), dir, "mods_disabled.conf");
    path_join(hidden, sizeof(hidden), dir, "mods_hidden.conf");

    if (preset_name && preset_name[0]) {
        strncpy(name, preset_name, sizeof(name) - 1);
        name[sizeof(name) - 1] = '\0';
    } else {
        strncpy(name, "Server Mods", sizeof(name) - 1);
    }

    char parent[DAYZ_MAX_PATH];
    strncpy(parent, preset_path, sizeof(parent) - 1);
    parent[sizeof(parent) - 1] = '\0';
    char *slash = strrchr(parent, '\\');
    if (!slash) {
        slash = strrchr(parent, '/');
    }
    if (slash) {
        *slash = '\0';
        ensure_directory(parent);
    }

    FILE *out = fopen(preset_path, "w");
    if (!out) {
        log_error("Could not create preset file: %s", preset_path);
        return -1;
    }

    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    char stamp[32] = "";
    if (tm_info) {
        strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", tm_info);
    }

    fprintf(out, "%s\n", MOD_PRESET_MAGIC);
    fprintf(out, "version=%d\n", MOD_PRESET_VERSION);
    fprintf(out, "name=%s\n", name);
    if (stamp[0]) {
        fprintf(out, "exported=%s\n", stamp);
    }
    fprintf(out, "\n");
    fprintf(out, "# Copy this file to another machine and use Load Mod Preset in DayZ Server Manager.\n");
    fprintf(out, "# Workshop IDs are portable; run Install/Update Mods then Link All Missing after import.\n\n");

    preset_copy_section(out, extra, "extra");
    preset_copy_section(out, disabled, "disabled");
    preset_copy_section(out, hidden, "hidden");

    fclose(out);
    log_info("Mod preset saved: %s", preset_path);
    return 0;
}

int mods_import_preset(const char *config_path, const char *preset_path)
{
    char dir[DAYZ_MAX_PATH];
    char extra[DAYZ_MAX_PATH];
    char disabled[DAYZ_MAX_PATH];
    char hidden[DAYZ_MAX_PATH];

    if (!config_path || !preset_path) {
        return -1;
    }

    FILE *fp = fopen(preset_path, "r");
    if (!fp) {
        log_error("Could not open preset file: %s", preset_path);
        return -1;
    }

    char line[DAYZ_MAX_LINE];
    bool magic_ok = false;
    while (fgets(line, sizeof(line), fp)) {
        if (strstr(line, MOD_PRESET_MAGIC) != NULL) {
            magic_ok = true;
            break;
        }
    }
    if (!magic_ok) {
        fclose(fp);
        log_error("Not a valid mod preset file: %s", preset_path);
        return -1;
    }

    preset_config_dir(config_path, dir, sizeof(dir));
    path_join(extra, sizeof(extra), dir, "mods_extra.conf");
    path_join(disabled, sizeof(disabled), dir, "mods_disabled.conf");
    path_join(hidden, sizeof(hidden), dir, "mods_hidden.conf");

    PresetSection section = PRESET_SEC_NONE;
    FILE *extra_fp = tmpfile();
    FILE *disabled_fp = tmpfile();
    FILE *hidden_fp = tmpfile();
    if (!extra_fp || !disabled_fp || !hidden_fp) {
        if (extra_fp) {
            fclose(extra_fp);
        }
        if (disabled_fp) {
            fclose(disabled_fp);
        }
        if (hidden_fp) {
            fclose(hidden_fp);
        }
        fclose(fp);
        log_error("Could not create temporary preset buffers");
        return -1;
    }

    while (fgets(line, sizeof(line), fp)) {
        PresetSection next = preset_section_from_line(line);
        if (next != PRESET_SEC_NONE) {
            section = next;
            continue;
        }
        preset_trim(line);
        if (line[0] == '\0' || line[0] == '#') {
            continue;
        }
        if (strncmp(line, "version=", 8) == 0 || strncmp(line, "name=", 5) == 0 || strncmp(line, "exported=", 9) == 0) {
            continue;
        }

        FILE *target = NULL;
        if (section == PRESET_SEC_EXTRA) {
            target = extra_fp;
        } else if (section == PRESET_SEC_DISABLED) {
            target = disabled_fp;
        } else if (section == PRESET_SEC_HIDDEN) {
            target = hidden_fp;
        }
        if (target) {
            fprintf(target, "%s\n", line);
        }
    }
    fclose(fp);

    if (preset_write_header_file(extra, "# Custom workshop mods: workshop_id|folder|description|required(0/1)\n", extra_fp) != 0) {
        fclose(disabled_fp);
        fclose(hidden_fp);
        log_error("Could not write %s", extra);
        return -1;
    }
    fclose(extra_fp);

    if (preset_write_header_file(disabled, "# Disabled workshop mod IDs (one per line)\n", disabled_fp) != 0) {
        fclose(hidden_fp);
        log_error("Could not write %s", disabled);
        return -1;
    }
    fclose(disabled_fp);

    if (preset_write_header_file(hidden, "# Hidden built-in mods (removed from manager list)\n", hidden_fp) != 0) {
        log_error("Could not write %s", hidden);
        return -1;
    }
    fclose(hidden_fp);

    log_info("Mod preset imported from %s", preset_path);
    log_info("Updated mods_extra.conf, mods_disabled.conf, and mods_hidden.conf");
    return 0;
}
