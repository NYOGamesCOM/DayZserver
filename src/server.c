#include "dayz_server.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#ifndef CREATE_NO_WINDOW
#define CREATE_NO_WINDOW 0x08000000
#endif
#endif

extern int run_command(const char *cmd);

#ifdef _WIN32
static DWORD g_managed_server_pid = 0;
static FILETIME g_server_launch_time;

static bool server_pid_alive(DWORD pid)
{
    if (pid == 0) {
        return false;
    }
    HANDLE proc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!proc) {
        return false;
    }
    DWORD exit_code = 0;
    bool alive = GetExitCodeProcess(proc, &exit_code) && exit_code == STILL_ACTIVE;
    CloseHandle(proc);
    return alive;
}
#endif

#ifdef _WIN32
static bool file_exists(const char *path)
{
    return GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES;
}
#else
static bool file_exists(const char *path)
{
    FILE *fp = fopen(path, "r");
    if (fp) {
        fclose(fp);
        return true;
    }
    return false;
}
#endif

static int server_copy_if_missing(const char *src, const char *dst)
{
    if (file_exists(dst)) {
        return 0;
    }
#ifdef _WIN32
    if (!CopyFileA(src, dst, FALSE)) {
        return -1;
    }
    return 0;
#else
    FILE *in = fopen(src, "rb");
    FILE *out = fopen(dst, "wb");
    if (!in || !out) {
        if (in) {
            fclose(in);
        }
        if (out) {
            fclose(out);
        }
        return -1;
    }
    char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), in)) > 0) {
        if (fwrite(buf, 1, n, out) != n) {
            fclose(in);
            fclose(out);
            return -1;
        }
    }
    fclose(in);
    fclose(out);
    return 0;
#endif
}

static bool server_mod_workshop_disabled(const ModList *list, const char *workshop_id)
{
    int i;

    if (!list || !workshop_id || !workshop_id[0]) {
        return true;
    }
    for (i = 0; i < list->count; i++) {
        if (strcmp(list->entries[i].workshop_id, workshop_id) == 0) {
            return !list->entries[i].enabled;
        }
    }
    return true;
}

static int server_deploy_pvez_config(const ServerConfig *cfg, const ModList *list)
{
    char template_dir[DAYZ_MAX_PATH];
    char dest_dir[DAYZ_MAX_PATH];
    char profiles[DAYZ_MAX_PATH];

    if (server_mod_workshop_disabled(list, "2831742849")) {
        return 0;
    }

    snprintf(
        template_dir,
        sizeof(template_dir),
        "%s%c..%cconfig%cpvez",
        cfg->root,
        '\\',
        '\\',
        '\\');
    path_normalize(template_dir);
    path_join(profiles, sizeof(profiles), cfg->root, "profiles");
    path_join(dest_dir, sizeof(dest_dir), profiles, "PVEZ_Config");
    ensure_directory(profiles);
    ensure_directory(dest_dir);

    static const char *files[] = {
        "PVEZ_Config.json",
        "PVEZ_Zones.json",
        "Admins.txt",
        NULL
    };

    int deployed = 0;
    for (int i = 0; files[i]; i++) {
        char src[DAYZ_MAX_PATH];
        char dst[DAYZ_MAX_PATH];
        path_join(src, sizeof(src), template_dir, files[i]);
        path_join(dst, sizeof(dst), dest_dir, files[i]);
        if (!file_exists(src)) {
            continue;
        }
        bool existed = file_exists(dst);
        if (server_copy_if_missing(src, dst) == 0 && !existed && file_exists(dst)) {
            deployed++;
        }
    }

    if (deployed > 0) {
        log_info(
            "Deployed %d PVEZ config file(s) — PvE map with PvP at military zones (edit server\\profiles\\PVEZ_Config)",
            deployed);
    }
    return 0;
}

static int server_deploy_roleplay_config(const ServerConfig *cfg)
{
    char script[DAYZ_MAX_PATH];
    snprintf(
        script,
        sizeof(script),
        "%s%c..%cscripts%cdeploy-roleplay-config.ps1",
        cfg->root,
        '\\',
        '\\',
        '\\');
    path_normalize(script);

    if (!file_exists(script)) {
        log_info("Roleplay deploy script not found (optional): %s", script);
        return 0;
    }

    char cmd[DAYZ_MAX_PATH + 64];
    snprintf(
        cmd,
        sizeof(cmd),
        "powershell -NoProfile -ExecutionPolicy Bypass -File \"%s\"",
        script);
    log_info("Deploying roleplay economy, traders, mission CE, and rules...");
    if (run_command(cmd) != 0) {
        return -1;
    }
    log_info("Roleplay config deployed (see server\\RULES.txt)");
    return 0;
}

bool server_is_installed(const ServerConfig *cfg)
{
    char exe_path[DAYZ_MAX_PATH];
    path_join(exe_path, sizeof(exe_path), cfg->root, "DayZServer_x64.exe");
    return file_exists(exe_path);
}

int server_prepare(const ServerConfig *cfg, const ModList *list)
{
    if (server_write_cfg(cfg, list) != 0) {
        return -1;
    }
    if (server_write_start_script(cfg, list) != 0) {
        return -1;
    }
    if (server_write_join_reference(cfg, list) != 0) {
        return -1;
    }
    if (server_deploy_pvez_config(cfg, list) != 0) {
        return -1;
    }
    if (server_deploy_roleplay_config(cfg) != 0) {
        log_error("Roleplay deploy had issues — see scripts\\deploy-roleplay-config.ps1");
    }
    if (server_write_client_play_script(cfg, list) != 0) {
        log_error("Could not write PLAY_LOCAL.bat — install DayZ from Steam on this PC");
    }
    return 0;
}

int server_write_join_reference(const ServerConfig *cfg, const ModList *list)
{
    char path[DAYZ_MAX_PATH];
    path_join(path, sizeof(path), cfg->root, "JOIN_INFO.txt");

    FILE *fp = fopen(path, "w");
    if (!fp) {
        return -1;
    }

    char mod_string[DAYZ_MAX_LINE];
    mods_build_launch_string(list, mod_string, sizeof(mod_string));

    fprintf(fp, "DayZ Server — how to join\n");
    fprintf(fp, "========================\n\n");
    fprintf(fp, "RECOMMENDED: double-click PLAY_LOCAL.bat next to DayZServerManager.exe\n");
    fprintf(fp, "It launches DayZ with the exact server mod list and connects to 127.0.0.1:%d.\n", cfg->port);
    fprintf(fp, "The DayZ Launcher Direct Connect button often does NOTHING with many mods.\n\n");
    fprintf(fp, "Launcher fallback (if PLAY_LOCAL.bat fails):\n");
    fprintf(fp, "  PARAMETERS tab -> Server IP 127.0.0.1, Port %d -> PLAY\n", cfg->port);
    fprintf(fp, "  Enable every server mod on the MODS tab first.\n\n");
    fprintf(fp, "Do NOT use the LAN tab for local servers.\n\n");
    fprintf(fp, "Firewall: allow UDP %d through %d and query port %d\n\n",
        cfg->port, cfg->port + 3, cfg->steam_query_port);
    fprintf(fp, "Launcher tip: if mod list shows empty, use Direct Connect above\n");
    fprintf(fp, "after subscribing to the same mods in Steam Workshop.\n");
    fprintf(fp, "With many mods the launcher may show \"can't transmit all data\".\n\n");
    fprintf(fp, "Server -mod= string:\n%s\n\n", mod_string[0] ? mod_string : "(none)");
    fprintf(fp, "Workshop IDs (enabled + linked):\n");

    int count = 0;
    for (int i = 0; i < list->count; i++) {
        if (!list->entries[i].enabled || !list->entries[i].installed) {
            continue;
        }
        fprintf(fp, "  %s  (%s)\n", list->entries[i].workshop_id, list->entries[i].folder);
        count++;
    }
    if (count == 0) {
        fprintf(fp, "  (no linked mods)\n");
    }

    char rules_src[DAYZ_MAX_PATH];
    snprintf(
        rules_src,
        sizeof(rules_src),
        "%s%c..%cconfig%croleplay%cRULES.txt",
        cfg->root,
        '\\',
        '\\',
        '\\',
        '\\');
    path_normalize(rules_src);
    if (file_exists(rules_src)) {
        fprintf(fp, "\nROLEPLAY\n");
        fprintf(fp, "========\n");
        fprintf(fp, "Server rules: RULES.txt in this folder (also deployed on each Start).\n");
        fprintf(fp, "Green Mountain traders (~3700 / 5990): Marie, Kevin, Bob, John, Pablo (TraderPlus).\n");
        fprintf(fp, "Economy: TraderPlus bank/ATM. Full PvP — safe zones only at trader hubs.\n");
    }

    fclose(fp);
    log_info("Wrote %s", path);
    return 0;
}

static void server_write_play_batch(
    FILE *fp,
    const ServerConfig *cfg,
    const char *client_root,
    const char *mod_abs,
    int mod_count)
{
    char be_path[DAYZ_MAX_PATH];
    path_join(be_path, sizeof(be_path), client_root, "DayZ_BE.exe");

    fprintf(fp, "@echo off\r\n");
    fprintf(fp, "title Join %s\r\n", cfg->hostname);
    fprintf(fp, "cd /d \"%s\"\r\n", client_root);
    fprintf(fp, "echo.\r\n");
    fprintf(fp, "echo Connecting to 127.0.0.1:%d with %d server mods...\r\n", cfg->port, mod_count);
    fprintf(fp, "echo Close DayZ completely before continuing (check system tray).\r\n");
    fprintf(fp, "echo.\r\n");
    fprintf(fp, "pause\r\n");
    fprintf(fp, "start \"\" \"%s\" 0 1 1 -exe DayZ_x64.exe \"-mod=%s\" -connect=127.0.0.1 -port=%d\r\n",
        be_path, mod_abs, cfg->port);
}

int server_write_client_play_script(const ServerConfig *cfg, const ModList *list)
{
    char client_root[DAYZ_MAX_PATH];
    if (!steam_local_find_dayz_client(client_root, sizeof(client_root))) {
        return -1;
    }

    char mod_abs[DAYZ_MAX_LINE];
    if (mods_build_launch_string_with_root(list, cfg->root, mod_abs, sizeof(mod_abs)) != 0) {
        return -1;
    }
    int mod_count = mods_count_launch_ready(list);

    char play_server[DAYZ_MAX_PATH];
    char play_project[DAYZ_MAX_PATH];
    path_join(play_server, sizeof(play_server), cfg->root, "PLAY_LOCAL.bat");
    snprintf(play_project, sizeof(play_project), "%s%c..%cPLAY_LOCAL.bat", cfg->root, '\\', '\\');
    path_normalize(play_project);

    FILE *fp = fopen(play_server, "w");
    if (!fp) {
        return -1;
    }
    server_write_play_batch(fp, cfg, client_root, mod_abs, mod_count);
    fclose(fp);

    fp = fopen(play_project, "w");
    if (fp) {
        server_write_play_batch(fp, cfg, client_root, mod_abs, mod_count);
        fclose(fp);
        log_info("Wrote PLAY_LOCAL.bat (project root and server folder)");
    } else {
        log_info("Wrote %s", play_server);
    }
    return 0;
}

int server_write_cfg(const ServerConfig *cfg, const ModList *list)
{
    char cfg_path[DAYZ_MAX_PATH];
    path_join(cfg_path, sizeof(cfg_path), cfg->root, "serverDZ.cfg");

    FILE *fp = fopen(cfg_path, "w");
    if (!fp) {
        log_error("Could not write %s", cfg_path);
        return -1;
    }

    char mod_string[DAYZ_MAX_LINE];
    mods_build_launch_string(list, mod_string, sizeof(mod_string));

    fprintf(fp, "// Generated by DayZ Server Manager (C)\n");
    fprintf(fp, "hostname = \"%s\";\n", cfg->hostname);
    fprintf(fp, "password = \"%s\";\n", cfg->password);
    fprintf(fp, "passwordAdmin = \"%s\";\n", cfg->admin_password);
    fprintf(fp, "maxPlayers = %d;\n", cfg->max_players);
    fprintf(fp, "verifySignatures = %d;\n", cfg->verify_signatures);
    fprintf(fp, "forceSameBuild = %d;\n", cfg->force_same_build);
    fprintf(fp, "disableVoN = %d;\n", cfg->disable_von);
    fprintf(fp, "vonCodecQuality = %d;\n", cfg->von_codec_quality);
    fprintf(fp, "disable3rdPerson = %d;\n", cfg->disable_3rd_person);
    fprintf(fp, "disableCrosshair = %d;\n", cfg->disable_crosshair);
    fprintf(fp, "disablePersonalLight = %d;\n", cfg->disable_personal_light);
    fprintf(fp, "lightingConfig = %d;\n", cfg->lighting_config);
    fprintf(fp, "serverTime=\"%s\";\n", cfg->server_time);
    fprintf(fp, "serverTimeAcceleration=%.1f;\n", cfg->time_acceleration);
    fprintf(fp, "serverNightTimeAcceleration=%.1f;\n", cfg->night_time_acceleration);
    fprintf(fp, "serverTimePersistent=%d;\n", cfg->time_persistent);
    fprintf(fp, "guaranteedUpdates=1;\n");
    fprintf(fp, "loginQueueConcurrentPlayers=5;\n");
    fprintf(fp, "loginQueueMaxPlayers=500;\n");
    fprintf(fp, "instanceId = 1;\n");
    fprintf(fp, "storageAutoFix = %d;\n", cfg->storage_autofix);
    fprintf(fp, "steamQueryPort=%d;\n", cfg->steam_query_port);
    fprintf(fp, "steamProtocolMaxDataSize=4096;\n");
    fprintf(fp, "motd[] = {\n");
    fprintf(fp, "  \"%s\",\n", cfg->motd_line1);
    fprintf(fp, "  \"%s\",\n", cfg->motd_line2);
    fprintf(fp, "  \"%s\"\n", cfg->motd_line3);
    fprintf(fp, "};\n");
    fprintf(fp, "motdInterval=%d;\n", cfg->motd_interval);
    if (cfg->vpp_disable_password) {
        fprintf(fp, "vppDisablePassword = 1;\n");
    }
    fprintf(fp, "\n");
    fprintf(fp, "class Missions\n");
    fprintf(fp, "{\n");
    fprintf(fp, "    class DayZ\n");
    fprintf(fp, "    {\n");
    fprintf(fp, "        template=\"%s\";\n", cfg->mission_template);
    fprintf(fp, "    };\n");
    fprintf(fp, "};\n");

    fclose(fp);
    log_info("Wrote serverDZ.cfg");
    (void)mod_string;
    return 0;
}

int server_write_start_script(const ServerConfig *cfg, const ModList *list)
{
    char bat_path[DAYZ_MAX_PATH];
    char mgr_bat_path[DAYZ_MAX_PATH];
    char exe_path[DAYZ_MAX_PATH];
    char profiles[DAYZ_MAX_PATH];
    char mod_string[DAYZ_MAX_LINE];

    path_join(bat_path, sizeof(bat_path), cfg->root, "start_server.bat");
    path_join(mgr_bat_path, sizeof(mgr_bat_path), cfg->root, "start_server_manager.bat");
    path_join(exe_path, sizeof(exe_path), cfg->root, "DayZServer_x64.exe");
    path_join(profiles, sizeof(profiles), cfg->root, "profiles");

    char cfg_path[DAYZ_MAX_PATH];
    char be_path[DAYZ_MAX_PATH];
    path_join(cfg_path, sizeof(cfg_path), cfg->root, "serverDZ.cfg");
    path_join(be_path, sizeof(be_path), cfg->root, "battleye");

    ensure_directory(profiles);
    if (mods_build_launch_string_with_root(list, cfg->root, mod_string, sizeof(mod_string)) != 0) {
        return -1;
    }

    FILE *fp = fopen(bat_path, "w");
    if (!fp) {
        return -1;
    }

    fprintf(fp, "@echo off\n");
    fprintf(fp, "title DayZ Modded Server\n");
    fprintf(fp, "cd /d \"%s\"\n", cfg->root);
    fprintf(fp, "echo Server root: %s\n", cfg->root);
    fprintf(fp, "echo Starting DayZ server with mods...\n");
    fprintf(fp, "echo Mods: %s\n", mod_string);
    fprintf(fp, "echo.\n");
    fprintf(fp, "\"%s\" ^\n", exe_path);
    fprintf(fp, "  -config=%s ^\n", cfg_path);
    fprintf(fp, "  -port=%d ^\n", cfg->port);
    fprintf(fp, "  -steamQueryPort=%d ^\n", cfg->steam_query_port);
    fprintf(fp, "  -profiles=%s ^\n", profiles);
    fprintf(fp, "  \"-mod=%s\" ^\n", mod_string);
    fprintf(fp, "  -bepath=%s ^\n", be_path);
    fprintf(fp, "  -cpuCount=%d ^\n", cfg->cpu_count);
    fprintf(fp, "  -dologs ^\n");
    fprintf(fp, "  -adminlog ^\n");
    fprintf(fp, "  -netlog ^\n");
    fprintf(fp, "  -noPause ^\n");
    fprintf(fp, "  -freezecheck\n");
    fprintf(fp, "pause\n");
    fclose(fp);

    fp = fopen(mgr_bat_path, "w");
    if (!fp) {
        log_error("Could not write %s", mgr_bat_path);
        return -1;
    }
    fprintf(fp, "@echo off\r\n");
    fprintf(fp, "cd /d \"%s\"\r\n", cfg->root);
    fprintf(fp, "start \"DayZServer\" /D \"%s\" \"%s\" \"-mod=%s\" -config=%s -port=%d -steamQueryPort=%d -profiles=%s -bepath=%s -cpuCount=%d -dologs -adminlog -netlog -noPause -freezecheck\r\n",
        cfg->root,
        exe_path,
        mod_string,
        cfg_path,
        cfg->port,
        cfg->steam_query_port,
        profiles,
        be_path,
        cfg->cpu_count);
    fclose(fp);

    log_info("Wrote start_server.bat and start_server_manager.bat");
    return 0;
}

#ifdef _WIN32
static bool server_wait_running(DWORD timeout_ms)
{
    DWORD start = GetTickCount();
    while (GetTickCount() - start < timeout_ms) {
        if (win_process_running("DayZServer_x64.exe")) {
            return true;
        }
        Sleep(300);
    }
    return false;
}

static void server_log_latest_crash(const ServerConfig *cfg)
{
    char profiles[DAYZ_MAX_PATH];
    char search[DAYZ_MAX_PATH];
    path_join(profiles, sizeof(profiles), cfg->root, "profiles");
    path_join(search, sizeof(search), profiles, "crash_*.log");

    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(search, &fd);
    if (h == INVALID_HANDLE_VALUE) {
        return;
    }

    FILETIME newest = fd.ftLastWriteTime;
    char newest_path[DAYZ_MAX_PATH];
    path_join(newest_path, sizeof(newest_path), profiles, fd.cFileName);

    while (FindNextFileA(h, &fd)) {
        if (CompareFileTime(&fd.ftLastWriteTime, &newest) > 0) {
            newest = fd.ftLastWriteTime;
            path_join(newest_path, sizeof(newest_path), profiles, fd.cFileName);
        }
    }
    FindClose(h);

    FILE *fp = fopen(newest_path, "r");
    if (!fp) {
        return;
    }

    char line[DAYZ_MAX_LINE];
    char summary[DAYZ_MAX_LINE];
    summary[0] = '\0';
    while (fgets(line, sizeof(line), fp)) {
        size_t len = strlen(line);
        while (len > 0 && (line[len - 1] == '\r' || line[len - 1] == '\n' || line[len - 1] == ' ')) {
            line[--len] = '\0';
        }
        if (line[0] == '\0') {
            continue;
        }
        if (strstr(line, "Can't compile") != NULL ||
            strstr(line, "Unknown type") != NULL ||
            strstr(line, "ERROR") != NULL) {
            strncpy(summary, line, sizeof(summary) - 1);
            summary[sizeof(summary) - 1] = '\0';
            break;
        }
    }
    fclose(fp);

    if (summary[0] != '\0') {
        log_error("Latest crash log: %s", summary);
        log_info("Full log: %s", newest_path);
    }
}

static int server_wait_for_stable(DWORD min_alive_ms, DWORD timeout_ms)
{
    if (!server_wait_running(20000)) {
        log_error("Server process did not appear within 20 seconds");
        return -1;
    }

    DWORD start = GetTickCount();
    while (GetTickCount() - start < timeout_ms) {
        if (!win_process_running("DayZServer_x64.exe")) {
            log_error("Server exited during startup - check profiles\\DayZServer_x64_*.RPT");
            log_info("Tip: close DayZ Launcher before starting, or wait longer after Stop");
            return -1;
        }
        if (GetTickCount() - start >= min_alive_ms) {
            return 0;
        }
        Sleep(500);
    }

    return win_process_running("DayZServer_x64.exe") ? 0 : -1;
}

static int server_validate_layout(const ServerConfig *cfg)
{
    char path[DAYZ_MAX_PATH];

    log_info("Server root: %s", cfg->root);

    path_join(path, sizeof(path), cfg->root, "DayZServer_x64.exe");
    if (GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES) {
        log_error("Missing %s", path);
        return -1;
    }

    path_join(path, sizeof(path), cfg->root, "serverDZ.cfg");
    if (GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES) {
        log_error("Missing %s", path);
        return -1;
    }

    path_join(path, sizeof(path), cfg->root, "battleye");
    if (GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES) {
        log_error("Missing BattlEye folder: %s", path);
        return -1;
    }

    path_join(path, sizeof(path), cfg->root, "mpmissions\\dayzOffline.chernarusplus");
    if (GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES) {
        log_error("Missing mission folder: %s", path);
        return -1;
    }

    path_join(path, sizeof(path), cfg->root, "keys");
    if (GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES) {
        log_error("Missing mod keys folder: %s", path);
        return -1;
    }

    return 0;
}

static int server_format_launch_cmd(
    const ServerConfig *cfg,
    const char *mod_string,
    char *cmdline,
    size_t cmdline_size)
{
    char exe_path[DAYZ_MAX_PATH];
    char cfg_path[DAYZ_MAX_PATH];
    char profiles_path[DAYZ_MAX_PATH];
    char be_path[DAYZ_MAX_PATH];

    path_join(exe_path, sizeof(exe_path), cfg->root, "DayZServer_x64.exe");
    path_join(cfg_path, sizeof(cfg_path), cfg->root, "serverDZ.cfg");
    path_join(profiles_path, sizeof(profiles_path), cfg->root, "profiles");
    path_join(be_path, sizeof(be_path), cfg->root, "battleye");
    ensure_directory(profiles_path);

    int n = snprintf(
        cmdline,
        cmdline_size,
        "\"%s\" \"-mod=%s\" -config=%s -port=%d -steamQueryPort=%d "
        "-profiles=%s -bepath=%s -cpuCount=%d -dologs -adminlog -netlog -noPause -freezecheck",
        exe_path,
        mod_string,
        cfg_path,
        cfg->port,
        cfg->steam_query_port,
        profiles_path,
        be_path,
        cfg->cpu_count);
    if (n < 0 || n >= (int)cmdline_size) {
        log_error("Launch command too long");
        return -1;
    }

    log_info("Config file: %s", cfg_path);
    log_info("Profiles dir: %s", profiles_path);
    log_info("BattlEye dir: %s", be_path);
    log_info("Mod load order: %s", mod_string);
    log_info("Launch cmd: %s", cmdline);
    return 0;
}

static int server_launch_process(const ServerConfig *cfg, const char *mod_string)
{
    char cmdline[DAYZ_MAX_LINE * 2];

    if (server_validate_layout(cfg) != 0) {
        log_error("Server folder layout is incomplete — run Install / Update in the manager");
        return -1;
    }

    if (server_format_launch_cmd(cfg, mod_string, cmdline, sizeof(cmdline)) != 0) {
        return -1;
    }

    if (cfg->show_server_console) {
        log_info("Launching DayZServer_x64.exe with console window (minimized in taskbar)");
    } else {
        log_info("Launching DayZServer_x64.exe hidden (enable show_server_console=1 in config to show console)");
    }

    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    ZeroMemory(&pi, sizeof(pi));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;

    DWORD create_flags = CREATE_NEW_PROCESS_GROUP;
    if (cfg->show_server_console) {
        si.wShowWindow = SW_SHOWMINNOACTIVE;
    } else {
        si.wShowWindow = SW_HIDE;
        create_flags |= CREATE_NO_WINDOW;
    }

    if (!CreateProcessA(
            NULL,
            cmdline,
            NULL,
            NULL,
            FALSE,
            create_flags,
            NULL,
            cfg->root,
            &si,
            &pi)) {
        log_error("Failed to start server (error %lu)", GetLastError());
        return -1;
    }

    g_managed_server_pid = pi.dwProcessId;
    GetSystemTimeAsFileTime(&g_server_launch_time);

    DWORD wait = WaitForSingleObject(pi.hProcess, 8000);
    if (wait == WAIT_OBJECT_0) {
        DWORD exit_code = 1;
        GetExitCodeProcess(pi.hProcess, &exit_code);
        log_error("Server exited within 8 seconds (code %lu)", (unsigned long)exit_code);
        server_log_latest_crash(cfg);
        g_managed_server_pid = 0;
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
        return -1;
    }

    log_info("Server process started (PID %lu)", (unsigned long)pi.dwProcessId);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return 0;
}
#endif

static bool server_tail_contains(const char *path, const char *needle)
{
    FILE *fp = fopen(path, "rb");
    if (!fp) {
        return false;
    }
    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return false;
    }
    long size = ftell(fp);
    if (size <= 0) {
        fclose(fp);
        return false;
    }
    long read_at = size > 16384 ? size - 16384 : 0;
    if (fseek(fp, read_at, SEEK_SET) != 0) {
        fclose(fp);
        return false;
    }
    char tail[16384 + 1];
    size_t got = fread(tail, 1, sizeof(tail) - 1, fp);
    fclose(fp);
    tail[got] = '\0';
    return strstr(tail, needle) != NULL;
}

static bool server_newest_profile_log_contains(
    const char *profiles,
    const char *pattern,
    const char *needle,
    const FILETIME *not_before,
    bool scan_from_start)
{
    char search[DAYZ_MAX_PATH];
    path_join(search, sizeof(search), profiles, pattern);

    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(search, &fd);
    if (h == INVALID_HANDLE_VALUE) {
        return false;
    }

    bool have_best = false;
    FILETIME best_time;
    char newest_path[DAYZ_MAX_PATH];

    do {
        if (not_before && CompareFileTime(&fd.ftCreationTime, not_before) < 0) {
            continue;
        }
        if (!have_best || CompareFileTime(&fd.ftCreationTime, &best_time) > 0) {
            best_time = fd.ftCreationTime;
            path_join(newest_path, sizeof(newest_path), profiles, fd.cFileName);
            have_best = true;
        }
    } while (FindNextFileA(h, &fd));

    FindClose(h);

    if (!have_best) {
        return false;
    }

    FILE *fp = fopen(newest_path, "rb");
    if (!fp) {
        return false;
    }
    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return false;
    }
    long size = ftell(fp);
    if (size <= 0) {
        fclose(fp);
        return false;
    }

    char buf[524288 + 1];
    long read_at = 0;
    long read_len = size;
    if (scan_from_start) {
        if (size > (long)sizeof(buf) - 1) {
            read_len = (long)sizeof(buf) - 1;
        }
    } else if (size > (long)sizeof(buf) - 1) {
        read_at = size - (long)sizeof(buf) + 1;
        read_len = (long)sizeof(buf) - 1;
    }

    if (fseek(fp, read_at, SEEK_SET) != 0) {
        fclose(fp);
        return false;
    }
    size_t got = fread(buf, 1, (size_t)read_len, fp);
    fclose(fp);
    buf[got] = '\0';
    return strstr(buf, needle) != NULL;
}

static long server_newest_profile_log_size(const char *profiles, const char *pattern, const FILETIME *not_before)
{
    char search[DAYZ_MAX_PATH];
    path_join(search, sizeof(search), profiles, pattern);

    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(search, &fd);
    if (h == INVALID_HANDLE_VALUE) {
        return 0;
    }

    bool have_best = false;
    FILETIME best_time;
    char newest_path[DAYZ_MAX_PATH];

    do {
        if (not_before && CompareFileTime(&fd.ftCreationTime, not_before) < 0) {
            continue;
        }
        if (!have_best || CompareFileTime(&fd.ftCreationTime, &best_time) > 0) {
            best_time = fd.ftCreationTime;
            path_join(newest_path, sizeof(newest_path), profiles, fd.cFileName);
            have_best = true;
        }
    } while (FindNextFileA(h, &fd));

    FindClose(h);

    if (!have_best) {
        return 0;
    }

    FILE *fp = fopen(newest_path, "rb");
    if (!fp) {
        return 0;
    }
    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return 0;
    }
    long size = ftell(fp);
    fclose(fp);
    return size > 0 ? size : 0;
}

bool server_save_load_stuck(const ServerConfig *cfg)
{
#ifdef _WIN32
    if (!server_is_running()) {
        return false;
    }

    char profiles[DAYZ_MAX_PATH];
    path_join(profiles, sizeof(profiles), cfg->root, "profiles");
    const FILETIME *since = (g_managed_server_pid != 0) ? &g_server_launch_time : NULL;

    if (server_newest_profile_log_contains(profiles, "script_*.log", "OnMissionStart", since, true)) {
        return false;
    }

    if (server_newest_profile_log_contains(
            profiles, "DayZServer_x64_*.RPT", "OnMissionStart", since, true)) {
        return false;
    }

    long script_size = server_newest_profile_log_size(profiles, "script_*.log", since);
    if (script_size > 512000) {
        return true;
    }

    if (server_newest_profile_log_contains(profiles, "script_*.log", "Virtual Machine Exception", since, false)) {
        return true;
    }

    if (server_newest_profile_log_contains(profiles, "script_*.log", "OnStoreLoad", since, false)) {
        return true;
    }
    if (server_newest_profile_log_contains(profiles, "script_*.log", "Failed to read modstorage", since, false)) {
        return true;
    }

    return false;
#else
    (void)cfg;
    return false;
#endif
}

bool server_loading_slow(const ServerConfig *cfg)
{
#ifdef _WIN32
    if (!server_is_running() || server_mission_ready(cfg) || server_save_load_stuck(cfg)) {
        return false;
    }

    if (g_managed_server_pid == 0) {
        return false;
    }

    FILETIME now;
    GetSystemTimeAsFileTime(&now);
    ULARGE_INTEGER start;
    ULARGE_INTEGER current;
    start.LowPart = g_server_launch_time.dwLowDateTime;
    start.HighPart = g_server_launch_time.dwHighDateTime;
    current.LowPart = now.dwLowDateTime;
    current.HighPart = now.dwHighDateTime;
    if (current.QuadPart <= start.QuadPart) {
        return false;
    }

    unsigned long long elapsed_min = (current.QuadPart - start.QuadPart) / 600000000ULL;
    if (elapsed_min >= 25) {
        return true;
    }
    if (cfg->loot_multiplier >= 8.0f && elapsed_min >= 10) {
        return true;
    }

    return false;
#else
    (void)cfg;
    return false;
#endif
}

bool server_fresh_world_loading(const ServerConfig *cfg)
{
#ifdef _WIN32
    if (!server_is_running() || server_mission_ready(cfg) || server_save_load_stuck(cfg)) {
        return false;
    }

    char profiles[DAYZ_MAX_PATH];
    path_join(profiles, sizeof(profiles), cfg->root, "profiles");
    const FILETIME *since = (g_managed_server_pid != 0) ? &g_server_launch_time : NULL;

    return server_newest_profile_log_contains(
        profiles,
        "DayZServer_x64_*.RPT",
        "Empty storage folder",
        since,
        true);
#else
    (void)cfg;
    return false;
#endif
}

int server_get_boot_phase(const ServerConfig *cfg, char *out, size_t out_size)
{
    if (!out || out_size == 0) {
        return -1;
    }
    out[0] = '\0';

#ifdef _WIN32
    if (!server_is_running()) {
        snprintf(out, out_size, "offline");
        return 0;
    }
    if (server_save_load_stuck(cfg)) {
        snprintf(out, out_size, "corrupt_save");
        return 0;
    }
    if (server_mission_ready(cfg)) {
        snprintf(out, out_size, "joinable");
        return 0;
    }

    char profiles[DAYZ_MAX_PATH];
    path_join(profiles, sizeof(profiles), cfg->root, "profiles");
    const FILETIME *since = (g_managed_server_pid != 0) ? &g_server_launch_time : NULL;

    if (server_newest_profile_log_contains(
            profiles, "DayZServer_x64_*.RPT", "Network post simulation", since, false)) {
        snprintf(out, out_size, "finalizing");
        return 0;
    }
    if (server_newest_profile_log_contains(
            profiles, "DayZServer_x64_*.RPT", "Init sequence finished", since, true)) {
        if (server_newest_profile_log_contains(
                profiles, "DayZServer_x64_*.RPT", "Empty storage folder", since, true)) {
            snprintf(out, out_size, "loading_map_first_boot");
        } else {
            snprintf(out, out_size, "loading_map");
        }
        return 0;
    }
    if (server_newest_profile_log_contains(
            profiles, "DayZServer_x64_*.RPT", "Empty storage folder", since, true)) {
        snprintf(out, out_size, "building_world");
        return 0;
    }

    snprintf(out, out_size, "starting");
    return 0;
#else
    (void)cfg;
    snprintf(out, out_size, "unknown");
    return 0;
#endif
}

int server_boot_elapsed_minutes(const ServerConfig *cfg)
{
#ifdef _WIN32
    if (!server_is_running()) {
        return 0;
    }

    FILETIME boot_time = { 0, 0 };
    if (g_managed_server_pid != 0) {
        boot_time = g_server_launch_time;
    } else {
        char profiles[DAYZ_MAX_PATH];
        char search[DAYZ_MAX_PATH];
        path_join(profiles, sizeof(profiles), cfg->root, "profiles");
        path_join(search, sizeof(search), profiles, "DayZServer_x64_*.RPT");

        WIN32_FIND_DATAA fd;
        HANDLE h = FindFirstFileA(search, &fd);
        if (h == INVALID_HANDLE_VALUE) {
            return 0;
        }

        FILETIME best = fd.ftCreationTime;
        do {
            if (CompareFileTime(&fd.ftCreationTime, &best) > 0) {
                best = fd.ftCreationTime;
            }
        } while (FindNextFileA(h, &fd));
        FindClose(h);
        boot_time = best;
    }

    FILETIME now;
    GetSystemTimeAsFileTime(&now);
    ULARGE_INTEGER start;
    ULARGE_INTEGER current;
    start.LowPart = boot_time.dwLowDateTime;
    start.HighPart = boot_time.dwHighDateTime;
    current.LowPart = now.dwLowDateTime;
    current.HighPart = now.dwHighDateTime;
    if (current.QuadPart <= start.QuadPart) {
        return 0;
    }

    return (int)((current.QuadPart - start.QuadPart) / 600000000ULL);
#else
    (void)cfg;
    return 0;
#endif
}

bool server_mission_ready(const ServerConfig *cfg)
{
#ifdef _WIN32
    if (!server_is_running() || server_save_load_stuck(cfg)) {
        return false;
    }

    char profiles[DAYZ_MAX_PATH];
    path_join(profiles, sizeof(profiles), cfg->root, "profiles");

    const FILETIME *since = (g_managed_server_pid != 0) ? &g_server_launch_time : NULL;

    if (server_newest_profile_log_contains(
            profiles, "script_*.log", "[MissionServer] OnMissionStart", since, true)) {
        return true;
    }

    if (server_newest_profile_log_contains(profiles, "script_*.log", "OnMissionStart", since, true)) {
        if (server_newest_profile_log_contains(profiles, "script_*.log", "Failed to read modstorage", since, false)) {
            return false;
        }
        return true;
    }

    if (server_newest_profile_log_contains(profiles, "DayZServer_x64_*.RPT", "OnMissionStart", since, true)) {
        if (server_newest_profile_log_contains(profiles, "script_*.log", "Failed to read modstorage", since, false)) {
            return false;
        }
        return true;
    }

    return false;
#else
    (void)cfg;
    return false;
#endif
}

bool server_last_run_failed(const ServerConfig *cfg)
{
#ifdef _WIN32
    char profiles[DAYZ_MAX_PATH];
    char search[DAYZ_MAX_PATH];
    path_join(profiles, sizeof(profiles), cfg->root, "profiles");
    path_join(search, sizeof(search), profiles, "DayZServer_x64_*.RPT");

    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(search, &fd);
    if (h == INVALID_HANDLE_VALUE) {
        return false;
    }

    FILETIME newest = fd.ftLastWriteTime;
    char newest_path[DAYZ_MAX_PATH];
    path_join(newest_path, sizeof(newest_path), profiles, fd.cFileName);

    while (FindNextFileA(h, &fd)) {
        if (CompareFileTime(&fd.ftLastWriteTime, &newest) > 0) {
            newest = fd.ftLastWriteTime;
            path_join(newest_path, sizeof(newest_path), profiles, fd.cFileName);
        }
    }
    FindClose(h);

    if (server_tail_contains(newest_path, "Fault address:")) {
        return true;
    }
    if (server_tail_contains(newest_path, "Minidump has been generated")) {
        return true;
    }
    if (server_tail_contains(newest_path, "Can't compile")) {
        return true;
    }

    long script_size = server_newest_profile_log_size(profiles, "script_*.log", NULL);
    if (script_size > 1048576) {
        return true;
    }
    if (server_newest_profile_log_contains(profiles, "script_*.log", "Virtual Machine Exception", NULL, false) &&
        !server_newest_profile_log_contains(profiles, "script_*.log", "OnMissionStart", NULL, true)) {
        return true;
    }
    if (server_newest_profile_log_contains(profiles, "crash_*.log", "Failed to read modstorage", NULL, false)) {
        return true;
    }
    if (server_newest_profile_log_contains(profiles, "crash_*.log", "modstorageplayers.bin", NULL, false)) {
        return true;
    }
    if (server_newest_profile_log_contains(
            profiles, "DayZServer_x64_*.RPT", "modstorageplayers.bin\" was not closed", NULL, true)) {
        return true;
    }

    return false;
#else
    (void)cfg;
    return false;
#endif
}

static int server_heal_storage_if_needed(const ServerConfig *cfg)
{
#ifdef _WIN32
    if (!cfg->storage_autofix) {
        return 0;
    }

    char mission_rel[DAYZ_MAX_PATH];
    char storage_path[DAYZ_MAX_PATH];
    snprintf(mission_rel, sizeof(mission_rel), "mpmissions\\%s", cfg->mission_template);
    path_join(mission_rel, sizeof(mission_rel), cfg->root, mission_rel);
    path_join(storage_path, sizeof(storage_path), mission_rel, "storage_1");

    if (GetFileAttributesA(storage_path) == INVALID_FILE_ATTRIBUTES) {
        return 0;
    }
    if (!server_last_run_failed(cfg)) {
        return 0;
    }

    log_info("Previous startup crashed while loading world save - resetting storage automatically");
    return server_reset_mission_storage(cfg);
#else
    (void)cfg;
    return 0;
#endif
}

int server_start(const ServerConfig *cfg, const ModList *list)
{
#ifdef _WIN32
    char mod_string[DAYZ_MAX_LINE];

    if (!server_is_installed(cfg)) {
        log_error("DayZ server not installed — click Install / Update first");
        return -1;
    }

    if (server_is_running()) {
        if (g_managed_server_pid != 0) {
            log_info(
                "Server is already running (PID %lu) - use Stop Server to restart",
                (unsigned long)g_managed_server_pid);
            return 0;
        }
        log_error(
            "Another DayZServer_x64.exe is already running outside this manager - "
            "close it in Task Manager before starting");
        return -1;
    }

    if (mods_build_launch_string_with_root(list, cfg->root, mod_string, sizeof(mod_string)) != 0) {
        return -1;
    }
    if (mod_string[0] == '\0') {
        log_error("No mods linked — run Install / Update and link mods in Workshop tab");
        return -1;
    }

    if (server_heal_storage_if_needed(cfg) != 0) {
        log_error("Could not reset corrupted world storage - click Reset World Storage on Dashboard");
        return -1;
    }

    if (cfg->loot_multiplier >= 8.0f) {
        log_info(
            "High loot x%.1f — first boot after a world wipe can take 30-90+ minutes. "
            "Use x5 or lower in Settings for faster startup.",
            cfg->loot_multiplier);
    }

    if (server_launch_process(cfg, mod_string) != 0) {
        return -1;
    }

    if (server_wait_for_stable(2000, 180000) != 0) {
        if (server_is_running()) {
            log_info("Server is running but still loading mods - wait 5-10 minutes before joining");
            return 0;
        }
        server_log_latest_crash(cfg);
        g_managed_server_pid = 0;
        return -1;
    }

    log_info("Server process running - mission still loading, wait 2-3 minutes before joining");
    return 0;
#else
    (void)list;
    char bat_path[DAYZ_MAX_PATH];
    path_join(bat_path, sizeof(bat_path), cfg->root, "start_server.sh");
    return run_command(bat_path);
#endif
}

int server_stop(void)
{
#ifdef _WIN32
    if (!server_is_running()) {
        g_managed_server_pid = 0;
        log_info("No running DayZ server process found");
        return 0;
    }

    log_info("Stopping server gracefully so world save can flush...");
    run_command("taskkill /IM DayZServer_x64.exe");

    for (int i = 0; i < 120; i++) {
        if (!win_process_running("DayZServer_x64.exe")) {
            g_managed_server_pid = 0;
            Sleep(3000);
            log_info("Server stopped");
            return 0;
        }
        Sleep(500);
    }

    log_info("Graceful stop timed out - force killing (this can corrupt storage_1)");
    run_command("taskkill /IM DayZServer_x64.exe /F");
    for (int i = 0; i < 60; i++) {
        if (!win_process_running("DayZServer_x64.exe")) {
            g_managed_server_pid = 0;
            log_info("Server force-stopped");
            return 0;
        }
        Sleep(250);
    }
    log_error("Server process still running - wait a few seconds before starting again");
    return -1;
#else
    return run_command("pkill -f DayZServer");
#endif
}

int server_reset_mission_storage(const ServerConfig *cfg)
{
#ifdef _WIN32
    if (server_is_running()) {
        log_error("Stop the server before resetting world storage");
        return -1;
    }

    char mission_dir[DAYZ_MAX_PATH];
    char storage_path[DAYZ_MAX_PATH];
    char backup_path[DAYZ_MAX_PATH];

    snprintf(mission_dir, sizeof(mission_dir), "mpmissions\\%s", cfg->mission_template);
    path_join(mission_dir, sizeof(mission_dir), cfg->root, mission_dir);
    path_join(storage_path, sizeof(storage_path), mission_dir, "storage_1");

    if (GetFileAttributesA(storage_path) == INVALID_FILE_ATTRIBUTES) {
        log_info("No mission storage folder to reset (fresh world on next start)");
        return 0;
    }

    char cmd[DAYZ_MAX_PATH * 2];
    snprintf(cmd, sizeof(cmd), "cmd /c rd /s /q \"%s\"", storage_path);
    log_info("Deleting world storage folder...");
    if (run_command(cmd) != 0 || GetFileAttributesA(storage_path) != INVALID_FILE_ATTRIBUTES) {
        SYSTEMTIME st;
        GetLocalTime(&st);
        snprintf(
            backup_path,
            sizeof(backup_path),
            "%s\\storage_1_backup_%04d%02d%02d_%02d%02d%02d",
            mission_dir,
            st.wYear,
            st.wMonth,
            st.wDay,
            st.wHour,
            st.wMinute,
            st.wSecond);

        if (!MoveFileA(storage_path, backup_path)) {
            log_error("Could not reset world storage - stop server, close DayZ, then try again");
            return -1;
        }
        log_info("World storage moved to backup:");
        log_info("%s", backup_path);
        log_info("Next server start creates a fresh Chernarus world");
        return 0;
    }

    log_info("World storage deleted");
    log_info("Next server start creates a fresh Chernarus world");

    char backup_search[DAYZ_MAX_PATH];
    path_join(backup_search, sizeof(backup_search), mission_dir, "storage_1_backup_*");

    WIN32_FIND_DATAA bfd;
    HANDLE bh = FindFirstFileA(backup_search, &bfd);
    if (bh != INVALID_HANDLE_VALUE) {
        do {
            if (bfd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
                char old_backup[DAYZ_MAX_PATH];
                path_join(old_backup, sizeof(old_backup), mission_dir, bfd.cFileName);
                snprintf(cmd, sizeof(cmd), "cmd /c rd /s /q \"%s\"", old_backup);
                run_command(cmd);
            }
        } while (FindNextFileA(bh, &bfd));
        FindClose(bh);
    }

    return 0;
#else
    (void)cfg;
    return -1;
#endif
}

bool server_is_running(void)
{
#ifdef _WIN32
    if (g_managed_server_pid != 0) {
        if (server_pid_alive(g_managed_server_pid)) {
            return true;
        }
        g_managed_server_pid = 0;
    }
    return win_process_running("DayZServer_x64.exe");
#else
    return false;
#endif
}

bool server_get_start_blocker(char *reason, size_t reason_size)
{
    if (!reason || reason_size == 0) {
        return false;
    }
    reason[0] = '\0';
#ifdef _WIN32
    if (win_process_running("DayZ_x64.exe")) {
        snprintf(
            reason,
            reason_size,
            "DayZ game client is running.\nStop the game before hosting on this PC.");
        return true;
    }
    if (win_process_running("DayZLauncher.exe")) {
        snprintf(
            reason,
            reason_size,
            "DayZ Launcher is running.\nLauncher auto-connect can kill the server during load.");
        return true;
    }
#endif
    return false;
}

bool server_has_start_blockers(void)
{
    char reason[256];
    return server_get_start_blocker(reason, sizeof(reason));
}
