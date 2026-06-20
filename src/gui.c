#include "app_core.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#include <commctrl.h>
#include <process.h>

#pragma comment(linker, "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

#define IDC_INSTALL     101
#define IDC_START       102
#define IDC_STOP        103
#define IDC_OPENFOLDER  104
#define IDC_EDITCONFIG  105
#define IDC_LOG         106
#define IDC_STATUS      107
#define WM_APP_LOG      (WM_APP + 1)
#define WM_APP_DONE     (WM_APP + 2)
#define WM_APP_STATUS   (WM_APP + 3)
#define IDT_STATUS      2001

typedef struct {
    HWND hwnd;
    HWND log_box;
    HWND status_label;
    HWND btn_install;
    HWND btn_start;
    HWND btn_stop;
    volatile LONG busy;
} AppUi;

static AppUi g_ui;
static HFONT g_font;
static HFONT g_font_mono;

static void gui_enable_actions(int enable)
{
    EnableWindow(g_ui.btn_install, enable);
    EnableWindow(g_ui.btn_start, enable);
    EnableWindow(g_ui.btn_stop, enable);
}

static void gui_post_log(const char *line, int is_error)
{
    char *copy = _strdup(line);
    if (!copy) {
        return;
    }
    PostMessageA(g_ui.hwnd, WM_APP_LOG, (WPARAM)is_error, (LPARAM)copy);
}

static void gui_log_callback(const char *line, int is_error, void *userdata)
{
    (void)userdata;
    gui_post_log(line, is_error);
}

static void gui_append_log(const char *line, int is_error)
{
    if (!g_ui.log_box) {
        return;
    }

    SYSTEMTIME st;
    GetLocalTime(&st);
    char formatted[DAYZ_MAX_LINE + 64];
    snprintf(
        formatted,
        sizeof(formatted),
        "[%02d:%02d:%02d] %s\r\n",
        st.wHour,
        st.wMinute,
        st.wSecond,
        line);

    int len = GetWindowTextLengthA(g_ui.log_box);
    SendMessageA(g_ui.log_box, EM_SETSEL, len, len);
    SendMessageA(g_ui.log_box, EM_REPLACESEL, FALSE, (LPARAM)formatted);
}

static void gui_refresh_status(void)
{
    AppStatus st;
    if (app_get_status(&st) != 0) {
        SetWindowTextA(g_ui.status_label, "Status: config error");
        return;
    }

    char text[512];
    snprintf(
        text,
        sizeof(text),
        "  %s  |  %s  |  %s:%d  |  Loot x%.1f  |  %d players",
        st.installed ? "Installed" : "Not installed",
        st.running ? "Running" : "Stopped",
        st.hostname,
        st.port,
        st.loot_multiplier,
        st.max_players);
    SetWindowTextA(g_ui.status_label, text);
}

static unsigned __stdcall worker_install(void *arg)
{
    (void)arg;
    int rc = app_install();
    InterlockedExchange(&g_ui.busy, 0);
    PostMessageA(g_ui.hwnd, WM_APP_DONE, (WPARAM)rc, 0);
    return 0;
}

static void gui_run_install(void)
{
    if (InterlockedCompareExchange(&g_ui.busy, 1, 0) != 0) {
        gui_post_log("Already working...", 0);
        return;
    }

    gui_enable_actions(FALSE);
    gui_append_log("Starting install...", 0);

    uintptr_t handle = _beginthreadex(NULL, 0, worker_install, NULL, 0, NULL);
    if (handle == 0) {
        InterlockedExchange(&g_ui.busy, 0);
        gui_enable_actions(TRUE);
        gui_append_log("Failed to start install thread", 1);
        return;
    }
    CloseHandle((HANDLE)handle);
}

static void gui_open_folder(void)
{
    AppStatus st;
    if (app_get_status(&st) != 0) {
        return;
    }
    ShellExecuteA(NULL, "open", st.root, NULL, NULL, SW_SHOW);
}

static void gui_edit_config(void)
{
    char config_path[DAYZ_MAX_PATH];
    char exe_dir[DAYZ_MAX_PATH];
    DWORD len = GetModuleFileNameA(NULL, exe_dir, sizeof(exe_dir));
    if (len > 0) {
        for (int i = (int)len - 1; i >= 0; i--) {
            if (exe_dir[i] == '\\' || exe_dir[i] == '/') {
                exe_dir[i] = '\0';
                break;
            }
        }
        path_join(config_path, sizeof(config_path), exe_dir, "config\\server.conf");
        ShellExecuteA(NULL, "open", "notepad.exe", config_path, NULL, SW_SHOW);
    }
}

static void gui_create_controls(HWND hwnd)
{
    g_ui.hwnd = hwnd;

    g_font = CreateFontA(
        -16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    g_font_mono = CreateFontA(
        -14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        FIXED_PITCH | FF_MODERN, "Consolas");

    HWND title = CreateWindowExA(
        0, "STATIC", "DayZ Modded Server Manager",
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        16, 12, 560, 24, hwnd, NULL, NULL, NULL);
    SendMessageA(title, WM_SETFONT, (WPARAM)g_font, TRUE);

    g_ui.btn_install = CreateWindowExA(
        0, "BUTTON", "Install / Update",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        16, 48, 130, 36, hwnd, (HMENU)IDC_INSTALL, NULL, NULL);
    g_ui.btn_start = CreateWindowExA(
        0, "BUTTON", "Start Server",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        156, 48, 130, 36, hwnd, (HMENU)IDC_START, NULL, NULL);
    g_ui.btn_stop = CreateWindowExA(
        0, "BUTTON", "Stop Server",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        296, 48, 130, 36, hwnd, (HMENU)IDC_STOP, NULL, NULL);

    CreateWindowExA(
        0, "BUTTON", "Open Folder",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        436, 48, 100, 36, hwnd, (HMENU)IDC_OPENFOLDER, NULL, NULL);

    CreateWindowExA(
        0, "BUTTON", "Settings",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        542, 48, 80, 36, hwnd, (HMENU)IDC_EDITCONFIG, NULL, NULL);

    SendMessageA(g_ui.btn_install, WM_SETFONT, (WPARAM)g_font, TRUE);
    SendMessageA(g_ui.btn_start, WM_SETFONT, (WPARAM)g_font, TRUE);
    SendMessageA(g_ui.btn_stop, WM_SETFONT, (WPARAM)g_font, TRUE);
    SendMessageA(GetDlgItem(hwnd, IDC_OPENFOLDER), WM_SETFONT, (WPARAM)g_font, TRUE);
    SendMessageA(GetDlgItem(hwnd, IDC_EDITCONFIG), WM_SETFONT, (WPARAM)g_font, TRUE);

    g_ui.status_label = CreateWindowExA(
        0, "STATIC", "Status: loading...",
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        16, 96, 600, 22, hwnd, (HMENU)IDC_STATUS, NULL, NULL);
    SendMessageA(g_ui.status_label, WM_SETFONT, (WPARAM)g_font, TRUE);

    g_ui.log_box = CreateWindowExA(
        WS_EX_CLIENTEDGE, "EDIT", "",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
        16, 128, 606, 300, hwnd, (HMENU)IDC_LOG, NULL, NULL);
    SendMessageA(g_ui.log_box, WM_SETFONT, (WPARAM)g_font_mono, TRUE);
}

static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    switch (msg) {
    case WM_CREATE:
        gui_create_controls(hwnd);
        app_set_log_callback(gui_log_callback, NULL);
        gui_refresh_status();
        SetTimer(hwnd, IDT_STATUS, 3000, NULL);
        gui_append_log("Ready. Click Install if this is your first time.", 0);
        return 0;

    case WM_TIMER:
        if (wparam == IDT_STATUS) {
            gui_refresh_status();
        }
        return 0;

    case WM_APP_LOG:
        gui_append_log((const char *)lparam, (int)wparam);
        free((void *)lparam);
        return 0;

    case WM_APP_DONE:
        gui_enable_actions(TRUE);
        gui_refresh_status();
        if (wparam == 0) {
            gui_append_log("Install finished successfully.", 0);
        } else {
            gui_append_log("Install failed. See log above.", 1);
        }
        return 0;

    case WM_COMMAND:
        switch (LOWORD(wparam)) {
        case IDC_INSTALL:
            gui_run_install();
            break;
        case IDC_START:
            if (app_start() == 0) {
                gui_refresh_status();
            }
            break;
        case IDC_STOP:
            app_stop();
            gui_refresh_status();
            break;
        case IDC_OPENFOLDER:
            gui_open_folder();
            break;
        case IDC_EDITCONFIG:
            gui_edit_config();
            break;
        }
        return 0;

    case WM_DESTROY:
        KillTimer(hwnd, IDT_STATUS);
        if (g_font) {
            DeleteObject(g_font);
        }
        if (g_font_mono) {
            DeleteObject(g_font_mono);
        }
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wparam, lparam);
}

int APIENTRY WinMain(HINSTANCE inst, HINSTANCE prev, LPSTR cmdline, int show)
{
    (void)prev;
    (void)cmdline;

    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_STANDARD_CLASSES };
    InitCommonControlsEx(&icc);

    WNDCLASSA wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = wnd_proc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = "DayZServerManager";
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowExA(
        0,
        "DayZServerManager",
        "DayZ Server Manager",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        660,
        500,
        NULL,
        NULL,
        inst,
        NULL);

    if (!hwnd) {
        return 1;
    }

    ShowWindow(hwnd, show);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageA(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return (int)msg.wParam;
}

#else
int main(void)
{
    return 1;
}
#endif
