#include "dayz_server.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void types_xml_path(const ServerConfig *cfg, char *out, size_t out_size)
{
    path_join(
        out,
        out_size,
        cfg->root,
        "mpmissions\\dayzOffline.chernarusplus\\db\\types.xml");
}

static void globals_xml_path(const ServerConfig *cfg, char *out, size_t out_size)
{
    path_join(
        out,
        out_size,
        cfg->root,
        "mpmissions\\dayzOffline.chernarusplus\\db\\globals.xml");
}

static int copy_file_path(const char *src, const char *dst)
{
    FILE *in = fopen(src, "rb");
    if (!in) {
        return -1;
    }
    FILE *out = fopen(dst, "wb");
    if (!out) {
        fclose(in);
        return -1;
    }
    char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), in)) > 0) {
        if (fwrite(buf, 1, n, out) != n) {
            fclose(in);
            fclose(out);
            return -1;
        }
    }
    fclose(in);
    fclose(out);
    return 0;
}

int loot_restore_types(const ServerConfig *cfg)
{
    char types_path[DAYZ_MAX_PATH];
    char backup_path[DAYZ_MAX_PATH];
    types_xml_path(cfg, types_path, sizeof(types_path));
    snprintf(backup_path, sizeof(backup_path), "%s.bak", types_path);

    FILE *bak = fopen(backup_path, "r");
    if (!bak) {
        return 0;
    }
    fclose(bak);

    if (copy_file_path(backup_path, types_path) != 0) {
        log_error("Could not restore types.xml from backup");
        return -1;
    }
    log_info("Restored types.xml from backup before applying loot multiplier");
    return 0;
}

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

#define LOOT_MAX_BLOCK_LINES 24
#define LOOT_MAX_CAT_BOOSTS 16

typedef struct {
    char name[32];
    float boost;
} LootCategoryBoost;

static int load_category_boosts(const ServerConfig *cfg, LootCategoryBoost *boosts, int max_boosts)
{
    char path[DAYZ_MAX_PATH];
    path_join(path, sizeof(path), cfg->root, "..\\config\\mission\\loot_category_boost.conf");

    FILE *fp = fopen(path, "r");
    if (!fp) {
        return 0;
    }

    int count = 0;
    char line[256];
    while (fgets(line, sizeof(line), fp) && count < max_boosts) {
        char *p = line;
        while (*p && isspace((unsigned char)*p)) {
            p++;
        }
        if (*p == '#' || *p == '\0' || *p == '\n') {
            continue;
        }
        char name[32];
        float value = 1.0f;
        if (sscanf(p, "%31[^=]=%f", name, &value) == 2 && value > 0.0f) {
            strncpy(boosts[count].name, name, sizeof(boosts[count].name) - 1);
            boosts[count].name[sizeof(boosts[count].name) - 1] = '\0';
            boosts[count].boost = value;
            count++;
        }
    }
    fclose(fp);
    return count;
}

static float category_boost_for(const LootCategoryBoost *boosts, int count, const char *category)
{
    if (!category || !category[0]) {
        return 1.0f;
    }
    for (int i = 0; i < count; i++) {
        if (strcmp(boosts[i].name, category) == 0) {
            return boosts[i].boost;
        }
    }
    return 1.0f;
}

static int extract_category_from_line(const char *line, char *out, size_t out_size)
{
    const char *marker = "<category name=\"";
    const char *start = strstr(line, marker);
    if (!start) {
        return 0;
    }
    start += strlen(marker);
    const char *end = strchr(start, '"');
    if (!end || (size_t)(end - start) >= out_size) {
        return 0;
    }
    memcpy(out, start, (size_t)(end - start));
    out[end - start] = '\0';
    return 1;
}

static int loot_write_type_block(
    FILE *out,
    char block[LOOT_MAX_BLOCK_LINES][DAYZ_MAX_LINE],
    int line_count,
    float multiplier,
    const LootCategoryBoost *boosts,
    int boost_count,
    int *nominal_count,
    int *min_count,
    int *restock_count)
{
    char category[32];
    category[0] = '\0';
    for (int i = 0; i < line_count; i++) {
        if (extract_category_from_line(block[i], category, sizeof(category))) {
            break;
        }
    }

    float cat_boost = category_boost_for(boosts, boost_count, category);
    for (int i = 0; i < line_count; i++) {
        float total = multiplier * cat_boost;
        patch_line_tag(block[i], "nominal", total, false, nominal_count);
        patch_line_tag(block[i], "min", total, false, min_count);
        patch_line_tag(block[i], "restock", multiplier, true, restock_count);
        fputs(block[i], out);
    }
    return 0;
}

int loot_apply_multiplier(const ServerConfig *cfg, float multiplier)
{
    char types_path[DAYZ_MAX_PATH];
    types_xml_path(cfg, types_path, sizeof(types_path));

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
    char block[LOOT_MAX_BLOCK_LINES][DAYZ_MAX_LINE];
    int block_count = 0;
    bool in_type = false;

    LootCategoryBoost boosts[LOOT_MAX_CAT_BOOSTS];
    int boost_count = load_category_boosts(cfg, boosts, LOOT_MAX_CAT_BOOSTS);

    while (fgets(line, sizeof(line), fp)) {
        if (bak) {
            fputs(line, bak);
        }

        if (strstr(line, "<type ") != NULL) {
            in_type = true;
            block_count = 0;
        }

        if (in_type) {
            if (block_count < LOOT_MAX_BLOCK_LINES) {
                strncpy(block[block_count], line, DAYZ_MAX_LINE - 1);
                block[block_count][DAYZ_MAX_LINE - 1] = '\0';
                block_count++;
            }
            if (strstr(line, "</type>") != NULL) {
                loot_write_type_block(
                    out,
                    block,
                    block_count,
                    multiplier,
                    boosts,
                    boost_count,
                    &nominal_count,
                    &min_count,
                    &restock_count);
                in_type = false;
                block_count = 0;
            }
            continue;
        }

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
        "Loot x%.1f (+category boosts): nominal=%d, min=%d, restock=%d tags updated",
        multiplier,
        nominal_count,
        min_count,
        restock_count);
    return 0;
}

int loot_patch_globals(const ServerConfig *cfg)
{
    char globals_path[DAYZ_MAX_PATH];
    char backup_path[DAYZ_MAX_PATH];
    globals_xml_path(cfg, globals_path, sizeof(globals_path));
    snprintf(backup_path, sizeof(backup_path), "%s.bak", globals_path);

    FILE *fp = fopen(globals_path, "r");
    if (!fp) {
        log_info("globals.xml not found — skipping (server may not be installed yet)");
        return 0;
    }

    FILE *bak_fp = fopen(backup_path, "r");
    if (bak_fp == NULL) {
        copy_file_path(globals_path, backup_path);
        log_info("Backup saved: %s", backup_path);
    } else {
        fclose(bak_fp);
    }

    char temp_path[DAYZ_MAX_PATH];
    snprintf(temp_path, sizeof(temp_path), "%s.tmp", globals_path);

    FILE *out = fopen(temp_path, "w");
    if (!out) {
        fclose(fp);
        return -1;
    }

    char line[DAYZ_MAX_LINE];
    char cleanup_default[64];
    char cleanup_limit[64];
    char cleanup_dead_player[64];
    snprintf(cleanup_default, sizeof(cleanup_default), "CleanupLifetimeDefault");
    snprintf(cleanup_limit, sizeof(cleanup_limit), "CleanupLifetimeLimit");
    snprintf(cleanup_dead_player, sizeof(cleanup_dead_player), "CleanupLifetimeDeadPlayer");

    while (fgets(line, sizeof(line), fp)) {
        if (strstr(line, cleanup_default) && strstr(line, "<var")) {
            fprintf(out, "    <var name=\"CleanupLifetimeDefault\" type=\"0\" value=\"%d\"/>\n", cfg->cleanup_lifetime_default);
        } else if (strstr(line, cleanup_limit) && strstr(line, "<var")) {
            fprintf(out, "    <var name=\"CleanupLifetimeLimit\" type=\"0\" value=\"%d\"/>\n", cfg->cleanup_lifetime_limit);
        } else if (strstr(line, cleanup_dead_player) && strstr(line, "<var")) {
            fprintf(out, "    <var name=\"CleanupLifetimeDeadPlayer\" type=\"0\" value=\"%d\"/>\n", cfg->cleanup_lifetime_dead_player);
        } else {
            fputs(line, out);
        }
    }

    fclose(fp);
    fclose(out);
    remove(globals_path);
    rename(temp_path, globals_path);
    log_info(
        "globals.xml updated (cleanup default=%d, limit=%d, dead player=%d)",
        cfg->cleanup_lifetime_default,
        cfg->cleanup_lifetime_limit,
        cfg->cleanup_lifetime_dead_player);
    return 0;
}

int loot_reapply(const ServerConfig *cfg)
{
    loot_restore_types(cfg);
    if (loot_apply_multiplier(cfg, cfg->loot_multiplier) != 0) {
        return -1;
    }
    return loot_patch_globals(cfg);
}
