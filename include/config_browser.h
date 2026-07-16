#ifndef CONFIG_BROWSER_H
#define CONFIG_BROWSER_H

#include <stddef.h>
#include <stdbool.h>

#define CONFIG_BROWSER_MAX_FILES 512
#define CONFIG_BROWSER_REL_MAX   260

typedef struct {
    char relative[CONFIG_BROWSER_REL_MAX]; /* path under config/, e.g. traderplus/Foo.json */
    char category[64];
} ConfigBrowserEntry;

typedef struct {
    ConfigBrowserEntry entries[CONFIG_BROWSER_MAX_FILES];
    int count;
} ConfigBrowserList;

/* Fill list of editable config files under <repo>/config. */
int config_browser_scan(const char *config_root, ConfigBrowserList *list);

/* Absolute path for a relative entry. */
int config_browser_abs_path(
    const char *config_root,
    const char *relative,
    char *out,
    size_t out_size);

/* Read entire text file into malloc'd buffer (NUL-terminated). Caller frees. */
int config_browser_read_file(const char *abs_path, char **text_out, size_t *size_out);

/* Write text file (UTF-8 / ANSI bytes as provided). */
int config_browser_write_file(const char *abs_path, const char *text, size_t len);

/* Run deploy-roleplay-config.ps1 from repo root. Returns process exit code or -1. */
int config_browser_deploy(const char *repo_root);

#endif
