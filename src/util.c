#include "dayz_server.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#include <io.h>
#include <process.h>
#include <windows.h>
#define PATH_SEP '\\'
#define mkdir(path, mode) _mkdir(path)
#else
#include <sys/stat.h>
#include <unistd.h>
#define PATH_SEP '/'
#endif

void path_normalize(char *path)
{
    for (char *p = path; *p; p++) {
        if (*p == '/') {
            *p = PATH_SEP;
        }
    }
    size_t len = strlen(path);
    while (len > 0 && (path[len - 1] == PATH_SEP || path[len - 1] == '/')) {
        path[--len] = '\0';
    }
}

void path_join(char *out, size_t out_size, const char *a, const char *b)
{
    snprintf(out, out_size, "%s%c%s", a, PATH_SEP, b);
    path_normalize(out);
}

int ensure_directory(const char *path)
{
    char tmp[DAYZ_MAX_PATH];
    strncpy(tmp, path, sizeof(tmp) - 1);
    tmp[sizeof(tmp) - 1] = '\0';
    path_normalize(tmp);

    for (char *p = tmp + 1; *p; p++) {
        if (*p == PATH_SEP) {
            *p = '\0';
            if (mkdir(tmp, 0755) != 0) {
#ifdef _WIN32
                if (GetLastError() != ERROR_ALREADY_EXISTS) {
                    return -1;
                }
#else
                if (access(tmp, F_OK) != 0) {
                    return -1;
                }
#endif
            }
            *p = PATH_SEP;
        }
    }
    if (mkdir(tmp, 0755) != 0) {
#ifdef _WIN32
        if (GetLastError() != ERROR_ALREADY_EXISTS) {
            return -1;
        }
#else
        if (access(tmp, F_OK) != 0) {
            return -1;
        }
#endif
    }
    return 0;
}

void log_info(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    printf("[INFO] ");
    vprintf(fmt, args);
    printf("\n");
    va_end(args);
}

void log_error(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    fprintf(stderr, "[ERROR] ");
    vfprintf(stderr, fmt, args);
    fprintf(stderr, "\n");
    va_end(args);
}

int run_command(const char *cmd)
{
    log_info("Running: %s", cmd);
#ifdef _WIN32
    int result = system(cmd);
    return result;
#else
    return system(cmd);
#endif
}
