#include "workshop_preview.h"
#include "dayz_server.h"
#include "steam_workshop.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#include <wininet.h>
#include <shlobj.h>
#include <initguid.h>
#include <wincodec.h>
#include <objbase.h>
#pragma comment(lib, "wininet.lib")
#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "shell32.lib")
#endif

#define HTTP_BIN_MAX (2 * 1024 * 1024)

static void json_unescape_inplace(char *s)
{
    char *r = s;
    char *w = s;
    while (*r) {
        if (*r == '\\' && r[1]) {
            r++;
            switch (*r) {
            case 'n':
                *w++ = '\n';
                break;
            case 'r':
                *w++ = '\r';
                break;
            case 't':
                *w++ = '\t';
                break;
            case '"':
            case '\\':
            case '/':
                *w++ = *r;
                break;
            case 'u':
                /* skip \uXXXX */
                if (isxdigit((unsigned char)r[1]) && isxdigit((unsigned char)r[2]) &&
                    isxdigit((unsigned char)r[3]) && isxdigit((unsigned char)r[4])) {
                    r += 4;
                }
                break;
            default:
                *w++ = *r;
                break;
            }
            r++;
        } else {
            *w++ = *r++;
        }
    }
    *w = '\0';
}

static int json_extract_string(const char *json, const char *key, char *out, size_t out_size)
{
    char pattern[96];
    snprintf(pattern, sizeof(pattern), "\"%s\":\"", key);
    const char *p = strstr(json, pattern);
    if (!p) {
        snprintf(pattern, sizeof(pattern), "\"%s\": \"", key);
        p = strstr(json, pattern);
        if (!p) {
            out[0] = '\0';
            return -1;
        }
    }
    p = strchr(p + strlen(key) + 2, '"');
    if (!p) {
        out[0] = '\0';
        return -1;
    }
    p++;
    size_t o = 0;
    while (*p && o + 1 < out_size) {
        if (*p == '\\' && p[1]) {
            if (o + 2 < out_size) {
                out[o++] = *p++;
                out[o++] = *p++;
            } else {
                break;
            }
            continue;
        }
        if (*p == '"') {
            break;
        }
        out[o++] = *p++;
    }
    out[o] = '\0';
    json_unescape_inplace(out);
    return out[0] ? 0 : -1;
}

#ifdef _WIN32
static int http_post_form(const char *url, const char *body, char **body_out, size_t *size_out)
{
    *body_out = NULL;
    *size_out = 0;

    HINTERNET inet = InternetOpenA("DayZServerManager/1.0", INTERNET_OPEN_TYPE_PRECONFIG, NULL, NULL, 0);
    if (!inet) {
        return -1;
    }

    URL_COMPONENTSA uc;
    ZeroMemory(&uc, sizeof(uc));
    uc.dwStructSize = sizeof(uc);
    char host[256];
    char path[1024];
    uc.lpszHostName = host;
    uc.dwHostNameLength = sizeof(host);
    uc.lpszUrlPath = path;
    uc.dwUrlPathLength = sizeof(path);
    if (!InternetCrackUrlA(url, 0, 0, &uc)) {
        InternetCloseHandle(inet);
        return -1;
    }

    HINTERNET conn = InternetConnectA(
        inet,
        host,
        uc.nPort ? uc.nPort : INTERNET_DEFAULT_HTTPS_PORT,
        NULL,
        NULL,
        INTERNET_SERVICE_HTTP,
        0,
        0);
    if (!conn) {
        InternetCloseHandle(inet);
        return -1;
    }

    DWORD flags = INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE | INTERNET_FLAG_SECURE;
    HINTERNET req = HttpOpenRequestA(conn, "POST", path, NULL, NULL, NULL, flags, 0);
    if (!req) {
        InternetCloseHandle(conn);
        InternetCloseHandle(inet);
        return -1;
    }

    const char *headers = "Content-Type: application/x-www-form-urlencoded\r\n";
    BOOL ok = HttpSendRequestA(req, headers, (DWORD)strlen(headers), (LPVOID)body, (DWORD)strlen(body));
    if (!ok) {
        InternetCloseHandle(req);
        InternetCloseHandle(conn);
        InternetCloseHandle(inet);
        return -1;
    }

    char *buf = (char *)malloc(HTTP_BIN_MAX);
    if (!buf) {
        InternetCloseHandle(req);
        InternetCloseHandle(conn);
        InternetCloseHandle(inet);
        return -1;
    }

    size_t total = 0;
    DWORD read = 0;
    while (InternetReadFile(req, buf + total, (DWORD)(HTTP_BIN_MAX - total - 1), &read) && read > 0) {
        total += read;
        if (total >= HTTP_BIN_MAX - 1) {
            break;
        }
    }
    buf[total] = '\0';

    InternetCloseHandle(req);
    InternetCloseHandle(conn);
    InternetCloseHandle(inet);

    *body_out = buf;
    *size_out = total;
    return total > 0 ? 0 : -1;
}

static int http_get_binary(const char *url, unsigned char **data_out, size_t *size_out)
{
    *data_out = NULL;
    *size_out = 0;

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

    unsigned char *buf = (unsigned char *)malloc(HTTP_BIN_MAX);
    if (!buf) {
        InternetCloseHandle(req);
        InternetCloseHandle(inet);
        return -1;
    }

    size_t total = 0;
    DWORD read = 0;
    while (InternetReadFile(req, buf + total, (DWORD)(HTTP_BIN_MAX - total), &read) && read > 0) {
        total += read;
        if (total >= HTTP_BIN_MAX) {
            break;
        }
    }

    InternetCloseHandle(req);
    InternetCloseHandle(inet);

    if (total == 0) {
        free(buf);
        return -1;
    }

    *data_out = buf;
    *size_out = total;
    return 0;
}
#endif

int workshop_preview_cache_dir(char *out, size_t out_size)
{
    if (!out || out_size < 8) {
        return -1;
    }
#ifdef _WIN32
    char base[MAX_PATH];
    if (FAILED(SHGetFolderPathA(NULL, CSIDL_LOCAL_APPDATA, NULL, 0, base))) {
        return -1;
    }
    snprintf(out, out_size, "%s\\DayZServerManager\\previews", base);
    ensure_directory(out);
    /* also ensure parent */
    char parent[DAYZ_MAX_PATH];
    snprintf(parent, sizeof(parent), "%s\\DayZServerManager", base);
    ensure_directory(parent);
    ensure_directory(out);
    return 0;
#else
    (void)out_size;
    return -1;
#endif
}

int workshop_preview_cache_path(const char *workshop_id, char *out, size_t out_size)
{
    char dir[DAYZ_MAX_PATH];
    if (!workshop_id || !workshop_id[0] || workshop_preview_cache_dir(dir, sizeof(dir)) != 0) {
        return -1;
    }
    snprintf(out, out_size, "%s\\%s.jpg", dir, workshop_id);
    return 0;
}

static int parse_published_file_block(const char *block, WorkshopItemDetails *out)
{
    memset(out, 0, sizeof(*out));
    if (json_extract_string(block, "publishedfileid", out->workshop_id, sizeof(out->workshop_id)) != 0) {
        return -1;
    }
    json_extract_string(block, "title", out->title, sizeof(out->title));
    json_extract_string(block, "preview_url", out->preview_url, sizeof(out->preview_url));
    json_extract_string(block, "description", out->description, sizeof(out->description));
    /* Trim description to first paragraph-ish for UI */
    for (char *p = out->description; *p; p++) {
        if (*p == '\r' || *p == '\n') {
            *p = ' ';
        }
    }
    out->ok = out->preview_url[0] != '\0' || out->title[0] != '\0';
    return out->ok ? 0 : -1;
}

int workshop_preview_fetch_details(const char *workshop_id, WorkshopItemDetails *out)
{
    WorkshopItemDetails one;
    memset(&one, 0, sizeof(one));
    strncpy(one.workshop_id, workshop_id, sizeof(one.workshop_id) - 1);
    if (workshop_preview_fetch_details_batch(&one, 1) != 0) {
        return -1;
    }
    *out = one;
    return one.ok ? 0 : -1;
}

int workshop_preview_fetch_details_batch(WorkshopItemDetails *items, int count)
{
    if (!items || count <= 0) {
        return -1;
    }
#ifdef _WIN32
    if (count > 50) {
        count = 50;
    }

    char body[4096];
    int o = snprintf(body, sizeof(body), "itemcount=%d", count);
    for (int i = 0; i < count && o > 0 && o < (int)sizeof(body) - 64; i++) {
        o += snprintf(
            body + o,
            sizeof(body) - (size_t)o,
            "&publishedfileids[%d]=%s",
            i,
            items[i].workshop_id);
    }

    char *json = NULL;
    size_t json_len = 0;
    if (http_post_form(
            "https://api.steampowered.com/ISteamRemoteStorage/GetPublishedFileDetails/v1/",
            body,
            &json,
            &json_len) != 0 ||
        !json) {
        return -1;
    }

    int filled = 0;
    const char *needle = "\"publishedfileid\":\"";
    const char *p = json;
    while ((p = strstr(p, needle)) != NULL) {
        const char *block_start = p;
        /* find previous '{' for this object — walk back a bit */
        const char *brace = p;
        for (int back = 0; back < 80 && brace > json; back++, brace--) {
            if (*brace == '{') {
                block_start = brace;
                break;
            }
        }
        const char *block_end = strchr(p, '}');
        if (!block_end) {
            break;
        }
        size_t blen = (size_t)(block_end - block_start + 1);
        char *block = (char *)malloc(blen + 1);
        if (!block) {
            break;
        }
        memcpy(block, block_start, blen);
        block[blen] = '\0';

        WorkshopItemDetails parsed;
        if (parse_published_file_block(block, &parsed) == 0) {
            for (int i = 0; i < count; i++) {
                if (strcmp(items[i].workshop_id, parsed.workshop_id) == 0) {
                    strncpy(items[i].title, parsed.title, sizeof(items[i].title) - 1);
                    strncpy(items[i].preview_url, parsed.preview_url, sizeof(items[i].preview_url) - 1);
                    strncpy(items[i].description, parsed.description, sizeof(items[i].description) - 1);
                    items[i].ok = true;
                    filled++;
                    break;
                }
            }
        }
        free(block);
        p = block_end + 1;
    }

    free(json);
    return filled > 0 ? 0 : -1;
#else
    (void)count;
    return -1;
#endif
}

int workshop_preview_download(const char *workshop_id, const char *preview_url)
{
    if (!workshop_id || !preview_url || !preview_url[0]) {
        return -1;
    }
#ifdef _WIN32
    char path[DAYZ_MAX_PATH];
    if (workshop_preview_cache_path(workshop_id, path, sizeof(path)) != 0) {
        return -1;
    }

    if (GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES) {
        return 0;
    }

    unsigned char *data = NULL;
    size_t size = 0;
    if (http_get_binary(preview_url, &data, &size) != 0 || !data) {
        return -1;
    }

    FILE *fp = fopen(path, "wb");
    if (!fp) {
        free(data);
        return -1;
    }
    size_t written = fwrite(data, 1, size, fp);
    fclose(fp);
    free(data);
    return written == size ? 0 : -1;
#else
    return -1;
#endif
}

int workshop_preview_ensure(const char *workshop_id, WorkshopItemDetails *details_out)
{
    WorkshopItemDetails d;
    memset(&d, 0, sizeof(d));
    strncpy(d.workshop_id, workshop_id, sizeof(d.workshop_id) - 1);

    char path[DAYZ_MAX_PATH];
    bool have_file = false;
    if (workshop_preview_cache_path(workshop_id, path, sizeof(path)) == 0) {
#ifdef _WIN32
        have_file = GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES;
#endif
    }

    if (workshop_preview_fetch_details(workshop_id, &d) == 0) {
        if (!have_file && d.preview_url[0]) {
            workshop_preview_download(workshop_id, d.preview_url);
        }
    }

    if (details_out) {
        *details_out = d;
    }

#ifdef _WIN32
    if (workshop_preview_cache_path(workshop_id, path, sizeof(path)) == 0 &&
        GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES) {
        return 0;
    }
#endif
    return d.ok ? 0 : -1;
}

#ifdef _WIN32
static HBITMAP wic_load_scaled(const wchar_t *wpath, int max_w, int max_h)
{
    HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    bool com_init = SUCCEEDED(hr) || hr == S_FALSE;

    IWICImagingFactory *factory = NULL;
    hr = CoCreateInstance(
        &CLSID_WICImagingFactory,
        NULL,
        CLSCTX_INPROC_SERVER,
        &IID_IWICImagingFactory,
        (void **)&factory);
    if (FAILED(hr) || !factory) {
        if (com_init && hr != S_FALSE) {
            CoUninitialize();
        }
        return NULL;
    }

    IWICBitmapDecoder *decoder = NULL;
    hr = factory->lpVtbl->CreateDecoderFromFilename(
        factory,
        wpath,
        NULL,
        GENERIC_READ,
        WICDecodeMetadataCacheOnLoad,
        &decoder);
    if (FAILED(hr) || !decoder) {
        factory->lpVtbl->Release(factory);
        if (com_init) {
            CoUninitialize();
        }
        return NULL;
    }

    IWICBitmapFrameDecode *frame = NULL;
    hr = decoder->lpVtbl->GetFrame(decoder, 0, &frame);
    if (FAILED(hr) || !frame) {
        decoder->lpVtbl->Release(decoder);
        factory->lpVtbl->Release(factory);
        if (com_init) {
            CoUninitialize();
        }
        return NULL;
    }

    IWICFormatConverter *converter = NULL;
    hr = factory->lpVtbl->CreateFormatConverter(factory, &converter);
    if (FAILED(hr) || !converter) {
        frame->lpVtbl->Release(frame);
        decoder->lpVtbl->Release(decoder);
        factory->lpVtbl->Release(factory);
        if (com_init) {
            CoUninitialize();
        }
        return NULL;
    }

    hr = converter->lpVtbl->Initialize(
        converter,
        (IWICBitmapSource *)frame,
        &GUID_WICPixelFormat32bppPBGRA,
        WICBitmapDitherTypeNone,
        NULL,
        0.0,
        WICBitmapPaletteTypeCustom);
    if (FAILED(hr)) {
        converter->lpVtbl->Release(converter);
        frame->lpVtbl->Release(frame);
        decoder->lpVtbl->Release(decoder);
        factory->lpVtbl->Release(factory);
        if (com_init) {
            CoUninitialize();
        }
        return NULL;
    }

    UINT width = 0;
    UINT height = 0;
    converter->lpVtbl->GetSize(converter, &width, &height);
    if (width == 0 || height == 0) {
        converter->lpVtbl->Release(converter);
        frame->lpVtbl->Release(frame);
        decoder->lpVtbl->Release(decoder);
        factory->lpVtbl->Release(factory);
        if (com_init) {
            CoUninitialize();
        }
        return NULL;
    }

    UINT dst_w = width;
    UINT dst_h = height;
    if (max_w > 0 && max_h > 0 && ((int)width > max_w || (int)height > max_h)) {
        double sx = (double)max_w / (double)width;
        double sy = (double)max_h / (double)height;
        double s = sx < sy ? sx : sy;
        dst_w = (UINT)(width * s);
        dst_h = (UINT)(height * s);
        if (dst_w < 1) {
            dst_w = 1;
        }
        if (dst_h < 1) {
            dst_h = 1;
        }
    }

    IWICBitmapScaler *scaler = NULL;
    IWICBitmapSource *source = (IWICBitmapSource *)converter;
    if (dst_w != width || dst_h != height) {
        hr = factory->lpVtbl->CreateBitmapScaler(factory, &scaler);
        if (SUCCEEDED(hr) && scaler) {
            hr = scaler->lpVtbl->Initialize(
                scaler,
                (IWICBitmapSource *)converter,
                dst_w,
                dst_h,
                WICBitmapInterpolationModeFant);
            if (SUCCEEDED(hr)) {
                source = (IWICBitmapSource *)scaler;
            }
        }
    }

    BITMAPINFO bmi;
    ZeroMemory(&bmi, sizeof(bmi));
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = (LONG)dst_w;
    bmi.bmiHeader.biHeight = -(LONG)dst_h;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    void *bits = NULL;
    HDC screen = GetDC(NULL);
    HBITMAP hbmp = CreateDIBSection(screen, &bmi, DIB_RGB_COLORS, &bits, NULL, 0);
    ReleaseDC(NULL, screen);

    if (hbmp && bits) {
        UINT stride = dst_w * 4;
        hr = source->lpVtbl->CopyPixels(source, NULL, stride, stride * dst_h, (BYTE *)bits);
        if (FAILED(hr)) {
            DeleteObject(hbmp);
            hbmp = NULL;
        }
    }

    if (scaler) {
        scaler->lpVtbl->Release(scaler);
    }
    converter->lpVtbl->Release(converter);
    frame->lpVtbl->Release(frame);
    decoder->lpVtbl->Release(decoder);
    factory->lpVtbl->Release(factory);
    if (com_init) {
        CoUninitialize();
    }
    return hbmp;
}

HBITMAP workshop_preview_load_bitmap(const char *path, int max_w, int max_h)
{
    if (!path || !path[0]) {
        return NULL;
    }
    wchar_t wpath[MAX_PATH];
    if (MultiByteToWideChar(CP_ACP, 0, path, -1, wpath, MAX_PATH) <= 0) {
        return NULL;
    }
    return wic_load_scaled(wpath, max_w, max_h);
}

HBITMAP workshop_preview_load_for_id(
    const char *workshop_id,
    int max_w,
    int max_h,
    WorkshopItemDetails *details_out)
{
    workshop_preview_ensure(workshop_id, details_out);
    char path[DAYZ_MAX_PATH];
    if (workshop_preview_cache_path(workshop_id, path, sizeof(path)) != 0) {
        return NULL;
    }
    if (GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES) {
        return NULL;
    }
    return workshop_preview_load_bitmap(path, max_w, max_h);
}
#endif
