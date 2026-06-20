#include "dayz_server.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int scale_value(int value, float multiplier)
{
    if (value <= 0) {
        return value;
    }
    int scaled = (int)(value * multiplier + 0.5f);
    if (scaled < 1) {
        scaled = 1;
    }
    if (scaled > 500) {
        scaled = 500;
    }
    return scaled;
}

static int patch_line_tag(char *line, const char *tag, float multiplier, bool scale_restock_down, int *count)
{
    char open[64];
    char close[64];
    snprintf(open, sizeof(open), "<%s>", tag);
    snprintf(close, sizeof(close), "</%s>", tag);

    char *start = strstr(line, open);
    if (!start) {
        return 0;
    }
    char *val_start = start + strlen(open);
    char *val_end = strstr(val_start, close);
    if (!val_end) {
        return 0;
    }

    int old_val = atoi(val_start);
    if (old_val <= 0) {
        return 0;
    }

    int new_val;
    if (scale_restock_down) {
        new_val = (int)(old_val / multiplier);
        if (new_val < 0) {
            new_val = 0;
        }
    } else {
        new_val = scale_value(old_val, multiplier);
    }

    char replacement[128];
    int new_len = snprintf(replacement, sizeof(replacement), "%s%d%s", open, new_val, close);
    if (new_len <= 0 || new_len >= (int)sizeof(replacement)) {
        return -1;
    }

    size_t prefix_len = (size_t)(start - line);
    size_t suffix_len = strlen(val_end + strlen(close));
    size_t needed = prefix_len + (size_t)new_len + suffix_len + 1;
    if (needed > DAYZ_MAX_LINE) {
        return -1;
    }

    char new_line[DAYZ_MAX_LINE];
    memcpy(new_line, line, prefix_len);
    new_line[prefix_len] = '\0';
    strncat(new_line, replacement, sizeof(new_line) - strlen(new_line) - 1);
    strncat(new_line, val_end + strlen(close), sizeof(new_line) - strlen(new_line) - 1);
    strcpy(line, new_line);
    (*count)++;
    return 0;
}

int loot_apply_multiplier(const ServerConfig *cfg, float multiplier)
{
    char types_path[DAYZ_MAX_PATH];
    path_join(
        types_path,
        DAYZ_MAX_PATH,
        cfg->root,
        "mpmissions\\dayzOffline.chernarusplus\\db\\types.xml");

    FILE *fp = fopen(types_path, "r");
    if (!fp) {
        log_error("types.xml not found at %s", types_path);
        log_info("Install/update the server first, then run: dayz_server loot");
        return -1;
    }

    char backup_path[DAYZ_MAX_PATH];
    snprintf(backup_path, sizeof(backup_path), "%s.bak", types_path);

    char temp_path[DAYZ_MAX_PATH];
    snprintf(temp_path, sizeof(temp_path), "%s.tmp", types_path);

    FILE *bak = fopen(backup_path, "w");
    FILE *out = fopen(temp_path, "w");
    if (!out) {
        fclose(fp);
        if (bak) {
            fclose(bak);
        }
        return -1;
    }

    int nominal_count = 0;
    int min_count = 0;
    int restock_count = 0;
    char line[DAYZ_MAX_LINE];

    while (fgets(line, sizeof(line), fp)) {
        if (bak) {
            fputs(line, bak);
        }
        patch_line_tag(line, "nominal", multiplier, false, &nominal_count);
        patch_line_tag(line, "min", multiplier, false, &min_count);
        patch_line_tag(line, "restock", multiplier, true, &restock_count);
        fputs(line, out);
    }

    fclose(fp);
    fclose(out);
    if (bak) {
        fclose(bak);
        log_info("Backup saved: %s", backup_path);
    }

    remove(types_path);
    if (rename(temp_path, types_path) != 0) {
        log_error("Could not replace types.xml");
        return -1;
    }

    log_info(
        "Loot x%.1f: nominal=%d, min=%d, restock=%d tags updated",
        multiplier,
        nominal_count,
        min_count,
        restock_count);
    return 0;
}

int loot_patch_globals(const ServerConfig *cfg, float multiplier)
{
    char globals_path[DAYZ_MAX_PATH];
    path_join(
        globals_path,
        DAYZ_MAX_PATH,
        cfg->root,
        "mpmissions\\dayzOffline.chernarusplus\\db\\globals.xml");

    FILE *fp = fopen(globals_path, "r");
    if (!fp) {
        log_info("globals.xml not found — skipping (server may not be installed yet)");
        return 0;
    }

    char temp_path[DAYZ_MAX_PATH];
    snprintf(temp_path, sizeof(temp_path), "%s.tmp", globals_path);

    FILE *out = fopen(temp_path, "w");
    if (!out) {
        fclose(fp);
        return -1;
    }

    char line[DAYZ_MAX_LINE];
    while (fgets(line, sizeof(line), fp)) {
        if (strstr(line, "CleanupLifetimeDefault") && strstr(line, "val=\"45\"")) {
            fputs("    <var name=\"CleanupLifetimeDefault\" val=\"90\"/>\n", out);
        } else if (strstr(line, "CleanupLifetimeLimit") && strstr(line, "val=\"3600\"")) {
            fputs("    <var name=\"CleanupLifetimeLimit\" val=\"7200\"/>\n", out);
        } else {
            fputs(line, out);
        }
    }

    fclose(fp);
    fclose(out);
    remove(globals_path);
    rename(temp_path, globals_path);
    log_info("globals.xml patched for longer item persistence");
    (void)multiplier;
    return 0;
}
