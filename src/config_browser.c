#include "config_browser.h"
#include "dayz_server.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#endif

static bool ends_with_ci(const char *s, const char *suffix)
{
    size_t sl = strlen(s);
    size_t su = strlen(suffix);
    if (su > sl) {
        return false;
    }
    for (size_t i = 0; i < su; i++) {
        if (tolower((unsigned char)s[sl - su + i]) != tolower((unsigned char)suffix[i])) {
            return false;
        }
    }
    return true;
}

static bool is_editable_ext(const char *name)
{
    return ends_with_ci(name, ".json") || ends_with_ci(name, ".xml") || ends_with_ci(name, ".conf") ||
           ends_with_ci(name, ".txt") || ends_with_ci(name, ".modpreset") || ends_with_ci(name, ".cfg");
}

static void category_for_rel(const char *rel, char *out, size_t out_size)
{
    if (_strnicmp(rel, "traderplus", 9) == 0) {
        strncpy(out, "TraderPlus", out_size - 1);
    } else if (_strnicmp(rel, "pvez", 4) == 0) {
        strncpy(out, "PVEZ", out_size - 1);
    } else if (_strnicmp(rel, "vpp", 3) == 0) {
        strncpy(out, "VPP Admin", out_size - 1);
    } else if (_strnicmp(rel, "mission", 7) == 0) {
        strncpy(out, "Mission / Loot", out_size - 1);
    } else if (_strnicmp(rel, "mod-presets", 11) == 0) {
        strncpy(out, "Mod Presets", out_size - 1);
    } else if (_strnicmp(rel, "roleplay\\expansion", 18) == 0 || _strnicmp(rel, "roleplay/expansion", 18) == 0) {
        strncpy(out, "Expansion", out_size - 1);
    } else if (_strnicmp(rel, "roleplay\\airdrop", 16) == 0 || _strnicmp(rel, "roleplay/airdrop", 16) == 0) {
        strncpy(out, "Airdrop", out_size - 1);
    } else if (_strnicmp(rel, "roleplay\\loading-screen", 23) == 0 ||
               _strnicmp(rel, "roleplay/loading-screen", 23) == 0) {
        strncpy(out, "Loading Screen", out_size - 1);
    } else if (_strnicmp(rel, "roleplay\\cj187", 14) == 0 || _strnicmp(rel, "roleplay/cj187", 14) == 0) {
        strncpy(out, "CJ187 Loot Chests", out_size - 1);
    } else if (_strnicmp(rel, "roleplay\\blr-trader", 19) == 0 || _strnicmp(rel, "roleplay/blr-trader", 19) == 0) {
        strncpy(out, "BLR Trader", out_size - 1);
    } else if (_strnicmp(rel, "roleplay\\4kbossk", 16) == 0 || _strnicmp(rel, "roleplay/4kbossk", 16) == 0) {
        strncpy(out, "4K Bossk Vehicles", out_size - 1);
    } else if (_strnicmp(rel, "roleplay\\traderplus", 19) == 0 || _strnicmp(rel, "roleplay/traderplus", 19) == 0) {
        strncpy(out, "Roleplay TraderPlus", out_size - 1);
    } else if (_strnicmp(rel, "roleplay", 8) == 0) {
        strncpy(out, "Roleplay", out_size - 1);
    } else if (_strnicmp(rel, "server.conf", 11) == 0 || _strnicmp(rel, "mods_", 5) == 0) {
        strncpy(out, "Server & Mods", out_size - 1);
    } else {
        strncpy(out, "Other", out_size - 1);
    }
    out[out_size - 1] = '\0';
}

static int add_entry(ConfigBrowserList *list, const char *rel)
{
    if (list->count >= CONFIG_BROWSER_MAX_FILES) {
        return -1;
    }
    ConfigBrowserEntry *e = &list->entries[list->count];
    strncpy(e->relative, rel, sizeof(e->relative) - 1);
    e->relative[sizeof(e->relative) - 1] = '\0';
    category_for_rel(rel, e->category, sizeof(e->category));
    list->count++;
    return 0;
}

#ifdef _WIN32
static void scan_dir(const char *abs_root, const char *rel_prefix, ConfigBrowserList *list)
{
    char pattern[DAYZ_MAX_PATH];
    if (rel_prefix[0]) {
        snprintf(pattern, sizeof(pattern), "%s\\%s\\*", abs_root, rel_prefix);
    } else {
        snprintf(pattern, sizeof(pattern), "%s\\*", abs_root);
    }

    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(pattern, &fd);
    if (h == INVALID_HANDLE_VALUE) {
        return;
    }

    do {
        if (fd.cFileName[0] == '.') {
            continue;
        }
        /* skip machine export bundles */
        if (_stricmp(fd.cFileName, "setup-export") == 0) {
            continue;
        }

        char rel[CONFIG_BROWSER_REL_MAX];
        if (rel_prefix[0]) {
            snprintf(rel, sizeof(rel), "%s\\%s", rel_prefix, fd.cFileName);
        } else {
            snprintf(rel, sizeof(rel), "%s", fd.cFileName);
        }

        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            scan_dir(abs_root, rel, list);
        } else if (is_editable_ext(fd.cFileName)) {
            add_entry(list, rel);
        }
    } while (FindNextFileA(h, &fd));

    FindClose(h);
}
#endif

static int cmp_entries(const void *a, const void *b)
{
    const ConfigBrowserEntry *ea = (const ConfigBrowserEntry *)a;
    const ConfigBrowserEntry *eb = (const ConfigBrowserEntry *)b;
    int c = _stricmp(ea->category, eb->category);
    if (c != 0) {
        return c;
    }
    return _stricmp(ea->relative, eb->relative);
}

int config_browser_scan(const char *config_root, ConfigBrowserList *list)
{
    if (!config_root || !list) {
        return -1;
    }
    list->count = 0;
#ifdef _WIN32
    scan_dir(config_root, "", list);
    qsort(list->entries, (size_t)list->count, sizeof(ConfigBrowserEntry), cmp_entries);
    return list->count > 0 ? 0 : -1;
#else
    return -1;
#endif
}

int config_browser_abs_path(
    const char *config_root,
    const char *relative,
    char *out,
    size_t out_size)
{
    if (!config_root || !relative || !out) {
        return -1;
    }
    path_join(out, out_size, config_root, relative);
    return 0;
}

int config_browser_read_file(const char *abs_path, char **text_out, size_t *size_out)
{
    *text_out = NULL;
    if (size_out) {
        *size_out = 0;
    }
    FILE *fp = fopen(abs_path, "rb");
    if (!fp) {
        return -1;
    }
    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return -1;
    }
    long sz = ftell(fp);
    if (sz < 0 || sz > 8 * 1024 * 1024) {
        fclose(fp);
        return -1;
    }
    rewind(fp);
    char *buf = (char *)malloc((size_t)sz + 1);
    if (!buf) {
        fclose(fp);
        return -1;
    }
    size_t n = fread(buf, 1, (size_t)sz, fp);
    fclose(fp);
    buf[n] = '\0';
    *text_out = buf;
    if (size_out) {
        *size_out = n;
    }
    return 0;
}

int config_browser_write_file(const char *abs_path, const char *text, size_t len)
{
    if (!abs_path || !text) {
        return -1;
    }
    FILE *fp = fopen(abs_path, "wb");
    if (!fp) {
        return -1;
    }
    size_t n = fwrite(text, 1, len, fp);
    fclose(fp);
    return n == len ? 0 : -1;
}

int config_browser_deploy(const char *repo_root)
{
    if (!repo_root || !repo_root[0]) {
        return -1;
    }
#ifdef _WIN32
    char script[DAYZ_MAX_PATH];
    path_join(script, sizeof(script), repo_root, "scripts\\deploy-roleplay-config.ps1");
    if (GetFileAttributesA(script) == INVALID_FILE_ATTRIBUTES) {
        log_error("Deploy script missing: %s", script);
        return -1;
    }

    char cmd[DAYZ_MAX_PATH * 2];
    snprintf(
        cmd,
        sizeof(cmd),
        "powershell.exe -NoProfile -ExecutionPolicy Bypass -File \"%s\"",
        script);
    log_info("Deploying roleplay/mod configs...");
    int rc = run_command(cmd);
    if (rc == 0) {
        log_info("Config deploy finished");
    } else {
        log_error("Config deploy failed (exit %d)", rc);
    }
    return rc;
#else
    return -1;
#endif
}
