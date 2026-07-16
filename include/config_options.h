#ifndef CONFIG_OPTIONS_H
#define CONFIG_OPTIONS_H

#include <stddef.h>
#include <stdbool.h>

#define CONFIG_OPT_MAX       2048
#define CONFIG_OPT_KEY_MAX   192
#define CONFIG_OPT_VAL_MAX   512

typedef enum {
    CONFIG_FMT_UNKNOWN = 0,
    CONFIG_FMT_CONF,
    CONFIG_FMT_JSON,
    CONFIG_FMT_TYPES_XML,
    CONFIG_FMT_GENERIC_XML
} ConfigFormat;

typedef struct {
    char key[CONFIG_OPT_KEY_MAX];   /* display / lookup path */
    char value[CONFIG_OPT_VAL_MAX];
    char group[96];                 /* optional section / type name */
    bool dirty;
} ConfigOption;

typedef struct {
    ConfigOption items[CONFIG_OPT_MAX];
    int count;
    ConfigFormat format;
    char *source;                   /* original file text (owned) */
    size_t source_len;
    char path[512];
} ConfigOptionList;

void config_options_clear(ConfigOptionList *list);

/* Load file into options list. Returns 0 on success. */
int config_options_load(const char *abs_path, ConfigOptionList *list);

/* Apply in-memory option values back into source text and write file. */
int config_options_save(ConfigOptionList *list);

/* Update one option value by index. */
int config_options_set(ConfigOptionList *list, int index, const char *value);

const char *config_options_format_name(ConfigFormat fmt);

#endif
