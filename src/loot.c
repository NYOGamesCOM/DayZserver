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

static int patch_tag_value(char **content, const char *tag, float multiplier, int *count, bool scale_restock_down)
{
    char open[64];
    char close[64];
    snprintf(open, sizeof(open), "<%s>", tag);
    snprintf(close, sizeof(close), "</%s>", tag);

    char *cursor = *content;
    while ((cursor = strstr(cursor, open)) != NULL) {
        char *val_start = cursor + strlen(open);
        char *val_end = strstr(val_start, close);
        if (!val_end) {
            break;
        }

        int old_val = atoi(val_start);
        if (old_val <= 0) {
            cursor = val_end;
            continue;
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

        char new_str[32];
        int new_len = snprintf(new_str, sizeof(new_str), "%d", new_val);
        int old_len = (int)(val_end - val_start);

        if (new_len != old_len) {
            size_t tail_len = strlen(val_end);
            size_t new_size = strlen(*content) + (size_t)(new_len - old_len) + 1;
            char *resized = (char *)realloc(*content, new_size);
            if (!resized) {
                return -1;
            }
            *content = resized;
            cursor = strstr(resized, open);
            if (!cursor) {
                break;
            }
            val_start = cursor + strlen(open);
            val_end = strstr(val_start, close);
            if (!val_end) {
                break;
            }
            old_len = (int)(val_end - val_start);
        }

        memcpy(val_start, new_str, (size_t)new_len);
        (*count)++;
        cursor = val_end + strlen(close);
    }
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

    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    fseek(fp, 0, SEEK_SET);

    if (size <= 0 || size > 50 * 1024 * 1024) {
        fclose(fp);
        log_error("types.xml size invalid");
        return -1;
    }

    char *content = (char *)malloc((size_t)size + 1);
    if (!content) {
        fclose(fp);
        return -1;
    }
    fread(content, 1, (size_t)size, fp);
    content[size] = '\0';
    fclose(fp);

    char backup_path[DAYZ_MAX_PATH];
    snprintf(backup_path, sizeof(backup_path), "%s.bak", types_path);
    FILE *bak = fopen(backup_path, "w");
    if (bak) {
        fwrite(content, 1, (size_t)size, bak);
        fclose(bak);
        log_info("Backup saved: %s", backup_path);
    }

    int nominal_count = 0;
    int min_count = 0;
    int restock_count = 0;

    patch_tag_value(&content, "nominal", multiplier, &nominal_count, false);
    patch_tag_value(&content, "min", multiplier, &min_count, false);
    patch_tag_value(&content, "restock", multiplier, &restock_count, true);

    fp = fopen(types_path, "w");
    if (!fp) {
        free(content);
        log_error("Could not write patched types.xml");
        return -1;
    }
    fwrite(content, 1, strlen(content), fp);
    fclose(fp);
    free(content);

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

    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    fseek(fp, 0, SEEK_SET);

    char *content = (char *)malloc((size_t)size + 1);
    if (!content) {
        fclose(fp);
        return -1;
    }
    fread(content, 1, (size_t)size, fp);
    content[size] = '\0';
    fclose(fp);

    const char *replacements[][2] = {
        {"<var name=\"CleanupLifetimeDefault\" val=\"45\"", "<var name=\"CleanupLifetimeDefault\" val=\"90\""},
        {"<var name=\"CleanupLifetimeLimit\" val=\"3600\"", "<var name=\"CleanupLifetimeLimit\" val=\"7200\""},
    };

    for (size_t i = 0; i < sizeof(replacements) / sizeof(replacements[0]); i++) {
        char *pos = strstr(content, replacements[i][0]);
        if (pos) {
            size_t old_len = strlen(replacements[i][0]);
            size_t new_len = strlen(replacements[i][1]);
            if (new_len <= old_len) {
                memcpy(pos, replacements[i][1], new_len);
                if (new_len < old_len) {
                    memmove(pos + new_len, pos + old_len, strlen(pos + old_len) + 1);
                }
            }
        }
    }

    fp = fopen(globals_path, "w");
    if (fp) {
        fwrite(content, 1, strlen(content), fp);
        fclose(fp);
        log_info("globals.xml patched for longer item persistence");
    }
    free(content);
    (void)multiplier;
    return 0;
}
