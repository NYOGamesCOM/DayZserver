#ifndef STEAM_WORKSHOP_H
#define STEAM_WORKSHOP_H

#include <stddef.h>

#define WORKSHOP_CATALOG_MAX 128

typedef struct {
    char workshop_id[32];
    char title[128];
    char preview_url[512];
    char description[512];
} WorkshopCatalogEntry;

typedef struct {
    WorkshopCatalogEntry items[WORKSHOP_CATALOG_MAX];
    int count;
} WorkshopCatalog;

WorkshopCatalog *workshop_catalog_create(void);
void workshop_catalog_destroy(WorkshopCatalog *cat);
int workshop_catalog_count(const WorkshopCatalog *cat);
const char *workshop_catalog_id(const WorkshopCatalog *cat, int index);
const char *workshop_catalog_title(const WorkshopCatalog *cat, int index);
const char *workshop_catalog_preview_url(const WorkshopCatalog *cat, int index);
const char *workshop_catalog_description(const WorkshopCatalog *cat, int index);
void workshop_catalog_set_preview(
    WorkshopCatalog *cat,
    int index,
    const char *preview_url,
    const char *description);

int steam_workshop_list_local(WorkshopCatalog *cat);
int steam_workshop_search(const char *query, WorkshopCatalog *cat);

int http_get(const char *url, char **body_out, size_t *size_out);
void url_encode_query(const char *input, char *out, size_t out_size);

#endif
