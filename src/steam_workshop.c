#include "dayz_server.h"
#include "steam_workshop.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#include <wininet.h>
#pragma comment(lib, "wininet.lib")
#endif

#define HTTP_BODY_MAX        (512 * 1024)

static bool catalog_has_id(const WorkshopCatalog *cat, const char *workshop_id)
{
    for (int i = 0; i < cat->count; i++) {
        if (strcmp(cat->items[i].workshop_id, workshop_id) == 0) {
            return true;
        }
    }
    return false;
}

static int catalog_add(
    WorkshopCatalog *cat,
    const char *workshop_id,
    const char *title,
    const char *preview_url)
{
    if (cat->count >= WORKSHOP_CATALOG_MAX) {
        return -1;
    }
    if (catalog_has_id(cat, workshop_id)) {
        return 0;
    }
    WorkshopCatalogEntry *e = &cat->items[cat->count++];
    memset(e, 0, sizeof(*e));
    strncpy(e->workshop_id, workshop_id, sizeof(e->workshop_id) - 1);
    strncpy(e->title, title, sizeof(e->title) - 1);
    e->title[sizeof(e->title) - 1] = '\0';
    if (preview_url && preview_url[0]) {
        strncpy(e->preview_url, preview_url, sizeof(e->preview_url) - 1);
    }
    return 0;
}

static void html_entity_decode(char *s)
{
    struct {
        const char *entity;
        const char repl;
    } map[] = {
        { "&amp;", '&' },
        { "&quot;", '"' },
        { "&#39;", '\'' },
        { "&lt;", '<' },
        { "&gt;", '>' },
    };
    for (size_t i = 0; i < sizeof(map) / sizeof(map[0]); i++) {
        char *p = s;
        size_t elen = strlen(map[i].entity);
        while ((p = strstr(p, map[i].entity)) != NULL) {
            *p = map[i].repl;
            memmove(p + 1, p + elen, strlen(p + elen) + 1);
        }
    }
}

static void trim_text(char *s)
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

static int read_meta_title(const char *mod_dir, char *title, size_t title_size)
{
    char meta[DAYZ_MAX_PATH];
    path_join(meta, sizeof(meta), mod_dir, "meta.cpp");
    FILE *fp = fopen(meta, "r");
    if (!fp) {
        return -1;
    }

    char line[256];
    title[0] = '\0';
    while (fgets(line, sizeof(line), fp)) {
        char *eq = strstr(line, "name");
        if (!eq) {
            continue;
        }
        char *q1 = strchr(eq, '"');
        if (!q1) {
            continue;
        }
        q1++;
        char *q2 = strchr(q1, '"');
        if (!q2) {
            continue;
        }
        size_t len = (size_t)(q2 - q1);
        if (len >= title_size) {
            len = title_size - 1;
        }
        memcpy(title, q1, len);
        title[len] = '\0';
        break;
    }
    fclose(fp);
    return title[0] ? 0 : -1;
}

#ifdef _WIN32
static void ws_add_library_path(char paths[][DAYZ_MAX_PATH], int *count, int max_paths, const char *path)
{
    if (*count >= max_paths) {
        return;
    }
    for (int i = 0; i < *count; i++) {
        if (_stricmp(paths[i], path) == 0) {
            return;
        }
    }
    strncpy(paths[*count], path, DAYZ_MAX_PATH - 1);
    paths[*count][DAYZ_MAX_PATH - 1] = '\0';
    path_normalize(paths[*count]);
    (*count)++;
}

static void collect_steam_libraries(char paths[][DAYZ_MAX_PATH], int *count, int max_paths)
{
    static const char *defaults[] = {
        "C:\\Program Files (x86)\\Steam",
        "C:\\Program Files\\Steam",
        "D:\\Steam",
        "E:\\SteamLibrary",
    };

    for (size_t i = 0; i < sizeof(defaults) / sizeof(defaults[0]); i++) {
        ws_add_library_path(paths, count, max_paths, defaults[i]);
    }

    for (size_t i = 0; i < sizeof(defaults) / sizeof(defaults[0]); i++) {
        char vdf[DAYZ_MAX_PATH];
        path_join(vdf, sizeof(vdf), defaults[i], "steamapps\\libraryfolders.vdf");
        FILE *fp = fopen(vdf, "r");
        if (!fp) {
            continue;
        }
        char line[DAYZ_MAX_LINE];
        while (fgets(line, sizeof(line), fp)) {
            char *path_key = strstr(line, "\"path\"");
            if (!path_key) {
                continue;
            }
            char *first_quote = strchr(path_key + 6, '"');
            if (!first_quote) {
                continue;
            }
            first_quote++;
            char *second_quote = strchr(first_quote, '"');
            if (!second_quote) {
                continue;
            }
            size_t len = (size_t)(second_quote - first_quote);
            if (len >= DAYZ_MAX_PATH) {
                continue;
            }
            char library[DAYZ_MAX_PATH];
            memcpy(library, first_quote, len);
            library[len] = '\0';
            ws_add_library_path(paths, count, max_paths, library);
        }
        fclose(fp);
    }
}

static void scan_workshop_root(const char *workshop_root, WorkshopCatalog *cat)
{
    char pattern[DAYZ_MAX_PATH];
    snprintf(pattern, sizeof(pattern), "%s\\*", workshop_root);

    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(pattern, &fd);
    if (h == INVALID_HANDLE_VALUE) {
        return;
    }

    do {
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
            continue;
        }
        if (fd.cFileName[0] == '.') {
            continue;
        }
        bool all_digits = true;
        for (const char *p = fd.cFileName; *p; p++) {
            if (!isdigit((unsigned char)*p)) {
                all_digits = false;
                break;
            }
        }
        if (!all_digits) {
            continue;
        }

        char mod_dir[DAYZ_MAX_PATH];
        path_join(mod_dir, sizeof(mod_dir), workshop_root, fd.cFileName);

        char title[128];
        if (read_meta_title(mod_dir, title, sizeof(title)) != 0) {
            snprintf(title, sizeof(title), "Workshop %s", fd.cFileName);
        }
        catalog_add(cat, fd.cFileName, title, NULL);
    } while (FindNextFileA(h, &fd));

    FindClose(h);
}
#endif

int http_get(const char *url, char **body_out, size_t *size_out)
{
    *body_out = NULL;
    *size_out = 0;
#ifdef _WIN32
    HINTERNET inet = InternetOpenA("DayZServerManager/1.0", INTERNET_OPEN_TYPE_PRECONFIG, NULL, NULL, 0);
    if (!inet) {
        return -1;
    }

    HINTERNET req = InternetOpenUrlA(
        inet,
        url,
        NULL,
        0,
        INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE | INTERNET_FLAG_SECURE,
        0);
    if (!req) {
        InternetCloseHandle(inet);
        return -1;
    }

    char *buf = (char *)malloc(HTTP_BODY_MAX);
    if (!buf) {
        InternetCloseHandle(req);
        InternetCloseHandle(inet);
        return -1;
    }

    size_t total = 0;
    DWORD read = 0;
    while (InternetReadFile(req, buf + total, (DWORD)(HTTP_BODY_MAX - total - 1), &read) && read > 0) {
        total += read;
        if (total >= HTTP_BODY_MAX - 1) {
            break;
        }
    }
    buf[total] = '\0';

    InternetCloseHandle(req);
    InternetCloseHandle(inet);

    *body_out = buf;
    *size_out = total;
    return total > 0 ? 0 : -1;
#else
    (void)url;
    return -1;
#endif
}

void url_encode_query(const char *input, char *out, size_t out_size)
{
    size_t o = 0;
    for (size_t i = 0; input[i] && o + 4 < out_size; i++) {
        unsigned char c = (unsigned char)input[i];
        if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
            out[o++] = (char)c;
        } else if (c == ' ') {
            out[o++] = '+';
        } else {
            o += (size_t)snprintf(out + o, out_size - o, "%%%02X", c);
        }
    }
    out[o] = '\0';
}

int steam_workshop_list_local(WorkshopCatalog *cat)
{
    if (!cat) {
        return -1;
    }
    cat->count = 0;
#ifdef _WIN32
    char libraries[16][DAYZ_MAX_PATH];
    int lib_count = 0;
    collect_steam_libraries(libraries, &lib_count, 16);

    for (int i = 0; i < lib_count; i++) {
        char workshop_root[DAYZ_MAX_PATH];
        path_join(workshop_root, sizeof(workshop_root), libraries[i], "steamapps\\workshop\\content\\221100");
        scan_workshop_root(workshop_root, cat);
    }

    log_info("Found %d DayZ workshop mods in Steam library", cat->count);
    return cat->count > 0 ? 0 : -1;
#else
    return -1;
#endif
}

static int extract_title_after(const char *html, const char *pos, char *title, size_t title_size)
{
    const char *window = pos;
    const char *end = pos + 4096;
    if (strlen(pos) < 4096) {
        end = pos + strlen(pos);
    }

    for (const char *p = window; p && p < end; p++) {
        const char *tag = strstr(p, "workshopItemTitle");
        if (!tag || tag >= end) {
            break;
        }
        const char *gt = strchr(tag, '>');
        if (!gt || gt >= end) {
            break;
        }
        gt++;
        const char *lt = strchr(gt, '<');
        if (!lt || lt >= end) {
            break;
        }
        size_t len = (size_t)(lt - gt);
        if (len >= title_size) {
            len = title_size - 1;
        }
        memcpy(title, gt, len);
        title[len] = '\0';
        trim_text(title);
        html_entity_decode(title);
        return title[0] ? 0 : -1;
    }
    return -1;
}

static int extract_preview_near(const char *html, const char *id_pos, char *url, size_t url_size)
{
    /* Search backwards from the publishedfileid for a preview image src. */
    const char *start = id_pos > html + 2500 ? id_pos - 2500 : html;
    const char *needles[] = {
        "workshopItemPreviewImage",
        "class=\"workshopItemPreviewImageEnlargeable\"",
        "shared.akamai.steamstatic.com",
        "images.steamusercontent.com",
        "steamuserimages-a.akamaihd.net",
    };
    url[0] = '\0';
    for (size_t n = 0; n < sizeof(needles) / sizeof(needles[0]); n++) {
        const char *p = start;
        const char *best = NULL;
        while (p < id_pos) {
            const char *hit = strstr(p, needles[n]);
            if (!hit || hit >= id_pos) {
                break;
            }
            best = hit;
            p = hit + 1;
        }
        if (!best) {
            continue;
        }
        const char *src = strstr(best > start + 200 ? best - 200 : start, "src=\"");
        if (!src || src > best + 120) {
            src = strstr(best, "src=\"");
        }
        if (!src || src > id_pos) {
            continue;
        }
        src += 5;
        const char *end = strchr(src, '"');
        if (!end || end - src >= (int)url_size || end - src < 12) {
            continue;
        }
        size_t len = (size_t)(end - src);
        memcpy(url, src, len);
        url[len] = '\0';
        html_entity_decode(url);
        if (strncmp(url, "http", 4) == 0) {
            return 0;
        }
    }
    return -1;
}

int steam_workshop_search(const char *query, WorkshopCatalog *cat)
{
    if (!cat || !query || query[0] == '\0') {
        return -1;
    }
    cat->count = 0;

    char encoded[512];
    url_encode_query(query, encoded, sizeof(encoded));

    char url[1024];
    snprintf(
        url,
        sizeof(url),
        "https://steamcommunity.com/workshop/browse/?appid=%d&searchtext=%s&browsesort=trend&actualsort=trend&p=1",
        DAYZ_WORKSHOP_APP,
        encoded);

    char *html = NULL;
    size_t html_len = 0;
    if (http_get(url, &html, &html_len) != 0 || !html) {
        log_error("Could not reach Steam Workshop — check your internet connection");
        return -1;
    }

    const char *needle = "data-publishedfileid=\"";
    const char *p = html;
    while ((p = strstr(p, needle)) != NULL && cat->count < WORKSHOP_CATALOG_MAX) {
        const char *id_attr = p;
        p += strlen(needle);
        char id[32];
        int i = 0;
        while (isdigit((unsigned char)*p) && i < (int)sizeof(id) - 1) {
            id[i++] = *p++;
        }
        id[i] = '\0';
        if (i == 0) {
            continue;
        }

        char title[128];
        if (extract_title_after(html, p, title, sizeof(title)) != 0) {
            snprintf(title, sizeof(title), "Workshop %s", id);
        }
        char preview[512];
        if (extract_preview_near(html, id_attr, preview, sizeof(preview)) != 0) {
            preview[0] = '\0';
        }
        catalog_add(cat, id, title, preview[0] ? preview : NULL);
    }

    free(html);

    if (cat->count == 0) {
        log_info("No workshop mods found for \"%s\"", query);
        return -1;
    }
    log_info("Workshop search returned %d results for \"%s\"", cat->count, query);
    return 0;
}

int workshop_catalog_count(const WorkshopCatalog *cat)
{
    return cat ? cat->count : 0;
}

const char *workshop_catalog_id(const WorkshopCatalog *cat, int index)
{
    if (!cat || index < 0 || index >= cat->count) {
        return "";
    }
    return cat->items[index].workshop_id;
}

const char *workshop_catalog_title(const WorkshopCatalog *cat, int index)
{
    if (!cat || index < 0 || index >= cat->count) {
        return "";
    }
    return cat->items[index].title;
}

const char *workshop_catalog_preview_url(const WorkshopCatalog *cat, int index)
{
    if (!cat || index < 0 || index >= cat->count) {
        return "";
    }
    return cat->items[index].preview_url;
}

const char *workshop_catalog_description(const WorkshopCatalog *cat, int index)
{
    if (!cat || index < 0 || index >= cat->count) {
        return "";
    }
    return cat->items[index].description;
}

void workshop_catalog_set_preview(
    WorkshopCatalog *cat,
    int index,
    const char *preview_url,
    const char *description)
{
    if (!cat || index < 0 || index >= cat->count) {
        return;
    }
    if (preview_url) {
        strncpy(cat->items[index].preview_url, preview_url, sizeof(cat->items[index].preview_url) - 1);
        cat->items[index].preview_url[sizeof(cat->items[index].preview_url) - 1] = '\0';
    }
    if (description) {
        strncpy(cat->items[index].description, description, sizeof(cat->items[index].description) - 1);
        cat->items[index].description[sizeof(cat->items[index].description) - 1] = '\0';
    }
}

WorkshopCatalog *workshop_catalog_create(void)
{
    WorkshopCatalog *cat = (WorkshopCatalog *)calloc(1, sizeof(WorkshopCatalog));
    return cat;
}

void workshop_catalog_destroy(WorkshopCatalog *cat)
{
    free(cat);
}
