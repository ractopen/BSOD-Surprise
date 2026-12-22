#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif

#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>
#include <shlobj.h>
#include <ctype.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#define BSOD_VERSION_W  L"0.0.2"
#define MAX_MONITORS    16
#define MAX_WTEXT       512
#define PRESET_COUNT    6

#define WM_TRAYICON     (WM_APP + 1)
#define HOTKEY_ID       0xB50D
#define TIMER_COUNTDOWN 101
#define TIMER_ANIM      102
#define TIMER_AUTOEXIT  103

/* Control IDs */
enum {
    /* Top Quick Bar */
    IDC_BTN_SETHOTKEY = 1001,
    IDC_EDIT_DELAY,
    IDC_MON_COMBO,
    IDC_CHK_TRAY,
    IDC_BTN_ARM,

    /* Card buttons: Show = 1100 + i, Configure = 1200 + i */
    IDC_CARD_SHOW_BASE = 1100,
    IDC_CARD_CFG_BASE  = 1200,

    /* Configure Popup Dialog controls */
    IDC_CFG_MSG = 1300,
    IDC_CFG_SUB,
    IDC_CFG_STOPCODE,
    IDC_CFG_WAITTEXT,
    IDC_CFG_STYLE,
    IDC_CFG_COLOR,
    IDC_CFG_PICKCOLOR,
    IDC_CFG_BLUE,
    IDC_CFG_BLACK,
    IDC_CFG_FACE,
    IDC_CFG_FONT,
    IDC_CFG_TWIST,
    IDC_CFG_SHOW,
    IDC_CFG_RESET,
    IDC_CFG_NOTEPAD,
    IDC_CFG_DONE,

    /* System Tray Menu */
    IDM_TRAY_OPEN = 2001,
    IDM_TRAY_SHOW,
    IDM_TRAY_ARM,
    IDM_TRAY_EXIT,
};

typedef enum {
    STYLE_REVEAL = 0,
    STYLE_MARQUEE = 1,
    STYLE_CLASSIC = 2,
} AnimStyle;

typedef enum {
    MON_ALL = 0,
    MON_MIRROR = 1,
    MON_PRIMARY = 2,
} MonitorMode;

typedef struct {
    const wchar_t *id;
    const wchar_t *title;
    const wchar_t *desc;
    AnimStyle style;
    double twist_delay;
    const wchar_t *face;
    const wchar_t *color_hex;
    const wchar_t *msg;
    const wchar_t *sub;
    const wchar_t *stopcode;
    const wchar_t *wait_text;
} BuiltinPreset;

static const BuiltinPreset g_defaults[PRESET_COUNT] = {
    {
        L"mahal", L"Blue Mode (Mahal)", L"Classic Win10/11 Blue -> smooth slide",
        STYLE_REVEAL, 3.0, L":(", L"#0078D7",
        L"Mahal mo pa ba ako?",
        L"Your PC is actually fine. System requires an honest answer\r\nbefore returning to normal operation.",
        L"MAHAL_MO_PA_BA_AKO", L"Waiting for your answer..."
    },
    {
        L"black", L"Black Mode (Win 11)", L"Modern Win11 Black -> smooth slide",
        STYLE_REVEAL, 3.0, L":(", L"#111111",
        L"Mahal mo pa ba ako?",
        L"Your PC is actually fine. System requires an honest answer\r\nbefore returning to normal operation.",
        L"MAHAL_MO_PA_BA_AKO", L"Waiting for your answer..."
    },
    {
        L"marquee", L"Sliding Ticker", L"Smooth continuous horizontal marquee",
        STYLE_MARQUEE, 3.0, L":(", L"#0078D7",
        L"Mahal mo pa ba ako?", L"",
        L"MAHAL_MO_PA_BA_AKO", L"Waiting for your answer..."
    },
    {
        L"lambing", L"Lambing Error", L"Cute crash demanding an immediate hug",
        STYLE_REVEAL, 3.0, L":(", L"#0078D7",
        L"Pahug nga ako :(",
        L"Critical shortage of lambing detected.\r\nPlease hug your boyfriend immediately to continue.",
        L"CRITICAL_LAMBING_DEFICIENCY", L"Waiting for hug..."
    },
    {
        L"miss", L"Miss Na Kita", L"System halted: missing-you overflow",
        STYLE_REVEAL, 3.0, L":(", L"#0078D7",
        L"Miss na kita.",
        L"System halted due to excessive missing-you levels.\r\nNo restart needed, just come here.",
        L"MISS_NA_KITA_OVERFLOW", L"Waiting for you..."
    },
    {
        L"classic", L"Classic BSOD", L"Pure Windows BSOD with no twist (99%)",
        STYLE_CLASSIC, 6.0, L":(", L"#0078D7",
        L"Your PC ran into a problem...", L"",
        L"CRITICAL_PROCESS_DIED", L"99% complete"
    }
};

typedef struct {
    wchar_t id[32];
    AnimStyle style;
    double twist_delay_sec;
    double marquee_speed;
    COLORREF bg_color;
    wchar_t color_hex[16];
    wchar_t face[32];
    wchar_t font_family[128];
    wchar_t msg[MAX_WTEXT];
    wchar_t sub[MAX_WTEXT];
    wchar_t stopcode[128];
    wchar_t wait_text[128];
    wchar_t bsod_msg[MAX_WTEXT];
    wchar_t initial_stopcode[128];
    wchar_t url_text[MAX_WTEXT];
    wchar_t support_text[256];
    bool customized;
} PresetConfig;

typedef struct {
    int selected_idx;
    double delay_sec;
    MonitorMode monitor_mode;
    UINT hotkey_mods;
    UINT hotkey_vk;
    bool hide_to_tray;
    bool strict_exit;
    double auto_exit_sec;
} GlobalSettings;

typedef struct {
    HDC hdc;
    HBITMAP hbm;
    HBITMAP old_bm;
    uint32_t *pixels;
    int w;
    int h;
} DibSurface;

typedef struct {
    RECT rc;
    bool is_primary;
} MonInfo;

typedef struct {
    HWND hwnd;
    RECT rc;
    int w;
    int h;
    bool is_primary;
    bool show_content;
    double scale;

    DibSurface backbuf;
    DibSurface tex_win_msg;
    DibSurface tex_twist_msg;
    DibSurface tex_win_stop;
    DibSurface tex_twist_stop;
    DibSurface tex_wait_prog;
    DibSurface tex_prog_cache;
    int cached_pct;
    int marquee_unit_w;

    int x0;
    int content_w;
    int y_sad;
    int qr_y;
    int qr_size;
    int info_x;
    int info_w;
    int sup_y;
    RECT rect_msg;
    RECT rect_prog;
    RECT rect_stop;
    bool bg_drawn;
} OverlayWin;

typedef struct {
    HINSTANCE hinst;
    GlobalSettings settings;
    PresetConfig presets[PRESET_COUNT];
    PresetConfig active_bsod;

    wchar_t config_dir[MAX_PATH];
    wchar_t presets_dir[MAX_PATH];
    wchar_t config_path[MAX_PATH];

    HWND hwnd_main;
    HWND hwnd_cfg;
    int editing_idx;
    bool cfg_syncing;
    bool capturing_hotkey;

    int dpi;
    HFONT f_title;
    HFONT f_card_title;
    HFONT f_ui;
    HFONT f_small;
    HFONT f_pv_face;
    HFONT f_pv_msg;
    HFONT f_pv_sub;
    HBRUSH white_brush;
    HBRUSH strip_brush;
    COLORREF custom_colors[16];

    RECT card_rects[PRESET_COUNT];
    RECT cfg_swatch_rc;

    bool tray_added;
    bool hotkey_active;
    bool cli_headless;

    bool armed;
    double arm_end_sec;
    bool overlay_active;
    bool overlay_strict;
    double overlay_start_sec;
    int esc_taps;
    double last_esc_sec;
    double mash_times[8];
    int mash_head;
    int mash_count;

    OverlayWin overlays[MAX_MONITORS];
    int overlay_count;
    int detected_monitors;
} AppState;

static AppState g_app;
static LARGE_INTEGER g_qpc_freq;

static double now_sec(void) {
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart / (double)g_qpc_freq.QuadPart;
}

static double clamp01(double x) {
    return x < 0.0 ? 0.0 : (x > 1.0 ? 1.0 : x);
}

static double ease_out_cubic(double t) {
    t = clamp01(t);
    double inv = 1.0 - t;
    return 1.0 - inv * inv * inv;
}

static double ease_in_out_cubic(double t) {
    t = clamp01(t);
    if (t < 0.5) return 4.0 * t * t * t;
    double f = -2.0 * t + 2.0;
    return 1.0 - (f * f * f) * 0.5;
}

static int sdp(int px) {
    return MulDiv(px, g_app.dpi > 0 ? g_app.dpi : 96, 96);
}

static bool parse_hex_color_w(const wchar_t *hex, COLORREF *out) {
    if (!hex) return false;
    if (hex[0] == L'#') hex++;
    if (wcslen(hex) != 6) return false;
    wchar_t *end = NULL;
    unsigned long v = wcstoul(hex, &end, 16);
    if (!end || *end != L'\0') return false;
    *out = RGB((v >> 16) & 0xFF, (v >> 8) & 0xFF, v & 0xFF);
    return true;
}

static void format_hex_color(COLORREF c, wchar_t *buf, size_t len) {
    swprintf(buf, len, L"#%02X%02X%02X", GetRValue(c), GetGValue(c), GetBValue(c));
}

static void unescape_newlines_w(wchar_t *dst, size_t dst_len, const wchar_t *src, bool crlf) {
    size_t j = 0;
    for (size_t i = 0; src && src[i] != L'\0' && j + 2 < dst_len; i++) {
        if (src[i] == L'\\' && src[i + 1] == L'n') {
            if (crlf) dst[j++] = L'\r';
            dst[j++] = L'\n';
            i++;
        } else if (src[i] == L'\n' && crlf && (i == 0 || src[i - 1] != L'\r')) {
            dst[j++] = L'\r';
            dst[j++] = L'\n';
        } else {
            dst[j++] = src[i];
        }
    }
    dst[j] = L'\0';
}

static void format_hotkey_label(UINT mods, UINT vk, wchar_t *buf, size_t len) {
    if (vk == 0) {
        wcsncpy(buf, L"None", len - 1);
        buf[len - 1] = L'\0';
        return;
    }
    buf[0] = L'\0';
    if (mods & MOD_CONTROL) wcsncat(buf, L"Ctrl + ", len - wcslen(buf) - 1);
    if (mods & MOD_ALT)     wcsncat(buf, L"Alt + ", len - wcslen(buf) - 1);
    if (mods & MOD_SHIFT)   wcsncat(buf, L"Shift + ", len - wcslen(buf) - 1);
    if (mods & MOD_WIN)     wcsncat(buf, L"Win + ", len - wcslen(buf) - 1);

    wchar_t keyname[32] = {0};
    if (vk >= 'A' && vk <= 'Z') {
        swprintf(keyname, 32, L"%c", (wchar_t)vk);
    } else if (vk >= '0' && vk <= '9') {
        swprintf(keyname, 32, L"%c", (wchar_t)vk);
    } else if (vk >= VK_F1 && vk <= VK_F12) {
        swprintf(keyname, 32, L"F%u", (unsigned)(vk - VK_F1 + 1));
    } else {
        UINT sc = MapVirtualKeyW(vk, MAPVK_VK_TO_VSC);
        if (GetKeyNameTextW((LONG)(sc << 16), keyname, 31) == 0) {
            swprintf(keyname, 32, L"0x%02X", (unsigned)vk);
        }
    }
    wcsncat(buf, keyname, len - wcslen(buf) - 1);
}

/* ---------- Storage & Auto-Save (%APPDATA%\BSOD-Surprise) ---------- */

static void init_storage_paths(void) {
    wchar_t appdata[MAX_PATH] = {0};
    if (SUCCEEDED(SHGetFolderPathW(NULL, CSIDL_APPDATA, NULL, 0, appdata)) && appdata[0]) {
        swprintf(g_app.config_dir, MAX_PATH, L"%s\\BSOD-Surprise", appdata);
    } else {
        swprintf(g_app.config_dir, MAX_PATH, L".\\BSOD-Surprise");
    }
    swprintf(g_app.presets_dir, MAX_PATH, L"%s\\presets", g_app.config_dir);
    swprintf(g_app.config_path, MAX_PATH, L"%s\\config.conf", g_app.config_dir);
}

static void reset_preset_to_default(int idx) {
    if (idx < 0 || idx >= PRESET_COUNT) return;
    PresetConfig *p = &g_app.presets[idx];
    const BuiltinPreset *d = &g_defaults[idx];
    memset(p, 0, sizeof(*p));
    wcsncpy(p->id, d->id, 31);
    p->style = d->style;
    p->twist_delay_sec = d->twist_delay;
    p->marquee_speed = 155.0;
    wcsncpy(p->color_hex, d->color_hex, 15);
    parse_hex_color_w(d->color_hex, &p->bg_color);
    wcsncpy(p->face, d->face, 31);
    wcsncpy(p->font_family, L"Segoe UI", 127);
    wcsncpy(p->msg, d->msg, MAX_WTEXT - 1);
    wcsncpy(p->sub, d->sub, MAX_WTEXT - 1);
    wcsncpy(p->stopcode, d->stopcode, 127);
    wcsncpy(p->wait_text, d->wait_text, 127);
    wcsncpy(p->bsod_msg,
            L"Your PC ran into a problem and needs to restart. We're\n"
            L"just collecting some error info, and then we'll restart for\n"
            L"you.", MAX_WTEXT - 1);
    wcsncpy(p->initial_stopcode, L"CRITICAL_PROCESS_DIED", 127);
    wcsncpy(p->url_text,
            L"For more information about this issue and possible fixes, visit https://www.windows.com/stopcode",
            MAX_WTEXT - 1);
    wcsncpy(p->support_text, L"If you call a support person, give them this info:", 255);
    p->customized = false;
}

static void trim_utf8(char *s, char **out) {
    while (*s && isspace((unsigned char)*s)) s++;
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) s[--len] = '\0';
    *out = s;
}

static void utf8_to_wide(const char *src, wchar_t *dst, int dst_chars) {
    if (!src || !src[0]) { dst[0] = L'\0'; return; }
    MultiByteToWideChar(CP_UTF8, 0, src, -1, dst, dst_chars);
}

static void write_utf8_kv(FILE *f, const char *key, const wchar_t *val) {
    char buf[1536] = {0};
    WideCharToMultiByte(CP_UTF8, 0, val, -1, buf, sizeof(buf) - 1, NULL, NULL);
    fprintf(f, "%s = ", key);
    for (const char *p = buf; *p; p++) {
        if (*p == '\r') continue;
        if (*p == '\n') fputs("\\n", f);
        else fputc(*p, f);
    }
    fputc('\n', f);
}

static void get_preset_file_path(int idx, wchar_t *out, size_t len) {
    swprintf(out, len, L"%s\\%s.conf", g_app.presets_dir, g_defaults[idx].id);
}

static void save_preset_file(int idx) {
    if (idx < 0 || idx >= PRESET_COUNT) return;
    CreateDirectoryW(g_app.config_dir, NULL);
    CreateDirectoryW(g_app.presets_dir, NULL);
    wchar_t path[MAX_PATH];
    get_preset_file_path(idx, path, MAX_PATH);
    FILE *f = _wfopen(path, L"wb");
    if (!f) return;
    const PresetConfig *p = &g_app.presets[idx];
    fprintf(f, "# BSOD-Surprise custom preset (%ls)\n", p->id);
    fprintf(f, "style = %s\n", p->style == STYLE_MARQUEE ? "marquee" : (p->style == STYLE_CLASSIC ? "classic" : "reveal"));
    fprintf(f, "twist_delay = %.1f\n", p->twist_delay_sec);
    fprintf(f, "marquee_speed = %.0f\n", p->marquee_speed);
    write_utf8_kv(f, "color", p->color_hex);
    write_utf8_kv(f, "face", p->face);
    write_utf8_kv(f, "font", p->font_family);
    write_utf8_kv(f, "msg", p->msg);
    write_utf8_kv(f, "sub", p->sub);
    write_utf8_kv(f, "stopcode", p->stopcode);
    write_utf8_kv(f, "wait_text", p->wait_text);
    write_utf8_kv(f, "bsod_msg", p->bsod_msg);
    write_utf8_kv(f, "initial_stopcode", p->initial_stopcode);
    write_utf8_kv(f, "url_text", p->url_text);
    write_utf8_kv(f, "support_text", p->support_text);
    fclose(f);
}

static void load_preset_file(int idx) {
    wchar_t path[MAX_PATH];
    get_preset_file_path(idx, path, MAX_PATH);
    FILE *f = _wfopen(path, L"rb");
    if (!f) return;

    PresetConfig *p = &g_app.presets[idx];
    char line[2048];
    while (fgets(line, sizeof(line), f)) {
        char *s = NULL;
        trim_utf8(line, &s);
        if (!s[0] || s[0] == '#' || s[0] == ';') continue;
        char *eq = strchr(s, '=');
        if (!eq) continue;
        *eq = '\0';
        char *k = NULL, *v = NULL;
        trim_utf8(s, &k);
        trim_utf8(eq + 1, &v);
        wchar_t wv[MAX_WTEXT] = {0};
        utf8_to_wide(v, wv, MAX_WTEXT);

        if (strcmp(k, "style") == 0) {
            if (strcmp(v, "marquee") == 0) p->style = STYLE_MARQUEE;
            else if (strcmp(v, "classic") == 0) p->style = STYLE_CLASSIC;
            else p->style = STYLE_REVEAL;
        } else if (strcmp(k, "twist_delay") == 0) {
            p->twist_delay_sec = atof(v);
            if (p->twist_delay_sec < 0.0) p->twist_delay_sec = 0.0;
        } else if (strcmp(k, "marquee_speed") == 0) {
            double sp = atof(v);
            if (sp >= 10.0 && sp <= 2000.0) p->marquee_speed = sp;
        } else if (strcmp(k, "color") == 0) {
            COLORREF c;
            if (parse_hex_color_w(wv, &c)) { p->bg_color = c; wcsncpy(p->color_hex, wv, 15); }
        } else if (strcmp(k, "face") == 0) {
            wcsncpy(p->face, wv, 31);
        } else if (strcmp(k, "font") == 0 && wv[0]) {
            wcsncpy(p->font_family, wv, 127);
        } else if (strcmp(k, "msg") == 0) {
            unescape_newlines_w(p->msg, MAX_WTEXT, wv, false);
        } else if (strcmp(k, "sub") == 0) {
            unescape_newlines_w(p->sub, MAX_WTEXT, wv, true);
        } else if (strcmp(k, "stopcode") == 0) {
            wcsncpy(p->stopcode, wv, 127);
        } else if (strcmp(k, "wait_text") == 0) {
            wcsncpy(p->wait_text, wv, 127);
        } else if (strcmp(k, "bsod_msg") == 0) {
            unescape_newlines_w(p->bsod_msg, MAX_WTEXT, wv, false);
        } else if (strcmp(k, "initial_stopcode") == 0) {
            wcsncpy(p->initial_stopcode, wv, 127);
        } else if (strcmp(k, "url_text") == 0) {
            wcsncpy(p->url_text, wv, MAX_WTEXT - 1);
        } else if (strcmp(k, "support_text") == 0) {
            wcsncpy(p->support_text, wv, 255);
        }
    }
    fclose(f);
    p->customized = true;
}

static void save_global_config(void) {
    CreateDirectoryW(g_app.config_dir, NULL);
    CreateDirectoryW(g_app.presets_dir, NULL);
    FILE *f = _wfopen(g_app.config_path, L"wb");
    if (!f) return;
    const GlobalSettings *g = &g_app.settings;
    fprintf(f, "# BSOD-Surprise Windows settings (auto-saved)\n");
    write_utf8_kv(f, "preset", g_defaults[g->selected_idx].id);
    fprintf(f, "delay = %.0f\n", g->delay_sec);
    fprintf(f, "monitors = %s\n", g->monitor_mode == MON_MIRROR ? "mirror" : (g->monitor_mode == MON_PRIMARY ? "primary" : "all"));
    fprintf(f, "hotkey_mods = %u\n", (unsigned)g->hotkey_mods);
    fprintf(f, "hotkey_vk = %u\n", (unsigned)g->hotkey_vk);
    fprintf(f, "hide_to_tray = %s\n", g->hide_to_tray ? "true" : "false");
    fprintf(f, "strict = %s\n", g->strict_exit ? "true" : "false");
    fclose(f);
}

static void load_all_storage(void) {
    g_app.settings.selected_idx = 0;
    g_app.settings.delay_sec = 60.0;
    g_app.settings.monitor_mode = MON_ALL;
    g_app.settings.hotkey_mods = MOD_CONTROL | MOD_ALT;
    g_app.settings.hotkey_vk = 'B';
    g_app.settings.hide_to_tray = true;
    g_app.settings.strict_exit = true;
    g_app.settings.auto_exit_sec = 0.0;

    for (int i = 0; i < PRESET_COUNT; i++) {
        reset_preset_to_default(i);
        load_preset_file(i);
    }

    FILE *f = _wfopen(g_app.config_path, L"rb");
    if (!f) return;
    char line[1024];
    while (fgets(line, sizeof(line), f)) {
        char *s = NULL;
        trim_utf8(line, &s);
        if (!s[0] || s[0] == '#' || s[0] == ';') continue;
        char *eq = strchr(s, '=');
        if (!eq) continue;
        *eq = '\0';
        char *k = NULL, *v = NULL;
        trim_utf8(s, &k);
        trim_utf8(eq + 1, &v);
        if (strcmp(k, "preset") == 0) {
            wchar_t wv[64] = {0};
            utf8_to_wide(v, wv, 64);
            for (int i = 0; i < PRESET_COUNT; i++) {
                if (_wcsicmp(wv, g_defaults[i].id) == 0) g_app.settings.selected_idx = i;
            }
        } else if (strcmp(k, "delay") == 0) {
            g_app.settings.delay_sec = atof(v);
            if (g_app.settings.delay_sec < 0.0) g_app.settings.delay_sec = 0.0;
        } else if (strcmp(k, "monitors") == 0) {
            if (strcmp(v, "mirror") == 0) g_app.settings.monitor_mode = MON_MIRROR;
            else if (strcmp(v, "primary") == 0) g_app.settings.monitor_mode = MON_PRIMARY;
            else g_app.settings.monitor_mode = MON_ALL;
        } else if (strcmp(k, "hotkey_mods") == 0) {
            g_app.settings.hotkey_mods = (UINT)strtoul(v, NULL, 10);
        } else if (strcmp(k, "hotkey_vk") == 0) {
            g_app.settings.hotkey_vk = (UINT)strtoul(v, NULL, 10);
        } else if (strcmp(k, "hide_to_tray") == 0) {
            g_app.settings.hide_to_tray = (strcmp(v, "true") == 0 || strcmp(v, "1") == 0);
        } else if (strcmp(k, "strict") == 0) {
            g_app.settings.strict_exit = (strcmp(v, "true") == 0 || strcmp(v, "1") == 0);
        }
    }
    fclose(f);
}

/* ---------- 32-bit DIB & Antialiased Premultiplied Text Surfaces ---------- */

static void destroy_dib(DibSurface *d) {
    if (d->hdc) {
        if (d->old_bm) SelectObject(d->hdc, d->old_bm);
        DeleteDC(d->hdc);
        d->hdc = NULL;
    }
    if (d->hbm) {
        DeleteObject(d->hbm);
        d->hbm = NULL;
    }
    d->old_bm = NULL;
    d->pixels = NULL;
    d->w = 0;
    d->h = 0;
}

static bool create_dib(DibSurface *d, int w, int h) {
    destroy_dib(d);
    if (w < 1) w = 1;
    if (h < 1) h = 1;
    BITMAPINFO bi;
    memset(&bi, 0, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;

    HDC screen = GetDC(NULL);
    d->hdc = CreateCompatibleDC(screen);
    void *bits = NULL;
    d->hbm = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    ReleaseDC(NULL, screen);
    if (!d->hdc || !d->hbm || !bits) {
        destroy_dib(d);
        return false;
    }
    d->old_bm = (HBITMAP)SelectObject(d->hdc, d->hbm);
    d->pixels = (uint32_t *)bits;
    d->w = w;
    d->h = h;
    memset(d->pixels, 0, (size_t)w * (size_t)h * 4);
    return true;
}

static HFONT make_bsod_font(const wchar_t *family, int height_px, int weight) {
    if (height_px < 10) height_px = 10;
    return CreateFontW(
        -height_px, 0, 0, 0, weight, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_SWISS,
        family && family[0] ? family : L"Segoe UI");
}

static void convert_dib_to_premul_white_alpha(DibSurface *d) {
    size_t count = (size_t)d->w * (size_t)d->h;
    for (size_t i = 0; i < count; i++) {
        uint32_t p = d->pixels[i];
        unsigned a = (((p >> 16) & 0xFFU) + ((p >> 8) & 0xFFU) + (p & 0xFFU)) / 3U;
        d->pixels[i] = (a << 24) | (a << 16) | (a << 8) | a;
    }
}

static int measure_text_height(HDC hdc, HFONT hf, const wchar_t *text, int max_w) {
    HFONT old = (HFONT)SelectObject(hdc, hf);
    RECT r = {0, 0, max_w > 0 ? max_w : 4096, 0};
    DrawTextW(hdc, text && text[0] ? text : L" ", -1, &r,
              DT_CALCRECT | DT_LEFT | DT_TOP | (max_w > 0 ? DT_WORDBREAK : DT_SINGLELINE) | DT_NOPREFIX);
    SelectObject(hdc, old);
    return r.bottom - r.top;
}

static int measure_text_width(HDC hdc, HFONT hf, const wchar_t *text) {
    HFONT old = (HFONT)SelectObject(hdc, hf);
    RECT r = {0, 0, 8192, 0};
    DrawTextW(hdc, text && text[0] ? text : L" ", -1, &r, DT_CALCRECT | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(hdc, old);
    return r.right - r.left;
}

static void prerender_text_dib(DibSurface *d, int w, int h, HFONT hf, const wchar_t *text, bool wrap) {
    if (!create_dib(d, w, h)) return;
    SetBkMode(d->hdc, TRANSPARENT);
    SetTextColor(d->hdc, RGB(255, 255, 255));
    HFONT old = (HFONT)SelectObject(d->hdc, hf);
    RECT r = {0, 0, w, h};
    DrawTextW(d->hdc, text ? text : L"", -1, &r,
              DT_LEFT | DT_TOP | (wrap ? DT_WORDBREAK : DT_SINGLELINE) | DT_NOPREFIX);
    SelectObject(d->hdc, old);
    GdiFlush();
    convert_dib_to_premul_white_alpha(d);
}

static void prerender_twist_dib(DibSurface *d, int w, int h, double s, const PresetConfig *cfg) {
    if (!create_dib(d, w, h)) return;
    SetBkMode(d->hdc, TRANSPARENT);
    SetTextColor(d->hdc, RGB(255, 255, 255));

    HFONT f_head = make_bsod_font(cfg->font_family, (int)lround(54.0 * s), FW_NORMAL);
    HFONT old = (HFONT)SelectObject(d->hdc, f_head);
    RECT r_head = {0, 0, w, h};
    int head_h = DrawTextW(d->hdc, cfg->msg, -1, &r_head, DT_LEFT | DT_TOP | DT_WORDBREAK | DT_NOPREFIX);
    SelectObject(d->hdc, old);
    DeleteObject(f_head);

    if (cfg->sub[0] != L'\0') {
        HFONT f_sub = make_bsod_font(cfg->font_family, (int)lround(28.0 * s), FW_LIGHT);
        old = (HFONT)SelectObject(d->hdc, f_sub);
        RECT r_sub = {0, head_h + (int)lround(14.0 * s), w, h};
        DrawTextW(d->hdc, cfg->sub, -1, &r_sub, DT_LEFT | DT_TOP | DT_WORDBREAK | DT_NOPREFIX);
        SelectObject(d->hdc, old);
        DeleteObject(f_sub);
    }

    GdiFlush();
    convert_dib_to_premul_white_alpha(d);
}

static void draw_bsod_qr_gdi(HDC hdc, int x, int y, int size, COLORREF bg_col) {
    const int N = 25;
    uint8_t m[25][25];
    memset(m, 0, sizeof(m));
    int fx[3] = {0, N - 7, 0}, fy[3] = {0, 0, N - 7};
    for (int f = 0; f < 3; f++)
        for (int r = 0; r < 7; r++)
            for (int c = 0; c < 7; c++)
                m[fy[f] + r][fx[f] + c] = (r == 0 || r == 6 || c == 0 || c == 6 || (r >= 2 && r <= 4 && c >= 2 && c <= 4)) ? 1 : 0;
    for (int r = -2; r <= 2; r++)
        for (int c = -2; c <= 2; c++)
            m[18 + r][18 + c] = (abs(r) == 2 || abs(c) == 2 || (r == 0 && c == 0)) ? 1 : 0;
    for (int i = 8; i < N - 8; i++) { m[6][i] = (i % 2 == 0) ? 1 : 0; m[i][6] = (i % 2 == 0) ? 1 : 0; }
    m[N - 8][8] = 1;
    uint32_t seed = 0x57494E31U;
    for (int r = 0; r < N; r++)
        for (int c = 0; c < N; c++) {
            if ((r < 8 && c < 8) || (r < 8 && c >= N - 8) || (r >= N - 8 && c < 8) ||
                r == 6 || c == 6 || (r >= 16 && r <= 20 && c >= 16 && c <= 20)) continue;
            seed = seed * 1664525U + 1013904223U;
            m[r][c] = ((seed >> 24) & 1U) ? 1 : 0;
        }

    HBRUSH white = CreateSolidBrush(RGB(255, 255, 255));
    HBRUSH blue = CreateSolidBrush(bg_col);
    RECT qr_rc = {x, y, x + size, y + size};
    FillRect(hdc, &qr_rc, white);
    double pad = floor(size * 0.08);
    double cell = (size - 2.0 * pad) / (double)N;
    for (int r = 0; r < N; r++)
        for (int c = 0; c < N; c++)
            if (m[r][c]) {
                RECT cr = { (int)floor(x + pad + c * cell), (int)floor(y + pad + r * cell),
                            (int)ceil(x + pad + (c + 1) * cell), (int)ceil(y + pad + (r + 1) * cell) };
                FillRect(hdc, &cr, blue);
            }
    DeleteObject(white);
    DeleteObject(blue);
}

/* ---------- Fullscreen Multi-Monitor Overlay ---------- */

static void free_overlay_resources(OverlayWin *ow) {
    destroy_dib(&ow->backbuf);
    destroy_dib(&ow->tex_win_msg);
    destroy_dib(&ow->tex_twist_msg);
    destroy_dib(&ow->tex_win_stop);
    destroy_dib(&ow->tex_twist_stop);
    destroy_dib(&ow->tex_wait_prog);
    destroy_dib(&ow->tex_prog_cache);
    ow->cached_pct = -1;
    ow->bg_drawn = false;
}

static void prepare_overlay_assets(OverlayWin *ow) {
    free_overlay_resources(ow);
    if (!create_dib(&ow->backbuf, ow->w, ow->h)) return;

    const PresetConfig *cfg = &g_app.active_bsod;
    double sh = (double)ow->h / 1080.0;
    double sw = (double)ow->w / 1920.0;
    double s = sh < sw ? sh : sw;
    if (s < 0.45) s = 0.45;
    ow->scale = s;

    HBRUSH bg_br = CreateSolidBrush(cfg->bg_color);
    RECT full = {0, 0, ow->w, ow->h};
    FillRect(ow->backbuf.hdc, &full, bg_br);
    DeleteObject(bg_br);

    if (!ow->show_content) { ow->bg_drawn = true; return; }

    int x0 = (int)lround((double)ow->w * 0.115);
    if (x0 < (int)lround(44.0 * s)) x0 = (int)lround(44.0 * s);
    int content_w = (int)lround(1060.0 * s);
    if (x0 + content_w > ow->w - (int)lround(44.0 * s)) content_w = ow->w - x0 - (int)lround(44.0 * s);
    if (content_w < 260) content_w = 260;
    ow->x0 = x0;
    ow->content_w = content_w;

    HFONT f_sad  = make_bsod_font(cfg->font_family, (int)lround(150.0 * s), FW_LIGHT);
    HFONT f_msg  = make_bsod_font(cfg->font_family, (int)lround(32.0 * s), FW_LIGHT);
    HFONT f_head = make_bsod_font(cfg->font_family, (int)lround(54.0 * s), FW_NORMAL);
    HFONT f_sub  = make_bsod_font(cfg->font_family, (int)lround(28.0 * s), FW_LIGHT);
    HFONT f_url  = make_bsod_font(cfg->font_family, (int)lround(20.0 * s), FW_LIGHT);
    HFONT f_sup  = make_bsod_font(cfg->font_family, (int)lround(17.5 * s), FW_LIGHT);

    int sad_h = measure_text_height(ow->backbuf.hdc, f_sad, cfg->face, 0);
    int win_msg_h = measure_text_height(ow->backbuf.hdc, f_msg, cfg->bsod_msg, content_w);

    int twist_msg_h = 0;
    if (cfg->style == STYLE_MARQUEE) {
        twist_msg_h = measure_text_height(ow->backbuf.hdc, f_head, cfg->msg, 0) + (int)lround(28.0 * s);
    } else if (cfg->style == STYLE_REVEAL) {
        twist_msg_h = measure_text_height(ow->backbuf.hdc, f_head, cfg->msg, content_w);
        if (cfg->sub[0]) twist_msg_h += (int)lround(14.0 * s) + measure_text_height(ow->backbuf.hdc, f_sub, cfg->sub, content_w);
    }
    int msg_h = (win_msg_h > twist_msg_h ? win_msg_h : twist_msg_h) + (int)lround(18.0 * s);

    int prog_h1 = measure_text_height(ow->backbuf.hdc, f_msg, L"100% complete", content_w);
    int prog_h2 = measure_text_height(ow->backbuf.hdc, f_msg, cfg->wait_text, content_w);
    int prog_h = (prog_h1 > prog_h2 ? prog_h1 : prog_h2) + (int)lround(12.0 * s);

    int qr_size = (int)lround(118.0 * s);
    int info_x = x0 + qr_size + (int)lround(24.0 * s);
    int info_w = content_w - (info_x - x0);
    if (info_w < 200) info_w = 200;

    int url_h = measure_text_height(ow->backbuf.hdc, f_url, cfg->url_text, info_w);
    int sup_h = measure_text_height(ow->backbuf.hdc, f_sup, cfg->support_text, info_w);

    wchar_t win_stop[256], twist_stop[256];
    swprintf(win_stop, 256, L"Stop code: %s", cfg->initial_stopcode);
    swprintf(twist_stop, 256, L"Stop code: %s", cfg->stopcode);
    int stop_h1 = measure_text_height(ow->backbuf.hdc, f_sup, win_stop, info_w);
    int stop_h2 = measure_text_height(ow->backbuf.hdc, f_sup, twist_stop, info_w);
    int stop_h = (stop_h1 > stop_h2 ? stop_h1 : stop_h2) + (int)lround(10.0 * s);

    int gap_sad_msg  = (int)lround(24.0 * s);
    int gap_msg_prog = (int)lround(26.0 * s);
    int gap_prog_qr  = (int)lround(44.0 * s);
    int gap_url_sup  = (int)lround(18.0 * s);
    int gap_sup_stop = (int)lround(8.0 * s);

    int info_block_h = url_h + gap_url_sup + sup_h + gap_sup_stop + stop_h;
    int bottom_h = info_block_h > qr_size ? info_block_h : qr_size;
    int total_h = sad_h + gap_sad_msg + msg_h + gap_msg_prog + prog_h + gap_prog_qr + bottom_h;

    int y_sad = (int)lround(145.0 * s);
    if (y_sad + total_h > ow->h - (int)lround(40.0 * s)) {
        y_sad = (ow->h - total_h) / 2;
        if (y_sad < (int)lround(20.0 * s)) y_sad = (int)lround(20.0 * s);
    }

    ow->y_sad = y_sad;
    ow->rect_msg = (RECT){ x0, y_sad + sad_h + gap_sad_msg, x0 + content_w, y_sad + sad_h + gap_sad_msg + msg_h };
    ow->rect_prog = (RECT){ x0, ow->rect_msg.bottom + gap_msg_prog, x0 + content_w, ow->rect_msg.bottom + gap_msg_prog + prog_h };
    ow->qr_y = ow->rect_prog.bottom + gap_prog_qr;
    ow->qr_size = qr_size;
    ow->info_x = info_x;
    ow->info_w = info_w;
    ow->sup_y = ow->qr_y + url_h + gap_url_sup;
    ow->rect_stop = (RECT){ info_x, ow->sup_y + sup_h + gap_sup_stop, info_x + info_w, ow->sup_y + sup_h + gap_sup_stop + stop_h };

    SetBkMode(ow->backbuf.hdc, TRANSPARENT);
    SetTextColor(ow->backbuf.hdc, RGB(255, 255, 255));
    HFONT old = (HFONT)SelectObject(ow->backbuf.hdc, f_sad);
    RECT r_sad = { x0, y_sad, x0 + content_w, y_sad + sad_h + 20 };
    DrawTextW(ow->backbuf.hdc, cfg->face, -1, &r_sad, DT_LEFT | DT_TOP | DT_SINGLELINE | DT_NOPREFIX);

    draw_bsod_qr_gdi(ow->backbuf.hdc, x0, ow->qr_y, qr_size, cfg->bg_color);

    SelectObject(ow->backbuf.hdc, f_url);
    RECT r_url = { info_x, ow->qr_y - 2, info_x + info_w, ow->qr_y + url_h + 8 };
    DrawTextW(ow->backbuf.hdc, cfg->url_text, -1, &r_url, DT_LEFT | DT_TOP | DT_WORDBREAK | DT_NOPREFIX);

    SelectObject(ow->backbuf.hdc, f_sup);
    RECT r_sup = { info_x, ow->sup_y, info_x + info_w, ow->sup_y + sup_h + 8 };
    DrawTextW(ow->backbuf.hdc, cfg->support_text, -1, &r_sup, DT_LEFT | DT_TOP | DT_WORDBREAK | DT_NOPREFIX);
    SelectObject(ow->backbuf.hdc, old);

    prerender_text_dib(&ow->tex_win_msg, content_w, msg_h, f_msg, cfg->bsod_msg, true);
    if (cfg->style == STYLE_MARQUEE) {
        wchar_t mtext[600];
        swprintf(mtext, 600, L"%s     /     ", cfg->msg);
        int uw = measure_text_width(ow->backbuf.hdc, f_head, mtext);
        if (uw < 64) uw = 64;
        ow->marquee_unit_w = uw;
        prerender_text_dib(&ow->tex_twist_msg, uw, msg_h, f_head, mtext, false);
    } else if (cfg->style == STYLE_REVEAL) {
        prerender_twist_dib(&ow->tex_twist_msg, content_w, msg_h, s, cfg);
    }

    prerender_text_dib(&ow->tex_win_stop, info_w, stop_h, f_sup, win_stop, true);
    prerender_text_dib(&ow->tex_twist_stop, info_w, stop_h, f_sup, twist_stop, true);
    prerender_text_dib(&ow->tex_wait_prog, content_w, prog_h, f_msg, cfg->wait_text, false);

    DeleteObject(f_sad); DeleteObject(f_msg); DeleteObject(f_head);
    DeleteObject(f_sub); DeleteObject(f_url); DeleteObject(f_sup);
    ow->cached_pct = -1;
    ow->bg_drawn = true;
}

static void update_pct_dib(OverlayWin *ow, int pct) {
    if (ow->cached_pct == pct && ow->tex_prog_cache.hdc) return;
    wchar_t buf[64];
    swprintf(buf, 64, L"%d%% complete", pct);
    HFONT f_msg = make_bsod_font(g_app.active_bsod.font_family, (int)lround(32.0 * ow->scale), FW_LIGHT);
    prerender_text_dib(&ow->tex_prog_cache,
                       ow->rect_prog.right - ow->rect_prog.left,
                       ow->rect_prog.bottom - ow->rect_prog.top,
                       f_msg, buf, false);
    DeleteObject(f_msg);
    ow->cached_pct = pct;
}

static int compute_bsod_pct(double elapsed, double td) {
    if (td <= 0.1) return 99;
    static const int stops[] = {0, 0, 12, 24, 38, 53, 67, 82, 94, 99};
    int count = (int)(sizeof(stops) / sizeof(stops[0]));
    int idx = (int)(clamp01(elapsed / (td * 0.92)) * (double)(count - 1));
    return stops[idx >= count ? count - 1 : idx];
}

static void alpha_blit_clipped(
    HDC dst, RECT clip,
    const DibSurface *old_tex, int old_dx, int old_dy, double old_alpha,
    const DibSurface *new_tex, int new_dx, int new_dy, double new_alpha)
{
    int saved = SaveDC(dst);
    IntersectClipRect(dst, clip.left, clip.top, clip.right, clip.bottom);
    HBRUSH br = CreateSolidBrush(g_app.active_bsod.bg_color);
    FillRect(dst, &clip, br);
    DeleteObject(br);
    if (old_tex && old_tex->hdc && old_alpha > 0.004) {
        BLENDFUNCTION bf = { AC_SRC_OVER, 0, (BYTE)lround(clamp01(old_alpha) * 255.0), AC_SRC_ALPHA };
        AlphaBlend(dst, clip.left + old_dx, clip.top + old_dy, old_tex->w, old_tex->h,
                   old_tex->hdc, 0, 0, old_tex->w, old_tex->h, bf);
    }
    if (new_tex && new_tex->hdc && new_alpha > 0.004) {
        BLENDFUNCTION bf = { AC_SRC_OVER, 0, (BYTE)lround(clamp01(new_alpha) * 255.0), AC_SRC_ALPHA };
        AlphaBlend(dst, clip.left + new_dx, clip.top + new_dy, new_tex->w, new_tex->h,
                   new_tex->hdc, 0, 0, new_tex->w, new_tex->h, bf);
    }
    RestoreDC(dst, saved);
}

static bool render_overlay_frame(OverlayWin *ow) {
    if (!ow->bg_drawn) prepare_overlay_assets(ow);
    if (!ow->backbuf.hdc || !ow->show_content) return false;

    const PresetConfig *cfg = &g_app.active_bsod;
    double elapsed = now_sec() - g_app.overlay_start_sec;
    double td = cfg->twist_delay_sec;
    update_pct_dib(ow, compute_bsod_pct(elapsed, td));

    bool need_more = false;
    const double slide_dur = 0.95;

    if (cfg->style == STYLE_CLASSIC || elapsed < td) {
        alpha_blit_clipped(ow->backbuf.hdc, ow->rect_msg, &ow->tex_win_msg, 0, 0, 1.0, NULL, 0, 0, 0.0);
        alpha_blit_clipped(ow->backbuf.hdc, ow->rect_prog, &ow->tex_prog_cache, 0, 0, 1.0, NULL, 0, 0, 0.0);
        alpha_blit_clipped(ow->backbuf.hdc, ow->rect_stop, &ow->tex_win_stop, 0, 0, 1.0, NULL, 0, 0, 0.0);
        if (elapsed < td) need_more = true;
    } else {
        double t_msg = clamp01((elapsed - td) / slide_dur);
        double e_msg = ease_in_out_cubic(t_msg);
        double e_prog = ease_out_cubic(clamp01((elapsed - (td + 0.18)) / 0.72));
        double e_stop = ease_out_cubic(clamp01((elapsed - (td + 0.28)) / 0.72));
        int msg_w = ow->rect_msg.right - ow->rect_msg.left;

        if (cfg->style == STYLE_MARQUEE && ow->marquee_unit_w > 0) {
            int saved = SaveDC(ow->backbuf.hdc);
            IntersectClipRect(ow->backbuf.hdc, ow->rect_msg.left, ow->rect_msg.top, ow->rect_msg.right, ow->rect_msg.bottom);
            HBRUSH br = CreateSolidBrush(cfg->bg_color);
            FillRect(ow->backbuf.hdc, &ow->rect_msg, br);
            DeleteObject(br);

            double win_alpha = 1.0 - clamp01(t_msg * 1.35);
            if (win_alpha > 0.004) {
                BLENDFUNCTION bf = { AC_SRC_OVER, 0, (BYTE)lround(win_alpha * 255.0), AC_SRC_ALPHA };
                AlphaBlend(ow->backbuf.hdc, ow->rect_msg.left + (int)lround(-e_msg * msg_w * 0.45), ow->rect_msg.top,
                           ow->tex_win_msg.w, ow->tex_win_msg.h, ow->tex_win_msg.hdc, 0, 0, ow->tex_win_msg.w, ow->tex_win_msg.h, bf);
            }

            double marq_alpha = ease_out_cubic(clamp01(t_msg * 1.15));
            double scroll = fmod((elapsed - td) * cfg->marquee_speed * ow->scale, (double)ow->marquee_unit_w);
            BLENDFUNCTION bf_m = { AC_SRC_OVER, 0, (BYTE)lround(marq_alpha * 255.0), AC_SRC_ALPHA };
            int y_off = (int)lround(((ow->rect_msg.bottom - ow->rect_msg.top) - (int)(56.0 * ow->scale)) * 0.35);
            if (y_off < 0) y_off = 0;
            for (double mx = (double)ow->rect_msg.left - scroll; mx < (double)ow->rect_msg.right; mx += (double)ow->marquee_unit_w) {
                AlphaBlend(ow->backbuf.hdc, (int)lround(mx), ow->rect_msg.top + y_off,
                           ow->tex_twist_msg.w, ow->tex_twist_msg.h, ow->tex_twist_msg.hdc, 0, 0, ow->tex_twist_msg.w, ow->tex_twist_msg.h, bf_m);
            }
            RestoreDC(ow->backbuf.hdc, saved);
            need_more = true;
        } else {
            double dist = msg_w * 0.32;
            alpha_blit_clipped(ow->backbuf.hdc, ow->rect_msg,
                               &ow->tex_win_msg, (int)lround(-e_msg * dist), 0, 1.0 - clamp01(t_msg * 1.45),
                               &ow->tex_twist_msg, (int)lround((1.0 - ease_out_cubic(t_msg)) * dist), 0, ease_out_cubic(clamp01((t_msg - 0.08) / 0.85)));
            if (t_msg < 1.0 || e_prog < 1.0 || e_stop < 1.0) need_more = true;
        }

        int prog_h = (int)lround((ow->rect_prog.bottom - ow->rect_prog.top) * 0.75);
        alpha_blit_clipped(ow->backbuf.hdc, ow->rect_prog,
                           &ow->tex_prog_cache, 0, (int)lround(-e_prog * prog_h), 1.0 - e_prog,
                           &ow->tex_wait_prog, 0, (int)lround((1.0 - e_prog) * prog_h), e_prog);

        double stop_dist = 90.0 * ow->scale;
        alpha_blit_clipped(ow->backbuf.hdc, ow->rect_stop,
                           &ow->tex_win_stop, (int)lround(-e_stop * stop_dist), 0, 1.0 - e_stop,
                           &ow->tex_twist_stop, (int)lround((1.0 - e_stop) * stop_dist), 0, e_stop);
    }
    return need_more;
}

static void stop_bsod_overlay(void);
static void refresh_main_ui(void);

static LRESULT CALLBACK overlay_wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    OverlayWin *ow = (OverlayWin *)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    switch (msg) {
        case WM_SETCURSOR:
            SetCursor(NULL);
            return TRUE;
        case WM_ERASEBKGND:
            return 1;
        case WM_SIZE: {
            int nw = LOWORD(lp), nh = HIWORD(lp);
            if (ow && nw > 0 && nh > 0 && (nw != ow->w || nh != ow->h)) {
                ow->w = nw; ow->h = nh;
                prepare_overlay_assets(ow);
                render_overlay_frame(ow);
                InvalidateRect(hwnd, NULL, FALSE);
            }
            return 0;
        }
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            if (ow && ow->backbuf.hdc) {
                BitBlt(hdc, ps.rcPaint.left, ps.rcPaint.top,
                       ps.rcPaint.right - ps.rcPaint.left, ps.rcPaint.bottom - ps.rcPaint.top,
                       ow->backbuf.hdc, ps.rcPaint.left, ps.rcPaint.top, SRCCOPY);
            }
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_TIMER:
            if (wp == TIMER_ANIM && g_app.overlay_active) {
                bool any_more = false;
                for (int i = 0; i < g_app.overlay_count; i++) {
                    if (render_overlay_frame(&g_app.overlays[i])) any_more = true;
                    InvalidateRect(g_app.overlays[i].hwnd, NULL, FALSE);
                }
                if (!any_more) KillTimer(hwnd, TIMER_ANIM);
            } else if (wp == TIMER_AUTOEXIT) {
                stop_bsod_overlay();
            }
            return 0;
        case WM_KEYDOWN:
        case WM_SYSKEYDOWN: {
            bool is_repeat = ((lp & (1L << 30)) != 0);
            bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
            if (ctrl && (wp == 'Q' || wp == 'q')) { stop_bsod_overlay(); return 0; }
            if (wp == VK_ESCAPE && !is_repeat) {
                if (!g_app.overlay_strict) { stop_bsod_overlay(); return 0; }
                double t = now_sec();
                g_app.esc_taps = (t - g_app.last_esc_sec <= 1.5) ? g_app.esc_taps + 1 : 1;
                g_app.last_esc_sec = t;
                if (g_app.esc_taps >= 3) { stop_bsod_overlay(); return 0; }
            }
            if (!is_repeat) {
                double t = now_sec();
                g_app.mash_times[g_app.mash_head] = t;
                g_app.mash_head = (g_app.mash_head + 1) % 8;
                if (g_app.mash_count < 8) g_app.mash_count++;
                if (g_app.mash_count == 8 && (t - g_app.mash_times[g_app.mash_head]) <= 1.5) {
                    stop_bsod_overlay();
                    return 0;
                }
            }
            return 0;
        }
        case WM_CLOSE:
            stop_bsod_overlay();
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

typedef struct { MonInfo list[MAX_MONITORS]; int count; } MonEnumCtx;

static BOOL CALLBACK enum_mon_proc(HMONITOR hmon, HDC hdc, LPRECT lprc, LPARAM data) {
    (void)hdc; (void)lprc;
    MonEnumCtx *ctx = (MonEnumCtx *)data;
    if (ctx->count >= MAX_MONITORS) return FALSE;
    MONITORINFO mi;
    mi.cbSize = sizeof(mi);
    if (GetMonitorInfoW(hmon, &mi)) {
        ctx->list[ctx->count].rc = mi.rcMonitor;
        ctx->list[ctx->count].is_primary = (mi.dwFlags & MONITORINFOF_PRIMARY) != 0;
        ctx->count++;
    }
    return TRUE;
}

static int collect_monitors(MonInfo *out, int max_count) {
    MonEnumCtx ctx;
    memset(&ctx, 0, sizeof(ctx));
    EnumDisplayMonitors(NULL, NULL, enum_mon_proc, (LPARAM)&ctx);
    if (ctx.count == 0) {
        out[0].rc = (RECT){ 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN) };
        out[0].is_primary = true;
        return 1;
    }
    int w = 0;
    for (int i = 0; i < ctx.count && w < max_count; i++) if (ctx.list[i].is_primary) out[w++] = ctx.list[i];
    for (int i = 0; i < ctx.count && w < max_count; i++) if (!ctx.list[i].is_primary) out[w++] = ctx.list[i];
    return w;
}

static void start_bsod_overlay(int preset_idx, bool strict) {
    if (g_app.overlay_active) return;
    if (preset_idx < 0 || preset_idx >= PRESET_COUNT) preset_idx = 0;
    g_app.active_bsod = g_app.presets[preset_idx];

    MonInfo mons[MAX_MONITORS];
    int count = collect_monitors(mons, MAX_MONITORS);
    g_app.detected_monitors = count;

    int target_count = (g_app.settings.monitor_mode == MON_PRIMARY) ? 1 : count;
    g_app.overlay_count = 0;
    g_app.overlay_active = true;
    g_app.overlay_strict = strict;
    g_app.overlay_start_sec = now_sec();
    g_app.esc_taps = 0;
    g_app.last_esc_sec = 0.0;
    g_app.mash_head = 0;
    g_app.mash_count = 0;

    for (int i = 0; i < target_count; i++) {
        OverlayWin *ow = &g_app.overlays[i];
        memset(ow, 0, sizeof(*ow));
        ow->rc = mons[i].rc;
        ow->w = ow->rc.right - ow->rc.left;
        ow->h = ow->rc.bottom - ow->rc.top;
        ow->is_primary = (i == 0);
        ow->show_content = ow->is_primary || (g_app.settings.monitor_mode == MON_MIRROR);
        ow->cached_pct = -1;

        ow->hwnd = CreateWindowExW(
            WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
            L"BsodSurpriseOverlayClass", L"BSOD Surprise",
            WS_POPUP | WS_VISIBLE,
            ow->rc.left, ow->rc.top, ow->w, ow->h,
            NULL, NULL, g_app.hinst, NULL);
        if (!ow->hwnd) continue;

        SetWindowLongPtrW(ow->hwnd, GWLP_USERDATA, (LONG_PTR)ow);
        RECT crc;
        if (GetClientRect(ow->hwnd, &crc) && (crc.right - crc.left) > 0 && (crc.bottom - crc.top) > 0) {
            ow->w = crc.right - crc.left;
            ow->h = crc.bottom - crc.top;
        }
        prepare_overlay_assets(ow);
        render_overlay_frame(ow);
        ShowWindow(ow->hwnd, SW_SHOW);
        UpdateWindow(ow->hwnd);
        g_app.overlay_count++;
    }

    if (g_app.overlay_count > 0) {
        SetForegroundWindow(g_app.overlays[0].hwnd);
        SetFocus(g_app.overlays[0].hwnd);
        SetTimer(g_app.overlays[0].hwnd, TIMER_ANIM, 16, NULL);
        if (g_app.settings.auto_exit_sec > 0.0) {
            SetTimer(g_app.overlays[0].hwnd, TIMER_AUTOEXIT, (UINT)lround(g_app.settings.auto_exit_sec * 1000.0), NULL);
        }
    }
    refresh_main_ui();
}

static void stop_bsod_overlay(void) {
    if (!g_app.overlay_active) return;
    g_app.overlay_active = false;
    for (int i = 0; i < g_app.overlay_count; i++) {
        if (g_app.overlays[i].hwnd) {
            KillTimer(g_app.overlays[i].hwnd, TIMER_ANIM);
            KillTimer(g_app.overlays[i].hwnd, TIMER_AUTOEXIT);
            DestroyWindow(g_app.overlays[i].hwnd);
            g_app.overlays[i].hwnd = NULL;
        }
        free_overlay_resources(&g_app.overlays[i]);
    }
    g_app.overlay_count = 0;

    if (g_app.cli_headless) PostQuitMessage(0);
    else refresh_main_ui();
}

/* ---------- Hotkey & Tray ---------- */

static void register_app_hotkey(void) {
    if (!g_app.hwnd_main) return;
    UnregisterHotKey(g_app.hwnd_main, HOTKEY_ID);
    g_app.hotkey_active = false;
    if (g_app.settings.hotkey_vk != 0) {
        if (RegisterHotKey(g_app.hwnd_main, HOTKEY_ID, g_app.settings.hotkey_mods, g_app.settings.hotkey_vk)) {
            g_app.hotkey_active = true;
        }
    }
}

static void add_tray_icon(void) {
    if (g_app.tray_added || !g_app.hwnd_main) return;
    NOTIFYICONDATAW nid;
    memset(&nid, 0, sizeof(nid));
    nid.cbSize = sizeof(nid);
    nid.hWnd = g_app.hwnd_main;
    nid.uID = 1;
    nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    nid.uCallbackMessage = WM_TRAYICON;
    nid.hIcon = LoadIconW(NULL, IDI_INFORMATION);
    wcsncpy(nid.szTip, L"BSOD Surprise - Control Panel", 127);
    Shell_NotifyIconW(NIM_ADD, &nid);
    g_app.tray_added = true;
}

static void remove_tray_icon(void) {
    if (!g_app.tray_added || !g_app.hwnd_main) return;
    NOTIFYICONDATAW nid;
    memset(&nid, 0, sizeof(nid));
    nid.cbSize = sizeof(nid);
    nid.hWnd = g_app.hwnd_main;
    nid.uID = 1;
    Shell_NotifyIconW(NIM_DELETE, &nid);
    g_app.tray_added = false;
}

static void toggle_arm_countdown(void) {
    if (g_app.overlay_active) { stop_bsod_overlay(); return; }
    if (g_app.armed) {
        g_app.armed = false;
        KillTimer(g_app.hwnd_main, TIMER_COUNTDOWN);
        refresh_main_ui();
        return;
    }
    if (g_app.settings.delay_sec <= 0.0) {
        if (g_app.settings.hide_to_tray && g_app.hwnd_main) ShowWindow(g_app.hwnd_main, SW_HIDE);
        start_bsod_overlay(g_app.settings.selected_idx, g_app.settings.strict_exit);
        return;
    }
    g_app.armed = true;
    g_app.arm_end_sec = now_sec() + g_app.settings.delay_sec;
    SetTimer(g_app.hwnd_main, TIMER_COUNTDOWN, 250, NULL);
    if (g_app.settings.hide_to_tray && g_app.hwnd_main) {
        add_tray_icon();
        ShowWindow(g_app.hwnd_main, SW_HIDE);
    }
    refresh_main_ui();
}

/* ---------- On-Demand Configure Preset Popup Dialog ---------- */

static HWND add_lbl(HWND parent, const wchar_t *text, int x, int y, int w, int h, HFONT font) {
    HWND c = CreateWindowExW(0, L"STATIC", text, WS_CHILD | WS_VISIBLE | SS_LEFT,
                             x, y, w, h, parent, NULL, g_app.hinst, NULL);
    SendMessageW(c, WM_SETFONT, (WPARAM)font, TRUE);
    return c;
}

static void sync_cfg_dialog_from_preset(HWND hdlg, int idx) {
    g_app.cfg_syncing = true;
    const PresetConfig *p = &g_app.presets[idx];
    SetDlgItemTextW(hdlg, IDC_CFG_MSG, p->msg);
    SetDlgItemTextW(hdlg, IDC_CFG_SUB, p->sub);
    SetDlgItemTextW(hdlg, IDC_CFG_STOPCODE, p->stopcode);
    SetDlgItemTextW(hdlg, IDC_CFG_WAITTEXT, p->wait_text);
    SendDlgItemMessageW(hdlg, IDC_CFG_STYLE, CB_SETCURSEL, (int)p->style, 0);
    SetDlgItemTextW(hdlg, IDC_CFG_COLOR, p->color_hex);
    SetDlgItemTextW(hdlg, IDC_CFG_FACE, p->face);
    SetDlgItemTextW(hdlg, IDC_CFG_FONT, p->font_family);
    wchar_t num[32];
    swprintf(num, 32, L"%.1f", p->twist_delay_sec);
    SetDlgItemTextW(hdlg, IDC_CFG_TWIST, num);
    InvalidateRect(hdlg, &g_app.cfg_swatch_rc, TRUE);
    g_app.cfg_syncing = false;
}

static void autosave_cfg_dialog(HWND hdlg) {
    if (g_app.cfg_syncing || g_app.editing_idx < 0) return;
    PresetConfig *p = &g_app.presets[g_app.editing_idx];
    GetDlgItemTextW(hdlg, IDC_CFG_MSG, p->msg, MAX_WTEXT);
    GetDlgItemTextW(hdlg, IDC_CFG_SUB, p->sub, MAX_WTEXT);
    GetDlgItemTextW(hdlg, IDC_CFG_STOPCODE, p->stopcode, 128);
    GetDlgItemTextW(hdlg, IDC_CFG_WAITTEXT, p->wait_text, 128);
    int st = (int)SendDlgItemMessageW(hdlg, IDC_CFG_STYLE, CB_GETCURSEL, 0, 0);
    if (st >= 0 && st <= 2) p->style = (AnimStyle)st;

    wchar_t colbuf[32];
    GetDlgItemTextW(hdlg, IDC_CFG_COLOR, colbuf, 32);
    COLORREF c;
    if (parse_hex_color_w(colbuf, &c)) {
        p->bg_color = c;
        format_hex_color(c, p->color_hex, 16);
        InvalidateRect(hdlg, &g_app.cfg_swatch_rc, TRUE);
    }

    GetDlgItemTextW(hdlg, IDC_CFG_FACE, p->face, 32);
    GetDlgItemTextW(hdlg, IDC_CFG_FONT, p->font_family, 128);

    wchar_t num[32];
    GetDlgItemTextW(hdlg, IDC_CFG_TWIST, num, 32);
    p->twist_delay_sec = _wtof(num);
    if (p->twist_delay_sec < 0.0) p->twist_delay_sec = 0.0;

    p->customized = true;
    save_preset_file(g_app.editing_idx);
    if (g_app.hwnd_main) InvalidateRect(g_app.hwnd_main, NULL, FALSE);
}

static LRESULT CALLBACK cfg_wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_CREATE: {
            int lx = sdp(20), fw = sdp(420), y = sdp(18);
            add_lbl(hwnd, L"Headline:", lx, y + sdp(3), sdp(88), sdp(20), g_app.f_ui);
            HWND c = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | WS_TABSTOP,
                                     lx + sdp(92), y, fw - sdp(92), sdp(24), hwnd, (HMENU)IDC_CFG_MSG, g_app.hinst, NULL);
            SendMessageW(c, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);

            y += sdp(32);
            add_lbl(hwnd, L"Subtitle:", lx, y + sdp(3), sdp(88), sdp(20), g_app.f_ui);
            c = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL | ES_WANTRETURN | WS_TABSTOP,
                                lx + sdp(92), y, fw - sdp(92), sdp(56), hwnd, (HMENU)IDC_CFG_SUB, g_app.hinst, NULL);
            SendMessageW(c, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);

            y += sdp(64);
            add_lbl(hwnd, L"Stop code:", lx, y + sdp(3), sdp(88), sdp(20), g_app.f_ui);
            c = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | WS_TABSTOP,
                                lx + sdp(92), y, fw - sdp(92), sdp(24), hwnd, (HMENU)IDC_CFG_STOPCODE, g_app.hinst, NULL);
            SendMessageW(c, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);

            y += sdp(32);
            add_lbl(hwnd, L"Progress:", lx, y + sdp(3), sdp(88), sdp(20), g_app.f_ui);
            c = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | WS_TABSTOP,
                                lx + sdp(92), y, fw - sdp(92), sdp(24), hwnd, (HMENU)IDC_CFG_WAITTEXT, g_app.hinst, NULL);
            SendMessageW(c, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);

            y += sdp(34);
            add_lbl(hwnd, L"Animation:", lx, y + sdp(3), sdp(88), sdp(20), g_app.f_ui);
            c = CreateWindowExW(0, L"COMBOBOX", NULL, WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_TABSTOP,
                                lx + sdp(92), y, fw - sdp(92), sdp(140), hwnd, (HMENU)IDC_CFG_STYLE, g_app.hinst, NULL);
            SendMessageW(c, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);
            SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)L"reveal - Smooth slide-in reveal");
            SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)L"marquee - Continuous horizontal ticker");
            SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)L"classic - Pure BSOD only");

            y += sdp(34);
            add_lbl(hwnd, L"Color:", lx, y + sdp(3), sdp(88), sdp(20), g_app.f_ui);
            c = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | WS_TABSTOP,
                                lx + sdp(92), y, sdp(78), sdp(24), hwnd, (HMENU)IDC_CFG_COLOR, g_app.hinst, NULL);
            SendMessageW(c, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);

            g_app.cfg_swatch_rc = (RECT){ lx + sdp(176), y, lx + sdp(206), y + sdp(24) };

            c = CreateWindowExW(0, L"BUTTON", L"Pick...", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | WS_TABSTOP,
                                lx + sdp(212), y - sdp(1), sdp(58), sdp(26), hwnd, (HMENU)IDC_CFG_PICKCOLOR, g_app.hinst, NULL);
            SendMessageW(c, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);
            c = CreateWindowExW(0, L"BUTTON", L"Blue", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | WS_TABSTOP,
                                lx + sdp(276), y - sdp(1), sdp(54), sdp(26), hwnd, (HMENU)IDC_CFG_BLUE, g_app.hinst, NULL);
            SendMessageW(c, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);
            c = CreateWindowExW(0, L"BUTTON", L"Black", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | WS_TABSTOP,
                                lx + sdp(336), y - sdp(1), sdp(58), sdp(26), hwnd, (HMENU)IDC_CFG_BLACK, g_app.hinst, NULL);
            SendMessageW(c, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);

            y += sdp(34);
            add_lbl(hwnd, L"Face / Font:", lx, y + sdp(3), sdp(88), sdp(20), g_app.f_ui);
            c = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | WS_TABSTOP,
                                lx + sdp(92), y, sdp(56), sdp(24), hwnd, (HMENU)IDC_CFG_FACE, g_app.hinst, NULL);
            SendMessageW(c, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);
            c = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | WS_TABSTOP,
                                lx + sdp(154), y, sdp(135), sdp(24), hwnd, (HMENU)IDC_CFG_FONT, g_app.hinst, NULL);
            SendMessageW(c, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);
            add_lbl(hwnd, L"Twist (s):", lx + sdp(298), y + sdp(3), sdp(58), sdp(20), g_app.f_ui);
            c = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | WS_TABSTOP,
                                lx + sdp(360), y, sdp(60), sdp(24), hwnd, (HMENU)IDC_CFG_TWIST, g_app.hinst, NULL);
            SendMessageW(c, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);

            y += sdp(42);
            c = CreateWindowExW(0, L"BUTTON", L"Show Now", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON | WS_TABSTOP,
                                lx, y, sdp(106), sdp(30), hwnd, (HMENU)IDC_CFG_SHOW, g_app.hinst, NULL);
            SendMessageW(c, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);
            c = CreateWindowExW(0, L"BUTTON", L"Reset Preset", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | WS_TABSTOP,
                                lx + sdp(114), y, sdp(98), sdp(30), hwnd, (HMENU)IDC_CFG_RESET, g_app.hinst, NULL);
            SendMessageW(c, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);
            c = CreateWindowExW(0, L"BUTTON", L"Notepad...", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | WS_TABSTOP,
                                lx + sdp(220), y, sdp(94), sdp(30), hwnd, (HMENU)IDC_CFG_NOTEPAD, g_app.hinst, NULL);
            SendMessageW(c, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);
            c = CreateWindowExW(0, L"BUTTON", L"Done", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | WS_TABSTOP,
                                lx + sdp(322), y, sdp(98), sdp(30), hwnd, (HMENU)IDC_CFG_DONE, g_app.hinst, NULL);
            SendMessageW(c, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);

            add_lbl(hwnd, L"All changes auto-save immediately to %APPDATA%\\BSOD-Surprise\\presets\\",
                    lx, y + sdp(38), fw, sdp(20), g_app.f_small);

            sync_cfg_dialog_from_preset(hwnd, g_app.editing_idx);
            return 0;
        }
        case WM_CTLCOLORSTATIC:
            SetBkColor((HDC)wp, RGB(255, 255, 255));
            SetTextColor((HDC)wp, RGB(32, 32, 32));
            return (LRESULT)g_app.white_brush;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT rc; GetClientRect(hwnd, &rc);
            FillRect(hdc, &rc, g_app.white_brush);
            if (g_app.editing_idx >= 0) {
                HBRUSH br = CreateSolidBrush(g_app.presets[g_app.editing_idx].bg_color);
                FillRect(hdc, &g_app.cfg_swatch_rc, br);
                DeleteObject(br);
                FrameRect(hdc, &g_app.cfg_swatch_rc, (HBRUSH)GetStockObject(GRAY_BRUSH));
            }
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_COMMAND: {
            int id = LOWORD(wp), code = HIWORD(wp);
            if ((code == EN_CHANGE || code == CBN_SELCHANGE) &&
                id >= IDC_CFG_MSG && id <= IDC_CFG_TWIST) {
                autosave_cfg_dialog(hwnd);
                return 0;
            }
            switch (id) {
                case IDC_CFG_PICKCOLOR: {
                    CHOOSECOLORW cc; memset(&cc, 0, sizeof(cc));
                    cc.lStructSize = sizeof(cc);
                    cc.hwndOwner = hwnd;
                    cc.rgbResult = g_app.presets[g_app.editing_idx].bg_color;
                    cc.lpCustColors = g_app.custom_colors;
                    cc.Flags = CC_FULLOPEN | CC_RGBINIT;
                    if (ChooseColorW(&cc)) {
                        wchar_t hex[16];
                        format_hex_color(cc.rgbResult, hex, 16);
                        SetDlgItemTextW(hwnd, IDC_CFG_COLOR, hex);
                        autosave_cfg_dialog(hwnd);
                    }
                    break;
                }
                case IDC_CFG_BLUE:
                    SetDlgItemTextW(hwnd, IDC_CFG_COLOR, L"#0078D7");
                    autosave_cfg_dialog(hwnd);
                    break;
                case IDC_CFG_BLACK:
                    SetDlgItemTextW(hwnd, IDC_CFG_COLOR, L"#111111");
                    autosave_cfg_dialog(hwnd);
                    break;
                case IDC_CFG_SHOW: {
                    int idx = g_app.editing_idx;
                    autosave_cfg_dialog(hwnd);
                    DestroyWindow(hwnd);
                    start_bsod_overlay(idx, false);
                    break;
                }
                case IDC_CFG_RESET: {
                    int idx = g_app.editing_idx;
                    wchar_t path[MAX_PATH];
                    get_preset_file_path(idx, path, MAX_PATH);
                    DeleteFileW(path);
                    reset_preset_to_default(idx);
                    sync_cfg_dialog_from_preset(hwnd, idx);
                    if (g_app.hwnd_main) InvalidateRect(g_app.hwnd_main, NULL, FALSE);
                    break;
                }
                case IDC_CFG_NOTEPAD: {
                    save_preset_file(g_app.editing_idx);
                    wchar_t path[MAX_PATH];
                    get_preset_file_path(g_app.editing_idx, path, MAX_PATH);
                    ShellExecuteW(hwnd, L"open", L"notepad.exe", path, NULL, SW_SHOWNORMAL);
                    break;
                }
                case IDC_CFG_DONE:
                    DestroyWindow(hwnd);
                    break;
            }
            return 0;
        }
        case WM_DESTROY:
            g_app.hwnd_cfg = NULL;
            g_app.editing_idx = -1;
            if (g_app.hwnd_main) {
                EnableWindow(g_app.hwnd_main, TRUE);
                SetForegroundWindow(g_app.hwnd_main);
            }
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static void open_config_dialog(int idx) {
    if (g_app.hwnd_cfg) { DestroyWindow(g_app.hwnd_cfg); }
    g_app.editing_idx = idx;
    g_app.settings.selected_idx = idx;
    save_global_config();

    wchar_t title[128];
    swprintf(title, 128, L"Configure Preset - %s", g_defaults[idx].title);
    int w = sdp(475), h = sdp(415);
    RECT mr; GetWindowRect(g_app.hwnd_main, &mr);
    int x = mr.left + ((mr.right - mr.left) - w) / 2;
    int y = mr.top + ((mr.bottom - mr.top) - h) / 2;

    EnableWindow(g_app.hwnd_main, FALSE);
    g_app.hwnd_cfg = CreateWindowExW(
        WS_EX_DLGMODALFRAME, L"BsodSurpriseCfgClass", title,
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
        x, y, w, h, g_app.hwnd_main, NULL, g_app.hinst, NULL);
    ShowWindow(g_app.hwnd_cfg, SW_SHOW);
}

/* ---------- Main Classic Control Panel Preset Gallery Window ---------- */

static void refresh_main_ui(void) {
    HWND h = g_app.hwnd_main;
    if (!h) return;

    wchar_t hk_lbl[96];
    if (g_app.capturing_hotkey) {
        wcsncpy(hk_lbl, L"Press key combo... (Esc cancels)", 95);
    } else {
        wchar_t keybuf[64];
        format_hotkey_label(g_app.settings.hotkey_mods, g_app.settings.hotkey_vk, keybuf, 64);
        swprintf(hk_lbl, 96, L"Hotkey: %s", keybuf);
    }
    SetDlgItemTextW(h, IDC_BTN_SETHOTKEY, hk_lbl);

    wchar_t arm_lbl[64];
    if (g_app.armed) {
        int rem = (int)ceil(g_app.arm_end_sec - now_sec());
        if (rem < 0) rem = 0;
        swprintf(arm_lbl, 64, L"Cancel Arm (%ds)", rem);
    } else {
        swprintf(arm_lbl, 64, L"Arm \"%s\" (%.0fs)", g_defaults[g_app.settings.selected_idx].id, g_app.settings.delay_sec);
    }
    SetDlgItemTextW(h, IDC_BTN_ARM, arm_lbl);
    InvalidateRect(h, NULL, FALSE);
}

static void create_main_gallery_controls(HWND hwnd) {
    g_app.f_title      = CreateFontW(-sdp(21), 0, 0, 0, FW_NORMAL,   FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    g_app.f_card_title = CreateFontW(-sdp(15), 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    g_app.f_ui         = CreateFontW(-sdp(13), 0, 0, 0, FW_NORMAL,   FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    g_app.f_small      = CreateFontW(-sdp(11), 0, 0, 0, FW_NORMAL,   FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    g_app.f_pv_face    = CreateFontW(-sdp(28), 0, 0, 0, FW_LIGHT,    FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    g_app.f_pv_msg     = CreateFontW(-sdp(14), 0, 0, 0, FW_NORMAL,   FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    g_app.f_pv_sub     = CreateFontW(-sdp(10), 0, 0, 0, FW_LIGHT,    FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");

    /* Quick Hotkey & Arm Bar (y = 92) */
    int by = sdp(96);
    HWND b_hk = CreateWindowExW(0, L"BUTTON", L"Hotkey: Ctrl + Alt + B",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | WS_TABSTOP,
        sdp(36), by, sdp(220), sdp(28), hwnd, (HMENU)IDC_BTN_SETHOTKEY, g_app.hinst, NULL);
    SendMessageW(b_hk, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);

    add_lbl(hwnd, L"Delay(s):", sdp(270), by + sdp(5), sdp(56), sdp(20), g_app.f_ui);
    HWND e_del = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"60",
        WS_CHILD | WS_VISIBLE | ES_NUMBER | WS_TABSTOP,
        sdp(328), by + sdp(2), sdp(48), sdp(24), hwnd, (HMENU)IDC_EDIT_DELAY, g_app.hinst, NULL);
    SendMessageW(e_del, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);

    add_lbl(hwnd, L"Screens:", sdp(388), by + sdp(5), sdp(54), sdp(20), g_app.f_ui);
    HWND cb_mon = CreateWindowExW(0, L"COMBOBOX", NULL,
        WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_TABSTOP,
        sdp(444), by + sdp(2), sdp(145), sdp(120), hwnd, (HMENU)IDC_MON_COMBO, g_app.hinst, NULL);
    SendMessageW(cb_mon, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);
    SendMessageW(cb_mon, CB_ADDSTRING, 0, (LPARAM)L"All (BSOD + cover)");
    SendMessageW(cb_mon, CB_ADDSTRING, 0, (LPARAM)L"Mirror on all");
    SendMessageW(cb_mon, CB_ADDSTRING, 0, (LPARAM)L"Primary only");

    HWND chk_tray = CreateWindowExW(0, L"BUTTON", L"Hide to Tray",
        WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX | WS_TABSTOP,
        sdp(602), by + sdp(4), sdp(96), sdp(22), hwnd, (HMENU)IDC_CHK_TRAY, g_app.hinst, NULL);
    SendMessageW(chk_tray, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);

    HWND b_arm = CreateWindowExW(0, L"BUTTON", L"Arm \"mahal\" (60s)",
        WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON | WS_TABSTOP,
        sdp(712), by, sdp(194), sdp(28), hwnd, (HMENU)IDC_BTN_ARM, g_app.hinst, NULL);
    SendMessageW(b_arm, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);

    /* 2x3 Visual Preset Card Grid */
    int cols = 3;
    int card_w = sdp(278);
    int card_h = sdp(216);
    int gap_x = sdp(18);
    int gap_y = sdp(16);
    int start_x = sdp(36);
    int start_y = sdp(142);

    for (int i = 0; i < PRESET_COUNT; i++) {
        int col = i % cols;
        int row = i / cols;
        int cx = start_x + col * (card_w + gap_x);
        int cy = start_y + row * (card_h + gap_y);
        g_app.card_rects[i] = (RECT){ cx, cy, cx + card_w, cy + card_h };

        int btn_y = cy + card_h - sdp(36);
        int bw = (card_w - sdp(30)) / 2;

        HWND bs = CreateWindowExW(0, L"BUTTON", L"Show",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | WS_TABSTOP,
            cx + sdp(10), btn_y, bw, sdp(26), hwnd, (HMENU)(intptr_t)(IDC_CARD_SHOW_BASE + i), g_app.hinst, NULL);
        SendMessageW(bs, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);

        HWND bc = CreateWindowExW(0, L"BUTTON", L"Configure",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | WS_TABSTOP,
            cx + sdp(20) + bw, btn_y, bw, sdp(26), hwnd, (HMENU)(intptr_t)(IDC_CARD_CFG_BASE + i), g_app.hinst, NULL);
        SendMessageW(bc, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);
    }

    /* Populate initial values */
    wchar_t num[32];
    swprintf(num, 32, L"%.0f", g_app.settings.delay_sec);
    SetDlgItemTextW(hwnd, IDC_EDIT_DELAY, num);
    SendDlgItemMessageW(hwnd, IDC_MON_COMBO, CB_SETCURSEL, (int)g_app.settings.monitor_mode, 0);
    CheckDlgButton(hwnd, IDC_CHK_TRAY, g_app.settings.hide_to_tray ? BST_CHECKED : BST_UNCHECKED);
}

static void paint_preset_card(HDC hdc, int idx) {
    const PresetConfig *p = &g_app.presets[idx];
    const BuiltinPreset *d = &g_defaults[idx];
    RECT r = g_app.card_rects[idx];
    bool sel = (idx == g_app.settings.selected_idx);

    FillRect(hdc, &r, g_app.white_brush);

    /* Card border (accent blue if selected) */
    HPEN bpen = CreatePen(PS_SOLID, sel ? sdp(2) : 1, sel ? RGB(0, 120, 215) : RGB(204, 208, 214));
    HPEN old_p = (HPEN)SelectObject(hdc, bpen);
    HBRUSH old_b = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
    Rectangle(hdc, r.left, r.top, r.right, r.bottom);
    SelectObject(hdc, old_b);
    SelectObject(hdc, old_p);
    DeleteObject(bpen);

    /* Mini live BSOD preview box at top of card */
    int pv_h = sdp(120);
    RECT pv = { r.left + sdp(2), r.top + sdp(2), r.right - sdp(2), r.top + pv_h };
    HBRUSH pv_br = CreateSolidBrush(p->bg_color);
    FillRect(hdc, &pv, pv_br);
    DeleteObject(pv_br);

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(255, 255, 255));

    /* Pill badge in top-right of mini BSOD */
    const wchar_t *badge = p->customized ? L"Configured" :
        (p->style == STYLE_MARQUEE ? L"marquee" : (p->style == STYLE_CLASSIC ? L"classic" : L"reveal"));
    RECT br_rc = { pv.right - sdp(72), pv.top + sdp(7), pv.right - sdp(8), pv.top + sdp(23) };
    HBRUSH pill_br = CreateSolidBrush(p->customized ? RGB(16, 124, 16) : RGB(30, 50, 75));
    FillRect(hdc, &br_rc, pill_br);
    DeleteObject(pill_br);
    HFONT old_f = (HFONT)SelectObject(hdc, g_app.f_small);
    DrawTextW(hdc, badge, -1, &br_rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    /* Mini :( face */
    SelectObject(hdc, g_app.f_pv_face);
    RECT f_rc = { pv.left + sdp(14), pv.top + sdp(8), pv.right - sdp(80), pv.top + sdp(40) };
    DrawTextW(hdc, p->face, -1, &f_rc, DT_LEFT | DT_SINGLELINE | DT_NOPREFIX);

    /* Mini headline */
    SelectObject(hdc, g_app.f_pv_msg);
    RECT m_rc = { pv.left + sdp(14), pv.top + sdp(42), pv.right - sdp(12), pv.top + sdp(64) };
    const wchar_t *head = (p->style == STYLE_CLASSIC) ? L"Your PC ran into a problem..." : p->msg;
    DrawTextW(hdc, head, -1, &m_rc, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);

    /* Mini subtitle (flatten newlines to spaces for clean single-line card preview) */
    SelectObject(hdc, g_app.f_pv_sub);
    RECT s_rc = { pv.left + sdp(14), pv.top + sdp(64), pv.right - sdp(12), pv.top + sdp(82) };
    const wchar_t *raw_sub = (p->style == STYLE_CLASSIC) ? L"99% complete" : (p->sub[0] ? p->sub : p->wait_text);
    wchar_t flat_sub[256];
    size_t fj = 0;
    for (size_t fi = 0; raw_sub[fi] != L'\0' && fj + 1 < 256; fi++) {
        if (raw_sub[fi] == L'\r') continue;
        flat_sub[fj++] = (raw_sub[fi] == L'\n') ? L' ' : raw_sub[fi];
    }
    flat_sub[fj] = L'\0';
    DrawTextW(hdc, flat_sub, -1, &s_rc, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);

    /* Mini QR + stop code */
    int qsz = sdp(22);
    draw_bsod_qr_gdi(hdc, pv.left + sdp(14), pv.bottom - qsz - sdp(9), qsz, p->bg_color);
    wchar_t stp[160];
    swprintf(stp, 160, L"Stop code: %s", p->stopcode);
    RECT st_rc = { pv.left + sdp(14) + qsz + sdp(8), pv.bottom - qsz - sdp(5), pv.right - sdp(10), pv.bottom - sdp(6) };
    DrawTextW(hdc, stp, -1, &st_rc, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);

    /* Card info below preview */
    SelectObject(hdc, g_app.f_card_title);
    SetTextColor(hdc, RGB(0, 102, 0));
    RECT t_rc = { r.left + sdp(11), pv.bottom + sdp(7), r.right - sdp(10), pv.bottom + sdp(28) };
    DrawTextW(hdc, d->title, -1, &t_rc, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);

    SelectObject(hdc, g_app.f_small);
    SetTextColor(hdc, RGB(90, 96, 105));
    RECT d_rc = { r.left + sdp(11), pv.bottom + sdp(29), r.right - sdp(10), pv.bottom + sdp(47) };
    DrawTextW(hdc, d->desc, -1, &d_rc, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);

    SelectObject(hdc, old_f);
}

static void paint_main_window(HWND hwnd, HDC hdc) {
    RECT rc;
    GetClientRect(hwnd, &rc);

    /* Double-buffer paint for zero flicker */
    HDC mem = CreateCompatibleDC(hdc);
    HBITMAP bm = CreateCompatibleBitmap(hdc, rc.right, rc.bottom);
    HBITMAP old_bm = (HBITMAP)SelectObject(mem, bm);

    FillRect(mem, &rc, g_app.white_brush);

    /* Top breadcrumb strip */
    RECT topbar = { 0, 0, rc.right, sdp(34) };
    FillRect(mem, &topbar, g_app.strip_brush);

    HPEN div_pen = CreatePen(PS_SOLID, 1, RGB(222, 224, 228));
    HPEN old_p = (HPEN)SelectObject(mem, div_pen);
    MoveToEx(mem, 0, sdp(34), NULL); LineTo(mem, rc.right, sdp(34));

    /* Quick bar background */
    RECT qbar = { sdp(24), sdp(88), rc.right - sdp(24), sdp(131) };
    FillRect(mem, &qbar, g_app.strip_brush);
    FrameRect(mem, &qbar, (HBRUSH)GetStockObject(LTGRAY_BRUSH));

    SetBkMode(mem, TRANSPARENT);
    HFONT old_f = (HFONT)SelectObject(mem, g_app.f_small);
    SetTextColor(mem, RGB(50, 50, 50));
    RECT crumb = { sdp(20), sdp(9), rc.right - sdp(20), sdp(28) };
    DrawTextW(mem, L"Control Panel   >   Appearance and Personalization   >   BSOD Surprise Presets", -1, &crumb, DT_LEFT | DT_SINGLELINE);

    /* Classic Control Panel deep-blue header */
    SelectObject(mem, g_app.f_title);
    SetTextColor(mem, RGB(0, 51, 153));
    RECT hdr = { sdp(36), sdp(46), rc.right - sdp(240), sdp(80) };
    DrawTextW(mem, L"Pick a BSOD preset — click Show or Configure", -1, &hdr, DT_LEFT | DT_SINGLELINE);

    SelectObject(mem, g_app.f_small);
    SetTextColor(mem, RGB(90, 90, 90));
    wchar_t mon_lbl[128];
    swprintf(mon_lbl, 128, L"%d monitor%s   |   Auto-saved", g_app.detected_monitors, g_app.detected_monitors == 1 ? L"" : L"s");
    RECT rview = { rc.right - sdp(240), sdp(55), rc.right - sdp(36), sdp(74) };
    DrawTextW(mem, mon_lbl, -1, &rview, DT_RIGHT | DT_SINGLELINE);

    /* Draw 2x3 preset cards */
    for (int i = 0; i < PRESET_COUNT; i++) {
        paint_preset_card(mem, i);
    }

    /* Bottom status bar */
    RECT sb = { 0, rc.bottom - sdp(30), rc.right, rc.bottom };
    FillRect(mem, &sb, g_app.strip_brush);
    MoveToEx(mem, 0, rc.bottom - sdp(30), NULL); LineTo(mem, rc.right, rc.bottom - sdp(30));

    SelectObject(mem, g_app.f_small);
    SetTextColor(mem, RGB(60, 60, 60));
    wchar_t st[256];
    wchar_t hk_str[64];
    format_hotkey_label(g_app.settings.hotkey_mods, g_app.settings.hotkey_vk, hk_str, 64);
    if (g_app.capturing_hotkey) {
        wcsncpy(st, L"  Press your desired hotkey combination now (e.g. Ctrl+Alt+B, Win+Shift+B, F9). Press Esc to cancel.", 255);
    } else if (g_app.armed) {
        int rem = (int)ceil(g_app.arm_end_sec - now_sec());
        if (rem < 0) rem = 0;
        swprintf(st, 256, L"  Status: ARMED [%s] (%ds left)  |  Dismiss: Ctrl+Q, 3x Esc, or frantic key-mash  |  v%s",
                 g_defaults[g_app.settings.selected_idx].id, rem, BSOD_VERSION_W);
    } else {
        swprintf(st, 256, L"  Status: Ready  |  Active: %s  |  Hotkey: %s%s  |  Safety: Ctrl+Q / 3x Esc / panic key-mash  |  v%s",
                 g_defaults[g_app.settings.selected_idx].id, hk_str,
                 g_app.hotkey_active ? L" (active)" : L"", BSOD_VERSION_W);
    }
    RECT sbr = { sdp(8), rc.bottom - sdp(23), rc.right - sdp(10), rc.bottom - sdp(4) };
    DrawTextW(mem, st, -1, &sbr, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);

    SelectObject(mem, old_f);
    SelectObject(mem, old_p);
    DeleteObject(div_pen);

    BitBlt(hdc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
    SelectObject(mem, old_bm);
    DeleteObject(bm);
    DeleteDC(mem);
}

static LRESULT CALLBACK main_wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_CREATE:
            g_app.hwnd_main = hwnd;
            create_main_gallery_controls(hwnd);
            register_app_hotkey();
            add_tray_icon();
            refresh_main_ui();
            return 0;

        case WM_ERASEBKGND:
            return 1;

        case WM_CTLCOLORSTATIC: {
            HDC hdc = (HDC)wp;
            SetBkColor(hdc, RGB(247, 248, 250));
            SetTextColor(hdc, RGB(32, 32, 32));
            return (LRESULT)g_app.strip_brush;
        }

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            paint_main_window(hwnd, hdc);
            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_LBUTTONDOWN:
        case WM_LBUTTONDBLCLK: {
            POINT pt = { (short)LOWORD(lp), (short)HIWORD(lp) };
            for (int i = 0; i < PRESET_COUNT; i++) {
                if (PtInRect(&g_app.card_rects[i], pt)) {
                    g_app.settings.selected_idx = i;
                    save_global_config();
                    refresh_main_ui();
                    if (msg == WM_LBUTTONDBLCLK) {
                        start_bsod_overlay(i, false);
                    }
                    break;
                }
            }
            return 0;
        }

        case WM_KEYDOWN:
        case WM_SYSKEYDOWN:
            if (g_app.capturing_hotkey) {
                UINT vk = (UINT)wp;
                if (vk == VK_ESCAPE) {
                    g_app.capturing_hotkey = false;
                    refresh_main_ui();
                    return 0;
                }
                if (vk == VK_CONTROL || vk == VK_SHIFT || vk == VK_MENU || vk == VK_LWIN || vk == VK_RWIN) {
                    return 0; /* wait for non-modifier key */
                }
                UINT mods = 0;
                if (GetKeyState(VK_CONTROL) & 0x8000) mods |= MOD_CONTROL;
                if (GetKeyState(VK_MENU) & 0x8000)    mods |= MOD_ALT;
                if (GetKeyState(VK_SHIFT) & 0x8000)   mods |= MOD_SHIFT;
                if ((GetKeyState(VK_LWIN) & 0x8000) || (GetKeyState(VK_RWIN) & 0x8000)) mods |= MOD_WIN;
                g_app.settings.hotkey_mods = mods;
                g_app.settings.hotkey_vk = vk;
                g_app.capturing_hotkey = false;
                register_app_hotkey();
                save_global_config();
                refresh_main_ui();
                return 0;
            }
            break;

        case WM_HOTKEY:
            if (wp == HOTKEY_ID) toggle_arm_countdown();
            return 0;

        case WM_TIMER:
            if (wp == TIMER_COUNTDOWN && g_app.armed) {
                if (now_sec() >= g_app.arm_end_sec) {
                    g_app.armed = false;
                    KillTimer(hwnd, TIMER_COUNTDOWN);
                    start_bsod_overlay(g_app.settings.selected_idx, g_app.settings.strict_exit);
                } else {
                    refresh_main_ui();
                }
            }
            return 0;

        case WM_TRAYICON:
            if (lp == WM_LBUTTONDBLCLK) {
                ShowWindow(hwnd, SW_SHOW);
                SetForegroundWindow(hwnd);
            } else if (lp == WM_RBUTTONUP) {
                POINT pt; GetCursorPos(&pt);
                HMENU menu = CreatePopupMenu();
                AppendMenuW(menu, MF_STRING, IDM_TRAY_OPEN, L"Open Preset Gallery");
                AppendMenuW(menu, MF_STRING, IDM_TRAY_SHOW, L"Show Active Preset Now");
                AppendMenuW(menu, MF_STRING, IDM_TRAY_ARM, g_app.armed ? L"Cancel Countdown" : L"Arm Countdown");
                AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
                AppendMenuW(menu, MF_STRING, IDM_TRAY_EXIT, L"Exit BSOD Surprise");
                SetForegroundWindow(hwnd);
                TrackPopupMenu(menu, TPM_BOTTOMALIGN | TPM_LEFTALIGN, pt.x, pt.y, 0, hwnd, NULL);
                DestroyMenu(menu);
            }
            return 0;

        case WM_COMMAND: {
            int id = LOWORD(wp), code = HIWORD(wp);

            if (id >= IDC_CARD_SHOW_BASE && id < IDC_CARD_SHOW_BASE + PRESET_COUNT) {
                int idx = id - IDC_CARD_SHOW_BASE;
                g_app.settings.selected_idx = idx;
                save_global_config();
                refresh_main_ui();
                start_bsod_overlay(idx, false);
                return 0;
            }
            if (id >= IDC_CARD_CFG_BASE && id < IDC_CARD_CFG_BASE + PRESET_COUNT) {
                int idx = id - IDC_CARD_CFG_BASE;
                open_config_dialog(idx);
                return 0;
            }

            if (id == IDC_EDIT_DELAY && code == EN_CHANGE) {
                wchar_t num[32]; GetDlgItemTextW(hwnd, IDC_EDIT_DELAY, num, 32);
                g_app.settings.delay_sec = _wtof(num);
                if (g_app.settings.delay_sec < 0.0) g_app.settings.delay_sec = 0.0;
                save_global_config();
                refresh_main_ui();
                return 0;
            }
            if (id == IDC_MON_COMBO && code == CBN_SELCHANGE) {
                int mm = (int)SendDlgItemMessageW(hwnd, IDC_MON_COMBO, CB_GETCURSEL, 0, 0);
                if (mm >= 0 && mm <= 2) g_app.settings.monitor_mode = (MonitorMode)mm;
                save_global_config();
                return 0;
            }

            switch (id) {
                case IDC_BTN_SETHOTKEY:
                    g_app.capturing_hotkey = !g_app.capturing_hotkey;
                    SetFocus(hwnd);
                    refresh_main_ui();
                    break;
                case IDC_CHK_TRAY:
                    g_app.settings.hide_to_tray = (IsDlgButtonChecked(hwnd, IDC_CHK_TRAY) == BST_CHECKED);
                    save_global_config();
                    break;
                case IDC_BTN_ARM:
                case IDM_TRAY_ARM:
                    toggle_arm_countdown();
                    break;
                case IDM_TRAY_SHOW:
                    start_bsod_overlay(g_app.settings.selected_idx, false);
                    break;
                case IDM_TRAY_OPEN:
                    ShowWindow(hwnd, SW_SHOW);
                    SetForegroundWindow(hwnd);
                    break;
                case IDM_TRAY_EXIT:
                    DestroyWindow(hwnd);
                    break;
            }
            return 0;
        }

        case WM_DESTROY:
            stop_bsod_overlay();
            if (g_app.hwnd_cfg) DestroyWindow(g_app.hwnd_cfg);
            UnregisterHotKey(hwnd, HOTKEY_ID);
            remove_tray_icon();
            if (g_app.f_title) DeleteObject(g_app.f_title);
            if (g_app.f_card_title) DeleteObject(g_app.f_card_title);
            if (g_app.f_ui) DeleteObject(g_app.f_ui);
            if (g_app.f_small) DeleteObject(g_app.f_small);
            if (g_app.f_pv_face) DeleteObject(g_app.f_pv_face);
            if (g_app.f_pv_msg) DeleteObject(g_app.f_pv_msg);
            if (g_app.f_pv_sub) DeleteObject(g_app.f_pv_sub);
            if (g_app.strip_brush) DeleteObject(g_app.strip_brush);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

/* ---------- Entry Point ---------- */

static void enable_dpi_awareness(void) {
    HMODULE u32 = GetModuleHandleW(L"user32.dll");
    if (u32) {
        typedef BOOL(WINAPI *SetDpiCtxFn)(HANDLE);
        SetDpiCtxFn fn = (SetDpiCtxFn)(void *)GetProcAddress(u32, "SetProcessDpiAwarenessContext");
        if (fn && fn((HANDLE)(intptr_t)-4)) return;
    }
    SetProcessDPIAware();
}

int WINAPI wWinMain(HINSTANCE hinst, HINSTANCE hprev, PWSTR cmdline, int nshow) {
    (void)hprev; (void)cmdline;
    enable_dpi_awareness();
    QueryPerformanceFrequency(&g_qpc_freq);

    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_STANDARD_CLASSES | ICC_WIN95_CLASSES };
    InitCommonControlsEx(&icc);

    memset(&g_app, 0, sizeof(g_app));
    g_app.hinst = hinst;
    g_app.editing_idx = -1;
    g_app.white_brush = (HBRUSH)GetStockObject(WHITE_BRUSH);
    g_app.strip_brush = CreateSolidBrush(RGB(247, 248, 250));
    g_app.custom_colors[0] = RGB(0, 120, 215);
    g_app.custom_colors[1] = RGB(17, 17, 17);
    g_app.custom_colors[2] = RGB(176, 0, 32);

    HDC scr = GetDC(NULL);
    g_app.dpi = GetDeviceCaps(scr, LOGPIXELSX);
    ReleaseDC(NULL, scr);
    if (g_app.dpi <= 0) g_app.dpi = 96;

    init_storage_paths();
    load_all_storage();

    MonInfo mons[MAX_MONITORS];
    g_app.detected_monitors = collect_monitors(mons, MAX_MONITORS);

    int argc = 0;
    LPWSTR *argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    bool run_now = false, run_arm = false;
    int cli_preset = g_app.settings.selected_idx;

    for (int i = 1; i < argc; i++) {
        if (wcscmp(argv[i], L"--version") == 0 || wcscmp(argv[i], L"-v") == 0) {
            if (AttachConsole(ATTACH_PARENT_PROCESS)) {
                freopen("CONOUT$", "w", stdout);
                wprintf(L"bsod-surprise %s (Windows)\n", BSOD_VERSION_W);
            }
            if (argv) LocalFree(argv);
            return 0;
        } else if (wcscmp(argv[i], L"--now") == 0 || wcscmp(argv[i], L"test") == 0) {
            run_now = true;
        } else if (wcscmp(argv[i], L"arm") == 0) {
            run_arm = true;
        } else if ((wcscmp(argv[i], L"--preset") == 0 || wcscmp(argv[i], L"-p") == 0) && i + 1 < argc) {
            const wchar_t *pn = argv[++i];
            for (int p = 0; p < PRESET_COUNT; p++) {
                if (_wcsicmp(pn, g_defaults[p].id) == 0) cli_preset = p;
            }
        } else if ((wcscmp(argv[i], L"--delay") == 0 || wcscmp(argv[i], L"-d") == 0) && i + 1 < argc) {
            g_app.settings.delay_sec = _wtof(argv[++i]);
        } else if ((wcscmp(argv[i], L"--twist-delay") == 0 || wcscmp(argv[i], L"-t") == 0) && i + 1 < argc) {
            g_app.presets[cli_preset].twist_delay_sec = _wtof(argv[++i]);
        } else if (wcscmp(argv[i], L"--monitors") == 0 && i + 1 < argc) {
            const wchar_t *mm = argv[++i];
            if (_wcsicmp(mm, L"mirror") == 0) g_app.settings.monitor_mode = MON_MIRROR;
            else if (_wcsicmp(mm, L"primary") == 0) g_app.settings.monitor_mode = MON_PRIMARY;
            else g_app.settings.monitor_mode = MON_ALL;
        } else if (wcscmp(argv[i], L"--auto-exit") == 0 && i + 1 < argc) {
            g_app.settings.auto_exit_sec = _wtof(argv[++i]);
        }
    }
    if (argv) LocalFree(argv);

    WNDCLASSEXW ov_wc; memset(&ov_wc, 0, sizeof(ov_wc));
    ov_wc.cbSize = sizeof(ov_wc);
    ov_wc.lpfnWndProc = overlay_wnd_proc;
    ov_wc.hInstance = hinst;
    ov_wc.lpszClassName = L"BsodSurpriseOverlayClass";
    RegisterClassExW(&ov_wc);

    WNDCLASSEXW cfg_wc; memset(&cfg_wc, 0, sizeof(cfg_wc));
    cfg_wc.cbSize = sizeof(cfg_wc);
    cfg_wc.lpfnWndProc = cfg_wnd_proc;
    cfg_wc.hInstance = hinst;
    cfg_wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    cfg_wc.hbrBackground = g_app.white_brush;
    cfg_wc.lpszClassName = L"BsodSurpriseCfgClass";
    RegisterClassExW(&cfg_wc);

    if (run_now || run_arm) {
        g_app.cli_headless = true;
        if (run_arm && g_app.settings.delay_sec > 0.0) {
            Sleep((DWORD)lround(g_app.settings.delay_sec * 1000.0));
        }
        start_bsod_overlay(cli_preset, run_arm ? g_app.settings.strict_exit : false);
    } else {
        WNDCLASSEXW main_wc; memset(&main_wc, 0, sizeof(main_wc));
        main_wc.cbSize = sizeof(main_wc);
        main_wc.lpfnWndProc = main_wnd_proc;
        main_wc.hInstance = hinst;
        main_wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
        main_wc.hIcon = LoadIconW(NULL, IDI_INFORMATION);
        main_wc.hbrBackground = g_app.white_brush;
        main_wc.style = CS_DBLCLKS;
        main_wc.lpszClassName = L"BsodSurpriseControlPanelClass";
        RegisterClassExW(&main_wc);

        int win_w = sdp(956), win_h = sdp(642);
        int sx = (GetSystemMetrics(SM_CXSCREEN) - win_w) / 2;
        int sy = (GetSystemMetrics(SM_CYSCREEN) - win_h) / 2;
        if (sx < 0) sx = 0;
        if (sy < 0) sy = 0;

        HWND hwnd = CreateWindowExW(
            0, L"BsodSurpriseControlPanelClass",
            L"Control Panel - BSOD Surprise",
            WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
            sx, sy, win_w, win_h, NULL, NULL, hinst, NULL);
        if (!hwnd) return 1;
        ShowWindow(hwnd, nshow);
        UpdateWindow(hwnd);
    }

    MSG m;
    while (GetMessageW(&m, NULL, 0, 0) > 0) {
        if (g_app.capturing_hotkey && (m.message == WM_KEYDOWN || m.message == WM_SYSKEYDOWN)) {
            SendMessageW(g_app.hwnd_main, m.message, m.wParam, m.lParam);
            continue;
        }
        if (g_app.hwnd_cfg && IsDialogMessageW(g_app.hwnd_cfg, &m)) continue;
        if (g_app.hwnd_main && IsDialogMessageW(g_app.hwnd_main, &m)) continue;
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    return (int)m.wParam;
}
