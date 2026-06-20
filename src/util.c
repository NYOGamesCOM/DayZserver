#include "dayz_server.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#include <io.h>
#include <process.h>
#include <tlhelp32.h>
#define PATH_SEP '\\'
#define mkdir(path, mode) _mkdir(path)
#ifndef CREATE_NO_WINDOW
#define CREATE_NO_WINDOW 0x08000000
#endif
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

static void (*g_log_fn)(const char *line, int is_error, void *userdata) = NULL;
static void *g_log_userdata = NULL;

void app_set_log_callback(void (*fn)(const char *line, int is_error, void *userdata), void *userdata)
{
    g_log_fn = fn;
    g_log_userdata = userdata;
}

static void log_emit(const char *prefix, const char *fmt, va_list args, int is_error)
{
    char body[DAYZ_MAX_LINE];
    vsnprintf(body, sizeof(body), fmt, args);

    char line[DAYZ_MAX_LINE + 32];
    snprintf(line, sizeof(line), "%s%s", prefix, body);

    if (g_log_fn) {
        g_log_fn(line, is_error, g_log_userdata);
    } else {
        if (is_error) {
            fprintf(stderr, "%s\n", line);
        } else {
            printf("%s\n", line);
        }
    }
}

void log_info(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    log_emit("[INFO] ", fmt, args, 0);
    va_end(args);
}

void log_error(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    log_emit("[ERROR] ", fmt, args, 1);
    va_end(args);
}

#ifdef _WIN32
static int run_hidden_process(char *cmdline, const char *work_dir)
{
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    ZeroMemory(&pi, sizeof(pi));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;

    if (!CreateProcessA(NULL, cmdline, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, work_dir, &si, &pi)) {
        return -1;
    }

    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD exit_code = 1;
    GetExitCodeProcess(pi.hProcess, &exit_code);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return (int)exit_code;
}

int win_remove_junction(const char *path)
{
    if (GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES) {
        return 0;
    }
    return RemoveDirectoryA(path) ? 0 : -1;
}

int win_create_junction(const char *junction, const char *target)
{
    char cmdline[DAYZ_MAX_PATH * 3];
    snprintf(cmdline, sizeof(cmdline), "cmd /c mklink /J \"%s\" \"%s\"", junction, target);
    return run_hidden_process(cmdline, NULL);
}
#endif

bool win_process_running(const char *exe_name)
{
#ifdef _WIN32
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) {
        return false;
    }

    PROCESSENTRY32 pe;
    pe.dwSize = sizeof(pe);
    bool running = false;

    if (Process32First(snap, &pe)) {
        do {
            if (_stricmp(pe.szExeFile, exe_name) == 0) {
                running = true;
                break;
            }
        } while (Process32Next(snap, &pe));
    }

    CloseHandle(snap);
    return running;
#else
    (void)exe_name;
    return false;
#endif
}

int run_command(const char *cmd)
{
#ifdef _WIN32
    char cmdline[DAYZ_MAX_PATH * 4];
    snprintf(cmdline, sizeof(cmdline), "cmd /c %s", cmd);
    return run_hidden_process(cmdline, NULL);
#else
    log_info("Running: %s", cmd);
    return system(cmd);
#endif
}

int run_process(const char *exe, const char *args, const char *work_dir)
{
#ifdef _WIN32
    char cmdline[DAYZ_MAX_PATH * 4];
    int n = snprintf(cmdline, sizeof(cmdline), "\"%s\" %s", exe, args);
    if (n <= 0 || n >= (int)sizeof(cmdline)) {
        log_error("Command line too long");
        return -1;
    }

    return run_hidden_process(cmdline, work_dir);
#else
    log_info("Running: \"%s\" %s", exe, args);
    char cmd[DAYZ_MAX_PATH * 4];
    snprintf(cmd, sizeof(cmd), "\"%s\" %s", exe, args);
    (void)work_dir;
    return system(cmd);
#endif
}
