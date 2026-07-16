#include "app_core.h"
#include "config_browser.h"
#include "config_options.h"
#include "manager_version.h"
#include "steam_workshop.h"
#include "workshop_preview.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <commdlg.h>
#include <process.h>
#include <uxtheme.h>
#include <dwmapi.h>

#pragma comment(linker, "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
#pragma comment(lib, "uxtheme.lib")
#pragma comment(lib, "dwmapi.lib")

#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif

#ifndef SS_WORDBREAK
#define SS_WORDBREAK 0x0010
#endif

#ifndef TCN_DRAWITEM
#define TCN_DRAWITEM (TCN_FIRST - 12)
#endif

#define IDC_INSTALL      101
#define IDC_START        102
#define IDC_STOP         103
#define IDC_OPENFOLDER   104
#define IDC_EDITCONFIG   105
#define IDC_LOG          106
#define IDC_LOG_CLEAR    133
#define IDC_LOG_LIST     134
#define IDC_TAB_DASH       210
#define IDC_TAB_WORK       211
#define IDC_TAB_SETTINGS   212
#define IDC_TAB_CONFIGS    213
#define IDC_TAB_LOG        214
#define IDC_STAT_STATUS  110
#define IDC_STAT_PLAYERS 111
#define IDC_STAT_MODS    112
#define IDC_STAT_LOOT    113
#define IDC_STAT_LOCAL   114
#define IDC_STAT_LAN     115
#define IDC_STAT_PUBLIC  116
#define IDC_STAT_HOST    117
#define IDC_MOD_LIST     120
#define IDC_MOD_ID       121
#define IDC_MOD_ADD      122
#define IDC_MOD_SYNC     123
#define IDC_MOD_WORKSHOP 124
#define IDC_MOD_APPLY    125
#define IDC_MOD_REMOVE   126
#define IDC_MOD_LINKALL  127
#define IDC_MOD_OPEN     128
#define IDC_MOD_PRESET_SAVE 138
#define IDC_MOD_PRESET_LOAD 139
#define IDC_MOD_PREV_LINK   141
#define IDC_MOD_PREV_OPEN   142
#define IDC_MOD_PREV_REMOVE 143
#define IDC_WS_SEARCH_EDIT 501
#define IDC_WS_SEARCH_BTN  502
#define IDC_WS_STEAM_BTN   503
#define IDC_WS_LIST        504
#define IDC_WS_ADD         505
#define IDC_WS_CLOSE       506
#define IDC_WS_STATUS      507
#define IDC_WS_OPEN        508
#define IDC_WS_PREVIEW       509
#define IDC_WS_PREVIEW_TITLE 510
#define IDC_WS_PREVIEW_DESC  511
#define IDC_WS_ADD_ONE       512
#define IDC_COPY_LOCAL   130
#define IDC_COPY_LAN     131
#define IDC_COPY_PUBLIC  132
#define IDC_RESET_WORLD  135
#define IDC_JOIN_HELP    136
#define IDC_PLAY_LOCAL   137

#define IDC_SET_HOSTNAME     301
#define IDC_SET_PASSWORD     302
#define IDC_SET_ADMIN        303
#define IDC_SET_MAXPLAYERS   304
#define IDC_SET_PORT         305
#define IDC_SET_QUERY        306
#define IDC_SET_CPU          307
#define IDC_SET_LOOT         308
#define IDC_SET_CLEANUP_DEF  309
#define IDC_SET_CLEANUP_LIM  310
#define IDC_SET_DAY_ACCEL    311
#define IDC_SET_NIGHT_ACCEL  312
#define IDC_SET_MISSION      313
#define IDC_SET_SERVER_TIME  314
#define IDC_SET_VERIFY       315
#define IDC_SET_MOTD1        316
#define IDC_SET_MOTD2        317
#define IDC_SET_MOTD3        318
#define IDC_SET_CHK_3RD      319
#define IDC_SET_CHK_CROSS    320
#define IDC_SET_CHK_VON      321
#define IDC_SET_CHK_LIGHT    322
#define IDC_SET_CHK_PERSIST  323
#define IDC_SET_CHK_FORCE    324
#define IDC_SET_SAVE         350
#define IDC_SET_RELOAD       351
#define IDC_SET_LOOT_BTN     352
#define IDC_SET_CLEANUP_BODY 353

#define IDC_CFG_TREE         401
#define IDC_CFG_LIST         402
#define IDC_CFG_VALUE        403
#define IDC_CFG_APPLY        404
#define IDC_CFG_SAVE         405
#define IDC_CFG_RELOAD       406
#define IDC_CFG_DEPLOY       407
#define IDC_CFG_OPEN         408
#define IDC_CFG_SLIDER       409
#define IDC_CFG_FILTER       410
#define IDC_CFG_MIN_LBL      411
#define IDC_CFG_MAX_LBL      412

#define WM_APP_LOG       (WM_APP + 1)
#define WM_APP_DONE      (WM_APP + 2)
#define WM_APP_DONE_INSTALL 0
#define WM_APP_DONE_MOD     1
#define WM_APP_DONE_START   2
#define WM_APP_DONE_STOP    3
#define WM_APP_DONE_ADD     4
#define WM_APP_DONE_REMOVE  5
#define WM_APP_DONE_ADD_BATCH 6
#define WM_APP_DONE_REMOVE_BATCH 7
#define WM_APP_REFRESH   (WM_APP + 3)
#define WM_APP_WORKSHOP  (WM_APP + 4)
#define WM_APP_MOD_PREVIEW (WM_APP + 5)
#define WM_APP_WS_PREVIEW  (WM_APP + 6)
#define WM_WS_LOCAL      0
#define WM_WS_SEARCH     1
#define IDT_STATUS       2001

#define CLR_BG           RGB(15, 17, 21)
#define CLR_PANEL        RGB(28, 31, 38)
#define CLR_SURFACE      RGB(20, 22, 28)
#define CLR_BORDER       RGB(42, 46, 56)
#define CLR_BORDER_SOFT  RGB(36, 40, 50)
#define CLR_TEXT         RGB(232, 234, 239)
#define CLR_MUTED        RGB(130, 136, 148)
#define CLR_ACCENT       RGB(76, 139, 245)
#define CLR_ACCENT_DIM   RGB(55, 110, 205)
#define CLR_ACCENT_SOFT  RGB(32, 48, 78)
#define CLR_OK           RGB(62, 176, 120)
#define CLR_BAD          RGB(220, 90, 90)
#define CLR_BAD_DIM      RGB(160, 60, 60)
#define CLR_CARD         RGB(24, 27, 34)
#define CLR_HOVER        RGB(34, 38, 48)
#define CLR_TAB_ACTIVE   RGB(232, 234, 239)
#define CLR_PRIMARY_TXT  RGB(255, 255, 255)

/* Compat aliases */
#define CLR_ORANGE       CLR_ACCENT
#define CLR_ORANGE_DIM   CLR_ACCENT_DIM
#define CLR_ORANGE_GLOW  CLR_ACCENT
#define MAX_SECTION_HDRS 12
#define MAX_SETTINGS_CTRLS 64
#define MAX_DASH_CTRLS 48
#define MAX_WORK_CTRLS 48
#define MAX_CONFIG_CTRLS 20
#define CFG_TREE_MIN_W    180
#define DASH_HDR_H        22
#define DASH_ROW_H        22
#define DASH_STAT_STEP    26
#define DASH_CONN_STEP    28
#define DASH_SECTION_GAP  18
#define DASH_ROW_GAP      12
#define DASH_ACTION_BTN_H 28
#define DASH_HINT_H       96
#define DASH_HINT_MIN_H   40
#define LOG_LINE_MAX      500
#define LOG_HEADER_H      52
#define PAD              16
#define BTN_H            32
#define BTN_GAP          10
#define ROW_GAP          12
#define BTN_RADIUS       8

typedef struct {
    HWND hostname;
    HWND password;
    HWND admin_password;
    HWND max_players;
    HWND port;
    HWND query_port;
    HWND cpu_count;
    HWND loot_mult;
    HWND cleanup_default;
    HWND cleanup_limit;
    HWND cleanup_dead_player;
    HWND day_accel;
    HWND night_accel;
    HWND mission;
    HWND server_time;
    HWND verify_sigs;
    HWND motd1;
    HWND motd2;
    HWND motd3;
    HWND chk_no3rd;
    HWND chk_nocross;
    HWND chk_novon;
    HWND chk_nolight;
    HWND chk_persistent;
    HWND chk_force_build;
} SettingsFields;

typedef struct {
    HWND hwnd;
    HWND tab_btns[5];
    HWND tab_page;
    HWND dash_panel;
    HWND work_panel;
    HWND configs_panel;
    HWND log_panel;
    HWND log_list;
    HWND log_clear_btn;
    HWND log_title;
    HWND mod_list;
    HWND mod_id_edit;
    HWND work_hint;
    HWND work_id_label;
    HWND btn_install;
    HWND btn_start;
    HWND btn_stop;
    HWND btn_open_folder;
    HWND btn_settings;
    HWND version_label;
    HWND stats[8];
    HWND dash_controls[MAX_DASH_CTRLS];
    int dash_count;
    HWND workshop_controls[MAX_WORK_CTRLS];
    int workshop_count;
    HWND settings_controls[MAX_SETTINGS_CTRLS];
    int settings_count;
    HWND settings_panel;
    HWND cfg_tree;
    HWND cfg_list;
    HWND cfg_value_edit;
    HWND cfg_apply_btn;
    HWND cfg_sel_label;
    HWND cfg_hint;
    HWND cfg_path;
    int settings_content_h;
    int settings_scroll_y;
    int tab_page_h;
    int current_tab;
    SettingsFields set;
    char config_root[DAYZ_MAX_PATH];
    char repo_root[DAYZ_MAX_PATH];
    ConfigBrowserList cfg_browser;
    ConfigOptionList cfg_options;
    int cfg_sel_index;
    char cfg_sel_rel[CONFIG_BROWSER_REL_MAX];
    HWND section_hdrs[MAX_SECTION_HDRS];
    int section_hdr_count;
    HWND hint_label;
    volatile LONG busy;
    volatile LONG restart_before_start;
    bool mod_list_filling;
    bool expect_running;
    /* Workshop preview pane */
    HWND mod_preview_panel;
    HWND mod_preview_bmp_ctrl;
    HWND mod_preview_title_lbl;
    HWND mod_preview_desc_lbl;
    HBITMAP mod_preview_bmp;
    /* Config editor slider */
    HWND cfg_slider;
    HWND cfg_filter;
    HWND cfg_min_lbl;
    HWND cfg_max_lbl;
    bool cfg_slider_updating;
    bool crash_notified;
    bool stuck_notified;
    bool start_in_progress;
    DWORD started_at;
    char config_path[DAYZ_MAX_PATH];
    ModList mod_cache;
} AppUi;

static AppUi g_ui;
static HFONT g_font;
static HFONT g_font_bold;
static HFONT g_font_title;
static HFONT g_font_mono;
static HFONT g_font_btn;
static HFONT g_font_status;
static HBRUSH g_brush_bg;
static HBRUSH g_brush_surface;
static HBRUSH g_brush_card;
static HBRUSH g_brush_orange;
static int g_cfg_slider_scale;

static void gui_theme_control(HWND ctrl);

static LRESULT gui_on_ctlcolor_static(HDC dc, HWND ctrl);
static LRESULT gui_on_ctlcolor_edit(HDC dc);
static LRESULT CALLBACK tab_page_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
static void gui_resize_content(int pw, int ph);
static void gui_resize_window(int client_w, int client_h);
static void gui_clear_log(void);
static void gui_layout_toolbar(int client_w);
static int gui_measure_hint_height(HWND hint, int width, int max_h);
static void gui_layout_dash_panel(int pw, int ph);
static void gui_layout_work_panel(int pw, int ph);
static void gui_layout_configs_panel(int pw, int ph);
static void gui_layout_log_panel(int pw, int ph);
static void gui_layout_settings_panel(int pw);
static void gui_configs_scan_tree(void);
static void gui_configs_load_file(int entry_index);
static void gui_configs_fill_list_filtered(const char *filter);
static void gui_configs_fill_list(void);
static void gui_configs_apply_value(void);
static void gui_configs_save(void);
static void gui_configs_reload(void);
static void gui_configs_deploy(void);
static void gui_configs_open_folder(void);
static void gui_configs_on_list_sel(int orig_index);
static void gui_cfg_setup_editor(int orig_index);
static void gui_cfg_on_slider_pos(void);
static void gui_open_configs_tab(void);
static void gui_layout_mod_columns(int list_w);
static void gui_run_reset_world(void);
static void gui_show_join_help(void);
static void gui_launch_play_local(void);
static void gui_check_startup_crash(const AppStatus *st);
static void gui_check_save_stuck(const AppStatus *st);
static void gui_show_workshop_browser(void);
static void gui_workshop_fill_list(HWND list, WorkshopCatalog *cat);
static void gui_populate_mod_list(void);
static void gui_settings_load_from_disk(void);
static void gui_refresh_status(void);
static void gui_fill_round_rect(HDC dc, RECT rc, int radius, COLORREF fill, COLORREF border);
static bool gui_btn_is_primary(int id);
static bool gui_btn_is_danger(int id);
static void gui_draw_button(const DRAWITEMSTRUCT *dis);
static void gui_mod_preview_clear(void);
static void gui_mod_preview_load(const char *workshop_id);

static void track_dash(HWND h) { if (g_ui.dash_count < MAX_DASH_CTRLS) g_ui.dash_controls[g_ui.dash_count++] = h; }
static void track_work(HWND h) { if (g_ui.workshop_count < MAX_WORK_CTRLS) g_ui.workshop_controls[g_ui.workshop_count++] = h; }
static void track_set(HWND h) { if (g_ui.settings_count < MAX_SETTINGS_CTRLS) g_ui.settings_controls[g_ui.settings_count++] = h; }

static HWND g_cfg_controls[MAX_CONFIG_CTRLS];
static int g_cfg_control_count;

static void track_cfg(HWND h)
{
    if (g_cfg_control_count < MAX_CONFIG_CTRLS) {
        g_cfg_controls[g_cfg_control_count++] = h;
    }
}

static void gui_settings_set_scroll(int y)
{
    if (!g_ui.settings_panel) {
        return;
    }
    if (y < 0) {
        y = 0;
    }
    int max_scroll = g_ui.settings_content_h - g_ui.tab_page_h;
    if (max_scroll < 0) {
        max_scroll = 0;
    }
    if (y > max_scroll) {
        y = max_scroll;
    }
    g_ui.settings_scroll_y = y;
    SetWindowPos(g_ui.settings_panel, NULL, 0, -y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);

    SCROLLINFO si;
    ZeroMemory(&si, sizeof(si));
    si.cbSize = sizeof(si);
    si.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
    si.nMin = 0;
    si.nMax = g_ui.settings_content_h;
    si.nPage = (UINT)(g_ui.tab_page_h > 0 ? g_ui.tab_page_h : 1);
    si.nPos = y;
    SetScrollInfo(g_ui.tab_page, SB_VERT, &si, TRUE);
    ShowScrollBar(g_ui.tab_page, SB_VERT, max_scroll > 0);
}

static bool gui_is_section_hdr(HWND h)
{
    for (int i = 0; i < g_ui.section_hdr_count; i++) {
        if (g_ui.section_hdrs[i] == h) {
            return true;
        }
    }
    return false;
}

static void gui_enable_actions(int enable)
{
    EnableWindow(g_ui.btn_install, enable);
    EnableWindow(g_ui.btn_start, enable);
    EnableWindow(g_ui.btn_stop, enable);
    EnableWindow(g_ui.btn_open_folder, enable);
    EnableWindow(g_ui.btn_settings, enable);
    for (int i = 0; i < 5; i++) {
        if (g_ui.tab_btns[i]) {
            EnableWindow(g_ui.tab_btns[i], enable);
        }
    }
    for (int i = 0; i < g_ui.dash_count; i++) {
        char cls[16];
        GetClassNameA(g_ui.dash_controls[i], cls, sizeof(cls));
        if (strcmp(cls, "Button") == 0) {
            EnableWindow(g_ui.dash_controls[i], enable);
        }
    }
    for (int i = 0; i < g_ui.workshop_count; i++) {
        if (g_ui.workshop_controls[i]) {
            EnableWindow(g_ui.workshop_controls[i], enable);
        }
    }
    if (g_ui.mod_list) {
        EnableWindow(g_ui.mod_list, enable);
    }
    if (g_ui.mod_id_edit) {
        EnableWindow(g_ui.mod_id_edit, enable);
    }
}

static void gui_raise_toolbar(void)
{
    HWND toolbar[] = { g_ui.btn_install, g_ui.btn_start, g_ui.btn_stop };
    for (int i = 0; i < 3; i++) {
        if (toolbar[i]) {
            SetWindowPos(toolbar[i], HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
        }
    }
}

static void gui_post_log(const char *line, int is_error)
{
    char *copy = _strdup(line);
    if (copy) {
        PostMessageA(g_ui.hwnd, WM_APP_LOG, (WPARAM)is_error, (LPARAM)copy);
    }
}

static void gui_log_callback(const char *line, int is_error, void *userdata)
{
    (void)userdata;
    gui_post_log(line, is_error);
}

static void gui_strip_crlf(char *s)
{
    if (!s) {
        return;
    }
    char *w = s;
    for (const char *r = s; *r; r++) {
        if (*r != '\r' && *r != '\n') {
            *w++ = *r;
        }
    }
    *w = '\0';
}

static void gui_append_log(const char *line, int is_error)
{
    if (!g_ui.log_list || !line) {
        return;
    }

    char body[DAYZ_MAX_LINE];
    strncpy(body, line, sizeof(body) - 1);
    body[sizeof(body) - 1] = '\0';
    gui_strip_crlf(body);

    SYSTEMTIME st;
    GetLocalTime(&st);
    char entry[DAYZ_MAX_LINE + 64];
    snprintf(entry, sizeof(entry), "%02d:%02d:%02d  %s\r\n", st.wHour, st.wMinute, st.wSecond, body);

    SendMessageA(g_ui.log_list, WM_SETREDRAW, FALSE, 0);
    SendMessageA(g_ui.log_list, EM_SETREADONLY, FALSE, 0);

    int line_count = (int)SendMessageA(g_ui.log_list, EM_GETLINECOUNT, 0, 0);
    if (line_count >= LOG_LINE_MAX) {
        int cut_to = (int)SendMessageA(g_ui.log_list, EM_LINEINDEX, 80, 0);
        if (cut_to > 0) {
            SendMessageA(g_ui.log_list, EM_SETSEL, 0, cut_to);
            SendMessageA(g_ui.log_list, EM_REPLACESEL, FALSE, (LPARAM)"");
        }
    }

    DWORD len = (DWORD)GetWindowTextLengthA(g_ui.log_list);
    SendMessageA(g_ui.log_list, EM_SETSEL, len, len);
    SendMessageA(g_ui.log_list, EM_REPLACESEL, FALSE, (LPARAM)entry);
    SendMessageA(g_ui.log_list, EM_SCROLLCARET, 0, 0);

    SendMessageA(g_ui.log_list, EM_SETREADONLY, TRUE, 0);
    SendMessageA(g_ui.log_list, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(g_ui.log_list, NULL, TRUE);
    (void)is_error;
}

static void gui_clear_log(void)
{
    if (g_ui.log_list) {
        SetWindowTextA(g_ui.log_list, "");
    }
}

static void gui_copy_clipboard(const char *text)
{
    if (!text || !text[0] || strcmp(text, "—") == 0) {
        return;
    }
    if (OpenClipboard(g_ui.hwnd)) {
        EmptyClipboard();
        HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, strlen(text) + 1);
        if (mem) {
            memcpy(GlobalLock(mem), text, strlen(text) + 1);
            GlobalUnlock(mem);
            SetClipboardData(CF_TEXT, mem);
        }
        CloseClipboard();
        gui_post_log("Copied to clipboard", 0);
    }
}

static void gui_set_stat(HWND h, const char *text)
{
    if (h) {
        SetWindowTextA(h, text);
        InvalidateRect(h, NULL, TRUE);
    }
}

static void gui_show_tab(int index)
{
    g_ui.current_tab = index;

    HWND panels[] = { g_ui.dash_panel, g_ui.work_panel, g_ui.settings_panel, g_ui.configs_panel, g_ui.log_panel };
    for (int i = 0; i < 5; i++) {
        if (panels[i]) {
            ShowWindow(panels[i], SW_HIDE);
        }
    }

    HWND active = g_ui.dash_panel;
    switch (index) {
    case 0:
        active = g_ui.dash_panel;
        break;
    case 1:
        active = g_ui.work_panel;
        break;
    case 2:
        active = g_ui.settings_panel;
        break;
    case 3:
        active = g_ui.configs_panel;
        break;
    case 4:
        active = g_ui.log_panel;
        break;
    default:
        break;
    }

    if (active) {
        ShowWindow(active, SW_SHOW);
        SetWindowPos(active, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    }

    if (index == 2) {
        g_ui.settings_scroll_y = 0;
        gui_settings_set_scroll(0);
    } else {
        ShowScrollBar(g_ui.tab_page, SB_VERT, FALSE);
    }
}

static void gui_select_tab(int index)
{
    if (index < 0 || index > 4) {
        return;
    }
    for (int i = 0; i < 5; i++) {
        if (g_ui.tab_btns[i]) {
            InvalidateRect(g_ui.tab_btns[i], NULL, FALSE);
        }
    }
    gui_show_tab(index);
    if (index == 1) {
        gui_populate_mod_list();
        gui_refresh_status();
    } else if (index == 3) {
        gui_configs_scan_tree();
    }
}

static void gui_resize_content(int pw, int ph)
{
    if (pw < 100 || ph < 100) {
        return;
    }
    g_ui.tab_page_h = ph;

    HWND panels[] = { g_ui.dash_panel, g_ui.work_panel, g_ui.log_panel, g_ui.settings_panel, g_ui.configs_panel };
    for (int i = 0; i < 5; i++) {
        if (panels[i]) {
            SetWindowPos(panels[i], NULL, 0, 0, pw, ph, SWP_NOZORDER | SWP_NOMOVE | SWP_NOACTIVATE);
        }
    }

    gui_layout_dash_panel(pw, ph);
    gui_layout_work_panel(pw, ph);
    gui_layout_log_panel(pw, ph);
    gui_layout_settings_panel(pw);
    gui_layout_configs_panel(pw, ph);

    if (g_ui.current_tab == 2) {
        gui_settings_set_scroll(g_ui.settings_scroll_y);
    }
}

static void gui_layout_toolbar(int client_w)
{
    const int y = 50;
    const int h = BTN_H;
    int x = 20;
    struct {
        HWND btn;
        int width;
    } items[] = {
        { g_ui.btn_install, 130 },
        { g_ui.btn_start, 118 },
        { g_ui.btn_stop, 118 },
        { g_ui.btn_open_folder, 112 },
        { g_ui.btn_settings, 100 },
    };
    for (size_t i = 0; i < sizeof(items) / sizeof(items[0]); i++) {
        if (items[i].btn) {
            SetWindowPos(items[i].btn, NULL, x, y, items[i].width, h, SWP_NOZORDER);
            x += items[i].width + BTN_GAP;
        }
    }

    if (g_ui.version_label && client_w > 320) {
        const int vw = 360;
        const int vx = client_w - vw - 16;
        if (vx > x + 12) {
            SetWindowPos(g_ui.version_label, NULL, vx, 16, vw, 22, SWP_NOZORDER);
        }
    }
}

static int gui_measure_hint_height(HWND hint, int width, int max_h)
{
    if (!hint || width < 80) {
        return DASH_HINT_MIN_H;
    }

    HDC hdc = GetDC(hint);
    if (!hdc) {
        return DASH_HINT_H;
    }

    HFONT font = (HFONT)SendMessageA(hint, WM_GETFONT, 0, 0);
    HFONT old = (HFONT)SelectObject(hdc, font ? font : g_font);

    char text[512];
    GetWindowTextA(hint, text, sizeof(text));
    RECT rc = { 0, 0, width, 0 };
    DrawTextA(hdc, text, -1, &rc, DT_LEFT | DT_WORDBREAK | DT_CALCRECT | DT_NOPREFIX | DT_EDITCONTROL);

    if (font) {
        SelectObject(hdc, old);
    }
    ReleaseDC(hint, hdc);

    int h = (rc.bottom - rc.top) + 10;
    if (h < DASH_HINT_MIN_H) {
        h = DASH_HINT_MIN_H;
    }
    if (max_h > 0 && h > max_h) {
        h = max_h;
    }
    return h;
}

static void gui_layout_dash_panel(int pw, int ph)
{
    if (!g_ui.dash_panel) {
        return;
    }

    HWND dash = g_ui.dash_panel;
    int ox = PAD;
    int cw = pw - PAD * 2;

    /* Big status word at top */
    if (g_ui.stats[0]) {
        SetWindowPos(g_ui.stats[0], NULL, ox, PAD, cw, 38, SWP_NOZORDER);
    }

    int y = PAD + 38 + 8;

    /* Two-column split: left metrics, right connect */
    int split = (cw * 55) / 100;
    int right_x = ox + split + 16;
    int right_w = cw - split - 16;
    if (right_w < 200) {
        right_w = 200;
        right_x = ox + cw - right_w;
        split = cw - right_w - 16;
    }
    int left_w = split;

    /* Left: status metrics (stats 1-4) */
    const int metric_step = 22;
    for (int i = 1; i <= 4; i++) {
        if (g_ui.stats[i]) {
            SetWindowPos(g_ui.stats[i], NULL, ox, y + (i - 1) * metric_step, left_w, 20, SWP_NOZORDER);
        }
    }

    /* Right: Connect section header */
    const int copy_w = 60;
    const int copy_ids[] = { IDC_COPY_LOCAL, IDC_COPY_LAN, IDC_COPY_PUBLIC };
    if (g_ui.section_hdr_count > 0 && g_ui.section_hdrs[0]) {
        SetWindowPos(g_ui.section_hdrs[0], NULL, right_x, y, right_w, 18, SWP_NOZORDER);
    }
    int ry = y + 22;
    for (int i = 0; i < 3; i++) {
        if (g_ui.stats[5 + i]) {
            SetWindowPos(g_ui.stats[5 + i], NULL, right_x, ry, right_w - copy_w - 6, 18, SWP_NOZORDER);
        }
        HWND copy_btn = GetDlgItem(dash, copy_ids[i]);
        if (copy_btn) {
            SetWindowPos(copy_btn, NULL, right_x + right_w - copy_w, ry - 3, copy_w, 24, SWP_NOZORDER);
        }
        ry += 22;
    }

    /* Action buttons row below both columns */
    int action_y = y + 4 * metric_step + 14;
    if (ry + 6 > action_y) {
        action_y = ry + 6;
    }
    const int play_w = 130;
    HWND btn_play = GetDlgItem(dash, IDC_PLAY_LOCAL);
    if (btn_play) {
        SetWindowPos(btn_play, NULL, ox, action_y, play_w, 32, SWP_NOZORDER);
    }
    HWND btn_reset = GetDlgItem(dash, IDC_RESET_WORLD);
    if (btn_reset) {
        SetWindowPos(btn_reset, NULL, ox + play_w + BTN_GAP, action_y, 154, 32, SWP_NOZORDER);
    }
    HWND btn_join = GetDlgItem(dash, IDC_JOIN_HELP);
    if (btn_join) {
        SetWindowPos(btn_join, NULL, ox + play_w + BTN_GAP + 164, action_y, 110, 32, SWP_NOZORDER);
    }
    int hint_y = action_y + 32 + 10;

    /* One-line hint at bottom */
    if (g_ui.hint_label) {
        int hint_avail = ph > 0 ? ph - hint_y - PAD : 40;
        if (hint_avail < 20) {
            hint_avail = 20;
        }
        if (hint_avail > 40) {
            hint_avail = 40;
        }
        SetWindowPos(g_ui.hint_label, NULL, ox, hint_y, cw, hint_avail, SWP_NOZORDER);
    }
}

static int gui_layout_button_row_end(HWND parent, int ox, int y, int cw, int h, const int *ids, const int *widths, int count)
{
    int x = ox;
    int row_y = y;
    for (int i = 0; i < count; i++) {
        HWND btn = GetDlgItem(parent, ids[i]);
        if (!btn) {
            continue;
        }
        if (x + widths[i] > ox + cw && x > ox) {
            x = ox;
            row_y += h + BTN_GAP;
        }
        SetWindowPos(btn, NULL, x, row_y, widths[i], h, SWP_NOZORDER);
        x += widths[i] + BTN_GAP;
    }
    return row_y + h;
}

static void gui_layout_work_panel(int pw, int ph)
{
    if (!g_ui.work_panel) {
        return;
    }

    const int preview_w = 264;
    int ox = PAD;
    int cw = pw - PAD * 2;

    /* Toolbar: one row — Browse & Add | edit | Add | Link All Missing */
    int y = PAD;
    const int linkall_w = 148;
    const int browse_w = 124;
    const int add_w = 76;
    int edit_w = cw - browse_w - BTN_GAP - add_w - BTN_GAP - linkall_w - BTN_GAP;
    if (edit_w < 120) {
        edit_w = 120;
    }
    HWND btn_browse = GetDlgItem(g_ui.work_panel, IDC_MOD_WORKSHOP);
    if (btn_browse) {
        SetWindowPos(btn_browse, NULL, ox, y, browse_w, BTN_H, SWP_NOZORDER);
    }
    if (g_ui.mod_id_edit) {
        SetWindowPos(g_ui.mod_id_edit, NULL, ox + browse_w + BTN_GAP, y, edit_w, BTN_H, SWP_NOZORDER);
    }
    HWND btn_add = GetDlgItem(g_ui.work_panel, IDC_MOD_ADD);
    if (btn_add) {
        SetWindowPos(btn_add, NULL, ox + browse_w + BTN_GAP + edit_w + BTN_GAP, y, add_w, BTN_H, SWP_NOZORDER);
    }
    HWND btn_linkall = GetDlgItem(g_ui.work_panel, IDC_MOD_LINKALL);
    if (btn_linkall) {
        SetWindowPos(btn_linkall, NULL, ox + browse_w + BTN_GAP + edit_w + BTN_GAP + add_w + BTN_GAP, y, linkall_w, BTN_H, SWP_NOZORDER);
    }
    y += BTN_H + 8;

    /* Second thin row: Save Preset | Load Preset */
    const int preset_w = 130;
    HWND btn_ps = GetDlgItem(g_ui.work_panel, IDC_MOD_PRESET_SAVE);
    if (btn_ps) {
        SetWindowPos(btn_ps, NULL, ox, y, preset_w, 24, SWP_NOZORDER);
    }
    HWND btn_pl = GetDlgItem(g_ui.work_panel, IDC_MOD_PRESET_LOAD);
    if (btn_pl) {
        SetWindowPos(btn_pl, NULL, ox + preset_w + BTN_GAP, y, preset_w, 24, SWP_NOZORDER);
    }
    y += 24 + 6;

    /* Hint label (compact) */
    if (g_ui.work_hint) {
        SetWindowPos(g_ui.work_hint, NULL, ox, y, cw, 18, SWP_NOZORDER);
        y += 22;
    }

    /* Left: mod list | Right: preview pane */
    int list_area_w = cw - preview_w - 12;
    if (list_area_w < 200) {
        list_area_w = 200;
    }
    int list_h = ph - y - PAD;
    if (list_h < 120) {
        list_h = 120;
    }

    if (g_ui.mod_list) {
        SetWindowPos(g_ui.mod_list, NULL, ox, y, list_area_w, list_h, SWP_NOZORDER);
        gui_layout_mod_columns(list_area_w);
    }

    /* Preview pane */
    int px = ox + list_area_w + 12;
    if (g_ui.mod_preview_panel) {
        SetWindowPos(g_ui.mod_preview_panel, NULL, px, y, preview_w, list_h, SWP_NOZORDER);
    }
    /* Inner controls within preview panel */
    const int img_h = 160;
    int py = 8;
    if (g_ui.mod_preview_bmp_ctrl) {
        SetWindowPos(g_ui.mod_preview_bmp_ctrl, NULL, 8, py, preview_w - 16, img_h, SWP_NOZORDER);
        py += img_h + 6;
    }
    if (g_ui.mod_preview_title_lbl) {
        SetWindowPos(g_ui.mod_preview_title_lbl, NULL, 8, py, preview_w - 16, 20, SWP_NOZORDER);
        py += 22;
    }
    int desc_h = list_h - py - 8 - (BTN_H + 6) * 3 - 8;
    if (desc_h < 40) desc_h = 40;
    if (desc_h > 160) desc_h = 160;
    if (g_ui.mod_preview_desc_lbl) {
        SetWindowPos(g_ui.mod_preview_desc_lbl, NULL, 8, py, preview_w - 16, desc_h, SWP_NOZORDER);
        py += desc_h + 8;
    }
    /* Action buttons in preview */
    const int act_w = preview_w - 16;
    HWND bpl = GetDlgItem(g_ui.mod_preview_panel, IDC_MOD_PREV_LINK);
    if (bpl) { SetWindowPos(bpl, NULL, 8, py, act_w, BTN_H, SWP_NOZORDER); py += BTN_H + 6; }
    HWND bpo = GetDlgItem(g_ui.mod_preview_panel, IDC_MOD_PREV_OPEN);
    if (bpo) { SetWindowPos(bpo, NULL, 8, py, act_w, BTN_H, SWP_NOZORDER); py += BTN_H + 6; }
    HWND bpr = GetDlgItem(g_ui.mod_preview_panel, IDC_MOD_PREV_REMOVE);
    if (bpr) { SetWindowPos(bpr, NULL, 8, py, act_w, BTN_H, SWP_NOZORDER); }

    /* Hide buttons from old layout that are now in preview pane */
    HWND btn_sync = GetDlgItem(g_ui.work_panel, IDC_MOD_SYNC);
    if (btn_sync) { SetWindowPos(btn_sync, NULL, -9999, -9999, 0, 0, SWP_NOZORDER | SWP_NOSIZE); }
    HWND btn_open = GetDlgItem(g_ui.work_panel, IDC_MOD_OPEN);
    if (btn_open) { SetWindowPos(btn_open, NULL, -9999, -9999, 0, 0, SWP_NOZORDER | SWP_NOSIZE); }
    HWND btn_rem = GetDlgItem(g_ui.work_panel, IDC_MOD_REMOVE);
    if (btn_rem) { SetWindowPos(btn_rem, NULL, -9999, -9999, 0, 0, SWP_NOZORDER | SWP_NOSIZE); }
    HWND btn_ref = GetDlgItem(g_ui.work_panel, IDC_MOD_APPLY);
    if (btn_ref) { SetWindowPos(btn_ref, NULL, -9999, -9999, 0, 0, SWP_NOZORDER | SWP_NOSIZE); }
    if (g_ui.work_id_label) { SetWindowPos(g_ui.work_id_label, NULL, -9999, -9999, 0, 0, SWP_NOZORDER | SWP_NOSIZE); }
}

static void gui_layout_log_panel(int pw, int ph)
{
    if (!g_ui.log_panel) {
        return;
    }
    int ox = PAD;
    int cw = pw - PAD * 2;
    const int clear_w = 88;

    if (g_ui.log_clear_btn) {
        SetWindowPos(g_ui.log_clear_btn, NULL, pw - PAD - clear_w, PAD, clear_w, 28, SWP_NOZORDER);
    }
    if (g_ui.log_title) {
        SetWindowPos(g_ui.log_title, NULL, ox, PAD + 4, cw - clear_w - BTN_GAP, 22, SWP_NOZORDER);
    }
    if (g_ui.log_list) {
        SetWindowPos(g_ui.log_list, NULL, ox, LOG_HEADER_H, cw, ph - LOG_HEADER_H - PAD, SWP_NOZORDER);
    }
}

static void gui_layout_cfg_columns(int list_w)
{
    if (!g_ui.cfg_list || list_w < 200) {
        return;
    }
    int w_val = list_w * 38 / 100;
    if (w_val < 140) {
        w_val = 140;
    }
    int w_opt = list_w - w_val - 28;
    if (w_opt < 160) {
        w_opt = 160;
    }
    ListView_SetColumnWidth(g_ui.cfg_list, 0, w_opt);
    ListView_SetColumnWidth(g_ui.cfg_list, 1, w_val);
}

static void gui_layout_configs_panel(int pw, int ph)
{
    if (!g_ui.configs_panel) {
        return;
    }

    int ox = PAD;
    int cw = pw - PAD * 2;
    int y = PAD;

    const int toolbar_ids[] = { IDC_CFG_SAVE, IDC_CFG_RELOAD, IDC_CFG_DEPLOY, IDC_CFG_OPEN };
    const int toolbar_widths[] = { 88, 88, 140, 110 };
    y = gui_layout_button_row_end(g_ui.configs_panel, ox, y, cw, BTN_H, toolbar_ids, toolbar_widths, 4) + 6;

    if (g_ui.cfg_path) {
        SetWindowPos(g_ui.cfg_path, NULL, ox, y, cw, 18, SWP_NOZORDER);
        y += 22;
    }

    int tree_w = 220;
    if (cw < 720) {
        tree_w = cw * 30 / 100;
        if (tree_w < CFG_TREE_MIN_W) {
            tree_w = CFG_TREE_MIN_W;
        }
    }
    int right_x = ox + tree_w + 12;
    int list_w = cw - tree_w - 12;
    if (list_w < 240) {
        list_w = 240;
    }

    /* Editor card height: label + slider row + value edit row + apply */
    const int card_label_h = 18;
    const int card_slider_h = 28;
    const int card_edit_h = 30;
    const int card_apply_h = BTN_H;
    const int card_h = card_label_h + 4 + card_slider_h + 6 + card_edit_h + 6 + card_apply_h + PAD;

    /* Filter bar above list */
    const int filter_h = 26;
    const int filter_gap = 6;

    int list_top = y;
    if (g_ui.cfg_filter) {
        SetWindowPos(g_ui.cfg_filter, NULL, right_x, list_top, list_w, filter_h, SWP_NOZORDER);
        list_top += filter_h + filter_gap;
    }

    int list_h = ph - list_top - card_h - 8;
    if (list_h < 100) {
        list_h = 100;
    }

    if (g_ui.cfg_tree) {
        int tree_h = ph - y - PAD;
        if (tree_h < 100) tree_h = 100;
        SetWindowPos(g_ui.cfg_tree, NULL, ox, y, tree_w, tree_h, SWP_NOZORDER);
    }
    if (g_ui.cfg_list) {
        SetWindowPos(g_ui.cfg_list, NULL, right_x, list_top, list_w, list_h, SWP_NOZORDER);
        gui_layout_cfg_columns(list_w);
    }

    /* Editor card below list */
    int card_y = list_top + list_h + 8;
    if (g_ui.cfg_sel_label) {
        SetWindowPos(g_ui.cfg_sel_label, NULL, right_x, card_y, list_w, card_label_h, SWP_NOZORDER);
        card_y += card_label_h + 4;
    }

    /* Slider row: min_lbl | slider | max_lbl */
    if (g_ui.cfg_slider) {
        const int ml_w = 48;
        SetWindowPos(g_ui.cfg_min_lbl, NULL, right_x, card_y + 4, ml_w, 20, SWP_NOZORDER);
        SetWindowPos(g_ui.cfg_slider, NULL, right_x + ml_w + 4, card_y, list_w - 2 * (ml_w + 4), card_slider_h, SWP_NOZORDER);
        SetWindowPos(g_ui.cfg_max_lbl, NULL, right_x + list_w - ml_w, card_y + 4, ml_w, 20, SWP_NOZORDER);
        card_y += card_slider_h + 6;
    }

    /* Value edit + Apply */
    const int apply_w = 88;
    int edit_w = list_w - apply_w - BTN_GAP;
    if (edit_w < 120) edit_w = 120;
    if (g_ui.cfg_value_edit) {
        SetWindowPos(g_ui.cfg_value_edit, NULL, right_x, card_y, edit_w, card_edit_h, SWP_NOZORDER);
    }
    if (g_ui.cfg_apply_btn) {
        SetWindowPos(g_ui.cfg_apply_btn, NULL, right_x + edit_w + BTN_GAP, card_y, apply_w, card_edit_h, SWP_NOZORDER);
    }

    /* Hide old hint label */
    if (g_ui.cfg_hint) {
        SetWindowPos(g_ui.cfg_hint, NULL, -9999, -9999, 0, 0, SWP_NOZORDER | SWP_NOSIZE);
    }
}

static void gui_resolve_config_roots(void)
{
    strncpy(g_ui.config_root, g_ui.config_path, sizeof(g_ui.config_root) - 1);
    g_ui.config_root[sizeof(g_ui.config_root) - 1] = '\0';
    char *slash = strrchr(g_ui.config_root, '\\');
    if (!slash) {
        slash = strrchr(g_ui.config_root, '/');
    }
    if (slash) {
        *slash = '\0';
    } else {
        strncpy(g_ui.config_root, "config", sizeof(g_ui.config_root) - 1);
        g_ui.config_root[sizeof(g_ui.config_root) - 1] = '\0';
    }

    strncpy(g_ui.repo_root, g_ui.config_root, sizeof(g_ui.repo_root) - 1);
    g_ui.repo_root[sizeof(g_ui.repo_root) - 1] = '\0';
    slash = strrchr(g_ui.repo_root, '\\');
    if (!slash) {
        slash = strrchr(g_ui.repo_root, '/');
    }
    if (slash) {
        *slash = '\0';
    } else {
        g_ui.repo_root[0] = '\0';
    }
}

static HTREEITEM gui_cfg_find_category(HWND tree, const char *cat)
{
    if (!tree || !cat) {
        return NULL;
    }
    HTREEITEM item = TreeView_GetRoot(tree);
    while (item) {
        char buf[64];
        TVITEMA tvi;
        ZeroMemory(&tvi, sizeof(tvi));
        tvi.mask = TVIF_TEXT | TVIF_HANDLE;
        tvi.hItem = item;
        tvi.pszText = buf;
        tvi.cchTextMax = (int)sizeof(buf);
        TreeView_GetItem(tree, &tvi);
        if (_stricmp(buf, cat) == 0) {
            return item;
        }
        item = TreeView_GetNextSibling(tree, item);
    }
    return NULL;
}

static void gui_configs_scan_tree(void)
{
    if (!g_ui.cfg_tree) {
        return;
    }

    TreeView_DeleteAllItems(g_ui.cfg_tree);
    gui_resolve_config_roots();
    memset(&g_ui.cfg_browser, 0, sizeof(g_ui.cfg_browser));
    if (config_browser_scan(g_ui.config_root, &g_ui.cfg_browser) != 0) {
        gui_post_log("Failed to scan config folder", 1);
        return;
    }

    for (int i = 0; i < g_ui.cfg_browser.count; i++) {
        ConfigBrowserEntry *e = &g_ui.cfg_browser.entries[i];
        HTREEITEM parent = gui_cfg_find_category(g_ui.cfg_tree, e->category);
        if (!parent) {
            TVINSERTSTRUCTA tvis;
            ZeroMemory(&tvis, sizeof(tvis));
            tvis.hParent = TVI_ROOT;
            tvis.hInsertAfter = TVI_LAST;
            tvis.item.mask = TVIF_TEXT | TVIF_PARAM;
            tvis.item.pszText = e->category;
            tvis.item.lParam = -1;
            parent = TreeView_InsertItem(g_ui.cfg_tree, &tvis);
        }

        const char *base = strrchr(e->relative, '\\');
        if (!base) {
            base = strrchr(e->relative, '/');
        }
        if (base) {
            base++;
        } else {
            base = e->relative;
        }

        TVINSERTSTRUCTA tvis;
        ZeroMemory(&tvis, sizeof(tvis));
        tvis.hParent = parent;
        tvis.hInsertAfter = TVI_LAST;
        tvis.item.mask = TVIF_TEXT | TVIF_PARAM;
        tvis.item.pszText = (LPSTR)base;
        tvis.item.lParam = i;
        TreeView_InsertItem(g_ui.cfg_tree, &tvis);
    }
}

static void gui_configs_fill_list_filtered(const char *filter)
{
    if (!g_ui.cfg_list) {
        return;
    }
    ListView_DeleteAllItems(g_ui.cfg_list);
    int row = 0;
    for (int i = 0; i < g_ui.cfg_options.count; i++) {
        ConfigOption *opt = &g_ui.cfg_options.items[i];

        /* Filter */
        if (filter && filter[0]) {
            char key_lc[CONFIG_OPT_KEY_MAX + 96];
            char flt_lc[128];
            strncpy(key_lc, opt->key, sizeof(key_lc) - 1);
            key_lc[sizeof(key_lc) - 1] = '\0';
            strncpy(flt_lc, filter, sizeof(flt_lc) - 1);
            flt_lc[sizeof(flt_lc) - 1] = '\0';
            for (char *p = key_lc; *p; p++) { *p = (char)tolower((unsigned char)*p); }
            for (char *p = flt_lc; *p; p++) { *p = (char)tolower((unsigned char)*p); }
            if (!strstr(key_lc, flt_lc)) {
                continue;
            }
        }

        char label[CONFIG_OPT_KEY_MAX + 96];
        if (opt->group[0] && strncmp(opt->key, opt->group, strlen(opt->group)) != 0) {
            snprintf(label, sizeof(label), "%s  ·  %s", opt->group, opt->key);
        } else {
            strncpy(label, opt->key, sizeof(label) - 1);
            label[sizeof(label) - 1] = '\0';
        }

        LVITEMA item;
        ZeroMemory(&item, sizeof(item));
        item.mask = LVIF_TEXT | LVIF_PARAM;
        item.iItem = row;
        item.pszText = label;
        item.lParam = (LPARAM)i;    /* original cfg_options index */
        ListView_InsertItem(g_ui.cfg_list, &item);

        char valbuf[CONFIG_OPT_VAL_MAX + 4];
        if (opt->dirty) {
            snprintf(valbuf, sizeof(valbuf), "%s *", opt->value);
        } else {
            strncpy(valbuf, opt->value, sizeof(valbuf) - 1);
            valbuf[sizeof(valbuf) - 1] = '\0';
        }
        ListView_SetItemText(g_ui.cfg_list, row, 1, valbuf);
        row++;
    }
}

static void gui_configs_fill_list(void)
{
    char filter[128] = "";
    if (g_ui.cfg_filter) {
        GetWindowTextA(g_ui.cfg_filter, filter, sizeof(filter));
    }
    gui_configs_fill_list_filtered(filter);
}

static void gui_configs_on_list_sel(int orig_index)
{
    if (orig_index < 0 || orig_index >= g_ui.cfg_options.count) {
        g_ui.cfg_sel_index = -1;
        if (g_ui.cfg_value_edit) {
            SetWindowTextA(g_ui.cfg_value_edit, "");
            EnableWindow(g_ui.cfg_value_edit, FALSE);
        }
        if (g_ui.cfg_apply_btn) {
            EnableWindow(g_ui.cfg_apply_btn, FALSE);
        }
        if (g_ui.cfg_sel_label) {
            SetWindowTextA(g_ui.cfg_sel_label, "Select an option above");
        }
        if (g_ui.cfg_slider) {
            ShowWindow(g_ui.cfg_slider, SW_HIDE);
        }
        return;
    }

    g_ui.cfg_sel_index = orig_index;
    ConfigOption *opt = &g_ui.cfg_options.items[orig_index];

    if (g_ui.cfg_sel_label) {
        char caption[320];
        snprintf(caption, sizeof(caption), "%s", opt->key);
        SetWindowTextA(g_ui.cfg_sel_label, caption);
    }

    gui_cfg_setup_editor(orig_index);
}

static void gui_cfg_setup_editor(int orig_index)
{
    if (orig_index < 0 || orig_index >= g_ui.cfg_options.count) {
        return;
    }
    ConfigOption *opt = &g_ui.cfg_options.items[orig_index];
    bool editable = opt->key[0] != '(';
    const char *val = opt->value;

    /* Detect numeric value */
    char *endp = NULL;
    double d = strtod(val, &endp);
    bool is_number = (endp && endp != val && *endp == '\0' && val[0] != '\0');
    bool has_dot = is_number && (strchr(val, '.') != NULL);

    if (g_ui.cfg_value_edit) {
        g_ui.cfg_slider_updating = true;
        SetWindowTextA(g_ui.cfg_value_edit, val);
        EnableWindow(g_ui.cfg_value_edit, editable ? TRUE : FALSE);
        g_ui.cfg_slider_updating = false;
    }
    if (g_ui.cfg_apply_btn) {
        EnableWindow(g_ui.cfg_apply_btn, editable ? TRUE : FALSE);
    }

    if (is_number && editable && g_ui.cfg_slider) {
        double dmin, dmax;
        int scale;
        if (!has_dot && d >= 0.0 && d <= 1.0 && (d == 0.0 || d == 1.0)) {
            /* bool-like */
            dmin = 0; dmax = 1; scale = 1;
        } else if (has_dot) {
            scale = 100;
            dmin = 0.0;
            dmax = (d <= 1.0) ? 1.0 : (d * 2.0 > 10.0 ? d * 2.0 : 10.0);
        } else {
            scale = 1;
            dmin = 0;
            double hi = d * 2.0;
            if (hi < 10.0) hi = 10.0;
            if (hi > 10000.0) hi = 10000.0;
            dmax = hi;
        }
        g_cfg_slider_scale = scale;
        int smin = (int)(dmin * scale);
        int smax = (int)(dmax * scale);
        int spos = (int)(d * scale);
        if (spos < smin) spos = smin;
        if (spos > smax) spos = smax;

        g_ui.cfg_slider_updating = true;
        SendMessageA(g_ui.cfg_slider, TBM_SETRANGEMIN, FALSE, (LPARAM)smin);
        SendMessageA(g_ui.cfg_slider, TBM_SETRANGEMAX, TRUE,  (LPARAM)smax);
        SendMessageA(g_ui.cfg_slider, TBM_SETPOS,      TRUE,  (LPARAM)spos);
        g_ui.cfg_slider_updating = false;

        char mn[32], mx[32];
        if (scale > 1) {
            snprintf(mn, sizeof(mn), "%.2f", dmin);
            snprintf(mx, sizeof(mx), "%.2f", dmax);
        } else {
            snprintf(mn, sizeof(mn), "%d", smin);
            snprintf(mx, sizeof(mx), "%d", smax);
        }
        if (g_ui.cfg_min_lbl) SetWindowTextA(g_ui.cfg_min_lbl, mn);
        if (g_ui.cfg_max_lbl) SetWindowTextA(g_ui.cfg_max_lbl, mx);
        ShowWindow(g_ui.cfg_slider, SW_SHOW);
        EnableWindow(g_ui.cfg_slider, TRUE);
    } else if (g_ui.cfg_slider) {
        ShowWindow(g_ui.cfg_slider, SW_HIDE);
    }
}

static void gui_cfg_on_slider_pos(void)
{
    if (g_ui.cfg_slider_updating || !g_ui.cfg_slider || !g_ui.cfg_value_edit) {
        return;
    }
    int pos = (int)SendMessageA(g_ui.cfg_slider, TBM_GETPOS, 0, 0);
    int scale = g_cfg_slider_scale > 0 ? g_cfg_slider_scale : 1;
    char buf[64];
    if (scale > 1) {
        double v = (double)pos / scale;
        snprintf(buf, sizeof(buf), "%.2f", v);
    } else {
        snprintf(buf, sizeof(buf), "%d", pos);
    }
    g_ui.cfg_slider_updating = true;
    SetWindowTextA(g_ui.cfg_value_edit, buf);
    g_ui.cfg_slider_updating = false;

    /* Auto-apply on slider change */
    if (g_ui.cfg_sel_index >= 0 && g_ui.cfg_sel_index < g_ui.cfg_options.count) {
        config_options_set(&g_ui.cfg_options, g_ui.cfg_sel_index, buf);
        gui_configs_fill_list();
        /* Re-select item */
        int count = ListView_GetItemCount(g_ui.cfg_list);
        for (int r = 0; r < count; r++) {
            LVITEMA li;
            ZeroMemory(&li, sizeof(li));
            li.mask = LVIF_PARAM;
            li.iItem = r;
            if (ListView_GetItem(g_ui.cfg_list, &li) && (int)li.lParam == g_ui.cfg_sel_index) {
                ListView_SetItemState(g_ui.cfg_list, r, LVIS_SELECTED, LVIS_SELECTED);
                break;
            }
        }
    }
}

static void gui_configs_load_file(int entry_index)
{
    if (entry_index < 0 || entry_index >= g_ui.cfg_browser.count) {
        return;
    }

    ConfigBrowserEntry *e = &g_ui.cfg_browser.entries[entry_index];
    char abs_path[512];
    if (config_browser_abs_path(g_ui.config_root, e->relative, abs_path, sizeof(abs_path)) != 0) {
        gui_post_log("Invalid config path", 1);
        return;
    }

    config_options_clear(&g_ui.cfg_options);
    if (config_options_load(abs_path, &g_ui.cfg_options) != 0) {
        gui_post_log("Could not parse config options for this file", 1);
        ListView_DeleteAllItems(g_ui.cfg_list);
        SetWindowTextA(g_ui.cfg_value_edit, "");
        g_ui.cfg_sel_rel[0] = '\0';
        g_ui.cfg_sel_index = -1;
        return;
    }

    strncpy(g_ui.cfg_sel_rel, e->relative, sizeof(g_ui.cfg_sel_rel) - 1);
    g_ui.cfg_sel_rel[sizeof(g_ui.cfg_sel_rel) - 1] = '\0';
    g_ui.cfg_sel_index = -1;
    /* Reset editor state */
    if (g_ui.cfg_slider) ShowWindow(g_ui.cfg_slider, SW_HIDE);
    if (g_ui.cfg_sel_label) SetWindowTextA(g_ui.cfg_sel_label, "Select an option above");
    gui_configs_fill_list();
    if (g_ui.cfg_path) {
        char status[640];
        snprintf(
            status,
            sizeof(status),
            "%s  ·  %d options",
            g_ui.cfg_sel_rel[0] ? g_ui.cfg_sel_rel : "",
            g_ui.cfg_options.count);
        SetWindowTextA(g_ui.cfg_path, status);
    }
    SetWindowTextA(g_ui.cfg_value_edit, "");

    char msg[320];
    snprintf(
        msg,
        sizeof(msg),
        "Loaded %d option(s) from %s (%s)",
        g_ui.cfg_options.count,
        e->relative,
        config_options_format_name(g_ui.cfg_options.format));
    gui_post_log(msg, 0);
}

static void gui_configs_apply_value(void)
{
    int vis_sel = ListView_GetNextItem(g_ui.cfg_list, -1, LVNI_SELECTED);
    if (vis_sel < 0) {
        gui_post_log("Select an option row first", 1);
        return;
    }

    /* Get original cfg_options index from lParam */
    LVITEMA li;
    ZeroMemory(&li, sizeof(li));
    li.mask = LVIF_PARAM;
    li.iItem = vis_sel;
    if (!ListView_GetItem(g_ui.cfg_list, &li)) {
        return;
    }
    int orig = (int)li.lParam;
    if (orig < 0 || orig >= g_ui.cfg_options.count) {
        return;
    }

    ConfigOption *opt = &g_ui.cfg_options.items[orig];
    if (opt->key[0] == '(') {
        gui_post_log("This row is read-only", 1);
        return;
    }

    char buf[CONFIG_OPT_VAL_MAX];
    GetWindowTextA(g_ui.cfg_value_edit, buf, sizeof(buf));
    if (config_options_set(&g_ui.cfg_options, orig, buf) != 0) {
        gui_post_log("Failed to apply value", 1);
        return;
    }

    gui_configs_fill_list();
    /* Re-select visually */
    int count = ListView_GetItemCount(g_ui.cfg_list);
    for (int r = 0; r < count; r++) {
        LVITEMA li2;
        ZeroMemory(&li2, sizeof(li2));
        li2.mask = LVIF_PARAM;
        li2.iItem = r;
        if (ListView_GetItem(g_ui.cfg_list, &li2) && (int)li2.lParam == orig) {
            ListView_SetItemState(g_ui.cfg_list, r, LVIS_SELECTED, LVIS_SELECTED);
            ListView_EnsureVisible(g_ui.cfg_list, r, FALSE);
            break;
        }
    }
    gui_post_log("Option updated — click Save to write the file", 0);
}

static void gui_configs_save(void)
{
    if (!g_ui.cfg_options.path[0]) {
        gui_post_log("Select a config file first", 1);
        return;
    }
    if (config_options_save(&g_ui.cfg_options) != 0) {
        gui_post_log("Failed to save config file", 1);
        return;
    }
    gui_configs_fill_list();
    gui_post_log("Config file saved", 0);
}

static void gui_configs_reload(void)
{
    if (!g_ui.cfg_sel_rel[0]) {
        config_options_clear(&g_ui.cfg_options);
        gui_configs_scan_tree();
        if (g_ui.cfg_list) {
            ListView_DeleteAllItems(g_ui.cfg_list);
        }
        SetWindowTextA(g_ui.cfg_value_edit, "");
        gui_post_log("Config tree refreshed", 0);
        return;
    }

    int idx = -1;
    for (int i = 0; i < g_ui.cfg_browser.count; i++) {
        if (_stricmp(g_ui.cfg_browser.entries[i].relative, g_ui.cfg_sel_rel) == 0) {
            idx = i;
            break;
        }
    }
    if (idx >= 0) {
        gui_configs_load_file(idx);
        gui_post_log("Config reloaded from disk", 0);
    } else {
        gui_configs_scan_tree();
        gui_post_log("Selected file no longer in tree — rescanned", 0);
    }
}

static void gui_configs_deploy(void)
{
    gui_resolve_config_roots();
    if (!g_ui.repo_root[0]) {
        gui_post_log("Could not resolve repo root for deploy", 1);
        return;
    }
    gui_post_log("Deploying configs to server...", 0);
    int rc = config_browser_deploy(g_ui.repo_root);
    if (rc == 0) {
        gui_post_log("Config deploy finished", 0);
    } else {
        gui_post_log("Config deploy failed — see Activity Log", 1);
    }
}

static void gui_configs_open_folder(void)
{
    gui_resolve_config_roots();
    if (g_ui.config_root[0]) {
        ShellExecuteA(NULL, "open", g_ui.config_root, NULL, NULL, SW_SHOW);
    }
}

static void gui_layout_settings_panel(int pw)
{
    if (!g_ui.settings_panel) {
        return;
    }

    /* Stretch the mission field and MOTD fields to fill available width */
    const int lx = 16;
    const int lw = 130;
    const int ex = lx + lw + 6;
    int field_w = pw - ex - 16;
    if (field_w < 120) {
        field_w = 120;
    }

    if (g_ui.set.mission) {
        RECT rc;
        GetWindowRect(g_ui.set.mission, &rc);
        MapWindowPoints(NULL, g_ui.settings_panel, (POINT *)&rc, 2);
        SetWindowPos(g_ui.set.mission, NULL, rc.left, rc.top, field_w, rc.bottom - rc.top, SWP_NOZORDER);
    }

    int motd_w = pw - lx - 68 - 16;
    if (motd_w < 120) {
        motd_w = 120;
    }
    HWND motds[] = { g_ui.set.motd1, g_ui.set.motd2, g_ui.set.motd3 };
    for (size_t i = 0; i < sizeof(motds) / sizeof(motds[0]); i++) {
        if (motds[i]) {
            RECT rc;
            GetWindowRect(motds[i], &rc);
            MapWindowPoints(NULL, g_ui.settings_panel, (POINT *)&rc, 2);
            SetWindowPos(motds[i], NULL, rc.left, rc.top, motd_w, rc.bottom - rc.top, SWP_NOZORDER);
        }
    }
}

static void gui_layout_mod_columns(int list_w)
{
    if (!g_ui.mod_list || list_w < 200) {
        return;
    }
    /* 3 columns: Mod | Status | Type */
    int w_status = 80;
    int w_type = 80;
    int w_mod = list_w - w_status - w_type - 26;
    if (w_mod < 140) {
        w_mod = 140;
    }
    ListView_SetColumnWidth(g_ui.mod_list, 0, w_mod);
    ListView_SetColumnWidth(g_ui.mod_list, 1, w_status);
    ListView_SetColumnWidth(g_ui.mod_list, 2, w_type);
}

static void gui_resize_window(int client_w, int client_h)
{
    if (!g_ui.tab_page) {
        return;
    }

    const int margin = 12;
    const int tab_y = 88;
    const int tab_h = 34;
    const int tab_gap = 4;
    int inner_w = client_w - margin * 2;
    if (inner_w < 320) {
        inner_w = 320;
    }

    int tab_btn_w = (inner_w - tab_gap * 4) / 5;
    if (tab_btn_w < 72) {
        tab_btn_w = 72;
    }
    for (int i = 0; i < 5; i++) {
        if (g_ui.tab_btns[i]) {
            SetWindowPos(
                g_ui.tab_btns[i],
                NULL,
                margin + i * (tab_btn_w + tab_gap),
                tab_y,
                tab_btn_w,
                tab_h,
                SWP_NOZORDER);
        }
    }

    const int content_y = tab_y + tab_h + 8;
    int content_h = client_h - content_y - margin;
    if (content_h < 240) {
        content_h = 240;
    }

    SetWindowPos(g_ui.tab_page, HWND_TOP, margin, content_y, inner_w, content_h, SWP_SHOWWINDOW);
    gui_layout_toolbar(client_w);
    gui_resize_content(inner_w, content_h);
}

static void gui_apply_dark_listview(HWND lv)
{
    ListView_SetBkColor(lv, CLR_CARD);
    ListView_SetTextColor(lv, CLR_TEXT);
    ListView_SetTextBkColor(lv, CLR_CARD);

    HWND hdr = ListView_GetHeader(lv);
    if (hdr) {
        SetWindowTheme(hdr, L"", L"");
    }
}

static void gui_populate_mod_list(void)
{
    if (!g_ui.mod_list) {
        return;
    }
    g_ui.mod_list_filling = true;
    ListView_DeleteAllItems(g_ui.mod_list);

    ServerConfig cfg;
    char config_path[DAYZ_MAX_PATH];
    if (app_load_config(&cfg, &g_ui.mod_cache, config_path, sizeof(config_path)) != 0) {
        g_ui.mod_list_filling = false;
        return;
    }
    strncpy(g_ui.config_path, config_path, sizeof(g_ui.config_path) - 1);
    mods_detect_installed(&cfg, &g_ui.mod_cache);

    for (int i = 0; i < g_ui.mod_cache.count; i++) {
        ModEntry *m = &g_ui.mod_cache.entries[i];
        LVITEMA item;
        ZeroMemory(&item, sizeof(item));
        item.mask = LVIF_TEXT;
        item.iItem = i;
        item.pszText = (LPSTR)m->folder;
        ListView_InsertItem(g_ui.mod_list, &item);

        /* 3-column layout: Mod | Status | Type */
        char tmp[DAYZ_MAX_PATH];
        const char *st;
        if (m->installed) {
            st = "Linked";
        } else if (steam_workshop_find_mod(m->workshop_id, tmp, sizeof(tmp))) {
            st = "In Steam";
        } else {
            st = "Missing";
        }
        ListView_SetItemText(g_ui.mod_list, i, 1, (LPSTR)st);
        ListView_SetItemText(g_ui.mod_list, i, 2, m->custom ? "Custom" : (m->required ? "Required" : "Built-in"));
        ListView_SetCheckState(g_ui.mod_list, i, m->enabled);
    }
    g_ui.mod_list_filling = false;
}

static void gui_save_mod_checks(void)
{
    if (!g_ui.mod_list) {
        return;
    }
    int count = ListView_GetItemCount(g_ui.mod_list);
    for (int i = 0; i < count && i < g_ui.mod_cache.count; i++) {
        g_ui.mod_cache.entries[i].enabled = ListView_GetCheckState(g_ui.mod_list, i) != 0;
    }
    app_save_mod_enabled_state(&g_ui.mod_cache, g_ui.config_path);
}

static void gui_refresh_status(void)
{
    AppStatus st;
    if (app_get_status(&st) != 0) {
        return;
    }

    gui_check_startup_crash(&st);
    gui_check_save_stuck(&st);

    /* Big status word — short, uppercase, for g_font_status display */
    char buf[256];
    char status_word[64];
    if (st.running) {
        if (st.save_load_stuck) {
            snprintf(status_word, sizeof(status_word), "STUCK");
            snprintf(buf, sizeof(buf), "Server: STUCK (corrupt save)");
        } else if (st.mission_ready) {
            snprintf(status_word, sizeof(status_word), "ONLINE");
            snprintf(buf, sizeof(buf), "Server: JOINABLE");
        } else if (st.loading_slow) {
            snprintf(status_word, sizeof(status_word), "LOADING");
            snprintf(buf, sizeof(buf), "Server: LOADING (slow — reduce loot)");
        } else if (st.fresh_world_loading) {
            snprintf(status_word, sizeof(status_word), "BOOTING");
            if (strcmp(st.boot_phase, "finalizing") == 0) {
                snprintf(buf, sizeof(buf), "Server: FINALIZING (almost joinable)");
            } else if (strcmp(st.boot_phase, "loading_map_first_boot") == 0) {
                snprintf(buf, sizeof(buf), "Server: LOADING MAP (first boot 60-90 min)");
            } else {
                snprintf(buf, sizeof(buf), "Server: BUILDING WORLD (first boot)");
            }
        } else if (strcmp(st.boot_phase, "finalizing") == 0) {
            snprintf(status_word, sizeof(status_word), "FINALIZING");
            snprintf(buf, sizeof(buf), "Server: FINALIZING (almost joinable)");
        } else {
            int online = 0;
            int max_q = 0;
            bool query_ok = server_query_players(st.port, st.query_port, &online, &max_q) == 0;
            if (query_ok && max_q > 0) {
                snprintf(status_word, sizeof(status_word), "ONLINE");
                snprintf(buf, sizeof(buf), "Server: ONLINE (loading mission)");
            } else {
                snprintf(status_word, sizeof(status_word), "LOADING");
                snprintf(buf, sizeof(buf), "Server: LOADING");
            }
        }
    } else if (g_ui.start_in_progress) {
        snprintf(status_word, sizeof(status_word), "STARTING...");
        snprintf(buf, sizeof(buf), "Server: STARTING...");
    } else {
        snprintf(status_word, sizeof(status_word), "OFFLINE");
        snprintf(buf, sizeof(buf), "Server: OFFLINE");
    }
    gui_set_stat(g_ui.stats[0], status_word);
    (void)buf;

    snprintf(buf, sizeof(buf), "Players: %d / %d", st.players_online, st.max_players);
    gui_set_stat(g_ui.stats[1], buf);

    snprintf(buf, sizeof(buf), "Mods: %d ready / %d enabled / %d linked", st.mods_launch_ready, st.mods_enabled, st.mods_linked);
    gui_set_stat(g_ui.stats[2], buf);

    snprintf(buf, sizeof(buf), "Loot multiplier: x%.1f", st.loot_multiplier);
    gui_set_stat(g_ui.stats[3], buf);

    snprintf(buf, sizeof(buf), "Hostname: %s", st.hostname);
    gui_set_stat(g_ui.stats[4], buf);

    snprintf(buf, sizeof(buf), "Local:  %s  (query UDP %d)", st.connect_local, st.query_port);
    gui_set_stat(g_ui.stats[5], buf);

    snprintf(buf, sizeof(buf), "LAN:    %s", st.connect_lan);
    gui_set_stat(g_ui.stats[6], buf);

    snprintf(buf, sizeof(buf), "Public: %s", st.connect_public);
    gui_set_stat(g_ui.stats[7], buf);

    if (g_ui.hint_label) {
        char hint[384];
        ServerConfig hint_cfg;
        ModList hint_list;
        char hint_path[DAYZ_MAX_PATH];
        bool anim_conflict = false;
        if (app_load_config(&hint_cfg, &hint_list, hint_path, sizeof(hint_path)) == 0) {
            anim_conflict = mods_has_animation_conflict(&hint_list);
        }
        if (st.save_load_stuck) {
            snprintf(
                hint,
                sizeof(hint),
                "World save is corrupted — server cannot accept players. "
                "Click Stop Server, then Reset World Storage, then Start once and wait for JOINABLE.");
        } else if (st.running) {
            if (st.mission_ready) {
                snprintf(
                    hint,
                    sizeof(hint),
                    "Server is ready — DayZ Launcher -> DIRECT CONNECT -> %s. "
                    "Click KEEP CURRENT SELECTION AND JOIN if mod list fails.",
                    st.connect_local);
            } else if (strcmp(st.boot_phase, "loading_map_first_boot") == 0) {
                snprintf(
                    hint,
                    sizeof(hint),
                    "First boot: loading map entities (%d min elapsed, usually 60-90 min total). "
                    "DO NOT stop or restart. Wait for JOINABLE, then Direct Connect %s.",
                    st.boot_elapsed_min,
                    st.connect_local);
            } else if (strcmp(st.boot_phase, "finalizing") == 0) {
                snprintf(
                    hint,
                    sizeof(hint),
                    "Server is finalizing — OnMissionStart should arrive soon. "
                    "Wait for JOINABLE, then Direct Connect %s.",
                    st.connect_local);
            } else if (st.fresh_world_loading) {
                snprintf(
                    hint,
                    sizeof(hint),
                    "First boot after a world wipe rebuilds the entire map (30-60+ min with mods). "
                    "Do NOT reset storage again. Wait for JOINABLE, then Direct Connect %s.",
                    st.connect_local);
            } else if (st.loading_slow || st.loot_multiplier >= 8.0f) {
                snprintf(
                    hint,
                    sizeof(hint),
                    "Loot x%.0f makes first boot very slow (30-90+ min). "
                    "Settings -> set loot to x5, Stop Server, Reset World Storage, Start once. "
                    "Close DayZ Launcher until JOINABLE.",
                    st.loot_multiplier);
            } else {
                snprintf(
                    hint,
                    sizeof(hint),
                    "Server is loading (10-20 min with many mods). "
                    "Close DayZ Launcher auto-connect (Parameters tab) or it may kill the server. "
                    "Do not click Start again until status says JOINABLE.");
            }
        } else if (anim_conflict) {
            snprintf(
                hint,
                sizeof(hint),
                "Warning: Survivor Animations and DayZ-Expansion-Animations conflict. "
                "Disable one, then Stop and Start the server.");
        } else if (st.mods_missing_enabled > 0) {
            snprintf(
                hint,
                sizeof(hint),
                "Warning: %d enabled mod(s) are not linked - use Link All Missing on the Workshop tab. "
                "Join via Direct Connect (127.0.0.1). See server\\JOIN_INFO.txt.",
                st.mods_missing_enabled);
        } else if (st.mods_launch_ready > 25) {
            snprintf(
                hint,
                sizeof(hint),
                "Warning: %d mods on server - DayZ Launcher may fail to list them. "
                "Use Direct Connect (127.0.0.1:%d) and KEEP CURRENT SELECTION AND JOIN.",
                st.mods_launch_ready,
                st.port);
        } else {
            snprintf(
                hint,
                sizeof(hint),
                "Use DIRECT CONNECT with %s. The LAN tab does not list local servers.",
                st.connect_local);
        }
        SetWindowTextA(g_ui.hint_label, hint);
        InvalidateRect(g_ui.hint_label, NULL, TRUE);
        if (g_ui.dash_panel) {
            RECT pr;
            GetClientRect(g_ui.dash_panel, &pr);
            gui_layout_dash_panel(pr.right - pr.left, pr.bottom - pr.top);
        }
    }

    if (st.running && !st.mission_ready) {
        SetTimer(g_ui.hwnd, IDT_STATUS, 2000, NULL);
    } else if (!g_ui.start_in_progress) {
        SetTimer(g_ui.hwnd, IDT_STATUS, 4000, NULL);
    }
}

static unsigned __stdcall worker_install(void *arg)
{
    (void)arg;
    int rc = app_install();
    InterlockedExchange(&g_ui.busy, 0);
    PostMessageA(g_ui.hwnd, WM_APP_DONE, (WPARAM)rc, WM_APP_DONE_INSTALL);
    return 0;
}

static unsigned __stdcall worker_sync_mod(void *arg)
{
    int idx = (int)(INT_PTR)arg;
    int rc = app_sync_workshop_mod(idx);
    InterlockedExchange(&g_ui.busy, 0);
    PostMessageA(g_ui.hwnd, WM_APP_DONE, (WPARAM)rc, WM_APP_DONE_MOD);
    return 0;
}

static unsigned __stdcall worker_add_mod(void *arg)
{
    char *wid = (char *)arg;
    int rc = app_add_workshop_mod(wid, NULL);
    free(wid);
    InterlockedExchange(&g_ui.busy, 0);
    PostMessageA(g_ui.hwnd, WM_APP_DONE, (WPARAM)rc, WM_APP_DONE_ADD);
    return 0;
}

static unsigned __stdcall worker_remove_mod(void *arg)
{
    int idx = (int)(INT_PTR)arg;
    int rc = app_remove_workshop_mod(idx);
    InterlockedExchange(&g_ui.busy, 0);
    PostMessageA(g_ui.hwnd, WM_APP_DONE, (WPARAM)rc, WM_APP_DONE_REMOVE);
    return 0;
}

typedef struct {
    int count;
    int indices[64];
} ModRemoveBatch;

static unsigned __stdcall worker_remove_mods_batch(void *arg)
{
    ModRemoveBatch *batch = (ModRemoveBatch *)arg;
    int ok = 0;
    int fail = 0;
    app_remove_workshop_mods(batch->indices, batch->count, &ok, &fail);
    free(batch);
    InterlockedExchange(&g_ui.busy, 0);
    PostMessageA(g_ui.hwnd, WM_APP_DONE, (WPARAM)((fail << 16) | (ok & 0xFFFF)), WM_APP_DONE_REMOVE_BATCH);
    return 0;
}

static unsigned __stdcall worker_link_all_mods(void *arg)
{
    (void)arg;
    ServerConfig cfg;
    ModList list;
    char config_path[DAYZ_MAX_PATH];
    int rc = 0;

    if (app_load_config(&cfg, &list, config_path, sizeof(config_path)) != 0) {
        rc = 1;
    } else {
        for (int i = 0; i < list.count; i++) {
            if (!list.entries[i].enabled) {
                continue;
            }
            if (list.entries[i].installed) {
                continue;
            }
            if (app_sync_workshop_mod(i) != 0) {
                rc = 1;
            }
        }
    }

    InterlockedExchange(&g_ui.busy, 0);
    PostMessageA(g_ui.hwnd, WM_APP_DONE, (WPARAM)rc, WM_APP_DONE_MOD);
    return 0;
}

static unsigned __stdcall worker_start(void *arg)
{
    (void)arg;
    int rc = 1;

    if (InterlockedExchange(&g_ui.restart_before_start, 0) != 0) {
        gui_post_log("Stopping server before restart...", 0);
        if (app_stop() != 0) {
            gui_post_log("Could not stop the running server — try Stop Server first", 1);
            InterlockedExchange(&g_ui.busy, 0);
            PostMessageA(g_ui.hwnd, WM_APP_DONE, (WPARAM)1, WM_APP_DONE_START);
            return 0;
        }
        for (int i = 0; i < 60; i++) {
            if (!server_is_running()) {
                break;
            }
            Sleep(250);
        }
        if (server_is_running()) {
            gui_post_log("Server did not stop in time — click Stop Server and wait", 1);
            InterlockedExchange(&g_ui.busy, 0);
            PostMessageA(g_ui.hwnd, WM_APP_DONE, (WPARAM)1, WM_APP_DONE_START);
            return 0;
        }
        Sleep(2000);
    }

    rc = app_start();
    InterlockedExchange(&g_ui.busy, 0);
    PostMessageA(g_ui.hwnd, WM_APP_DONE, (WPARAM)(rc == 0 ? 0 : 1), WM_APP_DONE_START);
    return 0;
}

static unsigned __stdcall worker_stop(void *arg)
{
    (void)arg;
    int rc = app_stop();
    InterlockedExchange(&g_ui.busy, 0);
    PostMessageA(g_ui.hwnd, WM_APP_DONE, (WPARAM)(rc == 0 ? 0 : 1), WM_APP_DONE_STOP);
    return 0;
}

static void gui_show_join_help(void)
{
    AppStatus st;
    char msg[1024];
    const char *addr = "127.0.0.1:2302";
    if (app_get_status(&st) == 0) {
        addr = st.connect_local;
    }
    snprintf(
        msg,
        sizeof(msg),
        "The DayZ Launcher Direct Connect button often does NOTHING with many mods.\n"
        "Your DayZ game folder also has no @mod folders — the launcher never loads them.\n\n"
        "USE THIS INSTEAD:\n"
        "  Double-click PLAY_LOCAL.bat next to DayZServerManager.exe\n"
        "  (or click Play Local on the Dashboard)\n\n"
        "It starts DayZ with the exact server mod paths and connects to %s.\n\n"
        "Steps:\n"
        "1. Wait until Dashboard says ONLINE / Player connect enabled.\n"
        "2. Close DayZ completely (system tray too).\n"
        "3. Run PLAY_LOCAL.bat.\n\n"
        "Launcher fallback: PARAMETERS tab, IP 127.0.0.1, port 2302, enable all mods on MODS tab.",
        addr);
    MessageBoxA(g_ui.hwnd, msg, "How to Join Your Server", MB_OK | MB_ICONINFORMATION);
}

static void gui_launch_play_local(void)
{
    AppStatus st;
    if (app_get_status(&st) != 0) {
        return;
    }

    char play_path[DAYZ_MAX_PATH];
    snprintf(play_path, sizeof(play_path), "%s%c..%cPLAY_LOCAL.bat", st.root, '\\', '\\');
    path_normalize(play_path);

    if (GetFileAttributesA(play_path) == INVALID_FILE_ATTRIBUTES) {
        path_join(play_path, sizeof(play_path), st.root, "PLAY_LOCAL.bat");
    }

    if (GetFileAttributesA(play_path) == INVALID_FILE_ATTRIBUTES) {
        MessageBoxA(
            g_ui.hwnd,
            "PLAY_LOCAL.bat not found.\nClick Start Server once to generate it.",
            "Play Local",
            MB_OK | MB_ICONWARNING);
        return;
    }

    HINSTANCE rc = ShellExecuteA(NULL, "open", play_path, NULL, NULL, SW_SHOW);
    if ((INT_PTR)rc <= 32) {
        MessageBoxA(g_ui.hwnd, "Could not run PLAY_LOCAL.bat", "Play Local", MB_OK | MB_ICONERROR);
    }
}

static void gui_check_save_stuck(const AppStatus *st)
{
    if (!st->running || !st->save_load_stuck || g_ui.stuck_notified) {
        return;
    }
    g_ui.stuck_notified = true;
    gui_post_log(
        "World save corrupted (OnStoreLoad errors) — Direct Connect will not work. "
        "Stop Server, Reset World Storage, then Start again.",
        1);
    MessageBoxA(
        g_ui.hwnd,
        "The server is running but stuck loading a corrupted world save.\n\n"
        "You cannot join until this is fixed.\n\n"
        "1. Click Stop Server\n"
        "2. Click Reset World Storage on Dashboard\n"
        "3. Click Start Server once and wait for JOINABLE\n\n"
        "Cause: stopping with taskkill or restarting mid-load corrupts storage_1.",
        "Corrupted World Save",
        MB_OK | MB_ICONWARNING);
}

static void gui_check_startup_crash(const AppStatus *st)
{
    if (!g_ui.expect_running || g_ui.crash_notified || st->running) {
        return;
    }
    if (GetTickCount() - g_ui.started_at > 600000) {
        g_ui.expect_running = false;
        return;
    }

    g_ui.expect_running = false;
    g_ui.crash_notified = true;
    gui_post_log(
        "Server exited during startup — corrupt world save OR mod conflict. "
        "Check server\\error.log tail. Dashboard -> Reset World Storage if save-related.",
        1);
    MessageBoxA(
        g_ui.hwnd,
        "The server process exited during startup.\n\n"
        "Common causes:\n"
        "  1. Corrupted world save after mod changes or force-kill (Reset World Storage)\n"
        "  2. Incompatible mod breaking map load (check Activity Log / server\\error.log)\n\n"
        "If error.log shows HouseType / StaticTransmitterType, disable BuilderItems "
        "(Expansion already includes it) and Building Fortifications, then restart.\n\n"
        "Reset World Storage backs up mpmissions\\...\\storage_1_backup_*",
        "Server Crashed During Load",
        MB_OK | MB_ICONWARNING);
}

static void gui_run_reset_world(void)
{
    if (server_is_running()) {
        gui_post_log("Stop the server before resetting world storage", 1);
        return;
    }
    if (MessageBoxA(
            g_ui.hwnd,
            "This backs up and removes the current Chernarus world save (bases, tents, loot state).\n\n"
            "Use this if the server crashes during startup after mod changes.\n\n"
            "Continue?",
            "Reset World Storage",
            MB_YESNO | MB_ICONWARNING) != IDYES) {
        return;
    }

    if (app_reset_world_storage() == 0) {
        gui_post_log("World storage reset - start the server for a fresh world", 0);
        g_ui.crash_notified = false;
    } else {
        gui_post_log("World storage reset failed - see Activity Log", 1);
    }
}

static void gui_run_start(void)
{
    if (InterlockedCompareExchange(&g_ui.busy, 1, 0) != 0) {
        gui_post_log("Already working — please wait", 0);
        return;
    }

    if (server_is_running()) {
        ServerConfig running_cfg;
        ModList running_list;
        char running_cfg_path[DAYZ_MAX_PATH];
        bool mission_ready = false;
        if (app_load_config(&running_cfg, &running_list, running_cfg_path, sizeof(running_cfg_path)) == 0) {
            mission_ready = server_mission_ready(&running_cfg);
        }

        const char *prompt = mission_ready
            ? "DayZ server is already running.\n\nRestart it now? (Stop, wait, then start fresh)"
            : "Server is still loading mods (can take 5-10 minutes).\n\n"
              "Restarting now will cancel the load.\n\nRestart anyway?";
        const char *title = mission_ready ? "Start Server" : "Server Still Loading";

        int r = MessageBoxA(
            g_ui.hwnd,
            prompt,
            title,
            MB_YESNO | (mission_ready ? MB_ICONQUESTION : MB_ICONWARNING));
        if (r != IDYES) {
            InterlockedExchange(&g_ui.busy, 0);
            if (mission_ready) {
                gui_post_log("Server already running — use Stop Server to shut down", 0);
            } else {
                gui_post_log("Server is loading — wait for JOINABLE on Dashboard before joining", 0);
            }
            gui_refresh_status();
            return;
        }
        gui_post_log("Restarting server...", 0);
        InterlockedExchange(&g_ui.restart_before_start, 1);
    }

    if (server_has_start_blockers()) {
        char reason[256];
        char prompt[512];
        server_get_start_blocker(reason, sizeof(reason));
        snprintf(
            prompt,
            sizeof(prompt),
            "%s\n\nStart the server anyway?",
            reason[0] ? reason : "Another DayZ process may interfere.");
        if (MessageBoxA(g_ui.hwnd, prompt, "Start Server", MB_YESNO | MB_ICONWARNING) != IDYES) {
            InterlockedExchange(&g_ui.busy, 0);
            return;
        }
    }
    g_ui.start_in_progress = true;
    gui_set_stat(g_ui.stats[0], "Server: STARTING...");
    SetTimer(g_ui.hwnd, IDT_STATUS, 1000, NULL);
    gui_enable_actions(FALSE);
    gui_post_log("Starting server...", 0);
    uintptr_t h = _beginthreadex(NULL, 0, worker_start, NULL, 0, NULL);
    if (h) {
        CloseHandle((HANDLE)h);
    } else {
        InterlockedExchange(&g_ui.busy, 0);
        gui_enable_actions(TRUE);
        gui_post_log("Could not start background task", 1);
    }
}

static void gui_run_stop(void)
{
    if (InterlockedCompareExchange(&g_ui.busy, 1, 0) != 0) {
        gui_post_log("Already working — please wait", 0);
        return;
    }
    gui_enable_actions(FALSE);
    gui_append_log("Stopping server...", 0);
    uintptr_t h = _beginthreadex(NULL, 0, worker_stop, NULL, 0, NULL);
    if (h) {
        CloseHandle((HANDLE)h);
    } else {
        InterlockedExchange(&g_ui.busy, 0);
        gui_enable_actions(TRUE);
        gui_post_log("Could not start background task", 1);
    }
}

static void gui_run_install(void)
{
    if (InterlockedCompareExchange(&g_ui.busy, 1, 0) != 0) {
        gui_post_log("Already working...", 0);
        return;
    }
    gui_enable_actions(FALSE);
    gui_append_log("Starting install...", 0);
    uintptr_t h = _beginthreadex(NULL, 0, worker_install, NULL, 0, NULL);
    if (h) {
        CloseHandle((HANDLE)h);
    } else {
        InterlockedExchange(&g_ui.busy, 0);
        gui_enable_actions(TRUE);
    }
}

static void gui_run_sync_selected(void)
{
    int sel = ListView_GetNextItem(g_ui.mod_list, -1, LVNI_SELECTED);
    if (sel < 0) {
        gui_post_log("Select a mod in the list first", 1);
        return;
    }
    if (InterlockedCompareExchange(&g_ui.busy, 1, 0) != 0) {
        gui_post_log("Already working — please wait", 0);
        return;
    }
    gui_enable_actions(FALSE);
    uintptr_t h = _beginthreadex(NULL, 0, worker_sync_mod, (void *)(INT_PTR)sel, 0, NULL);
    if (h) {
        CloseHandle((HANDLE)h);
    } else {
        InterlockedExchange(&g_ui.busy, 0);
        gui_enable_actions(TRUE);
    }
}

static void gui_run_link_all_missing(void)
{
    if (InterlockedCompareExchange(&g_ui.busy, 1, 0) != 0) {
        gui_post_log("Already working — please wait", 0);
        return;
    }
    gui_enable_actions(FALSE);
    gui_post_log("Linking missing mods from Steam...", 0);
    uintptr_t h = _beginthreadex(NULL, 0, worker_link_all_mods, NULL, 0, NULL);
    if (h) {
        CloseHandle((HANDLE)h);
    } else {
        InterlockedExchange(&g_ui.busy, 0);
        gui_enable_actions(TRUE);
    }
}

/* ---- Workshop mod preview ---- */
typedef struct {
    char workshop_id[32];
    WorkshopItemDetails details;
    HBITMAP bmp;
} ModPreviewResult;

static unsigned __stdcall worker_load_mod_preview(void *arg)
{
    ModPreviewResult *r = (ModPreviewResult *)arg;
    r->bmp = workshop_preview_load_for_id(r->workshop_id, 248, 156, &r->details);
    PostMessageA(g_ui.hwnd, WM_APP_MOD_PREVIEW, 0, (LPARAM)r);
    return 0;
}

static void gui_mod_preview_clear(void)
{
    if (g_ui.mod_preview_bmp_ctrl) {
        HBITMAP old = (HBITMAP)SendMessageA(g_ui.mod_preview_bmp_ctrl, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)NULL);
        if (old && old != g_ui.mod_preview_bmp) {
            DeleteObject(old);
        }
        ShowWindow(g_ui.mod_preview_bmp_ctrl, SW_HIDE);
    }
    if (g_ui.mod_preview_bmp) {
        DeleteObject(g_ui.mod_preview_bmp);
        g_ui.mod_preview_bmp = NULL;
    }
    if (g_ui.mod_preview_title_lbl) {
        SetWindowTextA(g_ui.mod_preview_title_lbl, "");
    }
    if (g_ui.mod_preview_desc_lbl) {
        SetWindowTextA(g_ui.mod_preview_desc_lbl, "");
    }
}

static void gui_mod_preview_load(const char *workshop_id)
{
    gui_mod_preview_clear();
    if (!workshop_id || !workshop_id[0]) {
        return;
    }
    ModPreviewResult *r = (ModPreviewResult *)calloc(1, sizeof(ModPreviewResult));
    if (!r) {
        return;
    }
    strncpy(r->workshop_id, workshop_id, sizeof(r->workshop_id) - 1);
    uintptr_t h = _beginthreadex(NULL, 0, worker_load_mod_preview, r, 0, NULL);
    if (h) {
        CloseHandle((HANDLE)h);
    } else {
        free(r);
    }
}

static int gui_mod_collect_selected(int *out_indices, int max_indices)
{
    if (!g_ui.mod_list) {
        return 0;
    }
    int n = 0;
    for (int sel = ListView_GetNextItem(g_ui.mod_list, -1, LVNI_SELECTED);
         sel >= 0 && n < max_indices;
         sel = ListView_GetNextItem(g_ui.mod_list, sel, LVNI_SELECTED)) {
        out_indices[n++] = sel;
    }
    return n;
}

static void gui_run_remove_selected(void)
{
    int indices[64];
    int count = gui_mod_collect_selected(indices, 64);
    if (count <= 0) {
        gui_post_log("Select one or more mods to remove (Ctrl+click for multiple)", 1);
        return;
    }

    int required_count = 0;
    for (int i = 0; i < count; i++) {
        if (indices[i] >= 0 && indices[i] < g_ui.mod_cache.count && g_ui.mod_cache.entries[indices[i]].required) {
            required_count++;
        }
    }
    if (required_count == count) {
        MessageBoxA(g_ui.hwnd, "Required framework mods cannot be removed.", "Cannot Remove", MB_OK | MB_ICONWARNING);
        return;
    }

    char msg[512];
    if (count == 1 && indices[0] >= 0 && indices[0] < g_ui.mod_cache.count) {
        ModEntry *m = &g_ui.mod_cache.entries[indices[0]];
        snprintf(
            msg,
            sizeof(msg),
            "Remove @%s from the server mod list?\n\nThis unlinks the mod folder from the server.",
            m->folder);
    } else {
        snprintf(
            msg,
            sizeof(msg),
            "Remove %d selected mod(s) from the server?\n\n"
            "This unlinks each mod folder from the server.%s",
            count,
            required_count > 0 ? "\n\nRequired framework mods in the selection will be skipped." : "");
    }
    if (MessageBoxA(g_ui.hwnd, msg, "Remove Mods", MB_YESNO | MB_ICONQUESTION) != IDYES) {
        return;
    }

    if (InterlockedCompareExchange(&g_ui.busy, 1, 0) != 0) {
        gui_post_log("Already working — please wait", 0);
        return;
    }

    if (count == 1) {
        gui_enable_actions(FALSE);
        uintptr_t h = _beginthreadex(NULL, 0, worker_remove_mod, (void *)(INT_PTR)indices[0], 0, NULL);
        if (h) {
            CloseHandle((HANDLE)h);
        } else {
            InterlockedExchange(&g_ui.busy, 0);
            gui_enable_actions(TRUE);
        }
        return;
    }

    ModRemoveBatch *batch = (ModRemoveBatch *)calloc(1, sizeof(ModRemoveBatch));
    if (!batch) {
        InterlockedExchange(&g_ui.busy, 0);
        return;
    }
    batch->count = count;
    memcpy(batch->indices, indices, (size_t)count * sizeof(indices[0]));

    gui_enable_actions(FALSE);
    gui_post_log("Removing selected mods...", 0);
    uintptr_t h = _beginthreadex(NULL, 0, worker_remove_mods_batch, batch, 0, NULL);
    if (h) {
        CloseHandle((HANDLE)h);
    } else {
        free(batch);
        InterlockedExchange(&g_ui.busy, 0);
        gui_enable_actions(TRUE);
    }
}

static void gui_open_selected_workshop(void)
{
    int sel = ListView_GetNextItem(g_ui.mod_list, -1, LVNI_SELECTED);
    if (sel < 0 || sel >= g_ui.mod_cache.count) {
        gui_post_log("Select a mod first", 1);
        return;
    }
    char url[128];
    snprintf(url, sizeof(url), "steam://url/CommunityFilePage/%s", g_ui.mod_cache.entries[sel].workshop_id);
    ShellExecuteA(NULL, "open", url, NULL, NULL, SW_SHOW);
}

static void gui_append_preset_extension(char *path, size_t path_size)
{
    size_t len = strlen(path);
    if (len < 10 || _stricmp(path + len - 10, ".modpreset") != 0) {
        if (len + 10 < path_size) {
            strcat(path, ".modpreset");
        }
    }
}

static void gui_save_mod_preset(void)
{
    char config_path[DAYZ_MAX_PATH];
    char preset_dir[DAYZ_MAX_PATH];
    char default_name[128];
    char file_path[DAYZ_MAX_PATH];
    char preset_name[128];
    ServerConfig cfg;

    app_get_config_path(config_path, sizeof(config_path));
    mods_preset_default_dir(config_path, preset_dir, sizeof(preset_dir));
    ensure_directory(preset_dir);

    strncpy(preset_name, "Server Mods", sizeof(preset_name) - 1);
    preset_name[sizeof(preset_name) - 1] = '\0';
    if (config_load(&cfg, config_path) == 0 && cfg.hostname[0]) {
        strncpy(preset_name, cfg.hostname, sizeof(preset_name) - 1);
        preset_name[sizeof(preset_name) - 1] = '\0';
    }
    mods_preset_sanitize_filename(preset_name, default_name, sizeof(default_name));
    snprintf(file_path, sizeof(file_path), "%s\\%s.modpreset", preset_dir, default_name);

    OPENFILENAMEA ofn;
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_ui.hwnd;
    ofn.lpstrFilter = "Mod Preset (*.modpreset)\0*.modpreset\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = file_path;
    ofn.nMaxFile = sizeof(file_path);
    ofn.lpstrInitialDir = preset_dir;
    ofn.lpstrDefExt = "modpreset";
    ofn.lpstrTitle = "Save Mod Preset";
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;

    if (!GetSaveFileNameA(&ofn)) {
        return;
    }
    gui_append_preset_extension(file_path, sizeof(file_path));

    if (app_export_mod_preset(file_path, preset_name) == 0) {
        gui_post_log("Mod preset saved", 0);
    } else {
        gui_post_log("Failed to save mod preset", 1);
    }
}

static void gui_load_mod_preset(void)
{
    char config_path[DAYZ_MAX_PATH];
    char preset_dir[DAYZ_MAX_PATH];
    char file_path[DAYZ_MAX_PATH];

    if (
        MessageBoxA(
            g_ui.hwnd,
            "This replaces mods_extra.conf, mods_disabled.conf, and mods_hidden.conf "
            "with the preset contents.\n\nContinue?",
            "Load Mod Preset",
            MB_YESNO | MB_ICONQUESTION) != IDYES) {
        return;
    }

    app_get_config_path(config_path, sizeof(config_path));
    mods_preset_default_dir(config_path, preset_dir, sizeof(preset_dir));
    ensure_directory(preset_dir);
    file_path[0] = '\0';

    OPENFILENAMEA ofn;
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_ui.hwnd;
    ofn.lpstrFilter = "Mod Preset (*.modpreset)\0*.modpreset\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = file_path;
    ofn.nMaxFile = sizeof(file_path);
    ofn.lpstrInitialDir = preset_dir;
    ofn.lpstrTitle = "Load Mod Preset";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;

    if (!GetOpenFileNameA(&ofn)) {
        return;
    }

    if (app_import_mod_preset(file_path) == 0) {
        gui_populate_mod_list();
        gui_refresh_status();
        gui_post_log("Mod preset loaded — use Install/Update Mods and Link All Missing", 0);
    } else {
        gui_post_log("Failed to load mod preset", 1);
    }
}

static void gui_add_mod_from_input(void)
{
    char raw[512];
    char wid[32];
    GetWindowTextA(g_ui.mod_id_edit, raw, sizeof(raw));
    if (raw[0] == '\0') {
        gui_post_log("Enter a Steam Workshop ID or paste a workshop URL", 1);
        return;
    }
    if (mods_parse_workshop_input(raw, wid, sizeof(wid)) != 0) {
        gui_post_log("Could not read workshop ID from input — paste a link or numeric ID", 1);
        return;
    }
    if (InterlockedCompareExchange(&g_ui.busy, 1, 0) != 0) {
        gui_post_log("Already working — please wait", 0);
        return;
    }
    char *copy = _strdup(wid);
    if (!copy) {
        InterlockedExchange(&g_ui.busy, 0);
        return;
    }
    gui_enable_actions(FALSE);
    char msg[64];
    snprintf(msg, sizeof(msg), "Adding mod %s...", wid);
    gui_post_log(msg, 0);
    uintptr_t h = _beginthreadex(NULL, 0, worker_add_mod, copy, 0, NULL);
    if (h) {
        CloseHandle((HANDLE)h);
        SetWindowTextA(g_ui.mod_id_edit, "");
    } else {
        free(copy);
        InterlockedExchange(&g_ui.busy, 0);
        gui_enable_actions(TRUE);
    }
}

static void gui_mod_on_check_changed(int index, bool checked)
{
    if (index < 0 || index >= g_ui.mod_cache.count) {
        return;
    }
    if (app_set_mod_enabled(index, checked) != 0) {
        g_ui.mod_list_filling = true;
        ListView_SetCheckState(g_ui.mod_list, index, !checked);
        g_ui.mod_list_filling = false;
        return;
    }
    g_ui.mod_cache.entries[index].enabled = checked;
    gui_refresh_status();
    gui_post_log(checked ? "Mod enabled" : "Mod disabled", 0);
}

static HWND gui_make_label(HWND parent, const char *text, int x, int y, int w, int h, bool bold)
{
    HWND lbl = CreateWindowExA(
        0,
        "STATIC",
        text,
        WS_CHILD | WS_VISIBLE | SS_LEFT | SS_ENDELLIPSIS | SS_NOPREFIX,
        x,
        y,
        w,
        h,
        parent,
        NULL,
        NULL,
        NULL);
    SendMessageA(lbl, WM_SETFONT, (WPARAM)(bold ? g_font_bold : g_font), TRUE);
    return lbl;
}

static HWND gui_make_hint_label(HWND parent, const char *text, int x, int y, int w, int h)
{
    HWND lbl = CreateWindowExA(
        0,
        "STATIC",
        text,
        WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX | SS_WORDBREAK,
        x,
        y,
        w,
        h,
        parent,
        NULL,
        NULL,
        NULL);
    SendMessageA(lbl, WM_SETFONT, (WPARAM)g_font, TRUE);
    return lbl;
}

static HWND gui_make_section_hdr(HWND parent, const char *text, int x, int y, int w, int h)
{
    HWND lbl = gui_make_label(parent, text, x, y, w, h, true);
    if (g_ui.section_hdr_count < MAX_SECTION_HDRS) {
        g_ui.section_hdrs[g_ui.section_hdr_count++] = lbl;
    }
    return lbl;
}

static HWND gui_make_btn(HWND parent, const char *text, int x, int y, int w, int h, int id)
{
    HWND btn = CreateWindowExA(
        0,
        "BUTTON",
        text,
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
        x,
        y,
        w,
        h,
        parent,
        (HMENU)(INT_PTR)id,
        NULL,
        NULL);
    SendMessageA(btn, WM_SETFONT, (WPARAM)g_font, TRUE);
    return btn;
}

static HWND gui_make_edit(HWND parent, int x, int y, int w, int h, int id)
{
    HWND edit = CreateWindowExA(
        0,
        "EDIT",
        "",
        WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
        x,
        y,
        w,
        h,
        parent,
        (HMENU)(INT_PTR)id,
        NULL,
        NULL);
    SendMessageA(edit, WM_SETFONT, (WPARAM)g_font, TRUE);
    gui_theme_control(edit);
    return edit;
}

static HWND gui_make_check(HWND parent, const char *text, int x, int y, int w, int h, int id)
{
    HWND chk = CreateWindowExA(
        0,
        "BUTTON",
        text,
        WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
        x,
        y,
        w,
        h,
        parent,
        (HMENU)(INT_PTR)id,
        NULL,
        NULL);
    SendMessageA(chk, WM_SETFONT, (WPARAM)g_font, TRUE);
    gui_theme_control(chk);
    return chk;
}

static void gui_set_edit_int(HWND h, int value)
{
    char buf[32];
    snprintf(buf, sizeof(buf), "%d", value);
    SetWindowTextA(h, buf);
}

static void gui_set_edit_float(HWND h, float value)
{
    char buf[32];
    snprintf(buf, sizeof(buf), "%.1f", value);
    SetWindowTextA(h, buf);
}

static int gui_get_edit_int(HWND h, int fallback)
{
    char buf[32];
    GetWindowTextA(h, buf, sizeof(buf));
    if (buf[0] == '\0') {
        return fallback;
    }
    return atoi(buf);
}

static float gui_get_edit_float(HWND h, float fallback)
{
    char buf[32];
    GetWindowTextA(h, buf, sizeof(buf));
    if (buf[0] == '\0') {
        return fallback;
    }
    return (float)atof(buf);
}

static void gui_get_edit_text(HWND h, char *out, size_t out_size)
{
    if (!h || !out || out_size == 0) {
        return;
    }
    GetWindowTextA(h, out, (int)out_size);
}

static bool gui_is_checked(HWND h)
{
    return h && (SendMessageA(h, BM_GETCHECK, 0, 0) == BST_CHECKED);
}

static void gui_set_checked(HWND h, bool checked)
{
    if (h) {
        SendMessageA(h, BM_SETCHECK, checked ? BST_CHECKED : BST_UNCHECKED, 0);
    }
}

static void gui_settings_load_fields(const ServerConfig *cfg)
{
    if (!cfg) {
        return;
    }
    SetWindowTextA(g_ui.set.hostname, cfg->hostname);
    SetWindowTextA(g_ui.set.password, cfg->password);
    SetWindowTextA(g_ui.set.admin_password, cfg->admin_password);
    gui_set_edit_int(g_ui.set.max_players, cfg->max_players);
    gui_set_edit_int(g_ui.set.port, cfg->port);
    gui_set_edit_int(g_ui.set.query_port, cfg->steam_query_port);
    gui_set_edit_int(g_ui.set.cpu_count, cfg->cpu_count);
    gui_set_edit_float(g_ui.set.loot_mult, cfg->loot_multiplier);
    gui_set_edit_int(g_ui.set.cleanup_default, cfg->cleanup_lifetime_default);
    gui_set_edit_int(g_ui.set.cleanup_limit, cfg->cleanup_lifetime_limit);
    gui_set_edit_int(g_ui.set.cleanup_dead_player, cfg->cleanup_lifetime_dead_player);
    gui_set_edit_float(g_ui.set.day_accel, cfg->time_acceleration);
    gui_set_edit_float(g_ui.set.night_accel, cfg->night_time_acceleration);
    SetWindowTextA(g_ui.set.mission, cfg->mission_template);
    SetWindowTextA(g_ui.set.server_time, cfg->server_time);
    gui_set_edit_int(g_ui.set.verify_sigs, cfg->verify_signatures);
    SetWindowTextA(g_ui.set.motd1, cfg->motd_line1);
    SetWindowTextA(g_ui.set.motd2, cfg->motd_line2);
    SetWindowTextA(g_ui.set.motd3, cfg->motd_line3);
    gui_set_checked(g_ui.set.chk_no3rd, cfg->disable_3rd_person != 0);
    gui_set_checked(g_ui.set.chk_nocross, cfg->disable_crosshair != 0);
    gui_set_checked(g_ui.set.chk_novon, cfg->disable_von != 0);
    gui_set_checked(g_ui.set.chk_nolight, cfg->disable_personal_light != 0);
    gui_set_checked(g_ui.set.chk_persistent, cfg->time_persistent != 0);
    gui_set_checked(g_ui.set.chk_force_build, cfg->force_same_build != 0);
}

static void gui_settings_load_from_disk(void)
{
    ServerConfig cfg;
    ModList list;
    char config_path[DAYZ_MAX_PATH];
    if (app_load_config(&cfg, &list, config_path, sizeof(config_path)) == 0) {
        gui_settings_load_fields(&cfg);
    }
}

static void gui_settings_collect(ServerConfig *cfg)
{
    ModList list;
    if (app_load_config(cfg, &list, g_ui.config_path, sizeof(g_ui.config_path)) != 0) {
        char root[DAYZ_MAX_PATH];
        config_default_root(root, sizeof(root));
        config_apply_defaults(cfg, root);
    }

    gui_get_edit_text(g_ui.set.hostname, cfg->hostname, sizeof(cfg->hostname));
    gui_get_edit_text(g_ui.set.password, cfg->password, sizeof(cfg->password));
    gui_get_edit_text(g_ui.set.admin_password, cfg->admin_password, sizeof(cfg->admin_password));
    cfg->max_players = gui_get_edit_int(g_ui.set.max_players, cfg->max_players);
    cfg->port = gui_get_edit_int(g_ui.set.port, cfg->port);
    cfg->steam_query_port = gui_get_edit_int(g_ui.set.query_port, cfg->steam_query_port);
    cfg->cpu_count = gui_get_edit_int(g_ui.set.cpu_count, cfg->cpu_count);
    cfg->loot_multiplier = gui_get_edit_float(g_ui.set.loot_mult, cfg->loot_multiplier);
    cfg->cleanup_lifetime_default = gui_get_edit_int(g_ui.set.cleanup_default, cfg->cleanup_lifetime_default);
    cfg->cleanup_lifetime_limit = gui_get_edit_int(g_ui.set.cleanup_limit, cfg->cleanup_lifetime_limit);
    cfg->cleanup_lifetime_dead_player = gui_get_edit_int(g_ui.set.cleanup_dead_player, cfg->cleanup_lifetime_dead_player);
    cfg->time_acceleration = gui_get_edit_float(g_ui.set.day_accel, cfg->time_acceleration);
    cfg->night_time_acceleration = gui_get_edit_float(g_ui.set.night_accel, cfg->night_time_acceleration);
    gui_get_edit_text(g_ui.set.mission, cfg->mission_template, sizeof(cfg->mission_template));
    gui_get_edit_text(g_ui.set.server_time, cfg->server_time, sizeof(cfg->server_time));
    cfg->verify_signatures = gui_get_edit_int(g_ui.set.verify_sigs, cfg->verify_signatures);
    gui_get_edit_text(g_ui.set.motd1, cfg->motd_line1, sizeof(cfg->motd_line1));
    gui_get_edit_text(g_ui.set.motd2, cfg->motd_line2, sizeof(cfg->motd_line2));
    gui_get_edit_text(g_ui.set.motd3, cfg->motd_line3, sizeof(cfg->motd_line3));
    cfg->disable_3rd_person = gui_is_checked(g_ui.set.chk_no3rd) ? 1 : 0;
    cfg->disable_crosshair = gui_is_checked(g_ui.set.chk_nocross) ? 1 : 0;
    cfg->disable_von = gui_is_checked(g_ui.set.chk_novon) ? 1 : 0;
    cfg->disable_personal_light = gui_is_checked(g_ui.set.chk_nolight) ? 1 : 0;
    cfg->time_persistent = gui_is_checked(g_ui.set.chk_persistent) ? 1 : 0;
    cfg->force_same_build = gui_is_checked(g_ui.set.chk_force_build) ? 1 : 0;

    if (cfg->max_players < 1) {
        cfg->max_players = 1;
    }
    if (cfg->max_players > 100) {
        cfg->max_players = 100;
    }
    if (cfg->loot_multiplier < 0.1f) {
        cfg->loot_multiplier = 0.1f;
    }
    if (cfg->loot_multiplier > 10.0f) {
        cfg->loot_multiplier = 10.0f;
    }
    if (cfg->verify_signatures < 0) {
        cfg->verify_signatures = 0;
    }
    if (cfg->verify_signatures > 2) {
        cfg->verify_signatures = 2;
    }
}

static void gui_settings_save(void)
{
    ServerConfig cfg;
    gui_settings_collect(&cfg);
    if (app_apply_settings(&cfg) == 0) {
        gui_refresh_status();
        gui_post_log("Server settings saved and applied", 0);
    }
}

static void gui_settings_apply_loot(void)
{
    ServerConfig cfg;
    gui_settings_collect(&cfg);
    if (config_save(&cfg, g_ui.config_path) != 0) {
        gui_post_log("Failed to save config", 1);
        return;
    }
    if (app_reapply_loot() == 0) {
        gui_refresh_status();
    }
}

static void gui_open_configs_tab(void)
{
    gui_select_tab(3);
}

typedef struct {
    HWND dlg;
    HWND hint;
    HWND list;
    HWND search_edit;
    HWND status;
    HWND preview_bmp_ctrl;
    HWND preview_title;
    HWND preview_desc;
    HBITMAP preview_bmp;
    WorkshopCatalog *catalog;
    volatile LONG busy;
    volatile LONG preview_busy;
} WorkshopDlgUi;

static WorkshopDlgUi g_ws_dlg;

static bool gui_workshop_row_checked(HWND list, int index)
{
    UINT state = ListView_GetItemState(list, index, LVIS_STATEIMAGEMASK);
    return ((state >> 12) - 1) == 1;
}

static int gui_workshop_collect_targets(int *out_indices, int max_indices)
{
    if (!g_ws_dlg.list || !g_ws_dlg.catalog) {
        return 0;
    }
    int count = workshop_catalog_count(g_ws_dlg.catalog);
    int n = 0;

    for (int i = 0; i < count && n < max_indices; i++) {
        if (gui_workshop_row_checked(g_ws_dlg.list, i)) {
            out_indices[n++] = i;
        }
    }
    if (n > 0) {
        return n;
    }

    for (int sel = ListView_GetNextItem(g_ws_dlg.list, -1, LVNI_SELECTED);
         sel >= 0 && n < max_indices;
         sel = ListView_GetNextItem(g_ws_dlg.list, sel, LVNI_SELECTED)) {
        out_indices[n++] = sel;
    }
    return n;
}

static void gui_workshop_fill_list(HWND list, WorkshopCatalog *cat)
{
    ListView_DeleteAllItems(list);
    if (!cat) {
        return;
    }
    for (int i = 0; i < workshop_catalog_count(cat); i++) {
        LVITEMA item;
        ZeroMemory(&item, sizeof(item));
        item.mask = LVIF_TEXT | LVIF_STATE;
        item.stateMask = LVIS_STATEIMAGEMASK;
        item.state = INDEXTOSTATEIMAGEMASK(1);
        item.iItem = i;
        item.pszText = (LPSTR)workshop_catalog_title(cat, i);
        ListView_InsertItem(list, &item);
        ListView_SetItemText(list, i, 1, (LPSTR)workshop_catalog_id(cat, i));
    }
}

typedef struct {
    int count;
    char ids[64][32];
} WorkshopAddBatch;

static unsigned __stdcall worker_add_mods_batch(void *arg)
{
    WorkshopAddBatch *batch = (WorkshopAddBatch *)arg;
    int ok = 0;
    int fail = 0;
    for (int i = 0; i < batch->count; i++) {
        if (app_add_workshop_mod(batch->ids[i], NULL) == 0) {
            ok++;
        } else {
            fail++;
        }
    }
    free(batch);
    InterlockedExchange(&g_ui.busy, 0);
    PostMessageA(g_ui.hwnd, WM_APP_DONE, (WPARAM)((fail << 16) | (ok & 0xFFFF)), WM_APP_DONE_ADD_BATCH);
    return 0;
}

static void gui_workshop_add_indices(const int *indices, int count)
{
    if (!g_ws_dlg.list || !g_ws_dlg.catalog || count <= 0) {
        MessageBoxA(
            g_ws_dlg.dlg,
            "Check one or more mods (or Ctrl+click rows), then click Add Selected.",
            "Add Mods",
            MB_OK | MB_ICONINFORMATION);
        return;
    }

    if (InterlockedCompareExchange(&g_ui.busy, 1, 0) != 0) {
        MessageBoxA(g_ws_dlg.dlg, "Server manager is busy — try again in a moment.", "Add Mods", MB_OK | MB_ICONWARNING);
        return;
    }

    WorkshopAddBatch *batch = (WorkshopAddBatch *)calloc(1, sizeof(WorkshopAddBatch));
    if (!batch) {
        InterlockedExchange(&g_ui.busy, 0);
        return;
    }

    for (int i = 0; i < count && batch->count < 64; i++) {
        const char *wid = workshop_catalog_id(g_ws_dlg.catalog, indices[i]);
        if (wid[0] == '\0') {
            continue;
        }
        strncpy(batch->ids[batch->count], wid, sizeof(batch->ids[batch->count]) - 1);
        batch->count++;
    }

    if (batch->count == 0) {
        free(batch);
        InterlockedExchange(&g_ui.busy, 0);
        return;
    }

    gui_enable_actions(FALSE);
    if (g_ws_dlg.status) {
        char msg[128];
        snprintf(msg, sizeof(msg), "Adding %d workshop mod(s)...", batch->count);
        SetWindowTextA(g_ws_dlg.status, msg);
    }

    uintptr_t h = _beginthreadex(NULL, 0, worker_add_mods_batch, batch, 0, NULL);
    if (h) {
        CloseHandle((HANDLE)h);
    } else {
        free(batch);
        InterlockedExchange(&g_ui.busy, 0);
        gui_enable_actions(TRUE);
    }
}

typedef struct {
    int mode;
    char query[256];
} WorkshopFetchJob;

static unsigned __stdcall worker_workshop_fetch(void *param)
{
    WorkshopFetchJob *job = (WorkshopFetchJob *)param;
    WorkshopCatalog *cat = workshop_catalog_create();
    int rc = -1;
    if (job->mode == WM_WS_LOCAL) {
        rc = steam_workshop_list_local(cat);
    } else {
        rc = steam_workshop_search(job->query, cat);
    }
    if (g_ws_dlg.catalog) {
        workshop_catalog_destroy(g_ws_dlg.catalog);
    }
    g_ws_dlg.catalog = cat;
    PostMessageA(g_ws_dlg.dlg, WM_APP_WORKSHOP, rc == 0 ? 1 : 0, job->mode);
    free(job);
    InterlockedExchange(&g_ws_dlg.busy, 0);
    return 0;
}

static void gui_workshop_start_fetch(int mode, const char *query)
{
    if (InterlockedCompareExchange(&g_ws_dlg.busy, 1, 0) != 0) {
        return;
    }
    if (g_ws_dlg.status) {
        SetWindowTextA(
            g_ws_dlg.status,
            mode == WM_WS_LOCAL ? "Loading mods from your Steam library..." : "Searching Steam Workshop...");
    }

    WorkshopFetchJob *job = (WorkshopFetchJob *)calloc(1, sizeof(WorkshopFetchJob));
    if (!job) {
        InterlockedExchange(&g_ws_dlg.busy, 0);
        return;
    }
    job->mode = mode;
    if (query) {
        strncpy(job->query, query, sizeof(job->query) - 1);
    }
    uintptr_t h = _beginthreadex(NULL, 0, worker_workshop_fetch, job, 0, NULL);
    if (h) {
        CloseHandle((HANDLE)h);
    } else {
        free(job);
        InterlockedExchange(&g_ws_dlg.busy, 0);
    }
}

static void gui_workshop_add_selected(void)
{
    int indices[64];
    int count = gui_workshop_collect_targets(indices, 64);
    gui_workshop_add_indices(indices, count);
}

static void gui_workshop_add_one(int index)
{
    if (index < 0) {
        return;
    }
    gui_workshop_add_indices(&index, 1);
}

/* --- Browse dialog preview --- */
typedef struct {
    char workshop_id[32];
    WorkshopItemDetails details;
    HBITMAP bmp;
} WsDlgPreviewResult;

static unsigned __stdcall worker_ws_preview(void *arg)
{
    WsDlgPreviewResult *r = (WsDlgPreviewResult *)arg;
    r->bmp = workshop_preview_load_for_id(r->workshop_id, 360, 225, &r->details);
    if (g_ws_dlg.dlg) {
        PostMessageA(g_ws_dlg.dlg, WM_APP_WS_PREVIEW, 0, (LPARAM)r);
    } else {
        if (r->bmp) {
            DeleteObject(r->bmp);
        }
        free(r);
    }
    InterlockedExchange(&g_ws_dlg.preview_busy, 0);
    return 0;
}

static void gui_ws_preview_load(const char *workshop_id, const char *title, const char *desc)
{
    /* Set placeholder text immediately */
    if (g_ws_dlg.preview_title) {
        SetWindowTextA(g_ws_dlg.preview_title, (title && title[0]) ? title : (workshop_id ? workshop_id : ""));
    }
    if (g_ws_dlg.preview_desc) {
        SetWindowTextA(g_ws_dlg.preview_desc, (desc && desc[0]) ? desc : "Loading preview...");
    }
    /* Clear old bitmap */
    if (g_ws_dlg.preview_bmp_ctrl) {
        HBITMAP old = (HBITMAP)SendMessageA(g_ws_dlg.preview_bmp_ctrl, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)NULL);
        if (old && old != g_ws_dlg.preview_bmp) {
            DeleteObject(old);
        }
        ShowWindow(g_ws_dlg.preview_bmp_ctrl, SW_HIDE);
    }
    if (g_ws_dlg.preview_bmp) {
        DeleteObject(g_ws_dlg.preview_bmp);
        g_ws_dlg.preview_bmp = NULL;
    }

    if (!workshop_id || !workshop_id[0]) {
        return;
    }
    if (InterlockedCompareExchange(&g_ws_dlg.preview_busy, 1, 0) != 0) {
        return;
    }
    WsDlgPreviewResult *r = (WsDlgPreviewResult *)calloc(1, sizeof(WsDlgPreviewResult));
    if (!r) {
        InterlockedExchange(&g_ws_dlg.preview_busy, 0);
        return;
    }
    strncpy(r->workshop_id, workshop_id, sizeof(r->workshop_id) - 1);

    uintptr_t h = _beginthreadex(NULL, 0, worker_ws_preview, r, 0, NULL);
    if (h) {
        CloseHandle((HANDLE)h);
    } else {
        free(r);
        InterlockedExchange(&g_ws_dlg.preview_busy, 0);
    }
}

static void gui_workshop_open_selected(void)
{
    int sel = ListView_GetNextItem(g_ws_dlg.list, -1, LVNI_SELECTED);
    if (sel < 0 || !g_ws_dlg.catalog) {
        return;
    }
    const char *wid = workshop_catalog_id(g_ws_dlg.catalog, sel);
    char url[128];
    snprintf(url, sizeof(url), "steam://url/CommunityFilePage/%s", wid);
    ShellExecuteA(NULL, "open", url, NULL, NULL, SW_SHOW);
}

static LRESULT CALLBACK workshop_dlg_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    switch (msg) {
    case WM_CTLCOLORSTATIC: {
        HDC dc = (HDC)wparam;
        HWND ctrl = (HWND)lparam;
        SetBkMode(dc, OPAQUE);
        if (ctrl == g_ws_dlg.preview_title) {
            SetBkColor(dc, CLR_CARD);
            SetTextColor(dc, CLR_TEXT);
            return (LRESULT)g_brush_card;
        }
        if (ctrl == g_ws_dlg.preview_desc) {
            SetBkColor(dc, CLR_CARD);
            SetTextColor(dc, CLR_MUTED);
            return (LRESULT)g_brush_card;
        }
        SetBkColor(dc, CLR_BG);
        SetTextColor(dc, CLR_MUTED);
        return (LRESULT)g_brush_bg;
    }

    case WM_CTLCOLOREDIT:
        return gui_on_ctlcolor_edit((HDC)wparam);

    case WM_DRAWITEM: {
        const DRAWITEMSTRUCT *dis = (const DRAWITEMSTRUCT *)lparam;
        if (dis->CtlType == ODT_BUTTON) {
            gui_draw_button(dis);
            return TRUE;
        }
        break;
    }

    case WM_APP_WORKSHOP: {
        gui_workshop_fill_list(g_ws_dlg.list, g_ws_dlg.catalog);
        if (g_ws_dlg.status) {
            if (wparam) {
                char status_msg[128];
                snprintf(
                    status_msg,
                    sizeof(status_msg),
                    "%d mod(s) - check rows (or Ctrl+click), then Add Selected.",
                    workshop_catalog_count(g_ws_dlg.catalog));
                SetWindowTextA(g_ws_dlg.status, status_msg);
            } else {
                SetWindowTextA(
                    g_ws_dlg.status,
                    lparam == WM_WS_LOCAL
                        ? "No DayZ workshop mods found in Steam. Subscribe in the DayZ Launcher first."
                        : "No results - try another search term.");
            }
        }
        /* Clear preview on new catalog load */
        gui_ws_preview_load(NULL, NULL, NULL);
        if (g_ws_dlg.preview_title) {
            SetWindowTextA(g_ws_dlg.preview_title, "Select a mod from the list");
        }
        return 0;
    }

    case WM_APP_WS_PREVIEW: {
        WsDlgPreviewResult *r = (WsDlgPreviewResult *)lparam;
        if (!r) return 0;
        if (g_ws_dlg.preview_bmp) {
            DeleteObject(g_ws_dlg.preview_bmp);
            g_ws_dlg.preview_bmp = NULL;
        }
        if (r->bmp) {
            g_ws_dlg.preview_bmp = r->bmp;
            HBITMAP old = (HBITMAP)SendMessageA(
                g_ws_dlg.preview_bmp_ctrl, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)r->bmp);
            if (old) DeleteObject(old);
            ShowWindow(g_ws_dlg.preview_bmp_ctrl, SW_SHOW);
            /* Reposition title/desc/buttons below the image */
            if (g_ws_dlg.preview_bmp_ctrl && g_ws_dlg.preview_title) {
                RECT ir;
                GetWindowRect(g_ws_dlg.preview_bmp_ctrl, &ir);
                MapWindowPoints(HWND_DESKTOP, hwnd, (POINT *)&ir, 2);
                int below = ir.bottom + 4;
                RECT tr;
                GetWindowRect(g_ws_dlg.preview_title, &tr);
                MapWindowPoints(HWND_DESKTOP, hwnd, (POINT *)&tr, 2);
                int tw = tr.right - tr.left;
                SetWindowPos(g_ws_dlg.preview_title, NULL, ir.left, below, tw, tr.bottom - tr.top, SWP_NOZORDER);
                below += (tr.bottom - tr.top) + 4;
                if (g_ws_dlg.preview_desc) {
                    RECT dr;
                    GetWindowRect(g_ws_dlg.preview_desc, &dr);
                    MapWindowPoints(HWND_DESKTOP, hwnd, (POINT *)&dr, 2);
                    /* Keep description height, just shift y */
                    SetWindowPos(g_ws_dlg.preview_desc, NULL, dr.left, below, dr.right - dr.left, dr.bottom - dr.top, SWP_NOZORDER);
                }
            }
        }
        /* Update title/desc with fetched details if richer than placeholder */
        if (r->details.title[0] && g_ws_dlg.preview_title) {
            SetWindowTextA(g_ws_dlg.preview_title, r->details.title);
        }
        if (r->details.description[0] && g_ws_dlg.preview_desc) {
            char short_desc[512];
            strncpy(short_desc, r->details.description, sizeof(short_desc) - 1);
            short_desc[sizeof(short_desc) - 1] = '\0';
            SetWindowTextA(g_ws_dlg.preview_desc, short_desc);
        }
        InvalidateRect(hwnd, NULL, FALSE);
        free(r);
        return 0;
    }

    case WM_NOTIFY: {
        NMHDR *hdr = (NMHDR *)lparam;
        if (hdr->idFrom == IDC_WS_LIST && hdr->code == NM_DBLCLK) {
            const NMITEMACTIVATE *ia = (const NMITEMACTIVATE *)lparam;
            gui_workshop_add_one(ia->iItem);
            return 0;
        }
        if (hdr->idFrom == IDC_WS_LIST && hdr->code == LVN_ITEMCHANGED) {
            NMLISTVIEW *lv = (NMLISTVIEW *)lparam;
            if ((lv->uNewState & LVIS_SELECTED) && !(lv->uOldState & LVIS_SELECTED)) {
                int sel = lv->iItem;
                if (sel >= 0 && g_ws_dlg.catalog) {
                    const char *wid   = workshop_catalog_id(g_ws_dlg.catalog, sel);
                    const char *title = workshop_catalog_title(g_ws_dlg.catalog, sel);
                    const char *desc  = workshop_catalog_description(g_ws_dlg.catalog, sel);
                    gui_ws_preview_load(wid, title, desc);
                }
            }
            return 0;
        }
        if (hdr->idFrom == IDC_WS_LIST && hdr->code == NM_CUSTOMDRAW) {
            NMLVCUSTOMDRAW *lv = (NMLVCUSTOMDRAW *)lparam;
            switch (lv->nmcd.dwDrawStage) {
            case CDDS_PREPAINT:
                return CDRF_NOTIFYITEMDRAW;
            case CDDS_ITEMPREPAINT: {
                bool selected = (lv->nmcd.uItemState & CDIS_SELECTED) != 0;
                lv->clrText = CLR_TEXT;
                lv->clrTextBk = selected ? CLR_ACCENT_SOFT : CLR_CARD;
                lv->nmcd.uItemState &= ~(CDIS_SELECTED | CDIS_FOCUS);
                return CDRF_NEWFONT;
            }
            default:
                break;
            }
            return 0;
        }
        break;
    }

    case WM_COMMAND:
        switch (LOWORD(wparam)) {
        case IDC_WS_SEARCH_BTN: {
            char query[256];
            GetWindowTextA(g_ws_dlg.search_edit, query, sizeof(query));
            if (query[0] == '\0') {
                MessageBoxA(hwnd, "Enter a mod name to search Steam Workshop.", "Search", MB_OK | MB_ICONINFORMATION);
                break;
            }
            gui_workshop_start_fetch(WM_WS_SEARCH, query);
            break;
        }
        case IDC_WS_STEAM_BTN:
            gui_workshop_start_fetch(WM_WS_LOCAL, NULL);
            break;
        case IDC_WS_ADD:
            gui_workshop_add_selected();
            break;
        case IDC_WS_ADD_ONE: {
            int sel = ListView_GetNextItem(g_ws_dlg.list, -1, LVNI_SELECTED);
            gui_workshop_add_one(sel);
            break;
        }
        case IDC_WS_OPEN:
            gui_workshop_open_selected();
            break;
        case IDC_WS_CLOSE:
            DestroyWindow(hwnd);
            break;
        }
        return 0;

    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        if (g_ws_dlg.preview_bmp) {
            DeleteObject(g_ws_dlg.preview_bmp);
            g_ws_dlg.preview_bmp = NULL;
        }
        if (g_ws_dlg.catalog) {
            workshop_catalog_destroy(g_ws_dlg.catalog);
            g_ws_dlg.catalog = NULL;
        }
        g_ws_dlg.dlg = NULL;
        EnableWindow(g_ui.hwnd, TRUE);
        SetForegroundWindow(g_ui.hwnd);
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wparam, lparam);
}

static void gui_show_workshop_browser(void)
{
    if (g_ws_dlg.dlg) {
        SetForegroundWindow(g_ws_dlg.dlg);
        return;
    }

    static bool registered = false;
    if (!registered) {
        WNDCLASSA wc;
        ZeroMemory(&wc, sizeof(wc));
        wc.lpfnWndProc = workshop_dlg_proc;
        wc.hInstance = GetModuleHandle(NULL);
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
        wc.hbrBackground = CreateSolidBrush(CLR_BG);
        wc.lpszClassName = "DayZWorkshopDlg";
        RegisterClassA(&wc);
        registered = true;
    }

    RECT pr;
    GetWindowRect(g_ui.hwnd, &pr);
    int w = 980;
    int h = 640;
    int x = pr.left + ((pr.right - pr.left) - w) / 2;
    int y = pr.top + ((pr.bottom - pr.top) - h) / 2;

    HWND dlg = CreateWindowExA(
        WS_EX_DLGMODALFRAME,
        "DayZWorkshopDlg",
        "Browse Steam Workshop Mods",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU,
        x, y, w, h,
        g_ui.hwnd, NULL, GetModuleHandle(NULL), NULL);
    if (!dlg) {
        return;
    }

    ZeroMemory(&g_ws_dlg, sizeof(g_ws_dlg));
    g_ws_dlg.dlg = dlg;
    g_ws_dlg.catalog = workshop_catalog_create();

    RECT cr;
    GetClientRect(dlg, &cr);
    int cw = cr.right;
    int ch = cr.bottom;
    const int pad = 14;
    const int status_h = 22;

    /* Search row */
    const int search_h = 28;
    const int search_btn_w = 80;
    const int library_btn_w = 110;
    int search_edit_w = cw - pad * 2 - search_btn_w - BTN_GAP - library_btn_w - BTN_GAP;
    if (search_edit_w < 200) {
        search_edit_w = 200;
    }
    int search_row_y = pad;

    /* Hint + list/preview area */
    int hint_y = search_row_y + search_h + 6;
    int list_top = hint_y + 20 + 6;

    /* Bottom row */
    int btn_row_y = ch - pad - BTN_H;
    int status_y = btn_row_y - status_h - 8;
    int list_h = status_y - list_top - 6;
    if (list_h < 200) {
        list_h = 200;
    }

    /* 60/40 split */
    int content_w = cw - pad * 2;
    int list_w = content_w * 60 / 100;
    int prev_w = content_w - list_w - 12;
    int prev_x = pad + list_w + 12;

    /* Search row controls */
    g_ws_dlg.search_edit = gui_make_edit(dlg, pad, search_row_y, search_edit_w, search_h, IDC_WS_SEARCH_EDIT);
    gui_make_btn(dlg, "Search", pad + search_edit_w + BTN_GAP, search_row_y, search_btn_w, BTN_H, IDC_WS_SEARCH_BTN);
    gui_make_btn(dlg, "My Library", pad + search_edit_w + BTN_GAP + search_btn_w + BTN_GAP, search_row_y, library_btn_w, BTN_H, IDC_WS_STEAM_BTN);

    g_ws_dlg.hint = gui_make_label(
        dlg,
        "Check mods to add multiple, or Ctrl+click. Double-click adds one mod directly.",
        pad, hint_y, cw - pad * 2, 18, false);

    /* Mod list */
    g_ws_dlg.list = CreateWindowExA(
        0, WC_LISTVIEWA, "",
        WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SHOWSELALWAYS | WS_CLIPSIBLINGS,
        pad, list_top, list_w, list_h,
        dlg, (HMENU)IDC_WS_LIST, NULL, NULL);
    ListView_SetExtendedListViewStyle(g_ws_dlg.list, LVS_EX_CHECKBOXES | LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    SendMessageA(g_ws_dlg.list, WM_SETFONT, (WPARAM)g_font, TRUE);
    gui_theme_control(g_ws_dlg.list);
    gui_apply_dark_listview(g_ws_dlg.list);

    {
        LVCOLUMNA col;
        ZeroMemory(&col, sizeof(col));
        col.mask = LVCF_TEXT | LVCF_WIDTH;
        col.pszText = "Mod Name";
        col.cx = list_w - 130;
        ListView_InsertColumn(g_ws_dlg.list, 0, &col);
        col.pszText = "Workshop ID";
        col.cx = 120;
        ListView_InsertColumn(g_ws_dlg.list, 1, &col);
    }

    /* Preview pane — image control occupies top slot (hidden until loaded) */
    const int prev_img_h = 200;
    const int prev_title_h = 22;
    int prev_btn_y = list_top + list_h - (BTN_H + 6) * 2;

    g_ws_dlg.preview_bmp_ctrl = CreateWindowExA(
        0, "STATIC", "",
        WS_CHILD | SS_BITMAP | SS_CENTERIMAGE,
        prev_x, list_top, prev_w, prev_img_h,
        dlg, (HMENU)IDC_WS_PREVIEW, NULL, NULL);

    g_ws_dlg.preview_title = CreateWindowExA(
        0, "STATIC", "Select a mod from the list",
        WS_CHILD | WS_VISIBLE | SS_LEFT | SS_ENDELLIPSIS | SS_NOPREFIX,
        prev_x, list_top, prev_w, prev_title_h,
        dlg, (HMENU)IDC_WS_PREVIEW_TITLE, NULL, NULL);
    SendMessageA(g_ws_dlg.preview_title, WM_SETFONT, (WPARAM)g_font_bold, TRUE);
    gui_theme_control(g_ws_dlg.preview_title);

    int prev_desc_top = list_top + prev_title_h + 4;
    int prev_desc_h = prev_btn_y - prev_desc_top - 8;
    if (prev_desc_h < 60) {
        prev_desc_h = 60;
    }
    g_ws_dlg.preview_desc = CreateWindowExA(
        0, "STATIC", "",
        WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX | SS_WORDBREAK,
        prev_x, prev_desc_top, prev_w, prev_desc_h,
        dlg, (HMENU)IDC_WS_PREVIEW_DESC, NULL, NULL);
    SendMessageA(g_ws_dlg.preview_desc, WM_SETFONT, (WPARAM)g_font, TRUE);
    gui_theme_control(g_ws_dlg.preview_desc);

    gui_make_btn(dlg, "Add this mod", prev_x, prev_btn_y, prev_w, BTN_H, IDC_WS_ADD_ONE);
    gui_make_btn(dlg, "Open in Steam", prev_x, prev_btn_y + BTN_H + 6, prev_w, BTN_H, IDC_WS_OPEN);

    /* Status + bottom buttons */
    g_ws_dlg.status = gui_make_label(dlg, "Loading your Steam library...", pad, status_y, cw - pad * 2, status_h, false);
    gui_make_btn(dlg, "Add Selected", pad, btn_row_y, 120, BTN_H, IDC_WS_ADD);
    gui_make_btn(dlg, "Close", cw - pad - 88, btn_row_y, 88, BTN_H, IDC_WS_CLOSE);

    EnableWindow(g_ui.hwnd, FALSE);
    ShowWindow(dlg, SW_SHOW);
    UpdateWindow(dlg);
    gui_workshop_start_fetch(WM_WS_LOCAL, NULL);
}

static void gui_fill_round_rect(HDC dc, RECT rc, int radius, COLORREF fill, COLORREF border)
{
    HBRUSH br = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, 1, border);
    HGDIOBJ old_br = SelectObject(dc, br);
    HGDIOBJ old_pen = SelectObject(dc, pen);
    RoundRect(dc, rc.left, rc.top, rc.right, rc.bottom, radius * 2, radius * 2);
    SelectObject(dc, old_br);
    SelectObject(dc, old_pen);
    DeleteObject(br);
    DeleteObject(pen);
}

static bool gui_btn_is_primary(int id)
{
    return id == IDC_START || id == IDC_SET_SAVE || id == IDC_CFG_SAVE || id == IDC_CFG_DEPLOY ||
           id == IDC_WS_ADD || id == IDC_WS_ADD_ONE || id == IDC_MOD_ADD || id == IDC_MOD_WORKSHOP ||
           id == IDC_INSTALL || id == IDC_PLAY_LOCAL || id == IDC_MOD_PREV_LINK;
}

static bool gui_btn_is_danger(int id)
{
    return id == IDC_STOP || id == IDC_RESET_WORLD || id == IDC_MOD_REMOVE || id == IDC_MOD_PREV_REMOVE;
}

static void gui_draw_button(const DRAWITEMSTRUCT *dis)
{
    bool pressed = (dis->itemState & ODS_SELECTED) != 0;
    bool disabled = (dis->itemState & ODS_DISABLED) != 0;
    bool is_tab = dis->CtlID >= IDC_TAB_DASH && dis->CtlID <= IDC_TAB_LOG;
    bool tab_active = is_tab && (dis->CtlID - IDC_TAB_DASH == g_ui.current_tab);
    bool primary = gui_btn_is_primary((int)dis->CtlID);
    bool danger = gui_btn_is_danger((int)dis->CtlID);

    /* Clear to parent background so rounded corners blend properly */
    {
        HWND btn_parent = GetParent(dis->hwndItem);
        HBRUSH bg = (btn_parent == g_ui.mod_preview_panel) ? g_brush_card
                  : (is_tab ? g_brush_surface : g_brush_bg);
        FillRect(dis->hDC, &dis->rcItem, bg);
    }

    COLORREF fill;
    COLORREF border;
    COLORREF text;

    if (is_tab) {
        fill = CLR_SURFACE;
        border = CLR_SURFACE;
        text = tab_active ? CLR_TAB_ACTIVE : CLR_MUTED;
    } else if (disabled) {
        fill = CLR_PANEL;
        border = CLR_BORDER_SOFT;
        text = CLR_MUTED;
    } else if (primary) {
        fill = pressed ? CLR_ACCENT_DIM : CLR_ACCENT;
        border = fill;
        text = CLR_PRIMARY_TXT;
    } else if (danger) {
        fill = pressed ? CLR_BAD_DIM : CLR_PANEL;
        border = CLR_BAD;
        text = pressed ? CLR_PRIMARY_TXT : CLR_BAD;
    } else if (pressed) {
        fill = CLR_HOVER;
        border = CLR_BORDER;
        text = CLR_TEXT;
    } else {
        fill = CLR_PANEL;
        border = CLR_BORDER;
        text = CLR_TEXT;
    }

    RECT btn_rc = dis->rcItem;
    if (!is_tab) {
        InflateRect(&btn_rc, -1, -1);
        gui_fill_round_rect(dis->hDC, btn_rc, BTN_RADIUS, fill, border);
    }

    char text_buf[96];
    GetWindowTextA(dis->hwndItem, text_buf, sizeof(text_buf));
    SetBkMode(dis->hDC, TRANSPARENT);
    SetTextColor(dis->hDC, text);

    HFONT use_font = is_tab ? g_font_btn : (primary ? g_font_bold : g_font_btn);
    HFONT old_font = (HFONT)SelectObject(dis->hDC, use_font);

    RECT text_rc = dis->rcItem;
    if (is_tab) {
        InflateRect(&text_rc, -4, 0);
        text_rc.bottom -= 4;
    } else {
        InflateRect(&text_rc, -8, 0);
    }
    DrawTextA(dis->hDC, text_buf, -1, &text_rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

    if (is_tab && tab_active) {
        HPEN pen = CreatePen(PS_SOLID, 2, CLR_ACCENT);
        HPEN old_pen = (HPEN)SelectObject(dis->hDC, pen);
        int y = dis->rcItem.bottom - 3;
        int inset = 12;
        MoveToEx(dis->hDC, dis->rcItem.left + inset, y, NULL);
        LineTo(dis->hDC, dis->rcItem.right - inset, y);
        SelectObject(dis->hDC, old_pen);
        DeleteObject(pen);
    }

    SelectObject(dis->hDC, old_font);
}

static void gui_theme_control(HWND ctrl)
{
    if (ctrl) {
        SetWindowTheme(ctrl, L"", L"");
    }
}

static LRESULT gui_on_ctlcolor_edit(HDC dc)
{
    SetTextColor(dc, CLR_TEXT);
    SetBkColor(dc, CLR_CARD);
    SetBkMode(dc, OPAQUE);
    return (LRESULT)g_brush_card;
}

static LRESULT gui_on_ctlcolor_btn(HDC dc)
{
    SetTextColor(dc, CLR_TEXT);
    SetBkColor(dc, CLR_BG);
    SetBkMode(dc, TRANSPARENT);
    return (LRESULT)g_brush_bg;
}

static HWND gui_create_tab_page(HWND main_hwnd, int x, int y, int w, int h)
{
    static bool registered = false;
    if (!registered) {
        WNDCLASSA wc;
        ZeroMemory(&wc, sizeof(wc));
        wc.lpfnWndProc = tab_page_proc;
        wc.hInstance = GetModuleHandle(NULL);
        wc.lpszClassName = "DayZTabPage";
        wc.hbrBackground = NULL;
        RegisterClassA(&wc);
        registered = true;
    }

    HWND page = CreateWindowExA(
        0,
        "DayZTabPage",
        "",
        WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_VSCROLL,
        x,
        y,
        w,
        h,
        main_hwnd,
        NULL,
        GetModuleHandle(NULL),
        NULL);

    SetWindowPos(page, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
    return page;
}

/* WndProc for the mod preview panel — fills CLR_CARD so static labels match. */
static LRESULT CALLBACK preview_panel_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    switch (msg) {
    case WM_ERASEBKGND: {
        RECT rc;
        GetClientRect(hwnd, &rc);
        FillRect((HDC)wparam, &rc, g_brush_card);
        return 1;
    }
    case WM_CTLCOLORSTATIC: {
        HDC dc = (HDC)wparam;
        HWND ctrl = (HWND)lparam;
        SetBkMode(dc, OPAQUE);
        SetBkColor(dc, CLR_CARD);
        if (ctrl == g_ui.mod_preview_title_lbl) {
            SetTextColor(dc, CLR_TEXT);
        } else {
            SetTextColor(dc, CLR_MUTED);
        }
        return (LRESULT)g_brush_card;
    }
    case WM_CTLCOLORBTN:
        return (LRESULT)g_brush_card;
    case WM_DRAWITEM:
        return SendMessageA(GetParent(hwnd), WM_DRAWITEM, wparam, lparam);
    case WM_COMMAND:
        return SendMessageA(GetParent(hwnd), WM_COMMAND, wparam, lparam);
    case WM_NOTIFY:
        return SendMessageA(GetParent(hwnd), WM_NOTIFY, wparam, lparam);
    default:
        break;
    }
    return DefWindowProcA(hwnd, msg, wparam, lparam);
}

static LRESULT CALLBACK tab_subpanel_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    HWND tab_page = GetParent(hwnd);

    switch (msg) {
    case WM_ERASEBKGND: {
        RECT rc;
        GetClientRect(hwnd, &rc);
        FillRect((HDC)wparam, &rc, g_brush_bg);
        return 1;
    }
    case WM_CTLCOLORSTATIC:
        return SendMessageA(tab_page, WM_CTLCOLORSTATIC, wparam, lparam);
    case WM_CTLCOLOREDIT:
        return SendMessageA(tab_page, WM_CTLCOLOREDIT, wparam, lparam);
    case WM_CTLCOLORBTN:
        return SendMessageA(tab_page, WM_CTLCOLORBTN, wparam, lparam);
    case WM_DRAWITEM:
        return SendMessageA(tab_page, WM_DRAWITEM, wparam, lparam);
    case WM_COMMAND:
        return SendMessageA(tab_page, WM_COMMAND, wparam, lparam);
    case WM_NOTIFY:
        return SendMessageA(tab_page, WM_NOTIFY, wparam, lparam);
    case WM_HSCROLL:
        return SendMessageA(tab_page, WM_HSCROLL, wparam, lparam);
    default:
        break;
    }
    return DefWindowProcA(hwnd, msg, wparam, lparam);
}

static HWND gui_create_subpanel(HWND page, int pw, int ph)
{
    static bool registered = false;
    if (!registered) {
        WNDCLASSA wc_sub;
        ZeroMemory(&wc_sub, sizeof(wc_sub));
        wc_sub.lpfnWndProc = tab_subpanel_proc;
        wc_sub.hInstance = GetModuleHandle(NULL);
        wc_sub.lpszClassName = "DayZTabPanel";
        wc_sub.hbrBackground = NULL;
        RegisterClassA(&wc_sub);
        registered = true;
    }

    return CreateWindowExA(
        0,
        "DayZTabPanel",
        "",
        WS_CHILD | WS_CLIPCHILDREN,
        0,
        0,
        pw,
        ph,
        page,
        NULL,
        GetModuleHandle(NULL),
        NULL);
}

static LRESULT CALLBACK settings_panel_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    return tab_subpanel_proc(hwnd, msg, wparam, lparam);
}

static LRESULT CALLBACK tab_page_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    switch (msg) {
    case WM_ERASEBKGND: {
        RECT rc;
        GetClientRect(hwnd, &rc);
        FillRect((HDC)wparam, &rc, g_brush_bg);
        return 1;
    }
    case WM_SIZE:
        if (hwnd == g_ui.tab_page) {
            gui_resize_content(LOWORD(lparam), HIWORD(lparam));
            return 0;
        }
        break;
    case WM_VSCROLL:
        if (hwnd == g_ui.tab_page && g_ui.current_tab == 2) {
            int y = g_ui.settings_scroll_y;
            switch (LOWORD(wparam)) {
            case SB_LINEUP:
                y -= 28;
                break;
            case SB_LINEDOWN:
                y += 28;
                break;
            case SB_PAGEUP:
                y -= g_ui.tab_page_h;
                break;
            case SB_PAGEDOWN:
                y += g_ui.tab_page_h;
                break;
            case SB_TOP:
                y = 0;
                break;
            case SB_BOTTOM:
                y = g_ui.settings_content_h;
                break;
            case SB_THUMBTRACK:
            case SB_THUMBPOSITION: {
                SCROLLINFO si;
                ZeroMemory(&si, sizeof(si));
                si.cbSize = sizeof(si);
                si.fMask = SIF_TRACKPOS;
                GetScrollInfo(hwnd, SB_VERT, &si);
                y = si.nTrackPos;
                break;
            }
            default:
                break;
            }
            gui_settings_set_scroll(y);
            return 0;
        }
        break;
    case WM_MOUSEWHEEL:
        if (hwnd == g_ui.tab_page && g_ui.current_tab == 2) {
            int delta = GET_WHEEL_DELTA_WPARAM(wparam);
            gui_settings_set_scroll(g_ui.settings_scroll_y - delta / 4);
            return 0;
        }
        break;
    case WM_CTLCOLORSTATIC:
        return gui_on_ctlcolor_static((HDC)wparam, (HWND)lparam);
    case WM_CTLCOLOREDIT:
        return gui_on_ctlcolor_edit((HDC)wparam);
    case WM_CTLCOLORBTN:
        return gui_on_ctlcolor_btn((HDC)wparam);
    case WM_DRAWITEM:
        return SendMessageA(GetParent(hwnd), WM_DRAWITEM, wparam, lparam);
    case WM_COMMAND:
        return SendMessageA(GetParent(hwnd), WM_COMMAND, wparam, lparam);
    case WM_NOTIFY:
        return SendMessageA(GetParent(hwnd), WM_NOTIFY, wparam, lparam);
    case WM_HSCROLL: {
        /* Trackbar (config slider) sends WM_HSCROLL to its parent */
        HWND ctrl = (HWND)lparam;
        if (ctrl && ctrl == g_ui.cfg_slider) {
            gui_cfg_on_slider_pos();
        }
        return 0;
    }
    default:
        break;
    }
    return DefWindowProcA(hwnd, msg, wparam, lparam);
}

static void gui_create_controls(HWND hwnd)
{
    g_ui.hwnd = hwnd;
    g_ui.dash_count = 0;
    g_ui.workshop_count = 0;
    g_ui.settings_count = 0;
    g_ui.section_hdr_count = 0;
    g_ui.hint_label = NULL;
    g_ui.mod_list_filling = false;

    g_font = CreateFontA(-14, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    g_font_bold = CreateFontA(-14, 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI Semibold");
    g_font_title = CreateFontA(-20, 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI Semibold");
    g_font_status = CreateFontA(-28, 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI Semibold");
    g_font_mono = CreateFontA(-13, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, "Cascadia Mono");
    if (!g_font_mono) {
        g_font_mono = CreateFontA(-13, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, "Consolas");
    }
    g_font_btn = CreateFontA(-13, 0, 0, 0, FW_MEDIUM, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    g_brush_bg = CreateSolidBrush(CLR_BG);
    g_brush_surface = CreateSolidBrush(CLR_SURFACE);
    g_brush_card = CreateSolidBrush(CLR_CARD);
    g_brush_orange = CreateSolidBrush(CLR_ORANGE);

    HWND title = gui_make_label(hwnd, "DayZ Modded Server Manager", 20, 12, 480, 28, false);
    SendMessageA(title, WM_SETFONT, (WPARAM)g_font_title, TRUE);

    char version_text[160];
    manager_version_format(version_text, sizeof(version_text));
    g_ui.version_label = CreateWindowExA(
        0,
        "STATIC",
        version_text,
        WS_CHILD | WS_VISIBLE | SS_RIGHT | SS_ENDELLIPSIS | SS_NOPREFIX,
        580,
        16,
        360,
        22,
        hwnd,
        NULL,
        NULL,
        NULL);
    SendMessageA(g_ui.version_label, WM_SETFONT, (WPARAM)g_font, TRUE);

    g_ui.btn_install = gui_make_btn(hwnd, "Install / Update", 20, 50, 130, BTN_H, IDC_INSTALL);
    g_ui.btn_start = gui_make_btn(hwnd, "Start Server", 160, 50, 118, BTN_H, IDC_START);
    g_ui.btn_stop = gui_make_btn(hwnd, "Stop Server", 288, 50, 118, BTN_H, IDC_STOP);
    g_ui.btn_open_folder = gui_make_btn(hwnd, "Open Folder", 416, 50, 112, BTN_H, IDC_OPENFOLDER);
    g_ui.btn_settings = gui_make_btn(hwnd, "Configs", 538, 50, 100, BTN_H, IDC_EDITCONFIG);

    static const char *tab_labels[] = {
        "Dashboard",
        "Workshop",
        "Server Settings",
        "Configs",
        "Activity Log",
    };
    for (int i = 0; i < 5; i++) {
        g_ui.tab_btns[i] = gui_make_btn(hwnd, tab_labels[i], 12, 88, 220, 34, IDC_TAB_DASH + i);
    }

    g_ui.tab_page = gui_create_tab_page(hwnd, 12, 128, 900, 500);
    HWND page = g_ui.tab_page;
    RECT pr;
    GetClientRect(page, &pr);
    int pw = pr.right - pr.left;
    int ph = pr.bottom - pr.top;
    int ox = 16;
    int oy = 12;
    int content_w = pw - 32;

    g_ui.tab_page_h = ph;
    g_ui.settings_scroll_y = 0;
    g_ui.current_tab = 0;

    g_ui.dash_panel = gui_create_subpanel(page, pw, ph);
    g_ui.work_panel = gui_create_subpanel(page, pw, ph);
    g_ui.configs_panel = gui_create_subpanel(page, pw, ph);
    g_ui.log_panel = gui_create_subpanel(page, pw, ph);
    ShowWindow(g_ui.work_panel, SW_HIDE);
    ShowWindow(g_ui.configs_panel, SW_HIDE);
    ShowWindow(g_ui.log_panel, SW_HIDE);

    HWND dash = g_ui.dash_panel;
    HWND work = g_ui.work_panel;
    HWND cfgp = g_ui.configs_panel;
    HWND logp = g_ui.log_panel;

    /* Dashboard: big status word */
    g_ui.stats[0] = gui_make_label(dash, "OFFLINE", ox, oy, content_w, 38, false);
    SendMessageA(g_ui.stats[0], WM_SETFONT, (WPARAM)g_font_status, TRUE);
    track_dash(g_ui.stats[0]);

    /* Left column: metrics (stats 1-4) */
    g_ui.stats[1] = gui_make_label(dash, "Players: —", ox, oy + 46, content_w / 2, 20, false);
    g_ui.stats[2] = gui_make_label(dash, "Mods: —", ox, oy + 68, content_w / 2, 20, false);
    g_ui.stats[3] = gui_make_label(dash, "Loot: —", ox, oy + 90, content_w / 2, 20, false);
    g_ui.stats[4] = gui_make_label(dash, "Hostname: —", ox, oy + 112, content_w / 2, 20, false);
    track_dash(g_ui.stats[1]);
    track_dash(g_ui.stats[2]);
    track_dash(g_ui.stats[3]);
    track_dash(g_ui.stats[4]);

    /* Right column: Connect section header + IPs */
    track_dash(gui_make_section_hdr(dash, "Connect", ox + content_w / 2 + 16, oy + 46, 200, 18));
    g_ui.stats[5] = gui_make_label(dash, "Local:  —", ox + content_w / 2 + 16, oy + 68, content_w / 2 - 80, 18, false);
    track_dash(g_ui.stats[5]);
    track_dash(gui_make_btn(dash, "Copy", ox + content_w - 64, oy + 65, 60, 24, IDC_COPY_LOCAL));
    g_ui.stats[6] = gui_make_label(dash, "LAN:    —", ox + content_w / 2 + 16, oy + 90, content_w / 2 - 80, 18, false);
    track_dash(g_ui.stats[6]);
    track_dash(gui_make_btn(dash, "Copy", ox + content_w - 64, oy + 87, 60, 24, IDC_COPY_LAN));
    g_ui.stats[7] = gui_make_label(dash, "Public: —", ox + content_w / 2 + 16, oy + 112, content_w / 2 - 80, 18, false);
    track_dash(g_ui.stats[7]);
    track_dash(gui_make_btn(dash, "Copy", ox + content_w - 64, oy + 109, 60, 24, IDC_COPY_PUBLIC));

    /* Action buttons row: Play Local (primary) | Reset World | How to Join */
    track_dash(gui_make_btn(dash, "Play Local (PLAY_LOCAL.bat)", ox, oy + 148, 220, 32, IDC_PLAY_LOCAL));
    track_dash(gui_make_btn(dash, "Reset World Storage", ox + 230, oy + 148, 154, 32, IDC_RESET_WORLD));
    track_dash(gui_make_btn(dash, "How to Join", ox + 394, oy + 148, 110, 32, IDC_JOIN_HELP));

    /* One-line hint */
    g_ui.hint_label = gui_make_hint_label(
        dash,
        "Use Play Local (PLAY_LOCAL.bat) — NOT Launcher Direct Connect with heavy mod lists.",
        ox,
        oy + 188,
        content_w,
        20);
    track_dash(g_ui.hint_label);

    /* Workshop toolbar: Browse & Add | ID edit | Add | Link All Missing */
    track_work(gui_make_btn(work, "Browse && Add", ox, oy, 124, BTN_H, IDC_MOD_WORKSHOP));
    g_ui.mod_id_edit = CreateWindowExA(
        0,
        "EDIT",
        "",
        WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
        ox + 134, oy, content_w - 134 - 76 - BTN_GAP - 148 - BTN_GAP, BTN_H,
        work,
        (HMENU)IDC_MOD_ID,
        NULL,
        NULL);
    SendMessageA(g_ui.mod_id_edit, WM_SETFONT, (WPARAM)g_font, TRUE);
    gui_theme_control(g_ui.mod_id_edit);
    track_work(g_ui.mod_id_edit);
    track_work(gui_make_btn(work, "Add", ox + content_w - 148 - BTN_GAP - 76, oy, 76, BTN_H, IDC_MOD_ADD));
    track_work(gui_make_btn(work, "Link All Missing", ox + content_w - 148, oy, 148, BTN_H, IDC_MOD_LINKALL));

    /* Second thin row: preset buttons (demoted) */
    track_work(gui_make_btn(work, "Save Preset", ox, oy + BTN_H + 8, 130, 24, IDC_MOD_PRESET_SAVE));
    track_work(gui_make_btn(work, "Load Preset", ox + 140, oy + BTN_H + 8, 130, 24, IDC_MOD_PRESET_LOAD));

    /* These old buttons go off-screen; moved to preview pane */
    track_work(g_ui.work_id_label = gui_make_label(work, "", -9999, -9999, 10, 10, false));
    track_work(gui_make_btn(work, "Link Selected", -9999, -9999, 112, BTN_H, IDC_MOD_SYNC));
    track_work(gui_make_btn(work, "Remove Selected", -9999, -9999, 128, BTN_H, IDC_MOD_REMOVE));
    track_work(gui_make_btn(work, "Open in Steam", -9999, -9999, 130, BTN_H, IDC_MOD_OPEN));
    track_work(gui_make_btn(work, "Refresh", -9999, -9999, 108, BTN_H, IDC_MOD_APPLY));

    /* Compact hint */
    track_work(g_ui.work_hint = gui_make_label(
        work,
        "Check = enabled. Double-click = link. Select row to see preview.",
        ox,
        oy + BTN_H + 8 + 24 + 6,
        content_w,
        18,
        false));

    /* Mod list — 3 columns */
    g_ui.mod_list = CreateWindowExA(
        0,
        WC_LISTVIEWA,
        "",
        WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SHOWSELALWAYS,
        ox,
        oy + BTN_H + 8 + 24 + 6 + 22,
        content_w - 276,
        180,
        work,
        (HMENU)IDC_MOD_LIST,
        NULL,
        NULL);
    ListView_SetExtendedListViewStyle(g_ui.mod_list, LVS_EX_CHECKBOXES | LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    SendMessageA(g_ui.mod_list, WM_SETFONT, (WPARAM)g_font, TRUE);
    gui_theme_control(g_ui.mod_list);
    gui_apply_dark_listview(g_ui.mod_list);
    track_work(g_ui.mod_list);

    {
        LVCOLUMNA col;
        ZeroMemory(&col, sizeof(col));
        col.mask = LVCF_TEXT | LVCF_WIDTH;
        col.pszText = "Mod";
        col.cx = 200;
        ListView_InsertColumn(g_ui.mod_list, 0, &col);
        col.pszText = "Status";
        col.cx = 80;
        ListView_InsertColumn(g_ui.mod_list, 1, &col);
        col.pszText = "Type";
        col.cx = 80;
        ListView_InsertColumn(g_ui.mod_list, 2, &col);
    }

    /* Preview pane (right of list) — uses preview_panel_proc for CLR_CARD bg */
    {
        static bool prev_panel_registered = false;
        if (!prev_panel_registered) {
            WNDCLASSA wc_prev;
            ZeroMemory(&wc_prev, sizeof(wc_prev));
            wc_prev.lpfnWndProc = preview_panel_proc;
            wc_prev.hInstance = GetModuleHandle(NULL);
            wc_prev.lpszClassName = "DayZPreviewPanel";
            wc_prev.hbrBackground = NULL;
            RegisterClassA(&wc_prev);
            prev_panel_registered = true;
        }
    }
    g_ui.mod_preview_panel = CreateWindowExA(
        WS_EX_CLIENTEDGE,
        "DayZPreviewPanel",
        "",
        WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN,
        ox + content_w - 264,
        oy + BTN_H + 8 + 24 + 6 + 22,
        264,
        200,
        work,
        NULL,
        GetModuleHandle(NULL),
        NULL);
    HWND prev = g_ui.mod_preview_panel;
    g_ui.mod_preview_bmp_ctrl = CreateWindowExA(
        0,
        "STATIC",
        "",
        WS_CHILD | WS_VISIBLE | SS_BITMAP | SS_CENTERIMAGE,
        8, 8, 248, 156,
        prev,
        NULL, NULL, NULL);
    ShowWindow(g_ui.mod_preview_bmp_ctrl, SW_HIDE);
    g_ui.mod_preview_title_lbl = CreateWindowExA(
        0,
        "STATIC",
        "Select a mod to preview",
        WS_CHILD | WS_VISIBLE | SS_LEFT | SS_ENDELLIPSIS | SS_NOPREFIX,
        8, 8, 248, 20,
        prev,
        NULL, NULL, NULL);
    SendMessageA(g_ui.mod_preview_title_lbl, WM_SETFONT, (WPARAM)g_font_bold, TRUE);
    g_ui.mod_preview_desc_lbl = CreateWindowExA(
        0,
        "STATIC",
        "",
        WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX | SS_WORDBREAK,
        8, 30, 248, 60,
        prev,
        NULL, NULL, NULL);
    SendMessageA(g_ui.mod_preview_desc_lbl, WM_SETFONT, (WPARAM)g_font, TRUE);
    gui_make_btn(prev, "Link", 8, 100, 248, BTN_H, IDC_MOD_PREV_LINK);
    gui_make_btn(prev, "Open in Steam", 8, 100 + BTN_H + 6, 248, BTN_H, IDC_MOD_PREV_OPEN);
    gui_make_btn(prev, "Remove", 8, 100 + (BTN_H + 6) * 2, 248, BTN_H, IDC_MOD_PREV_REMOVE);
    g_ui.mod_preview_bmp = NULL;

    track_cfg(g_ui.cfg_hint = gui_make_label(
        cfgp,
        "",
        -9999,
        -9999,
        10,
        10,
        false));
    track_cfg(gui_make_btn(cfgp, "Save", ox, oy, 88, BTN_H, IDC_CFG_SAVE));
    track_cfg(gui_make_btn(cfgp, "Reload", ox + 98, oy, 88, BTN_H, IDC_CFG_RELOAD));
    track_cfg(gui_make_btn(cfgp, "Deploy to Server", ox + 196, oy, 140, BTN_H, IDC_CFG_DEPLOY));
    track_cfg(gui_make_btn(cfgp, "Open Folder", ox + 346, oy, 110, BTN_H, IDC_CFG_OPEN));

    g_ui.cfg_path = gui_make_label(cfgp, "Select a file...", ox, oy + BTN_H + 6, content_w, 18, false);
    track_cfg(g_ui.cfg_path);

    int cfg_tree_y = oy + BTN_H + 6 + 22;
    g_ui.cfg_tree = CreateWindowExA(
        WS_EX_CLIENTEDGE,
        WC_TREEVIEWA,
        "",
        WS_CHILD | WS_VISIBLE | TVS_HASLINES | TVS_LINESATROOT | TVS_HASBUTTONS | TVS_SHOWSELALWAYS,
        ox,
        cfg_tree_y,
        220,
        260,
        cfgp,
        (HMENU)IDC_CFG_TREE,
        NULL,
        NULL);
    SendMessageA(g_ui.cfg_tree, WM_SETFONT, (WPARAM)g_font, TRUE);
    gui_theme_control(g_ui.cfg_tree);
    TreeView_SetBkColor(g_ui.cfg_tree, CLR_CARD);
    TreeView_SetTextColor(g_ui.cfg_tree, CLR_TEXT);
    track_cfg(g_ui.cfg_tree);

    /* Filter edit above list */
    g_ui.cfg_filter = CreateWindowExA(
        WS_EX_CLIENTEDGE,
        "EDIT",
        "",
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
        ox + 234,
        cfg_tree_y,
        content_w - 234,
        26,
        cfgp,
        (HMENU)IDC_CFG_FILTER,
        NULL,
        NULL);
    SendMessageA(g_ui.cfg_filter, WM_SETFONT, (WPARAM)g_font, TRUE);
    gui_theme_control(g_ui.cfg_filter);
    SendMessageA(g_ui.cfg_filter, EM_SETCUEBANNER, TRUE, (LPARAM)L"Filter options...");
    track_cfg(g_ui.cfg_filter);

    g_ui.cfg_list = CreateWindowExA(
        WS_EX_CLIENTEDGE,
        WC_LISTVIEWA,
        "",
        WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
        ox + 234,
        cfg_tree_y + 32,
        content_w - 234,
        220,
        cfgp,
        (HMENU)IDC_CFG_LIST,
        NULL,
        NULL);
    ListView_SetExtendedListViewStyle(
        g_ui.cfg_list,
        LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_LABELTIP);
    SendMessageA(g_ui.cfg_list, WM_SETFONT, (WPARAM)g_font, TRUE);
    gui_theme_control(g_ui.cfg_list);
    gui_apply_dark_listview(g_ui.cfg_list);
    track_cfg(g_ui.cfg_list);

    {
        LVCOLUMNA col;
        ZeroMemory(&col, sizeof(col));
        col.mask = LVCF_TEXT | LVCF_WIDTH;
        col.pszText = "Setting";
        col.cx = 340;
        ListView_InsertColumn(g_ui.cfg_list, 0, &col);
        col.pszText = "Value";
        col.cx = 180;
        ListView_InsertColumn(g_ui.cfg_list, 1, &col);
    }

    /* Editor card: label, slider, value edit, apply */
    g_ui.cfg_sel_label = gui_make_label(cfgp, "Select an option above", ox + 234, cfg_tree_y + 32 + 220 + 8, content_w - 234, 18, false);
    track_cfg(g_ui.cfg_sel_label);

    /* Min/max labels flanking slider */
    g_ui.cfg_min_lbl = gui_make_label(cfgp, "0", ox + 234, cfg_tree_y + 32 + 220 + 8 + 22, 48, 20, false);
    track_cfg(g_ui.cfg_min_lbl);

    g_ui.cfg_slider = CreateWindowExA(
        0,
        TRACKBAR_CLASSA,
        "",
        WS_CHILD | TBS_HORZ | TBS_NOTICKS | TBS_BOTH,
        ox + 234 + 52,
        cfg_tree_y + 32 + 220 + 8 + 18,
        content_w - 234 - 104,
        28,
        cfgp,
        (HMENU)IDC_CFG_SLIDER,
        NULL,
        NULL);
    SendMessageA(g_ui.cfg_slider, TBM_SETRANGEMIN, FALSE, 0);
    SendMessageA(g_ui.cfg_slider, TBM_SETRANGEMAX, TRUE, 100);
    ShowWindow(g_ui.cfg_slider, SW_HIDE);
    track_cfg(g_ui.cfg_slider);

    g_ui.cfg_max_lbl = gui_make_label(cfgp, "100", ox + content_w - 48, cfg_tree_y + 32 + 220 + 8 + 22, 48, 20, false);
    track_cfg(g_ui.cfg_max_lbl);

    g_ui.cfg_value_edit = CreateWindowExA(
        WS_EX_CLIENTEDGE,
        "EDIT",
        "",
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
        ox + 234,
        cfg_tree_y + 32 + 220 + 8 + 22 + 28 + 6,
        content_w - 234 - 100,
        30,
        cfgp,
        (HMENU)IDC_CFG_VALUE,
        NULL,
        NULL);
    SendMessageA(g_ui.cfg_value_edit, WM_SETFONT, (WPARAM)g_font, TRUE);
    gui_theme_control(g_ui.cfg_value_edit);
    EnableWindow(g_ui.cfg_value_edit, FALSE);
    track_cfg(g_ui.cfg_value_edit);

    g_ui.cfg_apply_btn = gui_make_btn(cfgp, "Apply", ox + content_w - 88, cfg_tree_y + 32 + 220 + 8 + 22 + 28 + 6, 88, 30, IDC_CFG_APPLY);
    EnableWindow(g_ui.cfg_apply_btn, FALSE);
    track_cfg(g_ui.cfg_apply_btn);

    g_ui.cfg_sel_index = -1;
    g_ui.cfg_sel_rel[0] = '\\0';
    memset(&g_ui.cfg_browser, 0, sizeof(g_ui.cfg_browser));
    memset(&g_ui.cfg_options, 0, sizeof(g_ui.cfg_options));

    g_ui.log_title = gui_make_label(logp, "Activity Log", PAD, PAD + 4, 200, 22, true);
    g_ui.log_clear_btn = gui_make_btn(logp, "Clear", pw - PAD - 88, PAD, 88, 28, IDC_LOG_CLEAR);

    g_ui.log_list = CreateWindowExA(
        0,
        "EDIT",
        "",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL,
        PAD,
        LOG_HEADER_H,
        content_w,
        ph - LOG_HEADER_H - PAD,
        logp,
        (HMENU)IDC_LOG_LIST,
        NULL,
        NULL);
    SendMessageA(g_ui.log_list, WM_SETFONT, (WPARAM)g_font_mono, TRUE);
    SendMessageA(g_ui.log_list, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(6, 6));
    gui_theme_control(g_ui.log_list);

    {
        static bool settings_panel_registered = false;
        if (!settings_panel_registered) {
            WNDCLASSA wc_set;
            ZeroMemory(&wc_set, sizeof(wc_set));
            wc_set.lpfnWndProc = settings_panel_proc;
            wc_set.hInstance = GetModuleHandle(NULL);
            wc_set.lpszClassName = "DayZSettingsPanel";
            wc_set.hbrBackground = NULL;
            RegisterClassA(&wc_set);
            settings_panel_registered = true;
        }
    }

    g_ui.settings_panel = CreateWindowExA(
        0,
        "DayZSettingsPanel",
        "",
        WS_CHILD | WS_CLIPCHILDREN,
        0,
        0,
        pw,
        ph,
        page,
        NULL,
        GetModuleHandle(NULL),
        NULL);
    ShowWindow(g_ui.settings_panel, SW_HIDE);

    HWND set_page = g_ui.settings_panel;
    int sy = 0;
    int lx = 16;
    int lw = 130;
    int ex = lx + lw + 6;
    int lx2 = lx + 356;
    int ex2 = lx2 + 115;
    int lx3 = lx + 570;
    int ex3 = lx3 + 72;
    const int row = 36;        /* taller rows */
    const int edit_h = 28;     /* taller edits */
    const int hdr = 26;
    const int gap = 12;

    track_set(gui_make_section_hdr(set_page, "General", lx, sy, 200, 22));
    sy += hdr;
    track_set(gui_make_label(set_page, "Hostname:", lx, sy, lw, 22, false));
    g_ui.set.hostname = gui_make_edit(set_page, ex, sy - 2, 240, edit_h, IDC_SET_HOSTNAME);
    track_set(g_ui.set.hostname);
    track_set(gui_make_label(set_page, "Max players:", lx2, sy, 100, 22, false));
    g_ui.set.max_players = gui_make_edit(set_page, ex2, sy - 2, 70, edit_h, IDC_SET_MAXPLAYERS);
    track_set(g_ui.set.max_players);
    sy += row;
    track_set(gui_make_label(set_page, "Password:", lx, sy, lw, 22, false));
    g_ui.set.password = gui_make_edit(set_page, ex, sy - 2, 240, edit_h, IDC_SET_PASSWORD);
    track_set(g_ui.set.password);
    track_set(gui_make_label(set_page, "Admin password:", lx2, sy, 110, 22, false));
    g_ui.set.admin_password = gui_make_edit(set_page, ex2, sy - 2, 200, edit_h, IDC_SET_ADMIN);
    track_set(g_ui.set.admin_password);
    sy += row + gap;

    track_set(gui_make_section_hdr(set_page, "Network", lx, sy, 200, 22));
    sy += hdr;
    track_set(gui_make_label(set_page, "Game port:", lx, sy, lw, 22, false));
    g_ui.set.port = gui_make_edit(set_page, ex, sy - 2, 90, edit_h, IDC_SET_PORT);
    track_set(g_ui.set.port);
    track_set(gui_make_label(set_page, "Query port:", lx2, sy, 100, 22, false));
    g_ui.set.query_port = gui_make_edit(set_page, ex2, sy - 2, 90, edit_h, IDC_SET_QUERY);
    track_set(g_ui.set.query_port);
    track_set(gui_make_label(set_page, "CPU cores:", lx3, sy, 80, 22, false));
    g_ui.set.cpu_count = gui_make_edit(set_page, ex3, sy - 2, 70, edit_h, IDC_SET_CPU);
    track_set(g_ui.set.cpu_count);
    sy += row + gap;

    track_set(gui_make_section_hdr(set_page, "Loot & economy", lx, sy, 240, 22));
    sy += hdr;
    track_set(gui_make_label(set_page, "Loot multiplier:", lx, sy, lw, 22, false));
    g_ui.set.loot_mult = gui_make_edit(set_page, ex, sy - 2, 90, edit_h, IDC_SET_LOOT);
    track_set(g_ui.set.loot_mult);
    track_set(gui_make_label(set_page, "Cleanup (sec):", lx2, sy, 110, 22, false));
    g_ui.set.cleanup_default = gui_make_edit(set_page, ex2, sy - 2, 80, edit_h, IDC_SET_CLEANUP_DEF);
    track_set(g_ui.set.cleanup_default);
    track_set(gui_make_label(set_page, "Body lifetime:", lx3, sy, 90, 22, false));
    g_ui.set.cleanup_dead_player = gui_make_edit(set_page, ex3, sy - 2, 90, edit_h, IDC_SET_CLEANUP_BODY);
    track_set(g_ui.set.cleanup_dead_player);
    g_ui.set.cleanup_limit = NULL;
    sy += row;
    track_set(gui_make_btn(set_page, "Apply Loot to types.xml", lx, sy, 200, BTN_H, IDC_SET_LOOT_BTN));
    sy += row + gap;

    track_set(gui_make_section_hdr(set_page, "Time & mission", lx, sy, 240, 22));
    sy += hdr;
    track_set(gui_make_label(set_page, "Day accel:", lx, sy, lw, 22, false));
    g_ui.set.day_accel = gui_make_edit(set_page, ex, sy - 2, 90, edit_h, IDC_SET_DAY_ACCEL);
    track_set(g_ui.set.day_accel);
    track_set(gui_make_label(set_page, "Night accel:", lx2, sy, 100, 22, false));
    g_ui.set.night_accel = gui_make_edit(set_page, ex2, sy - 2, 90, edit_h, IDC_SET_NIGHT_ACCEL);
    track_set(g_ui.set.night_accel);
    track_set(gui_make_label(set_page, "Server time:", lx3, sy, 90, 22, false));
    g_ui.set.server_time = gui_make_edit(set_page, ex3, sy - 2, 120, edit_h, IDC_SET_SERVER_TIME);
    track_set(g_ui.set.server_time);
    sy += row;
    track_set(gui_make_label(set_page, "Mission template:", lx, sy, lw, 22, false));
    g_ui.set.mission = gui_make_edit(set_page, ex, sy - 2, pw - ex - 16, edit_h, IDC_SET_MISSION);
    track_set(g_ui.set.mission);
    g_ui.set.chk_persistent = gui_make_check(set_page, "Persistent time", lx2, sy - 2 + (edit_h - 22) / 2, 160, 22, IDC_SET_CHK_PERSIST);
    track_set(g_ui.set.chk_persistent);
    sy += row + gap;

    track_set(gui_make_section_hdr(set_page, "Gameplay", lx, sy, 200, 22));
    sy += hdr;
    g_ui.set.chk_no3rd = gui_make_check(set_page, "Disable 3rd person", lx, sy, 180, 24, IDC_SET_CHK_3RD);
    track_set(g_ui.set.chk_no3rd);
    g_ui.set.chk_nocross = gui_make_check(set_page, "Disable crosshair", lx + 190, sy, 180, 24, IDC_SET_CHK_CROSS);
    track_set(g_ui.set.chk_nocross);
    g_ui.set.chk_novon = gui_make_check(set_page, "Disable VoN", lx + 380, sy, 150, 24, IDC_SET_CHK_VON);
    track_set(g_ui.set.chk_novon);
    sy += row;
    g_ui.set.chk_nolight = gui_make_check(set_page, "Disable personal light", lx, sy, 200, 24, IDC_SET_CHK_LIGHT);
    track_set(g_ui.set.chk_nolight);
    g_ui.set.chk_force_build = gui_make_check(set_page, "Force same game build", lx + 210, sy, 210, 24, IDC_SET_CHK_FORCE);
    track_set(g_ui.set.chk_force_build);
    sy += row;
    track_set(gui_make_label(set_page, "Verify signatures:", lx, sy, 140, 22, false));
    g_ui.set.verify_sigs = gui_make_edit(set_page, ex, sy - 2, 50, edit_h, IDC_SET_VERIFY);
    track_set(g_ui.set.verify_sigs);
    track_set(gui_make_label(set_page, "(0=off  1=warn  2=kick)", lx + 284, sy + 3, 200, 20, false));
    sy += row + gap;

    track_set(gui_make_section_hdr(set_page, "MOTD (join messages)", lx, sy, 260, 22));
    sy += hdr;
    track_set(gui_make_label(set_page, "Line 1:", lx, sy, 60, 22, false));
    g_ui.set.motd1 = gui_make_edit(set_page, lx + 64, sy - 2, pw - lx - 80, edit_h, IDC_SET_MOTD1);
    track_set(g_ui.set.motd1);
    sy += row;
    track_set(gui_make_label(set_page, "Line 2:", lx, sy, 60, 22, false));
    g_ui.set.motd2 = gui_make_edit(set_page, lx + 64, sy - 2, pw - lx - 80, edit_h, IDC_SET_MOTD2);
    track_set(g_ui.set.motd2);
    sy += row;
    track_set(gui_make_label(set_page, "Line 3:", lx, sy, 60, 22, false));
    g_ui.set.motd3 = gui_make_edit(set_page, lx + 64, sy - 2, pw - lx - 80, edit_h, IDC_SET_MOTD3);
    track_set(g_ui.set.motd3);
    sy += row + 14;
    track_set(gui_make_btn(set_page, "Save && Apply Settings", lx, sy, 190, BTN_H, IDC_SET_SAVE));
    track_set(gui_make_btn(set_page, "Reload from Config", lx + 200, sy, 165, BTN_H, IDC_SET_RELOAD));
    sy += BTN_H + 20;

    g_ui.settings_content_h = sy;
    SetWindowPos(g_ui.settings_panel, NULL, 0, 0, pw, g_ui.settings_content_h, SWP_NOZORDER | SWP_NOMOVE | SWP_NOACTIVATE);

    gui_settings_load_from_disk();
    gui_raise_toolbar();
    gui_select_tab(0);

    RECT cr;
    GetClientRect(hwnd, &cr);
    gui_resize_window(cr.right, cr.bottom);
}

static LRESULT gui_on_ctlcolor_static(HDC dc, HWND ctrl)
{
    if (gui_is_section_hdr(ctrl)) {
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, CLR_ORANGE);
        return (LRESULT)GetStockObject(HOLLOW_BRUSH);
    }

    if (ctrl == g_ui.version_label) {
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, CLR_MUTED);
        return (LRESULT)GetStockObject(HOLLOW_BRUSH);
    }

    /* Preview panel labels are handled by preview_panel_proc; these come from other parents */
    if (ctrl == g_ui.mod_preview_title_lbl || ctrl == g_ui.mod_preview_desc_lbl) {
        SetBkMode(dc, OPAQUE);
        SetBkColor(dc, CLR_CARD);
        SetTextColor(dc, ctrl == g_ui.mod_preview_title_lbl ? CLR_TEXT : CLR_MUTED);
        return (LRESULT)g_brush_card;
    }

    SetBkMode(dc, OPAQUE);
    SetBkColor(dc, CLR_BG);
    if (ctrl == g_ui.hint_label || ctrl == g_ui.work_hint || ctrl == g_ui.cfg_hint ||
        ctrl == g_ui.cfg_path || ctrl == g_ui.cfg_sel_label || ctrl == g_ui.version_label ||
        ctrl == g_ui.cfg_min_lbl || ctrl == g_ui.cfg_max_lbl) {
        SetTextColor(dc, CLR_MUTED);
    } else if (ctrl == g_ui.stats[0]) {
        /* Big status word — color based on content */
        char buf[32];
        GetWindowTextA(ctrl, buf, sizeof(buf));
        if (strstr(buf, "ONLINE") || strstr(buf, "JOINABLE")) {
            SetTextColor(dc, CLR_OK);
        } else if (strstr(buf, "OFFLINE")) {
            SetTextColor(dc, CLR_MUTED);
        } else {
            SetTextColor(dc, CLR_ACCENT);
        }
    } else {
        SetTextColor(dc, CLR_TEXT);
    }
    return (LRESULT)g_brush_bg;
}

static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    switch (msg) {
    case WM_CREATE: {
        gui_create_controls(hwnd);
        app_set_log_callback(gui_log_callback, NULL);
        app_get_config_path(g_ui.config_path, sizeof(g_ui.config_path));
        gui_populate_mod_list();
        gui_refresh_status();
        SetTimer(hwnd, IDT_STATUS, 4000, NULL);

        char version_line[192];
        manager_version_format(version_line, sizeof(version_line));
        char ready_msg[256];
        snprintf(
            ready_msg,
            sizeof(ready_msg),
            "DayZ Server Manager %s — use the toolbar to manage the server.",
            version_line);
        gui_post_log(ready_msg, 0);

        BOOL dark = TRUE;
        DwmSetWindowAttribute(hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &dark, sizeof(dark));
        return 0;
    }

    case WM_ERASEBKGND: {
        RECT rc;
        GetClientRect(hwnd, &rc);
        FillRect((HDC)wparam, &rc, g_brush_bg);
        return 1;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        RECT r;
        GetClientRect(hwnd, &r);
        RECT header = { 0, 0, r.right, 86 };
        FillRect(dc, &header, g_brush_surface);
        RECT accent = { 0, 84, r.right, 86 };
        FillRect(dc, &accent, g_brush_orange);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_SIZE:
        if (wparam != SIZE_MINIMIZED) {
            gui_resize_window(LOWORD(lparam), HIWORD(lparam));
        }
        return 0;

    case WM_CTLCOLORSTATIC:
        return gui_on_ctlcolor_static((HDC)wparam, (HWND)lparam);

    case WM_CTLCOLOREDIT:
        return gui_on_ctlcolor_edit((HDC)wparam);

    case WM_CTLCOLORBTN:
        return gui_on_ctlcolor_btn((HDC)wparam);

    case WM_DRAWITEM: {
        const DRAWITEMSTRUCT *dis = (const DRAWITEMSTRUCT *)lparam;
        if (dis->CtlType == ODT_BUTTON) {
            gui_draw_button(dis);
            return TRUE;
        }
        break;
    }

    case WM_NOTIFY: {
        NMHDR *hdr = (NMHDR *)lparam;
        if (hdr->idFrom == IDC_MOD_LIST && hdr->code == LVN_ITEMCHANGED) {
            NMLISTVIEW *lv = (NMLISTVIEW *)lparam;
            if (!g_ui.mod_list_filling && (lv->uChanged & LVIF_STATE)) {
                int old_check = ((lv->uOldState & LVIS_STATEIMAGEMASK) >> 12) - 1;
                int new_check = ((lv->uNewState & LVIS_STATEIMAGEMASK) >> 12) - 1;
                if (old_check != new_check && new_check >= 0) {
                    gui_mod_on_check_changed(lv->iItem, new_check == 1);
                }
                /* Load preview on selection change */
                if ((lv->uNewState & LVIS_SELECTED) && !g_ui.mod_list_filling) {
                    int sel = lv->iItem;
                    if (sel >= 0 && sel < g_ui.mod_cache.count) {
                        ModEntry *me = &g_ui.mod_cache.entries[sel];
                        /* Start async load (clears current preview first) */
                        gui_mod_preview_load(me->workshop_id);
                        /* Immediately show mod identity while image loads */
                        if (g_ui.mod_preview_title_lbl) {
                            SetWindowTextA(g_ui.mod_preview_title_lbl,
                                me->folder[0] ? me->folder : me->workshop_id);
                        }
                        if (g_ui.mod_preview_desc_lbl) {
                            SetWindowTextA(g_ui.mod_preview_desc_lbl,
                                me->description[0] ? me->description : "Loading preview...");
                        }
                    }
                }
            }
            return 0;
        }
        if (hdr->idFrom == IDC_MOD_LIST && hdr->code == NM_DBLCLK) {
            gui_run_sync_selected();
            return 0;
        }
        if (hdr->idFrom == IDC_MOD_LIST && hdr->code == NM_CUSTOMDRAW) {
            NMLVCUSTOMDRAW *lv = (NMLVCUSTOMDRAW *)lparam;
            switch (lv->nmcd.dwDrawStage) {
            case CDDS_PREPAINT:
                return CDRF_NOTIFYITEMDRAW;
            case CDDS_ITEMPREPAINT: {
                bool selected = (lv->nmcd.uItemState & CDIS_SELECTED) != 0;
                lv->clrText = CLR_TEXT;
                lv->clrTextBk = selected ? CLR_ACCENT_SOFT : CLR_CARD;
                /* Prevent system highlight painting over our colors */
                lv->nmcd.uItemState &= ~(CDIS_SELECTED | CDIS_FOCUS);
                return CDRF_NEWFONT;
            }
            default:
                break;
            }
            return 0;
        }
        if (hdr->idFrom == IDC_CFG_LIST && hdr->code == LVN_ITEMCHANGED) {
            NMLISTVIEW *lv = (NMLISTVIEW *)lparam;
            if ((lv->uChanged & LVIF_STATE) && (lv->uNewState & LVIS_SELECTED)) {
                /* Read original cfg_options index from lParam */
                LVITEMA li;
                ZeroMemory(&li, sizeof(li));
                li.mask = LVIF_PARAM;
                li.iItem = lv->iItem;
                if (ListView_GetItem(g_ui.cfg_list, &li)) {
                    gui_configs_on_list_sel((int)li.lParam);
                }
            }
            return 0;
        }
        if (hdr->idFrom == IDC_CFG_LIST && hdr->code == NM_CUSTOMDRAW) {
            NMLVCUSTOMDRAW *lv = (NMLVCUSTOMDRAW *)lparam;
            switch (lv->nmcd.dwDrawStage) {
            case CDDS_PREPAINT:
                return CDRF_NOTIFYITEMDRAW;
            case CDDS_ITEMPREPAINT: {
                bool selected = (lv->nmcd.uItemState & CDIS_SELECTED) != 0;
                lv->clrText = CLR_TEXT;
                lv->clrTextBk = selected ? CLR_ACCENT_SOFT : CLR_CARD;
                /* Prevent system highlight painting over our colors */
                lv->nmcd.uItemState &= ~(CDIS_SELECTED | CDIS_FOCUS);
                return CDRF_NEWFONT;
            }
            default:
                break;
            }
            return 0;
        }
        if (hdr->idFrom == IDC_CFG_TREE && hdr->code == TVN_SELCHANGEDA) {
            NMTREEVIEWA *tv = (NMTREEVIEWA *)lparam;
            TVITEMA tvi;
            ZeroMemory(&tvi, sizeof(tvi));
            tvi.mask = TVIF_PARAM;
            tvi.hItem = tv->itemNew.hItem;
            if (TreeView_GetItem(g_ui.cfg_tree, &tvi) && tvi.lParam >= 0) {
                gui_configs_load_file((int)tvi.lParam);
            }
            return 0;
        }
        return 0;
    }

    case WM_APP_MOD_PREVIEW: {
        ModPreviewResult *r = (ModPreviewResult *)lparam;
        if (!r) return 0;

        /* Delete old preview bitmap */
        if (g_ui.mod_preview_bmp) {
            DeleteObject(g_ui.mod_preview_bmp);
            g_ui.mod_preview_bmp = NULL;
        }

        if (r->bmp) {
            g_ui.mod_preview_bmp = r->bmp;
            HBITMAP old = (HBITMAP)SendMessageA(
                g_ui.mod_preview_bmp_ctrl, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)r->bmp);
            if (old) DeleteObject(old);
            ShowWindow(g_ui.mod_preview_bmp_ctrl, SW_SHOW);
        } else {
            ShowWindow(g_ui.mod_preview_bmp_ctrl, SW_HIDE);
        }
        /* Always show title + description under (or instead of) the image */
        if (g_ui.mod_preview_title_lbl) {
            ShowWindow(g_ui.mod_preview_title_lbl, SW_SHOW);
        }
        if (g_ui.mod_preview_desc_lbl) {
            ShowWindow(g_ui.mod_preview_desc_lbl, SW_SHOW);
        }

        const char *title = r->details.title[0] ? r->details.title : r->workshop_id;
        if (g_ui.mod_preview_title_lbl) {
            SetWindowTextA(g_ui.mod_preview_title_lbl, title);
        }
        if (g_ui.mod_preview_desc_lbl) {
            /* Truncate desc for display */
            char short_desc[512];
            strncpy(short_desc, r->details.description, sizeof(short_desc) - 1);
            short_desc[sizeof(short_desc) - 1] = '\0';
            SetWindowTextA(g_ui.mod_preview_desc_lbl, short_desc);
        }

        if (g_ui.mod_preview_panel) {
            RECT pr;
            GetClientRect(g_ui.mod_preview_panel, &pr);
            int pw_in = pr.right - pr.left;
            int ph_in = pr.bottom - pr.top;
            const int img_h = 160;
            int py = 8;
            if (g_ui.mod_preview_bmp_ctrl && r->bmp) {
                SetWindowPos(g_ui.mod_preview_bmp_ctrl, NULL, 8, py, pw_in - 16, img_h, SWP_NOZORDER);
                py += img_h + 6;
            }
            if (g_ui.mod_preview_title_lbl) {
                SetWindowPos(g_ui.mod_preview_title_lbl, NULL, 8, py, pw_in - 16, 20, SWP_NOZORDER);
                py += 22;
            }
            int desc_h = ph_in - py - 8 - (BTN_H + 6) * 3 - 8;
            if (desc_h < 30) desc_h = 30;
            if (g_ui.mod_preview_desc_lbl) {
                SetWindowPos(g_ui.mod_preview_desc_lbl, NULL, 8, py, pw_in - 16, desc_h, SWP_NOZORDER);
                py += desc_h + 8;
            }
            HWND bpl = GetDlgItem(g_ui.mod_preview_panel, IDC_MOD_PREV_LINK);
            if (bpl) { SetWindowPos(bpl, NULL, 8, py, pw_in - 16, BTN_H, SWP_NOZORDER); py += BTN_H + 6; }
            HWND bpo = GetDlgItem(g_ui.mod_preview_panel, IDC_MOD_PREV_OPEN);
            if (bpo) { SetWindowPos(bpo, NULL, 8, py, pw_in - 16, BTN_H, SWP_NOZORDER); py += BTN_H + 6; }
            HWND bpr = GetDlgItem(g_ui.mod_preview_panel, IDC_MOD_PREV_REMOVE);
            if (bpr) { SetWindowPos(bpr, NULL, 8, py, pw_in - 16, BTN_H, SWP_NOZORDER); }
            InvalidateRect(g_ui.mod_preview_panel, NULL, TRUE);
        }

        free(r);
        return 0;
    }

    case WM_TIMER:
        if (wparam == IDT_STATUS) {
            gui_refresh_status();
        }
        return 0;

    case WM_APP_LOG:
        gui_append_log((const char *)lparam, (int)wparam);
        free((void *)lparam);
        return 0;

    case WM_APP_DONE: {
        int kind = (int)lparam;
        gui_enable_actions(TRUE);
        switch (kind) {
        case WM_APP_DONE_INSTALL:
            if (wparam == 0) {
                gui_append_log("Install finished successfully.", 0);
            } else {
                gui_append_log("Install failed.", 1);
            }
            break;
        case WM_APP_DONE_MOD:
            gui_populate_mod_list();
            if (wparam == 0) {
                gui_post_log("Mod link finished.", 0);
            } else {
                gui_post_log("One or more mods failed to link.", 1);
            }
            break;
        case WM_APP_DONE_ADD_BATCH: {
            int ok = (int)(wparam & 0xFFFF);
            int fail = (int)((wparam >> 16) & 0xFFFF);
            gui_populate_mod_list();
            if (fail == 0) {
                char msg[128];
                snprintf(msg, sizeof(msg), "Added %d mod(s) successfully.", ok);
                gui_post_log(msg, 0);
                if (g_ws_dlg.status) {
                    SetWindowTextA(g_ws_dlg.status, "Done — check more mods or close this window.");
                }
            } else {
                char msg[128];
                snprintf(msg, sizeof(msg), "Added %d mod(s), %d failed — subscribe in Steam first.", ok, fail);
                gui_post_log(msg, 1);
                if (g_ws_dlg.status) {
                    SetWindowTextA(g_ws_dlg.status, msg);
                }
            }
            break;
        }
        case WM_APP_DONE_ADD:
            gui_populate_mod_list();
            if (wparam == 0) {
                gui_post_log("Workshop mod added and linked.", 0);
                if (g_ws_dlg.status) {
                    SetWindowTextA(g_ws_dlg.status, "Mod added — select another or close this window.");
                }
            } else {
                gui_post_log("Could not add mod — subscribe in Steam first.", 1);
                if (g_ws_dlg.status) {
                    SetWindowTextA(g_ws_dlg.status, "Add failed — subscribe in Steam, then try again.");
                }
            }
            break;
        case WM_APP_DONE_REMOVE:
            gui_populate_mod_list();
            if (wparam == 0) {
                gui_post_log("Mod removed from server.", 0);
            } else {
                gui_post_log("Mod removal failed.", 1);
            }
            break;
        case WM_APP_DONE_REMOVE_BATCH: {
            int ok = (int)(wparam & 0xFFFF);
            int fail = (int)((wparam >> 16) & 0xFFFF);
            gui_populate_mod_list();
            if (ok > 0 && fail == 0) {
                char msg[128];
                snprintf(msg, sizeof(msg), "Removed %d mod(s) from server.", ok);
                gui_post_log(msg, 0);
            } else if (ok > 0) {
                char msg[128];
                snprintf(msg, sizeof(msg), "Removed %d mod(s), %d skipped or failed.", ok, fail);
                gui_post_log(msg, fail > 0 ? 1 : 0);
            } else {
                gui_post_log("No mods were removed.", 1);
            }
            break;
        }
        case WM_APP_DONE_START:
            g_ui.start_in_progress = false;
            SetTimer(g_ui.hwnd, IDT_STATUS, 4000, NULL);
            if (server_is_running()) {
                g_ui.expect_running = true;
                g_ui.crash_notified = false;
                g_ui.stuck_notified = false;
                g_ui.started_at = GetTickCount();
                gui_post_log(
                    "Server process started — wait until Dashboard says JOINABLE (5-10 min with many mods).",
                    0);
            } else if (wparam == 0) {
                gui_post_log("Server reported started but process is not running - see Activity Log", 1);
            } else {
                g_ui.expect_running = false;
                gui_post_log("Server start failed - see Activity Log", 1);
                MessageBoxA(
                    g_ui.hwnd,
                    "Server did not start or exited within a few seconds.\n\n"
                    "Check the Activity Log on the Dashboard — common causes:\n"
                    "  • A mod is enabled but not linked (Workshop -> Link All Missing)\n"
                    "  • A mod compile error in server\\profiles\\crash_*.log\n"
                    "  • DayZ Launcher auto-connect stealing the port\n\n"
                    "Reset World Storage only helps corrupt saves, not mod errors.",
                    "Server Start Failed",
                    MB_OK | MB_ICONERROR);
            }
            break;
        case WM_APP_DONE_STOP:
            g_ui.expect_running = false;
            if (wparam == 0) {
                gui_append_log("Server stopped.", 0);
            } else {
                gui_post_log("Server may still be running — check Task Manager", 1);
            }
            break;
        default:
            break;
        }
        gui_refresh_status();
        return 0;
    }

    case WM_COMMAND:
        if (LOWORD(wparam) >= IDC_TAB_DASH && LOWORD(wparam) <= IDC_TAB_LOG) {
            gui_select_tab(LOWORD(wparam) - IDC_TAB_DASH);
            return 0;
        }
        switch (LOWORD(wparam)) {
        case IDC_INSTALL:
            gui_run_install();
            break;
        case IDC_START:
            gui_run_start();
            break;
        case IDC_STOP:
            gui_run_stop();
            break;
        case IDC_RESET_WORLD:
            gui_run_reset_world();
            break;
        case IDC_JOIN_HELP:
            gui_show_join_help();
            break;
        case IDC_PLAY_LOCAL:
            gui_launch_play_local();
            break;
        case IDC_OPENFOLDER: {
            AppStatus st;
            if (app_get_status(&st) == 0) {
                ShellExecuteA(NULL, "open", st.root, NULL, NULL, SW_SHOW);
            }
            break;
        }
        case IDC_EDITCONFIG:
            gui_open_configs_tab();
            break;
        case IDC_COPY_LOCAL: {
            AppStatus st;
            if (app_get_status(&st) == 0) {
                gui_copy_clipboard(st.connect_local);
            }
            break;
        }
        case IDC_COPY_LAN: {
            AppStatus st;
            if (app_get_status(&st) == 0) {
                gui_copy_clipboard(st.connect_lan);
            }
            break;
        }
        case IDC_COPY_PUBLIC: {
            AppStatus st;
            if (app_get_status(&st) == 0) {
                gui_copy_clipboard(st.connect_public);
            }
            break;
        }
        case IDC_MOD_ADD:
            gui_add_mod_from_input();
            break;
        case IDC_MOD_SYNC:
            gui_run_sync_selected();
            break;
        case IDC_MOD_LINKALL:
            gui_run_link_all_missing();
            break;
        case IDC_MOD_REMOVE:
            gui_run_remove_selected();
            break;
        case IDC_MOD_OPEN:
            gui_open_selected_workshop();
            break;
        case IDC_MOD_WORKSHOP:
            gui_show_workshop_browser();
            break;
        case IDC_MOD_PREV_LINK:
            gui_run_sync_selected();
            break;
        case IDC_MOD_PREV_OPEN:
            gui_open_selected_workshop();
            break;
        case IDC_MOD_PREV_REMOVE:
            gui_run_remove_selected();
            break;
        case IDC_MOD_APPLY:
            gui_populate_mod_list();
            gui_refresh_status();
            gui_post_log("Mod list refreshed", 0);
            break;
        case IDC_MOD_PRESET_SAVE:
            gui_save_mod_preset();
            break;
        case IDC_MOD_PRESET_LOAD:
            gui_load_mod_preset();
            break;
        case IDC_LOG_CLEAR:
            gui_clear_log();
            break;
        case IDC_SET_SAVE:
            gui_settings_save();
            break;
        case IDC_SET_RELOAD:
            gui_settings_load_from_disk();
            gui_post_log("Settings reloaded from config", 0);
            break;
        case IDC_SET_LOOT_BTN:
            gui_settings_apply_loot();
            break;
        case IDC_CFG_SAVE:
            gui_configs_save();
            break;
        case IDC_CFG_RELOAD:
            gui_configs_reload();
            break;
        case IDC_CFG_DEPLOY:
            gui_configs_deploy();
            break;
        case IDC_CFG_OPEN:
            gui_configs_open_folder();
            break;
        case IDC_CFG_APPLY:
            gui_configs_apply_value();
            break;
        case IDC_CFG_FILTER:
            if (HIWORD(wparam) == EN_CHANGE) {
                gui_configs_fill_list();
            }
            break;
        case IDC_CFG_VALUE:
            if (HIWORD(wparam) == EN_CHANGE && !g_ui.cfg_slider_updating && g_ui.cfg_slider) {
                /* Update slider to match manually typed value */
                char buf[64];
                GetWindowTextA(g_ui.cfg_value_edit, buf, sizeof(buf));
                char *ep = NULL;
                double d = strtod(buf, &ep);
                if (ep && ep != buf && *ep == '\0') {
                    int scale = g_cfg_slider_scale > 0 ? g_cfg_slider_scale : 1;
                    int smin = (int)SendMessageA(g_ui.cfg_slider, TBM_GETRANGEMIN, 0, 0);
                    int smax = (int)SendMessageA(g_ui.cfg_slider, TBM_GETRANGEMAX, 0, 0);
                    int pos = (int)(d * scale);
                    if (pos < smin) pos = smin;
                    if (pos > smax) pos = smax;
                    g_ui.cfg_slider_updating = true;
                    SendMessageA(g_ui.cfg_slider, TBM_SETPOS, TRUE, (LPARAM)pos);
                    g_ui.cfg_slider_updating = false;
                }
            }
            break;
        }
        return 0;

    case WM_DESTROY:
        KillTimer(hwnd, IDT_STATUS);
        config_options_clear(&g_ui.cfg_options);
        if (g_ui.mod_preview_bmp) {
            DeleteObject(g_ui.mod_preview_bmp);
            g_ui.mod_preview_bmp = NULL;
        }
        DeleteObject(g_font);
        DeleteObject(g_font_bold);
        DeleteObject(g_font_title);
        DeleteObject(g_font_status);
        DeleteObject(g_font_mono);
        DeleteObject(g_font_btn);
        DeleteObject(g_brush_bg);
        DeleteObject(g_brush_surface);
        DeleteObject(g_brush_card);
        DeleteObject(g_brush_orange);
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wparam, lparam);
}

int APIENTRY WinMain(HINSTANCE inst, HINSTANCE prev, LPSTR cmdline, int show)
{
    (void)prev;

#ifdef _WIN32
    if (cmdline && strstr(cmdline, "--reapply-loot") != NULL) {
        AllocConsole();
        freopen("CONOUT$", "w", stdout);
        freopen("CONOUT$", "w", stderr);
        if (app_init_config(NULL) != 0) {
            return 1;
        }
        return app_reapply_loot() == 0 ? 0 : 1;
    }
    if (cmdline && strstr(cmdline, "--repair-and-start") != NULL) {
        AllocConsole();
        freopen("CONOUT$", "w", stdout);
        freopen("CONOUT$", "w", stderr);
        if (app_init_config(NULL) != 0) {
            return 1;
        }
        return app_repair_and_start() == 0 ? 0 : 1;
    }
    if (cmdline && (strstr(cmdline, "--fix-high-loot") != NULL || strstr(cmdline, "--fix-loot") != NULL)) {
        AllocConsole();
        freopen("CONOUT$", "w", stdout);
        freopen("CONOUT$", "w", stderr);
        if (app_init_config(NULL) != 0) {
            return 1;
        }
        return app_fix_high_loot_boot() == 0 ? 0 : 1;
    }
#endif

    (void)cmdline;

    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_TAB_CLASSES | ICC_LISTVIEW_CLASSES | ICC_TREEVIEW_CLASSES | ICC_STANDARD_CLASSES | ICC_BAR_CLASSES };
    InitCommonControlsEx(&icc);

    WNDCLASSA wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = wnd_proc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(CLR_BG);
    wc.lpszClassName = "DayZServerManager";
    RegisterClassA(&wc);

    char window_title[128];
    manager_version_window_title(window_title, sizeof(window_title));

    HWND hwnd = CreateWindowExA(
        0,
        "DayZServerManager",
        window_title,
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        980,
        720,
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
int main(void) { return 1; }
#endif
