#ifndef WORKSHOP_PREVIEW_H
#define WORKSHOP_PREVIEW_H

#include <stddef.h>
#include <stdbool.h>

#ifdef _WIN32
#include <windows.h>
#endif

#define WORKSHOP_PREVIEW_DESC_MAX 1024
#define WORKSHOP_PREVIEW_URL_MAX  512

typedef struct {
    char workshop_id[32];
    char title[128];
    char preview_url[WORKSHOP_PREVIEW_URL_MAX];
    char description[WORKSHOP_PREVIEW_DESC_MAX];
    bool ok;
} WorkshopItemDetails;

/* Resolve %LOCALAPPDATA%\DayZServerManager\previews */
int workshop_preview_cache_dir(char *out, size_t out_size);

/* Cached file path for a workshop id (may not exist yet). */
int workshop_preview_cache_path(const char *workshop_id, char *out, size_t out_size);

/* Fetch title/preview_url/description from Steam Web API (no key required). */
int workshop_preview_fetch_details(const char *workshop_id, WorkshopItemDetails *out);

/* Batch fetch details for many IDs (up to 50). Fills matching entries by workshop_id. */
int workshop_preview_fetch_details_batch(WorkshopItemDetails *items, int count);

/* Download preview image into cache. Returns 0 on success. */
int workshop_preview_download(const char *workshop_id, const char *preview_url);

/* Ensure cached image exists (fetch details + download if needed). */
int workshop_preview_ensure(const char *workshop_id, WorkshopItemDetails *details_out);

#ifdef _WIN32
/* Load cached (or any) image file as HBITMAP. Caller must DeleteObject. */
HBITMAP workshop_preview_load_bitmap(const char *path, int max_w, int max_h);

/* Convenience: ensure + load. Returns NULL if unavailable. */
HBITMAP workshop_preview_load_for_id(const char *workshop_id, int max_w, int max_h, WorkshopItemDetails *details_out);
#endif

#endif
