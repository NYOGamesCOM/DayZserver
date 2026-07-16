#include "config_options.h"
#include "config_browser.h"
#include "dayz_server.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#endif

void config_options_clear(ConfigOptionList *list)
{
    if (!list) {
        return;
    }
    free(list->source);
    memset(list, 0, sizeof(*list));
}

const char *config_options_format_name(ConfigFormat fmt)
{
    switch (fmt) {
    case CONFIG_FMT_CONF:
        return "Settings";
    case CONFIG_FMT_JSON:
        return "JSON options";
    case CONFIG_FMT_TYPES_XML:
        return "Loot / spawn types";
    case CONFIG_FMT_GENERIC_XML:
        return "XML values";
    default:
        return "Unsupported";
    }
}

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

static int add_opt(ConfigOptionList *list, const char *group, const char *key, const char *value)
{
    if (!list || list->count >= CONFIG_OPT_MAX || !key || !key[0]) {
        return -1;
    }
    ConfigOption *o = &list->items[list->count];
    memset(o, 0, sizeof(*o));
    if (group) {
        strncpy(o->group, group, sizeof(o->group) - 1);
    }
    strncpy(o->key, key, sizeof(o->key) - 1);
    if (value) {
        strncpy(o->value, value, sizeof(o->value) - 1);
    }
    list->count++;
    return 0;
}

static void trim_inplace(char *s)
{
    if (!s) {
        return;
    }
    char *a = s;
    while (*a && isspace((unsigned char)*a)) {
        a++;
    }
    if (a != s) {
        memmove(s, a, strlen(a) + 1);
    }
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) {
        s[--n] = '\0';
    }
}

static int parse_conf(ConfigOptionList *list, const char *text)
{
    list->format = CONFIG_FMT_CONF;
    const char *p = text;
    while (*p) {
        char line[CONFIG_OPT_KEY_MAX + CONFIG_OPT_VAL_MAX + 8];
        size_t i = 0;
        while (*p && *p != '\n' && *p != '\r' && i + 1 < sizeof(line)) {
            line[i++] = *p++;
        }
        line[i] = '\0';
        while (*p == '\n' || *p == '\r') {
            p++;
        }
        trim_inplace(line);
        if (!line[0] || line[0] == '#' || line[0] == ';') {
            continue;
        }
        char *eq = strchr(line, '=');
        if (!eq) {
            continue;
        }
        *eq = '\0';
        char *key = line;
        char *val = eq + 1;
        trim_inplace(key);
        trim_inplace(val);
        add_opt(list, "", key, val);
    }
    return list->count > 0 ? 0 : -1;
}

/* Very small JSON leaf walker: collects string/number/bool leaves with dotted paths. */
static const char *json_skip_ws(const char *p)
{
    while (*p && isspace((unsigned char)*p)) {
        p++;
    }
    return p;
}

static const char *json_parse_string(const char *p, char *out, size_t out_size)
{
    out[0] = '\0';
    p = json_skip_ws(p);
    if (*p != '"') {
        return NULL;
    }
    p++;
    size_t o = 0;
    while (*p && *p != '"') {
        if (*p == '\\' && p[1]) {
            p++;
            char c = *p++;
            char mapped = c;
            if (c == 'n') {
                mapped = '\n';
            } else if (c == 't') {
                mapped = '\t';
            } else if (c == 'r') {
                mapped = '\r';
            }
            if (o + 1 < out_size) {
                out[o++] = mapped;
            }
        } else {
            if (o + 1 < out_size) {
                out[o++] = *p;
            }
            p++;
        }
    }
    out[o] = '\0';
    if (*p == '"') {
        p++;
    }
    return p;
}

static const char *json_parse_primitive(const char *p, char *out, size_t out_size)
{
    p = json_skip_ws(p);
    size_t o = 0;
    if (*p == '"') {
        return json_parse_string(p, out, out_size);
    }
    if (strncmp(p, "true", 4) == 0) {
        strncpy(out, "true", out_size - 1);
        return p + 4;
    }
    if (strncmp(p, "false", 5) == 0) {
        strncpy(out, "false", out_size - 1);
        return p + 5;
    }
    if (strncmp(p, "null", 4) == 0) {
        strncpy(out, "null", out_size - 1);
        return p + 4;
    }
    while (*p && (isdigit((unsigned char)*p) || *p == '-' || *p == '+' || *p == '.' || *p == 'e' || *p == 'E')) {
        if (o + 1 < out_size) {
            out[o++] = *p;
        }
        p++;
    }
    out[o] = '\0';
    return p;
}

static const char *json_walk(ConfigOptionList *list, const char *p, char *path, size_t path_cap, int depth);

static const char *json_walk_value(ConfigOptionList *list, const char *p, char *path, size_t path_cap, int depth)
{
    p = json_skip_ws(p);
    if (*p == '{') {
        return json_walk(list, p, path, path_cap, depth);
    }
    if (*p == '[') {
        /* Arrays: index leaves as path[0], path[1], ... for primitives only */
        p++;
        int idx = 0;
        p = json_skip_ws(p);
        if (*p == ']') {
            return p + 1;
        }
        while (*p) {
            char child[CONFIG_OPT_KEY_MAX];
            snprintf(child, sizeof(child), "%s[%d]", path[0] ? path : "item", idx);
            p = json_skip_ws(p);
            if (*p == '{' || *p == '[') {
                char tmp_path[CONFIG_OPT_KEY_MAX];
                strncpy(tmp_path, child, sizeof(tmp_path) - 1);
                p = json_walk_value(list, p, tmp_path, sizeof(tmp_path), depth + 1);
            } else {
                char val[CONFIG_OPT_VAL_MAX];
                p = json_parse_primitive(p, val, sizeof(val));
                if (p) {
                    add_opt(list, "", child, val);
                }
            }
            if (!p) {
                return NULL;
            }
            p = json_skip_ws(p);
            if (*p == ',') {
                p++;
                idx++;
                continue;
            }
            if (*p == ']') {
                return p + 1;
            }
            break;
        }
        return p;
    }

    char val[CONFIG_OPT_VAL_MAX];
    p = json_parse_primitive(p, val, sizeof(val));
    if (p && path[0]) {
        /* group = first segment */
        char group[96] = "";
        const char *dot = strchr(path, '.');
        if (dot && (size_t)(dot - path) < sizeof(group)) {
            memcpy(group, path, (size_t)(dot - path));
            group[dot - path] = '\0';
        }
        add_opt(list, group, path, val);
    }
    return p;
}

static const char *json_walk(ConfigOptionList *list, const char *p, char *path, size_t path_cap, int depth)
{
    if (depth > 12) {
        return p;
    }
    p = json_skip_ws(p);
    if (*p != '{') {
        return json_walk_value(list, p, path, path_cap, depth);
    }
    p++;
    p = json_skip_ws(p);
    if (*p == '}') {
        return p + 1;
    }
    while (*p) {
        char key[128];
        p = json_parse_string(p, key, sizeof(key));
        if (!p) {
            return NULL;
        }
        p = json_skip_ws(p);
        if (*p != ':') {
            return NULL;
        }
        p++;
        char child[CONFIG_OPT_KEY_MAX];
        if (path[0]) {
            snprintf(child, sizeof(child), "%s.%s", path, key);
        } else {
            strncpy(child, key, sizeof(child) - 1);
            child[sizeof(child) - 1] = '\0';
        }
        p = json_walk_value(list, p, child, sizeof(child), depth + 1);
        if (!p) {
            return NULL;
        }
        p = json_skip_ws(p);
        if (*p == ',') {
            p++;
            continue;
        }
        if (*p == '}') {
            return p + 1;
        }
        break;
    }
    return p;
}

static int parse_json(ConfigOptionList *list, const char *text)
{
    list->format = CONFIG_FMT_JSON;
    char path[CONFIG_OPT_KEY_MAX] = "";
    const char *end = json_walk(list, text, path, sizeof(path), 0);
    (void)end;
    return list->count > 0 ? 0 : -1;
}

static int extract_tag_value(const char *block, const char *tag, char *out, size_t out_size)
{
    char open[64];
    char close[64];
    snprintf(open, sizeof(open), "<%s>", tag);
    snprintf(close, sizeof(close), "</%s>", tag);
    const char *a = strstr(block, open);
    if (!a) {
        out[0] = '\0';
        return -1;
    }
    a += strlen(open);
    const char *b = strstr(a, close);
    if (!b) {
        out[0] = '\0';
        return -1;
    }
    size_t n = (size_t)(b - a);
    if (n >= out_size) {
        n = out_size - 1;
    }
    memcpy(out, a, n);
    out[n] = '\0';
    trim_inplace(out);
    return 0;
}

static int parse_types_xml(ConfigOptionList *list, const char *text)
{
    list->format = CONFIG_FMT_TYPES_XML;
    const char *p = text;
    static const char *fields[] = { "nominal", "lifetime", "restock", "min", "quantmin", "quantmax", "cost" };

    while ((p = strstr(p, "<type")) != NULL) {
        const char *name_attr = strstr(p, "name=\"");
        if (!name_attr || name_attr > p + 80) {
            p += 5;
            continue;
        }
        name_attr += 6;
        const char *name_end = strchr(name_attr, '"');
        if (!name_end) {
            p += 5;
            continue;
        }
        char type_name[128];
        size_t nlen = (size_t)(name_end - name_attr);
        if (nlen >= sizeof(type_name)) {
            nlen = sizeof(type_name) - 1;
        }
        memcpy(type_name, name_attr, nlen);
        type_name[nlen] = '\0';

        const char *block_end = strstr(p, "</type>");
        if (!block_end) {
            break;
        }
        size_t blen = (size_t)(block_end - p);
        char *block = (char *)malloc(blen + 1);
        if (!block) {
            break;
        }
        memcpy(block, p, blen);
        block[blen] = '\0';

        for (size_t i = 0; i < sizeof(fields) / sizeof(fields[0]); i++) {
            char val[64];
            if (extract_tag_value(block, fields[i], val, sizeof(val)) == 0) {
                char key[CONFIG_OPT_KEY_MAX];
                snprintf(key, sizeof(key), "%s.%s", type_name, fields[i]);
                add_opt(list, type_name, key, val);
            }
        }
        free(block);
        p = block_end + 7;
        if (list->count >= CONFIG_OPT_MAX - 8) {
            break;
        }
    }
    return list->count > 0 ? 0 : -1;
}

static int parse_generic_xml_values(ConfigOptionList *list, const char *text)
{
    list->format = CONFIG_FMT_GENERIC_XML;
    /* Collect simple <tag>value</tag> leaves (no nested tags inside). */
    const char *p = text;
    while (*p) {
        const char *lt = strchr(p, '<');
        if (!lt) {
            break;
        }
        if (lt[1] == '/' || lt[1] == '!' || lt[1] == '?') {
            p = lt + 1;
            continue;
        }
        const char *gt = strchr(lt, '>');
        if (!gt) {
            break;
        }
        if (gt[-1] == '/') {
            p = gt + 1;
            continue;
        }
        char tag[96];
        size_t tlen = 0;
        const char *t = lt + 1;
        while (*t && !isspace((unsigned char)*t) && *t != '>' && tlen + 1 < sizeof(tag)) {
            tag[tlen++] = *t++;
        }
        tag[tlen] = '\0';
        if (!tag[0]) {
            p = gt + 1;
            continue;
        }
        const char *val_start = gt + 1;
        char close[112];
        snprintf(close, sizeof(close), "</%s>", tag);
        const char *val_end = strstr(val_start, close);
        if (!val_end) {
            p = gt + 1;
            continue;
        }
        /* Skip if value contains nested tags */
        bool nested = false;
        for (const char *c = val_start; c < val_end; c++) {
            if (*c == '<') {
                nested = true;
                break;
            }
        }
        if (!nested) {
            char val[CONFIG_OPT_VAL_MAX];
            size_t n = (size_t)(val_end - val_start);
            if (n >= sizeof(val)) {
                n = sizeof(val) - 1;
            }
            memcpy(val, val_start, n);
            val[n] = '\0';
            trim_inplace(val);
            if (val[0]) {
                add_opt(list, "", tag, val);
            }
        }
        p = val_end + strlen(close);
        if (list->count >= CONFIG_OPT_MAX) {
            break;
        }
    }
    return list->count > 0 ? 0 : -1;
}

int config_options_load(const char *abs_path, ConfigOptionList *list)
{
    if (!abs_path || !list) {
        return -1;
    }
    config_options_clear(list);
    strncpy(list->path, abs_path, sizeof(list->path) - 1);

    char *text = NULL;
    size_t size = 0;
    if (config_browser_read_file(abs_path, &text, &size) != 0 || !text) {
        return -1;
    }
    list->source = text;
    list->source_len = size;

    int rc = -1;
    if (ends_with_ci(abs_path, ".conf") || ends_with_ci(abs_path, ".cfg") ||
        ends_with_ci(abs_path, "mods_extra.conf") || strstr(abs_path, "server.conf")) {
        rc = parse_conf(list, text);
    } else if (ends_with_ci(abs_path, ".json")) {
        rc = parse_json(list, text);
    } else if (ends_with_ci(abs_path, ".xml")) {
        if (strstr(text, "<types") || strstr(text, "<type name=")) {
            rc = parse_types_xml(list, text);
        } else {
            rc = parse_generic_xml_values(list, text);
        }
    } else if (ends_with_ci(abs_path, ".txt") || ends_with_ci(abs_path, ".modpreset")) {
        /* Treat as conf-like if key=value present, else single note */
        if (strchr(text, '=')) {
            rc = parse_conf(list, text);
        } else {
            list->format = CONFIG_FMT_UNKNOWN;
            add_opt(list, "", "(file)", "This file is free-form text — open in an external editor.");
            rc = 0;
        }
    }

    if (rc != 0 && list->count == 0) {
        list->format = CONFIG_FMT_UNKNOWN;
        add_opt(list, "", "(unsupported)", "No editable options detected for this file.");
        rc = 0;
    }
    return rc;
}

int config_options_set(ConfigOptionList *list, int index, const char *value)
{
    if (!list || index < 0 || index >= list->count || !value) {
        return -1;
    }
    strncpy(list->items[index].value, value, sizeof(list->items[index].value) - 1);
    list->items[index].value[sizeof(list->items[index].value) - 1] = '\0';
    list->items[index].dirty = true;
    return 0;
}

static int replace_conf_value(char **text_io, size_t *len_io, const char *key, const char *new_val)
{
    char *text = *text_io;
    char pattern[CONFIG_OPT_KEY_MAX + 4];
    snprintf(pattern, sizeof(pattern), "%s=", key);
    char *line = text;
    while (line && *line) {
        char *eol = strpbrk(line, "\r\n");
        size_t line_len = eol ? (size_t)(eol - line) : strlen(line);
        if (line_len >= strlen(pattern) && _strnicmp(line, pattern, strlen(pattern)) == 0) {
            /* rebuild file with this line replaced */
            size_t prefix = (size_t)(line - text);
            size_t suffix_start = prefix + line_len;
            char newline[CONFIG_OPT_KEY_MAX + CONFIG_OPT_VAL_MAX + 8];
            snprintf(newline, sizeof(newline), "%s=%s", key, new_val);
            size_t new_len = prefix + strlen(newline) + (*len_io - suffix_start);
            char *out = (char *)malloc(new_len + 1);
            if (!out) {
                return -1;
            }
            memcpy(out, text, prefix);
            memcpy(out + prefix, newline, strlen(newline));
            memcpy(out + prefix + strlen(newline), text + suffix_start, *len_io - suffix_start);
            out[new_len] = '\0';
            free(text);
            *text_io = out;
            *len_io = new_len;
            return 0;
        }
        if (!eol) {
            break;
        }
        line = eol;
        while (*line == '\r' || *line == '\n') {
            line++;
        }
    }
    return -1;
}

static int replace_xml_type_field(
    char **text_io,
    size_t *len_io,
    const char *type_name,
    const char *field,
    const char *new_val)
{
    char *text = *text_io;
    char type_pat[160];
    snprintf(type_pat, sizeof(type_pat), "name=\"%s\"", type_name);
    char *type_pos = strstr(text, type_pat);
    if (!type_pos) {
        return -1;
    }
    char *block_end = strstr(type_pos, "</type>");
    if (!block_end) {
        return -1;
    }
    char open[64];
    char close[64];
    snprintf(open, sizeof(open), "<%s>", field);
    snprintf(close, sizeof(close), "</%s>", field);
    char *a = strstr(type_pos, open);
    if (!a || a > block_end) {
        return -1;
    }
    a += strlen(open);
    char *b = strstr(a, close);
    if (!b || b > block_end) {
        return -1;
    }
    size_t prefix = (size_t)(a - text);
    size_t suffix_start = (size_t)(b - text);
    size_t new_len = prefix + strlen(new_val) + (*len_io - suffix_start);
    char *out = (char *)malloc(new_len + 1);
    if (!out) {
        return -1;
    }
    memcpy(out, text, prefix);
    memcpy(out + prefix, new_val, strlen(new_val));
    memcpy(out + prefix + strlen(new_val), text + suffix_start, *len_io - suffix_start);
    out[new_len] = '\0';
    free(text);
    *text_io = out;
    *len_io = new_len;
    return 0;
}

static int replace_json_leaf(char **text_io, size_t *len_io, const char *leaf_key, const char *new_val)
{
    /* Replace "leaf_key": <old> with new value. leaf_key is last path segment. */
    const char *dot = strrchr(leaf_key, '.');
    const char *bracket = strrchr(leaf_key, '[');
    const char *key = leaf_key;
    if (dot && (!bracket || dot > bracket)) {
        key = dot + 1;
    }
    char *text = *text_io;
    char pattern[160];
    snprintf(pattern, sizeof(pattern), "\"%s\"", key);

    char *p = text;
    while ((p = strstr(p, pattern)) != NULL) {
        char *colon = strchr(p + strlen(pattern), ':');
        if (!colon) {
            p += strlen(pattern);
            continue;
        }
        colon++;
        while (*colon && isspace((unsigned char)*colon)) {
            colon++;
        }
        const char *end = colon;
        if (*colon == '"') {
            end = colon + 1;
            while (*end && *end != '"') {
                if (*end == '\\' && end[1]) {
                    end += 2;
                } else {
                    end++;
                }
            }
            if (*end == '"') {
                end++;
            }
        } else if (strncmp(colon, "true", 4) == 0) {
            end = colon + 4;
        } else if (strncmp(colon, "false", 5) == 0) {
            end = colon + 5;
        } else if (strncmp(colon, "null", 4) == 0) {
            end = colon + 4;
        } else {
            while (*end && (isdigit((unsigned char)*end) || *end == '-' || *end == '+' || *end == '.' || *end == 'e' ||
                            *end == 'E')) {
                end++;
            }
        }

        /* Decide quoting: if new_val is bool/number/null, no quotes; else quotes */
        bool bare = false;
        if (strcmp(new_val, "true") == 0 || strcmp(new_val, "false") == 0 || strcmp(new_val, "null") == 0) {
            bare = true;
        } else if (new_val[0] == '-' || isdigit((unsigned char)new_val[0])) {
            bare = true;
            for (const char *c = new_val; *c; c++) {
                if (!isdigit((unsigned char)*c) && *c != '-' && *c != '+' && *c != '.' && *c != 'e' && *c != 'E') {
                    bare = false;
                    break;
                }
            }
        }
        char encoded[CONFIG_OPT_VAL_MAX + 8];
        if (bare) {
            strncpy(encoded, new_val, sizeof(encoded) - 1);
        } else {
            snprintf(encoded, sizeof(encoded), "\"%s\"", new_val);
        }

        size_t prefix = (size_t)(colon - text);
        size_t suffix_start = (size_t)(end - text);
        size_t new_len = prefix + strlen(encoded) + (*len_io - suffix_start);
        char *out = (char *)malloc(new_len + 1);
        if (!out) {
            return -1;
        }
        memcpy(out, text, prefix);
        memcpy(out + prefix, encoded, strlen(encoded));
        memcpy(out + prefix + strlen(encoded), text + suffix_start, *len_io - suffix_start);
        out[new_len] = '\0';
        free(text);
        *text_io = out;
        *len_io = new_len;
        return 0;
    }
    return -1;
}

static int replace_generic_xml_tag(char **text_io, size_t *len_io, const char *tag, const char *new_val)
{
    char open[96];
    char close[96];
    snprintf(open, sizeof(open), "<%s>", tag);
    snprintf(close, sizeof(close), "</%s>", tag);
    char *text = *text_io;
    char *a = strstr(text, open);
    if (!a) {
        return -1;
    }
    a += strlen(open);
    char *b = strstr(a, close);
    if (!b) {
        return -1;
    }
    size_t prefix = (size_t)(a - text);
    size_t suffix_start = (size_t)(b - text);
    size_t new_len = prefix + strlen(new_val) + (*len_io - suffix_start);
    char *out = (char *)malloc(new_len + 1);
    if (!out) {
        return -1;
    }
    memcpy(out, text, prefix);
    memcpy(out + prefix, new_val, strlen(new_val));
    memcpy(out + prefix + strlen(new_val), text + suffix_start, *len_io - suffix_start);
    out[new_len] = '\0';
    free(text);
    *text_io = out;
    *len_io = new_len;
    return 0;
}

int config_options_save(ConfigOptionList *list)
{
    if (!list || !list->source || !list->path[0]) {
        return -1;
    }

    for (int i = 0; i < list->count; i++) {
        ConfigOption *o = &list->items[i];
        if (!o->dirty) {
            continue;
        }
        if (o->key[0] == '(') {
            continue;
        }

        int rc = -1;
        if (list->format == CONFIG_FMT_CONF) {
            rc = replace_conf_value(&list->source, &list->source_len, o->key, o->value);
        } else if (list->format == CONFIG_FMT_TYPES_XML) {
            const char *dot = strrchr(o->key, '.');
            if (dot && o->group[0]) {
                rc = replace_xml_type_field(&list->source, &list->source_len, o->group, dot + 1, o->value);
            }
        } else if (list->format == CONFIG_FMT_JSON) {
            rc = replace_json_leaf(&list->source, &list->source_len, o->key, o->value);
        } else if (list->format == CONFIG_FMT_GENERIC_XML) {
            rc = replace_generic_xml_tag(&list->source, &list->source_len, o->key, o->value);
        }
        if (rc == 0) {
            o->dirty = false;
        } else {
            log_error("Could not apply option: %s", o->key);
        }
    }

    return config_browser_write_file(list->path, list->source, list->source_len);
}
