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

#define BSOD_VERSION_W L"0.0.1"
#define MAX_MONITORS   16
#define MAX_WTEXT      512

#define WM_TRAYICON    (WM_APP + 1)
#define HOTKEY_ID      0xB50D
#define TIMER_COUNTDOWN 101
#define TIMER_ANIM      102
#define TIMER_AUTOEXIT  103

/* Control IDs */
enum {
    IDC_PRESET_COMBO = 1001,
    IDC_BTN_SAVE_PRESET,
    IDC_EDIT_MSG,
    IDC_EDIT_SUB,
    IDC_EDIT_STOPCODE,
    IDC_EDIT_WAITTEXT,
    IDC_STYLE_COMBO,
    IDC_EDIT_COLOR,
    IDC_BTN_COLOR,
    IDC_EDIT_FACE,
    IDC_EDIT_FONT,
    IDC_EDIT_DELAY,
    IDC_EDIT_TWIST,
    IDC_MON_COMBO,
    IDC_HOTKEY_COMBO,
    IDC_CHK_TRAY,
    IDC_CHK_STRICT,
    IDC_BTN_TEST,
    IDC_BTN_ARM,
    IDC_BTN_SAVE,
    IDC_BTN_NOTEPAD,
    IDM_TRAY_OPEN = 2001,
    IDM_TRAY_TEST,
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
    const wchar_t *name;
    const wchar_t *label;
    AnimStyle style;
    double twist_delay;
    const wchar_t *face;
    const wchar_t *color_hex;
    const wchar_t *msg;
    const wchar_t *sub;
    const wchar_t *stopcode;
    const wchar_t *wait_text;
} BuiltinPreset;

static const BuiltinPreset g_presets[] = {
    {
        L"mahal", L"mahal - Blue BSOD -> Slide reveal: Mahal mo pa ba ako?",
        STYLE_REVEAL, 3.0, L":(", L"#0078D7",
        L"Mahal mo pa ba ako?",
        L"Your PC is actually fine. System requires an honest answer\r\nbefore returning to normal operation.",
        L"MAHAL_MO_PA_BA_AKO",
        L"Waiting for your answer..."
    },
    {
        L"black", L"black - Win11 Black Screen -> Slide reveal: Mahal mo pa ba ako?",
        STYLE_REVEAL, 3.0, L":(", L"#111111",
        L"Mahal mo pa ba ako?",
        L"Your PC is actually fine. System requires an honest answer\r\nbefore returning to normal operation.",
        L"MAHAL_MO_PA_BA_AKO",
        L"Waiting for your answer..."
    },
    {
        L"marquee", L"marquee - Smooth sliding ticker: Mahal mo pa ba ako?",
        STYLE_MARQUEE, 3.0, L":(", L"#0078D7",
        L"Mahal mo pa ba ako?",
        L"",
        L"MAHAL_MO_PA_BA_AKO",
        L"Waiting for your answer..."
    },
    {
        L"lambing", L"lambing - Slide reveal: Pahug nga ako :(",
        STYLE_REVEAL, 3.0, L":(", L"#0078D7",
        L"Pahug nga ako :(",
        L"Critical shortage of lambing detected.\r\nPlease hug your boyfriend immediately to continue.",
        L"CRITICAL_LAMBING_DEFICIENCY",
        L"Waiting for hug..."
    },
    {
        L"miss", L"miss - Slide reveal: Miss na kita.",
        STYLE_REVEAL, 3.0, L":(", L"#0078D7",
        L"Miss na kita.",
        L"System halted due to excessive missing-you levels.\r\nNo restart needed, just come here.",
        L"MISS_NA_KITA_OVERFLOW",
        L"Waiting for you..."
    },
    {
        L"classic", L"classic - Pure Windows 10/11 BSOD (no twist)",
        STYLE_CLASSIC, 6.0, L":(", L"#0078D7",
        L"",
        L"",
        L"CRITICAL_PROCESS_DIED",
        L"99% complete"
    }
};
#define BUILTIN_COUNT ((int)(sizeof(g_presets) / sizeof(g_presets[0])))

typedef struct {
    const wchar_t *label;
    UINT mods;
    UINT vk;
} HotkeyOption;

static const HotkeyOption g_hotkeys[] = {
    { L"Ctrl + Alt + B (Recommended)",   MOD_CONTROL | MOD_ALT,   'B' },
    { L"Win + Shift + B",                MOD_WIN | MOD_SHIFT,     'B' },
    { L"Ctrl + Shift + B",               MOD_CONTROL | MOD_SHIFT, 'B' },
    { L"Alt + Shift + B",                MOD_ALT | MOD_SHIFT,     'B' },
    { L"Disabled (Manual Launch Only)",  0,                       0   },
};
#define HOTKEY_COUNT ((int)(sizeof(g_hotkeys) / sizeof(g_hotkeys[0])))

typedef struct {
    wchar_t preset[64];
    AnimStyle style;
    MonitorMode monitor_mode;
    int hotkey_idx;
    double delay_sec;
    double twist_delay_sec;
    double marquee_speed;
    double auto_exit_sec;
    bool hide_to_tray;
    bool strict_exit;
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
} Config;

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
    Config cfg;
    wchar_t config_dir[MAX_PATH];
    wchar_t config_path[MAX_PATH];

    HWND hwnd_main;
    int dpi;
    HFONT f_title;
    HFONT f_cat;
    HFONT f_ui;
    HFONT f_small;
    HBRUSH white_brush;
    COLORREF custom_colors[16];
    bool tray_added;
    bool hotkey_active;
    bool cli_headless;

    /* Countdown / Overlay state */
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
    RECT swatch_rc;
} AppState;

static AppState g_app;
static LARGE_INTEGER g_qpc_freq;

static double now_sec(void) {
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart / (double)g_qpc_freq.QuadPart;
}

static double clamp01(double x) {
    if (x < 0.0) return 0.0;
    if (x > 1.0) return 1.0;
    return x;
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

/* ---------- Config Directory & INI/Conf Persistence (%APPDATA%\BSOD-Surprise) ---------- */

static void init_config_paths(void) {
    wchar_t appdata[MAX_PATH] = {0};
    if (SUCCEEDED(SHGetFolderPathW(NULL, CSIDL_APPDATA, NULL, 0, appdata)) && appdata[0]) {
        swprintf(g_app.config_dir, MAX_PATH, L"%s\\BSOD-Surprise", appdata);
    } else {
        swprintf(g_app.config_dir, MAX_PATH, L".\\BSOD-Surprise");
    }
    swprintf(g_app.config_path, MAX_PATH, L"%s\\config.conf", g_app.config_dir);
}

static void apply_preset_defaults(Config *c, int idx) {
    if (idx < 0 || idx >= BUILTIN_COUNT) idx = 0;
    const BuiltinPreset *p = &g_presets[idx];
    wcsncpy(c->preset, p->name, 63);
    c->style = p->style;
    c->twist_delay_sec = p->twist_delay;
    wcsncpy(c->face, p->face, 31);
    wcsncpy(c->color_hex, p->color_hex, 15);
    parse_hex_color_w(p->color_hex, &c->bg_color);
    wcsncpy(c->msg, p->msg, MAX_WTEXT - 1);
    wcsncpy(c->sub, p->sub, MAX_WTEXT - 1);
    wcsncpy(c->stopcode, p->stopcode, 127);
    wcsncpy(c->wait_text, p->wait_text, 127);
}

static void init_default_config(Config *c) {
    memset(c, 0, sizeof(*c));
    c->delay_sec = 60.0;
    c->marquee_speed = 155.0;
    c->monitor_mode = MON_ALL;
    c->hotkey_idx = 0;
    c->hide_to_tray = true;
    c->strict_exit = true;
    wcsncpy(c->font_family, L"Segoe UI", 127);
    wcsncpy(c->bsod_msg,
            L"Your PC ran into a problem and needs to restart. We're\n"
            L"just collecting some error info, and then we'll restart for\n"
            L"you.", MAX_WTEXT - 1);
    wcsncpy(c->initial_stopcode, L"CRITICAL_PROCESS_DIED", 127);
    wcsncpy(c->url_text,
            L"For more information about this issue and possible fixes, visit https://www.windows.com/stopcode",
            MAX_WTEXT - 1);
    wcsncpy(c->support_text, L"If you call a support person, give them this info:", 255);
    apply_preset_defaults(c, 0);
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

static void write_utf8_escaped(FILE *f, const char *key, const wchar_t *val) {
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

static bool save_config_file(const wchar_t *path, const Config *c) {
    CreateDirectoryW(g_app.config_dir, NULL);
    wchar_t pdir[MAX_PATH];
    swprintf(pdir, MAX_PATH, L"%s\\presets", g_app.config_dir);
    CreateDirectoryW(pdir, NULL);

    FILE *f = _wfopen(path, L"wb");
    if (!f) return false;
    fprintf(f, "# BSOD-Surprise configuration (compatible with Linux Wayland & Windows)\n");
    write_utf8_escaped(f, "preset", c->preset);
    fprintf(f, "delay = %.0f\n", c->delay_sec);
    fprintf(f, "twist_delay = %.1f\n", c->twist_delay_sec);
    fprintf(f, "marquee_speed = %.0f\n", c->marquee_speed);
    fprintf(f, "style = %s\n", c->style == STYLE_MARQUEE ? "marquee" : (c->style == STYLE_CLASSIC ? "classic" : "reveal"));
    fprintf(f, "monitors = %s\n", c->monitor_mode == MON_MIRROR ? "mirror" : (c->monitor_mode == MON_PRIMARY ? "primary" : "all"));
    fprintf(f, "hotkey_idx = %d\n", c->hotkey_idx);
    fprintf(f, "hide_to_tray = %s\n", c->hide_to_tray ? "true" : "false");
    fprintf(f, "strict = %s\n", c->strict_exit ? "true" : "false");
    write_utf8_escaped(f, "color", c->color_hex);
    write_utf8_escaped(f, "face", c->face);
    write_utf8_escaped(f, "font", c->font_family);
    write_utf8_escaped(f, "msg", c->msg);
    write_utf8_escaped(f, "sub", c->sub);
    write_utf8_escaped(f, "stopcode", c->stopcode);
    write_utf8_escaped(f, "wait_text", c->wait_text);
    write_utf8_escaped(f, "bsod_msg", c->bsod_msg);
    write_utf8_escaped(f, "initial_stopcode", c->initial_stopcode);
    write_utf8_escaped(f, "url_text", c->url_text);
    write_utf8_escaped(f, "support_text", c->support_text);
    fclose(f);
    return true;
}

static bool load_config_file(const wchar_t *path, Config *c) {
    FILE *f = _wfopen(path, L"rb");
    if (!f) return false;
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

        if (strcmp(k, "preset") == 0) {
            wcsncpy(c->preset, wv, 63);
        } else if (strcmp(k, "delay") == 0) {
            c->delay_sec = atof(v);
            if (c->delay_sec < 0.0) c->delay_sec = 0.0;
        } else if (strcmp(k, "twist_delay") == 0) {
            c->twist_delay_sec = atof(v);
            if (c->twist_delay_sec < 0.0) c->twist_delay_sec = 0.0;
        } else if (strcmp(k, "marquee_speed") == 0) {
            double sp = atof(v);
            if (sp >= 10.0 && sp <= 2000.0) c->marquee_speed = sp;
        } else if (strcmp(k, "style") == 0) {
            if (strcmp(v, "marquee") == 0) c->style = STYLE_MARQUEE;
            else if (strcmp(v, "classic") == 0) c->style = STYLE_CLASSIC;
            else c->style = STYLE_REVEAL;
        } else if (strcmp(k, "monitors") == 0) {
            if (strcmp(v, "mirror") == 0) c->monitor_mode = MON_MIRROR;
            else if (strcmp(v, "primary") == 0) c->monitor_mode = MON_PRIMARY;
            else c->monitor_mode = MON_ALL;
        } else if (strcmp(k, "hotkey_idx") == 0) {
            int hi = atoi(v);
            if (hi >= 0 && hi < HOTKEY_COUNT) c->hotkey_idx = hi;
        } else if (strcmp(k, "hide_to_tray") == 0) {
            c->hide_to_tray = (strcmp(v, "true") == 0 || strcmp(v, "1") == 0);
        } else if (strcmp(k, "strict") == 0) {
            c->strict_exit = (strcmp(v, "true") == 0 || strcmp(v, "1") == 0);
        } else if (strcmp(k, "color") == 0) {
            COLORREF col;
            if (parse_hex_color_w(wv, &col)) {
                c->bg_color = col;
                wcsncpy(c->color_hex, wv, 15);
            }
        } else if (strcmp(k, "face") == 0) {
            wcsncpy(c->face, wv, 31);
        } else if (strcmp(k, "font") == 0 && wv[0]) {
            wcsncpy(c->font_family, wv, 127);
        } else if (strcmp(k, "msg") == 0) {
            unescape_newlines_w(c->msg, MAX_WTEXT, wv, false);
        } else if (strcmp(k, "sub") == 0) {
            unescape_newlines_w(c->sub, MAX_WTEXT, wv, true);
        } else if (strcmp(k, "stopcode") == 0) {
            wcsncpy(c->stopcode, wv, 127);
        } else if (strcmp(k, "wait_text") == 0) {
            wcsncpy(c->wait_text, wv, 127);
        } else if (strcmp(k, "bsod_msg") == 0) {
            unescape_newlines_w(c->bsod_msg, MAX_WTEXT, wv, false);
        } else if (strcmp(k, "initial_stopcode") == 0) {
            wcsncpy(c->initial_stopcode, wv, 127);
        } else if (strcmp(k, "url_text") == 0) {
            wcsncpy(c->url_text, wv, MAX_WTEXT - 1);
        } else if (strcmp(k, "support_text") == 0) {
            wcsncpy(c->support_text, wv, 255);
        }
    }
    fclose(f);
    return true;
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
    bi.bmiHeader.biHeight = -h; /* top-down */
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

/* Convert grayscale white-on-black text pixels into premultiplied white ARGB for crisp AlphaBlend */
static void convert_dib_to_premul_white_alpha(DibSurface *d, double opacity_scale) {
    size_t count = (size_t)d->w * (size_t)d->h;
    for (size_t i = 0; i < count; i++) {
        uint32_t p = d->pixels[i];
        unsigned r = (p >> 16) & 0xFFU;
        unsigned g = (p >> 8) & 0xFFU;
        unsigned b = p & 0xFFU;
        unsigned a = (r + g + b) / 3U;
        if (opacity_scale < 0.999) {
            a = (unsigned)(a * opacity_scale);
        }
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
    convert_dib_to_premul_white_alpha(d, 1.0);
}

static void prerender_twist_dib(DibSurface *d, int w, int h, double s, const Config *cfg) {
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
    convert_dib_to_premul_white_alpha(d, 1.0);
}

static void draw_bsod_qr_gdi(HDC hdc, int x, int y, int size, COLORREF bg_col) {
    const int N = 25;
    uint8_t m[25][25];
    memset(m, 0, sizeof(m));

    int fx[3] = {0, N - 7, 0};
    int fy[3] = {0, 0, N - 7};
    for (int f = 0; f < 3; f++) {
        for (int r = 0; r < 7; r++) {
            for (int c = 0; c < 7; c++) {
                bool dark = (r == 0 || r == 6 || c == 0 || c == 6 || (r >= 2 && r <= 4 && c >= 2 && c <= 4));
                m[fy[f] + r][fx[f] + c] = dark ? 1 : 0;
            }
        }
    }
    for (int r = -2; r <= 2; r++) {
        for (int c = -2; c <= 2; c++) {
            m[18 + r][18 + c] = (abs(r) == 2 || abs(c) == 2 || (r == 0 && c == 0)) ? 1 : 0;
        }
    }
    for (int i = 8; i < N - 8; i++) {
        m[6][i] = (i % 2 == 0) ? 1 : 0;
        m[i][6] = (i % 2 == 0) ? 1 : 0;
    }
    m[N - 8][8] = 1;

    uint32_t seed = 0x57494E31U;
    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            bool reserved = (r < 8 && c < 8) || (r < 8 && c >= N - 8) ||
                            (r >= N - 8 && c < 8) || (r == 6 || c == 6) ||
                            (r >= 16 && r <= 20 && c >= 16 && c <= 20);
            if (reserved) continue;
            seed = seed * 1664525U + 1013904223U;
            m[r][c] = ((seed >> 24) & 1U) ? 1 : 0;
        }
    }

    HBRUSH white = CreateSolidBrush(RGB(255, 255, 255));
    HBRUSH blue = CreateSolidBrush(bg_col);
    RECT qr_rc = {x, y, x + size, y + size};
    FillRect(hdc, &qr_rc, white);

    double pad = floor(size * 0.08);
    double cell = (size - 2.0 * pad) / (double)N;
    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            if (m[r][c]) {
                RECT cr = {
                    (int)floor(x + pad + c * cell),
                    (int)floor(y + pad + r * cell),
                    (int)ceil(x + pad + (c + 1) * cell),
                    (int)ceil(y + pad + (r + 1) * cell)
                };
                FillRect(hdc, &cr, blue);
            }
        }
    }
    DeleteObject(white);
    DeleteObject(blue);
}

/* ---------- Overlay Lifecycle & Rendering ---------- */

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

    const Config *cfg = &g_app.cfg;
    double sh = (double)ow->h / 1080.0;
    double sw = (double)ow->w / 1920.0;
    double s = sh < sw ? sh : sw;
    if (s < 0.45) s = 0.45;
    ow->scale = s;

    HBRUSH bg_br = CreateSolidBrush(cfg->bg_color);
    RECT full = {0, 0, ow->w, ow->h};
    FillRect(ow->backbuf.hdc, &full, bg_br);
    DeleteObject(bg_br);

    if (!ow->show_content) {
        ow->bg_drawn = true;
        return;
    }

    int x0 = (int)lround((double)ow->w * 0.115);
    if (x0 < (int)lround(48.0 * s)) x0 = (int)lround(48.0 * s);
    int content_w = (int)lround(1060.0 * s);
    if (x0 + content_w > ow->w - (int)lround(48.0 * s)) {
        content_w = ow->w - x0 - (int)lround(48.0 * s);
    }
    if (content_w < 280) content_w = 280;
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
        if (cfg->sub[0] != L'\0') {
            twist_msg_h += (int)lround(14.0 * s) + measure_text_height(ow->backbuf.hdc, f_sub, cfg->sub, content_w);
        }
    }
    int msg_h = (win_msg_h > twist_msg_h ? win_msg_h : twist_msg_h) + (int)lround(18.0 * s);

    int prog_h1 = measure_text_height(ow->backbuf.hdc, f_msg, L"100% complete", content_w);
    int prog_h2 = measure_text_height(ow->backbuf.hdc, f_msg, cfg->wait_text, content_w);
    int prog_h = (prog_h1 > prog_h2 ? prog_h1 : prog_h2) + (int)lround(12.0 * s);

    int qr_size = (int)lround(118.0 * s);
    int info_x = x0 + qr_size + (int)lround(24.0 * s);
    int info_w = content_w - (info_x - x0);
    if (info_w < 220) info_w = 220;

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

    /* Paint static BSOD elements ONCE into backbuf */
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

    /* Pre-render animated text textures ONCE */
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

    DeleteObject(f_sad);
    DeleteObject(f_msg);
    DeleteObject(f_head);
    DeleteObject(f_sub);
    DeleteObject(f_url);
    DeleteObject(f_sup);

    ow->cached_pct = -1;
    ow->bg_drawn = true;
}

static void update_pct_dib(OverlayWin *ow, int pct) {
    if (ow->cached_pct == pct && ow->tex_prog_cache.hdc) return;
    wchar_t buf[64];
    swprintf(buf, 64, L"%d%% complete", pct);
    HFONT f_msg = make_bsod_font(g_app.cfg.font_family, (int)lround(32.0 * ow->scale), FW_LIGHT);
    prerender_text_dib(&ow->tex_prog_cache,
                       ow->rect_prog.right - ow->rect_prog.left,
                       ow->rect_prog.bottom - ow->rect_prog.top,
                       f_msg, buf, false);
    DeleteObject(f_msg);
    ow->cached_pct = pct;
}

static int compute_bsod_pct(double elapsed, double td) {
    if (td <= 0.1) return 99;
    double u = clamp01(elapsed / (td * 0.92));
    static const int stops[] = {0, 0, 12, 24, 38, 53, 67, 82, 94, 99};
    int count = (int)(sizeof(stops) / sizeof(stops[0]));
    int idx = (int)(u * (double)(count - 1));
    if (idx >= count) idx = count - 1;
    return stops[idx];
}

static void alpha_blit_clipped(
    HDC dst, RECT clip,
    const DibSurface *old_tex, int old_dx, int old_dy, double old_alpha,
    const DibSurface *new_tex, int new_dx, int new_dy, double new_alpha)
{
    int saved = SaveDC(dst);
    IntersectClipRect(dst, clip.left, clip.top, clip.right, clip.bottom);

    HBRUSH br = CreateSolidBrush(g_app.cfg.bg_color);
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
    if (!ow->backbuf.hdc) return false;
    if (!ow->show_content) return false;

    const Config *cfg = &g_app.cfg;
    double elapsed = now_sec() - g_app.overlay_start_sec;
    double td = cfg->twist_delay_sec;
    int pct = compute_bsod_pct(elapsed, td);
    update_pct_dib(ow, pct);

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
        double t_prog = clamp01((elapsed - (td + 0.18)) / 0.72);
        double e_prog = ease_out_cubic(t_prog);
        double t_stop = clamp01((elapsed - (td + 0.28)) / 0.72);
        double e_stop = ease_out_cubic(t_stop);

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
                int win_dx = (int)lround(-e_msg * msg_w * 0.45);
                AlphaBlend(ow->backbuf.hdc, ow->rect_msg.left + win_dx, ow->rect_msg.top,
                           ow->tex_win_msg.w, ow->tex_win_msg.h,
                           ow->tex_win_msg.hdc, 0, 0, ow->tex_win_msg.w, ow->tex_win_msg.h, bf);
            }

            double marq_alpha = ease_out_cubic(clamp01(t_msg * 1.15));
            double speed = cfg->marquee_speed * ow->scale;
            double scroll = fmod((elapsed - td) * speed, (double)ow->marquee_unit_w);
            BLENDFUNCTION bf_m = { AC_SRC_OVER, 0, (BYTE)lround(marq_alpha * 255.0), AC_SRC_ALPHA };
            int y_off = (int)lround(((ow->rect_msg.bottom - ow->rect_msg.top) - (int)(56.0 * ow->scale)) * 0.35);
            if (y_off < 0) y_off = 0;
            for (double mx = (double)ow->rect_msg.left - scroll; mx < (double)ow->rect_msg.right; mx += (double)ow->marquee_unit_w) {
                AlphaBlend(ow->backbuf.hdc, (int)lround(mx), ow->rect_msg.top + y_off,
                           ow->tex_twist_msg.w, ow->tex_twist_msg.h,
                           ow->tex_twist_msg.hdc, 0, 0, ow->tex_twist_msg.w, ow->tex_twist_msg.h, bf_m);
            }
            RestoreDC(ow->backbuf.hdc, saved);
            need_more = true;
        } else {
            double slide_dist = msg_w * 0.32;
            int old_dx = (int)lround(-e_msg * slide_dist);
            double old_alpha = 1.0 - clamp01(t_msg * 1.45);
            int new_dx = (int)lround((1.0 - ease_out_cubic(t_msg)) * slide_dist);
            double new_alpha = ease_out_cubic(clamp01((t_msg - 0.08) / 0.85));
            alpha_blit_clipped(ow->backbuf.hdc, ow->rect_msg,
                               &ow->tex_win_msg, old_dx, 0, old_alpha,
                               &ow->tex_twist_msg, new_dx, 0, new_alpha);
            if (t_msg < 1.0 || t_prog < 1.0 || t_stop < 1.0) need_more = true;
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
static void update_status_bar(void);

static LRESULT CALLBACK overlay_wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    OverlayWin *ow = (OverlayWin *)GetWindowLongPtrW(hwnd, GWLP_USERDATA);

    switch (msg) {
        case WM_SETCURSOR:
            SetCursor(NULL);
            return TRUE;

        case WM_ERASEBKGND:
            return 1;

        case WM_SIZE: {
            int nw = LOWORD(lp);
            int nh = HIWORD(lp);
            if (ow && nw > 0 && nh > 0 && (nw != ow->w || nh != ow->h)) {
                ow->w = nw;
                ow->h = nh;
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
                       ps.rcPaint.right - ps.rcPaint.left,
                       ps.rcPaint.bottom - ps.rcPaint.top,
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
                if (!any_more) {
                    KillTimer(hwnd, TIMER_ANIM);
                }
            } else if (wp == TIMER_AUTOEXIT) {
                stop_bsod_overlay();
            }
            return 0;

        case WM_KEYDOWN:
        case WM_SYSKEYDOWN: {
            /* Ignore OS key-repeat flood so holding a single key doesn't false-trigger mash detection */
            bool is_repeat = ((lp & (1L << 30)) != 0);
            bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
            if (ctrl && (wp == 'Q' || wp == 'q')) {
                stop_bsod_overlay();
                return 0;
            }
            if (wp == VK_ESCAPE && !is_repeat) {
                if (!g_app.overlay_strict) {
                    stop_bsod_overlay();
                    return 0;
                }
                double t = now_sec();
                if (t - g_app.last_esc_sec <= 1.5) g_app.esc_taps++;
                else g_app.esc_taps = 1;
                g_app.last_esc_sec = t;
                if (g_app.esc_taps >= 3) {
                    stop_bsod_overlay();
                    return 0;
                }
            }
            /* Safety panic auto-close: pressing any keys frantically (8 keys within 1.5s) exits cleanly */
            if (!is_repeat) {
                double t = now_sec();
                g_app.mash_times[g_app.mash_head] = t;
                g_app.mash_head = (g_app.mash_head + 1) % 8;
                if (g_app.mash_count < 8) g_app.mash_count++;
                if (g_app.mash_count == 8) {
                    double oldest = g_app.mash_times[g_app.mash_head];
                    if (t - oldest <= 1.5) {
                        stop_bsod_overlay();
                        return 0;
                    }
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

typedef struct {
    MonInfo list[MAX_MONITORS];
    int count;
} MonEnumCtx;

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
    /* Put primary monitor at index 0 */
    int w = 0;
    for (int i = 0; i < ctx.count && w < max_count; i++) {
        if (ctx.list[i].is_primary) out[w++] = ctx.list[i];
    }
    for (int i = 0; i < ctx.count && w < max_count; i++) {
        if (!ctx.list[i].is_primary) out[w++] = ctx.list[i];
    }
    return w;
}

static void start_bsod_overlay(bool strict) {
    if (g_app.overlay_active) return;

    MonInfo mons[MAX_MONITORS];
    int count = collect_monitors(mons, MAX_MONITORS);
    g_app.detected_monitors = count;

    int target_count = (g_app.cfg.monitor_mode == MON_PRIMARY) ? 1 : count;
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
        ow->show_content = ow->is_primary || (g_app.cfg.monitor_mode == MON_MIRROR);
        ow->cached_pct = -1;

        ow->hwnd = CreateWindowExW(
            WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
            L"BsodSurpriseOverlayClass",
            L"BSOD Surprise",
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
        if (g_app.cfg.auto_exit_sec > 0.0) {
            SetTimer(g_app.overlays[0].hwnd, TIMER_AUTOEXIT, (UINT)lround(g_app.cfg.auto_exit_sec * 1000.0), NULL);
        }
    }
    update_status_bar();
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

    if (g_app.cli_headless) {
        PostQuitMessage(0);
    } else if (g_app.hwnd_main) {
        update_status_bar();
    }
}

/* ---------- Classic Windows 10 Control Panel UI ---------- */

static void sync_ui_from_config(void) {
    HWND h = g_app.hwnd_main;
    if (!h) return;

    int pidx = 0;
    for (int i = 0; i < BUILTIN_COUNT; i++) {
        if (_wcsicmp(g_app.cfg.preset, g_presets[i].name) == 0) { pidx = i; break; }
    }
    SendDlgItemMessageW(h, IDC_PRESET_COMBO, CB_SETCURSEL, pidx, 0);
    SetDlgItemTextW(h, IDC_EDIT_MSG, g_app.cfg.msg);
    SetDlgItemTextW(h, IDC_EDIT_SUB, g_app.cfg.sub);
    SetDlgItemTextW(h, IDC_EDIT_STOPCODE, g_app.cfg.stopcode);
    SetDlgItemTextW(h, IDC_EDIT_WAITTEXT, g_app.cfg.wait_text);

    SendDlgItemMessageW(h, IDC_STYLE_COMBO, CB_SETCURSEL, (int)g_app.cfg.style, 0);
    SetDlgItemTextW(h, IDC_EDIT_COLOR, g_app.cfg.color_hex);
    SetDlgItemTextW(h, IDC_EDIT_FACE, g_app.cfg.face);
    SetDlgItemTextW(h, IDC_EDIT_FONT, g_app.cfg.font_family);

    wchar_t num[32];
    swprintf(num, 32, L"%.0f", g_app.cfg.delay_sec);
    SetDlgItemTextW(h, IDC_EDIT_DELAY, num);
    swprintf(num, 32, L"%.1f", g_app.cfg.twist_delay_sec);
    SetDlgItemTextW(h, IDC_EDIT_TWIST, num);

    SendDlgItemMessageW(h, IDC_MON_COMBO, CB_SETCURSEL, (int)g_app.cfg.monitor_mode, 0);
    SendDlgItemMessageW(h, IDC_HOTKEY_COMBO, CB_SETCURSEL, g_app.cfg.hotkey_idx, 0);
    CheckDlgButton(h, IDC_CHK_TRAY, g_app.cfg.hide_to_tray ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(h, IDC_CHK_STRICT, g_app.cfg.strict_exit ? BST_CHECKED : BST_UNCHECKED);
    InvalidateRect(h, &g_app.swatch_rc, TRUE);
}

static void sync_config_from_ui(void) {
    HWND h = g_app.hwnd_main;
    if (!h) return;

    int pidx = (int)SendDlgItemMessageW(h, IDC_PRESET_COMBO, CB_GETCURSEL, 0, 0);
    if (pidx >= 0 && pidx < BUILTIN_COUNT) {
        wcsncpy(g_app.cfg.preset, g_presets[pidx].name, 63);
    }

    GetDlgItemTextW(h, IDC_EDIT_MSG, g_app.cfg.msg, MAX_WTEXT);
    GetDlgItemTextW(h, IDC_EDIT_SUB, g_app.cfg.sub, MAX_WTEXT);
    GetDlgItemTextW(h, IDC_EDIT_STOPCODE, g_app.cfg.stopcode, 128);
    GetDlgItemTextW(h, IDC_EDIT_WAITTEXT, g_app.cfg.wait_text, 128);

    int st = (int)SendDlgItemMessageW(h, IDC_STYLE_COMBO, CB_GETCURSEL, 0, 0);
    if (st >= 0 && st <= 2) g_app.cfg.style = (AnimStyle)st;

    wchar_t colbuf[32];
    GetDlgItemTextW(h, IDC_EDIT_COLOR, colbuf, 32);
    COLORREF c;
    if (parse_hex_color_w(colbuf, &c)) {
        g_app.cfg.bg_color = c;
        format_hex_color(c, g_app.cfg.color_hex, 16);
    }

    GetDlgItemTextW(h, IDC_EDIT_FACE, g_app.cfg.face, 32);
    GetDlgItemTextW(h, IDC_EDIT_FONT, g_app.cfg.font_family, 128);

    wchar_t num[32];
    GetDlgItemTextW(h, IDC_EDIT_DELAY, num, 32);
    g_app.cfg.delay_sec = _wtof(num);
    if (g_app.cfg.delay_sec < 0.0) g_app.cfg.delay_sec = 0.0;

    GetDlgItemTextW(h, IDC_EDIT_TWIST, num, 32);
    g_app.cfg.twist_delay_sec = _wtof(num);
    if (g_app.cfg.twist_delay_sec < 0.0) g_app.cfg.twist_delay_sec = 0.0;

    int mm = (int)SendDlgItemMessageW(h, IDC_MON_COMBO, CB_GETCURSEL, 0, 0);
    if (mm >= 0 && mm <= 2) g_app.cfg.monitor_mode = (MonitorMode)mm;

    int hk = (int)SendDlgItemMessageW(h, IDC_HOTKEY_COMBO, CB_GETCURSEL, 0, 0);
    if (hk >= 0 && hk < HOTKEY_COUNT) g_app.cfg.hotkey_idx = hk;

    g_app.cfg.hide_to_tray = (IsDlgButtonChecked(h, IDC_CHK_TRAY) == BST_CHECKED);
    g_app.cfg.strict_exit = (IsDlgButtonChecked(h, IDC_CHK_STRICT) == BST_CHECKED);
}

static void register_app_hotkey(void) {
    if (!g_app.hwnd_main) return;
    UnregisterHotKey(g_app.hwnd_main, HOTKEY_ID);
    g_app.hotkey_active = false;
    int idx = g_app.cfg.hotkey_idx;
    if (idx >= 0 && idx < HOTKEY_COUNT && g_hotkeys[idx].vk != 0) {
        if (RegisterHotKey(g_app.hwnd_main, HOTKEY_ID, g_hotkeys[idx].mods, g_hotkeys[idx].vk)) {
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
    wcsncpy(nid.szTip, L"BSOD Surprise (Control Panel)", 127);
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

static void update_status_bar(void) {
    if (!g_app.hwnd_main) return;
    if (g_app.armed) {
        int rem = (int)ceil(g_app.arm_end_sec - now_sec());
        if (rem < 0) rem = 0;
        wchar_t lbl[64];
        swprintf(lbl, 64, L"Cancel Countdown (%ds)", rem);
        SetDlgItemTextW(g_app.hwnd_main, IDC_BTN_ARM, lbl);
    } else {
        wchar_t lbl[64];
        swprintf(lbl, 64, L"Arm Countdown (%.0fs)", g_app.cfg.delay_sec);
        SetDlgItemTextW(g_app.hwnd_main, IDC_BTN_ARM, lbl);
    }
    RECT rc;
    GetClientRect(g_app.hwnd_main, &rc);
    RECT status_rc = { 0, rc.bottom - sdp(30), rc.right, rc.bottom };
    InvalidateRect(g_app.hwnd_main, &status_rc, TRUE);
}

static void toggle_arm_countdown(void) {
    if (g_app.overlay_active) {
        stop_bsod_overlay();
        return;
    }
    if (g_app.armed) {
        g_app.armed = false;
        KillTimer(g_app.hwnd_main, TIMER_COUNTDOWN);
        update_status_bar();
        return;
    }
    sync_config_from_ui();
    save_config_file(g_app.config_path, &g_app.cfg);

    if (g_app.cfg.delay_sec <= 0.0) {
        if (g_app.cfg.hide_to_tray && g_app.hwnd_main) ShowWindow(g_app.hwnd_main, SW_HIDE);
        start_bsod_overlay(g_app.cfg.strict_exit);
        return;
    }
    g_app.armed = true;
    g_app.arm_end_sec = now_sec() + g_app.cfg.delay_sec;
    SetTimer(g_app.hwnd_main, TIMER_COUNTDOWN, 250, NULL);
    if (g_app.cfg.hide_to_tray && g_app.hwnd_main) {
        add_tray_icon();
        ShowWindow(g_app.hwnd_main, SW_HIDE);
    }
    update_status_bar();
}

static HWND add_label(HWND parent, const wchar_t *text, int x, int y, int w, int h, HFONT font) {
    HWND ctl = CreateWindowExW(0, L"STATIC", text, WS_CHILD | WS_VISIBLE | SS_LEFT,
                               x, y, w, h, parent, NULL, g_app.hinst, NULL);
    SendMessageW(ctl, WM_SETFONT, (WPARAM)font, TRUE);
    return ctl;
}

static void create_control_panel_ui(HWND hwnd) {
    g_app.f_title = CreateFontW(-sdp(21), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    g_app.f_cat   = CreateFontW(-sdp(16), 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    g_app.f_ui    = CreateFontW(-sdp(13), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    g_app.f_small = CreateFontW(-sdp(12), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");

    int lx = sdp(36);
    int lw = sdp(395);
    int rx = sdp(470);
    int rw = sdp(395);

    /* Left Column: Presets and Message */
    int y = sdp(130);
    add_label(hwnd, L"Preset:", lx, y + sdp(3), sdp(78), sdp(20), g_app.f_ui);
    HWND cb_preset = CreateWindowExW(0, L"COMBOBOX", NULL,
        WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP,
        lx + sdp(82), y, lw - sdp(82), sdp(180), hwnd, (HMENU)IDC_PRESET_COMBO, g_app.hinst, NULL);
    SendMessageW(cb_preset, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);
    for (int i = 0; i < BUILTIN_COUNT; i++) {
        SendMessageW(cb_preset, CB_ADDSTRING, 0, (LPARAM)g_presets[i].label);
    }

    y += sdp(34);
    add_label(hwnd, L"Headline:", lx, y + sdp(3), sdp(78), sdp(20), g_app.f_ui);
    HWND e_msg = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | WS_TABSTOP,
        lx + sdp(82), y, lw - sdp(82), sdp(24), hwnd, (HMENU)IDC_EDIT_MSG, g_app.hinst, NULL);
    SendMessageW(e_msg, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);

    y += sdp(32);
    add_label(hwnd, L"Subtitle:", lx, y + sdp(3), sdp(78), sdp(20), g_app.f_ui);
    HWND e_sub = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL | ES_WANTRETURN | WS_TABSTOP,
        lx + sdp(82), y, lw - sdp(82), sdp(54), hwnd, (HMENU)IDC_EDIT_SUB, g_app.hinst, NULL);
    SendMessageW(e_sub, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);

    y += sdp(62);
    add_label(hwnd, L"Stop code:", lx, y + sdp(3), sdp(78), sdp(20), g_app.f_ui);
    HWND e_stop = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | WS_TABSTOP,
        lx + sdp(82), y, lw - sdp(82), sdp(24), hwnd, (HMENU)IDC_EDIT_STOPCODE, g_app.hinst, NULL);
    SendMessageW(e_stop, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);

    y += sdp(32);
    add_label(hwnd, L"Progress:", lx, y + sdp(3), sdp(78), sdp(20), g_app.f_ui);
    HWND e_wait = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | WS_TABSTOP,
        lx + sdp(82), y, lw - sdp(82), sdp(24), hwnd, (HMENU)IDC_EDIT_WAITTEXT, g_app.hinst, NULL);
    SendMessageW(e_wait, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);

    /* Left Column: Appearance and Personalization (y_cat = 342) */
    y = sdp(376);
    add_label(hwnd, L"Animation:", lx, y + sdp(3), sdp(78), sdp(20), g_app.f_ui);
    HWND cb_style = CreateWindowExW(0, L"COMBOBOX", NULL,
        WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_TABSTOP,
        lx + sdp(82), y, lw - sdp(82), sdp(140), hwnd, (HMENU)IDC_STYLE_COMBO, g_app.hinst, NULL);
    SendMessageW(cb_style, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);
    SendMessageW(cb_style, CB_ADDSTRING, 0, (LPARAM)L"reveal - Smooth slide-in reveal");
    SendMessageW(cb_style, CB_ADDSTRING, 0, (LPARAM)L"marquee - Continuous horizontal ticker");
    SendMessageW(cb_style, CB_ADDSTRING, 0, (LPARAM)L"classic - Authentic BSOD (no twist)");

    y += sdp(34);
    add_label(hwnd, L"Color:", lx, y + sdp(3), sdp(78), sdp(20), g_app.f_ui);
    HWND e_col = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | WS_TABSTOP,
        lx + sdp(82), y, sdp(95), sdp(24), hwnd, (HMENU)IDC_EDIT_COLOR, g_app.hinst, NULL);
    SendMessageW(e_col, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);

    g_app.swatch_rc = (RECT){ lx + sdp(186), y, lx + sdp(224), y + sdp(24) };

    HWND b_col = CreateWindowExW(0, L"BUTTON", L"Pick Color...",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | WS_TABSTOP,
        lx + sdp(234), y - sdp(1), sdp(110), sdp(26), hwnd, (HMENU)IDC_BTN_COLOR, g_app.hinst, NULL);
    SendMessageW(b_col, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);

    y += sdp(34);
    add_label(hwnd, L"Face / Font:", lx, y + sdp(3), sdp(78), sdp(20), g_app.f_ui);
    HWND e_face = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | WS_TABSTOP,
        lx + sdp(82), y, sdp(64), sdp(24), hwnd, (HMENU)IDC_EDIT_FACE, g_app.hinst, NULL);
    SendMessageW(e_face, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);

    HWND e_font = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | WS_TABSTOP,
        lx + sdp(154), y, lw - sdp(154), sdp(24), hwnd, (HMENU)IDC_EDIT_FONT, g_app.hinst, NULL);
    SendMessageW(e_font, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);

    /* Right Column: Timing, Monitors and Hotkey */
    int ry = sdp(130);
    add_label(hwnd, L"Delay (sec):", rx, ry + sdp(3), sdp(92), sdp(20), g_app.f_ui);
    HWND e_del = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | WS_TABSTOP,
        rx + sdp(96), ry, sdp(76), sdp(24), hwnd, (HMENU)IDC_EDIT_DELAY, g_app.hinst, NULL);
    SendMessageW(e_del, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);

    add_label(hwnd, L"Twist (sec):", rx + sdp(188), ry + sdp(3), sdp(76), sdp(20), g_app.f_ui);
    HWND e_tw = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | WS_TABSTOP,
        rx + sdp(268), ry, sdp(76), sdp(24), hwnd, (HMENU)IDC_EDIT_TWIST, g_app.hinst, NULL);
    SendMessageW(e_tw, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);

    ry += sdp(34);
    add_label(hwnd, L"Monitors:", rx, ry + sdp(3), sdp(92), sdp(20), g_app.f_ui);
    HWND cb_mon = CreateWindowExW(0, L"COMBOBOX", NULL,
        WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_TABSTOP,
        rx + sdp(96), ry, rw - sdp(96), sdp(140), hwnd, (HMENU)IDC_MON_COMBO, g_app.hinst, NULL);
    SendMessageW(cb_mon, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);
    SendMessageW(cb_mon, CB_ADDSTRING, 0, (LPARAM)L"All monitors (BSOD on primary + cover)");
    SendMessageW(cb_mon, CB_ADDSTRING, 0, (LPARAM)L"Mirror BSOD on every monitor");
    SendMessageW(cb_mon, CB_ADDSTRING, 0, (LPARAM)L"Primary monitor only");

    ry += sdp(34);
    add_label(hwnd, L"Hotkey:", rx, ry + sdp(3), sdp(92), sdp(20), g_app.f_ui);
    HWND cb_hk = CreateWindowExW(0, L"COMBOBOX", NULL,
        WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_TABSTOP,
        rx + sdp(96), ry, rw - sdp(96), sdp(160), hwnd, (HMENU)IDC_HOTKEY_COMBO, g_app.hinst, NULL);
    SendMessageW(cb_hk, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);
    for (int i = 0; i < HOTKEY_COUNT; i++) {
        SendMessageW(cb_hk, CB_ADDSTRING, 0, (LPARAM)g_hotkeys[i].label);
    }

    ry += sdp(36);
    HWND chk_tray = CreateWindowExW(0, L"BUTTON", L"Hide Control Panel to System Tray when armed",
        WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX | WS_TABSTOP,
        rx, ry, rw, sdp(22), hwnd, (HMENU)IDC_CHK_TRAY, g_app.hinst, NULL);
    SendMessageW(chk_tray, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);

    ry += sdp(26);
    HWND chk_strict = CreateWindowExW(0, L"BUTTON", L"Strict dismiss when armed (Ctrl+Q or 3x Esc)",
        WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX | WS_TABSTOP,
        rx, ry, rw, sdp(22), hwnd, (HMENU)IDC_CHK_STRICT, g_app.hinst, NULL);
    SendMessageW(chk_strict, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);

    /* Right Column: System Actions (y_cat = 342) */
    ry = sdp(376);
    HWND b_test = CreateWindowExW(0, L"BUTTON", L"Test Now (Instant)",
        WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON | WS_TABSTOP,
        rx, ry, sdp(188), sdp(34), hwnd, (HMENU)IDC_BTN_TEST, g_app.hinst, NULL);
    SendMessageW(b_test, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);

    HWND b_arm = CreateWindowExW(0, L"BUTTON", L"Arm Countdown (60s)",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | WS_TABSTOP,
        rx + sdp(202), ry, sdp(193), sdp(34), hwnd, (HMENU)IDC_BTN_ARM, g_app.hinst, NULL);
    SendMessageW(b_arm, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);

    ry += sdp(44);
    HWND b_save = CreateWindowExW(0, L"BUTTON", L"Save Settings",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | WS_TABSTOP,
        rx, ry, sdp(188), sdp(30), hwnd, (HMENU)IDC_BTN_SAVE, g_app.hinst, NULL);
    SendMessageW(b_save, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);

    HWND b_note = CreateWindowExW(0, L"BUTTON", L"Edit Advanced Config...",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | WS_TABSTOP,
        rx + sdp(202), ry, sdp(193), sdp(30), hwnd, (HMENU)IDC_BTN_NOTEPAD, g_app.hinst, NULL);
    SendMessageW(b_note, WM_SETFONT, (WPARAM)g_app.f_ui, TRUE);

    ry += sdp(42);
    add_label(hwnd, L"Test: Esc exits. Armed: Ctrl+Q, 3x Esc, or frantic key-mash (8 keys/1.5s) auto-closes safely.",
              rx, ry, rw, sdp(36), g_app.f_small);
}

static void draw_category_badge(HDC hdc, int x, int y, COLORREF c1, COLORREF c2) {
    int sz = sdp(18);
    HBRUSH b1 = CreateSolidBrush(c1);
    HBRUSH b2 = CreateSolidBrush(c2);
    RECT r1 = { x, y + sdp(2), x + sz, y + sdp(2) + sz };
    RECT r2 = { x + sdp(4), y + sdp(6), x + sz - sdp(4), y + sdp(2) + sz - sdp(4) };
    FillRect(hdc, &r1, b1);
    FillRect(hdc, &r2, b2);
    DeleteObject(b1);
    DeleteObject(b2);
}

static void paint_control_panel_chrome(HWND hwnd, HDC hdc) {
    RECT rc;
    GetClientRect(hwnd, &rc);

    /* Crisp pure white Control Panel background */
    FillRect(hdc, &rc, g_app.white_brush);

    /* Top breadcrumb strip (classic Windows 10 Control Panel feel) */
    RECT topbar = { 0, 0, rc.right, sdp(36) };
    HBRUSH top_br = CreateSolidBrush(RGB(247, 248, 250));
    FillRect(hdc, &topbar, top_br);
    DeleteObject(top_br);

    HPEN div_pen = CreatePen(PS_SOLID, 1, RGB(222, 224, 228));
    HPEN old_pen = (HPEN)SelectObject(hdc, div_pen);
    MoveToEx(hdc, 0, sdp(36), NULL);
    LineTo(hdc, rc.right, sdp(36));

    SetBkMode(hdc, TRANSPARENT);
    HFONT old_f = (HFONT)SelectObject(hdc, g_app.f_small);
    SetTextColor(hdc, RGB(50, 50, 50));
    RECT crumb = { sdp(20), sdp(10), rc.right - sdp(20), sdp(30) };
    DrawTextW(hdc, L"Control Panel   >   Appearance and Personalization   >   BSOD Surprise", -1, &crumb, DT_LEFT | DT_SINGLELINE);

    /* Classic Control Panel deep-blue header */
    SelectObject(hdc, g_app.f_title);
    SetTextColor(hdc, RGB(0, 51, 153));
    RECT hdr = { sdp(36), sdp(52), rc.right - sdp(220), sdp(84) };
    DrawTextW(hdc, L"Adjust your BSOD surprise settings", -1, &hdr, DT_LEFT | DT_SINGLELINE);

    /* Right-aligned "View by: Classic" + monitor count */
    SelectObject(hdc, g_app.f_small);
    SetTextColor(hdc, RGB(90, 90, 90));
    wchar_t mon_lbl[128];
    swprintf(mon_lbl, 128, L"View by: Classic   |   %d monitor%s",
             g_app.detected_monitors, g_app.detected_monitors == 1 ? L"" : L"s");
    RECT rview = { rc.right - sdp(260), sdp(60), rc.right - sdp(36), sdp(80) };
    DrawTextW(hdc, mon_lbl, -1, &rview, DT_RIGHT | DT_SINGLELINE);

    /* Classic Control Panel green category headings */
    SelectObject(hdc, g_app.f_cat);
    SetTextColor(hdc, RGB(0, 102, 0));

    draw_category_badge(hdc, sdp(36), sdp(96), RGB(0, 120, 215), RGB(255, 255, 255));
    RECT c1 = { sdp(62), sdp(95), sdp(430), sdp(120) };
    DrawTextW(hdc, L"Presets and Message", -1, &c1, DT_LEFT | DT_SINGLELINE);

    draw_category_badge(hdc, sdp(36), sdp(342), RGB(16, 124, 16), RGB(210, 240, 210));
    RECT c2 = { sdp(62), sdp(341), sdp(430), sdp(366) };
    DrawTextW(hdc, L"Appearance and Personalization", -1, &c2, DT_LEFT | DT_SINGLELINE);

    draw_category_badge(hdc, sdp(470), sdp(96), RGB(0, 99, 177), RGB(204, 230, 255));
    RECT c3 = { sdp(496), sdp(95), sdp(865), sdp(120) };
    DrawTextW(hdc, L"Timing, Monitors and Hotkey", -1, &c3, DT_LEFT | DT_SINGLELINE);

    draw_category_badge(hdc, sdp(470), sdp(342), RGB(0, 130, 114), RGB(215, 245, 240));
    RECT c4 = { sdp(496), sdp(341), sdp(865), sdp(366) };
    DrawTextW(hdc, L"System Actions", -1, &c4, DT_LEFT | DT_SINGLELINE);

    /* Live background color swatch */
    HBRUSH sw_br = CreateSolidBrush(g_app.cfg.bg_color);
    FillRect(hdc, &g_app.swatch_rc, sw_br);
    DeleteObject(sw_br);
    FrameRect(hdc, &g_app.swatch_rc, (HBRUSH)GetStockObject(GRAY_BRUSH));

    /* Bottom status strip */
    RECT sb = { 0, rc.bottom - sdp(30), rc.right, rc.bottom };
    HBRUSH sb_br = CreateSolidBrush(RGB(242, 243, 245));
    FillRect(hdc, &sb, sb_br);
    DeleteObject(sb_br);

    MoveToEx(hdc, 0, rc.bottom - sdp(30), NULL);
    LineTo(hdc, rc.right, rc.bottom - sdp(30));

    SelectObject(hdc, g_app.f_small);
    SetTextColor(hdc, RGB(60, 60, 60));
    wchar_t st[256];
    if (g_app.armed) {
        int rem = (int)ceil(g_app.arm_end_sec - now_sec());
        if (rem < 0) rem = 0;
        swprintf(st, 256, L"  Status: ARMED (%ds remaining)  |  Press hotkey again to cancel  |  v%s",
                 rem, BSOD_VERSION_W);
    } else {
        const wchar_t *hk_txt = (g_app.cfg.hotkey_idx >= 0 && g_app.cfg.hotkey_idx < HOTKEY_COUNT)
            ? g_hotkeys[g_app.cfg.hotkey_idx].label : L"Disabled";
        swprintf(st, 256, L"  Status: Ready  |  Global Hotkey: %s%s  |  v%s",
                 hk_txt, g_app.hotkey_active ? L" (active)" : L"", BSOD_VERSION_W);
    }
    RECT sbr = { sdp(8), rc.bottom - sdp(23), rc.right - sdp(10), rc.bottom - sdp(4) };
    DrawTextW(hdc, st, -1, &sbr, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);

    SelectObject(hdc, old_f);
    SelectObject(hdc, old_pen);
    DeleteObject(div_pen);
}

static LRESULT CALLBACK main_wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_CREATE:
            g_app.hwnd_main = hwnd;
            create_control_panel_ui(hwnd);
            sync_ui_from_config();
            register_app_hotkey();
            add_tray_icon();
            update_status_bar();
            return 0;

        case WM_CTLCOLORSTATIC: {
            HDC hdc = (HDC)wp;
            SetBkColor(hdc, RGB(255, 255, 255));
            SetTextColor(hdc, RGB(32, 32, 32));
            return (LRESULT)g_app.white_brush;
        }

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            paint_control_panel_chrome(hwnd, hdc);
            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_HOTKEY:
            if (wp == HOTKEY_ID) {
                toggle_arm_countdown();
            }
            return 0;

        case WM_TIMER:
            if (wp == TIMER_COUNTDOWN && g_app.armed) {
                if (now_sec() >= g_app.arm_end_sec) {
                    g_app.armed = false;
                    KillTimer(hwnd, TIMER_COUNTDOWN);
                    start_bsod_overlay(g_app.cfg.strict_exit);
                } else {
                    update_status_bar();
                }
            }
            return 0;

        case WM_TRAYICON:
            if (lp == WM_LBUTTONDBLCLK) {
                ShowWindow(hwnd, SW_SHOW);
                SetForegroundWindow(hwnd);
            } else if (lp == WM_RBUTTONUP) {
                POINT pt;
                GetCursorPos(&pt);
                HMENU menu = CreatePopupMenu();
                AppendMenuW(menu, MF_STRING, IDM_TRAY_OPEN, L"Open Control Panel");
                AppendMenuW(menu, MF_STRING, IDM_TRAY_TEST, L"Test Now (Instant)");
                AppendMenuW(menu, MF_STRING, IDM_TRAY_ARM, g_app.armed ? L"Cancel Countdown" : L"Arm Countdown");
                AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
                AppendMenuW(menu, MF_STRING, IDM_TRAY_EXIT, L"Exit BSOD Surprise");
                SetForegroundWindow(hwnd);
                TrackPopupMenu(menu, TPM_BOTTOMALIGN | TPM_LEFTALIGN, pt.x, pt.y, 0, hwnd, NULL);
                DestroyMenu(menu);
            }
            return 0;

        case WM_COMMAND: {
            int id = LOWORD(wp);
            int code = HIWORD(wp);

            if (id == IDC_PRESET_COMBO && code == CBN_SELCHANGE) {
                int sel = (int)SendDlgItemMessageW(hwnd, IDC_PRESET_COMBO, CB_GETCURSEL, 0, 0);
                if (sel >= 0 && sel < BUILTIN_COUNT) {
                    apply_preset_defaults(&g_app.cfg, sel);
                    sync_ui_from_config();
                }
                return 0;
            }
            if (id == IDC_HOTKEY_COMBO && code == CBN_SELCHANGE) {
                sync_config_from_ui();
                register_app_hotkey();
                update_status_bar();
                return 0;
            }
            if (id == IDC_EDIT_COLOR && code == EN_CHANGE) {
                wchar_t colbuf[32];
                GetDlgItemTextW(hwnd, IDC_EDIT_COLOR, colbuf, 32);
                COLORREF c;
                if (parse_hex_color_w(colbuf, &c)) {
                    g_app.cfg.bg_color = c;
                    format_hex_color(c, g_app.cfg.color_hex, 16);
                    InvalidateRect(hwnd, &g_app.swatch_rc, TRUE);
                }
                return 0;
            }

            switch (id) {
                case IDC_BTN_COLOR: {
                    CHOOSECOLORW cc;
                    memset(&cc, 0, sizeof(cc));
                    cc.lStructSize = sizeof(cc);
                    cc.hwndOwner = hwnd;
                    cc.rgbResult = g_app.cfg.bg_color;
                    cc.lpCustColors = g_app.custom_colors;
                    cc.Flags = CC_FULLOPEN | CC_RGBINIT;
                    if (ChooseColorW(&cc)) {
                        g_app.cfg.bg_color = cc.rgbResult;
                        format_hex_color(cc.rgbResult, g_app.cfg.color_hex, 16);
                        SetDlgItemTextW(hwnd, IDC_EDIT_COLOR, g_app.cfg.color_hex);
                        InvalidateRect(hwnd, &g_app.swatch_rc, TRUE);
                    }
                    break;
                }
                case IDC_BTN_TEST:
                case IDM_TRAY_TEST:
                    sync_config_from_ui();
                    save_config_file(g_app.config_path, &g_app.cfg);
                    start_bsod_overlay(false);
                    break;

                case IDC_BTN_ARM:
                case IDM_TRAY_ARM:
                    toggle_arm_countdown();
                    break;

                case IDC_BTN_SAVE:
                    sync_config_from_ui();
                    register_app_hotkey();
                    if (save_config_file(g_app.config_path, &g_app.cfg)) {
                        update_status_bar();
                        MessageBoxW(hwnd, L"Settings saved to %APPDATA%\\BSOD-Surprise\\config.conf.",
                                    L"BSOD Surprise", MB_OK | MB_ICONINFORMATION);
                    }
                    break;

                case IDC_BTN_NOTEPAD:
                    sync_config_from_ui();
                    save_config_file(g_app.config_path, &g_app.cfg);
                    ShellExecuteW(hwnd, L"open", L"notepad.exe", g_app.config_path, NULL, SW_SHOWNORMAL);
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
            UnregisterHotKey(hwnd, HOTKEY_ID);
            remove_tray_icon();
            if (g_app.f_title) DeleteObject(g_app.f_title);
            if (g_app.f_cat) DeleteObject(g_app.f_cat);
            if (g_app.f_ui) DeleteObject(g_app.f_ui);
            if (g_app.f_small) DeleteObject(g_app.f_small);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

/* ---------- DPI Initialization & Entry Point ---------- */

static void enable_dpi_awareness(void) {
    HMODULE u32 = GetModuleHandleW(L"user32.dll");
    if (u32) {
        typedef BOOL(WINAPI *SetDpiCtxFn)(HANDLE);
        SetDpiCtxFn fn = (SetDpiCtxFn)(void *)GetProcAddress(u32, "SetProcessDpiAwarenessContext");
        if (fn && fn((HANDLE)(intptr_t)-4)) { /* DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2 */
            return;
        }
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
    g_app.white_brush = (HBRUSH)GetStockObject(WHITE_BRUSH);
    g_app.custom_colors[0] = RGB(0, 120, 215);
    g_app.custom_colors[1] = RGB(17, 17, 17);
    g_app.custom_colors[2] = RGB(176, 0, 32);

    HDC scr = GetDC(NULL);
    g_app.dpi = GetDeviceCaps(scr, LOGPIXELSX);
    ReleaseDC(NULL, scr);
    if (g_app.dpi <= 0) g_app.dpi = 96;

    init_config_paths();
    init_default_config(&g_app.cfg);
    load_config_file(g_app.config_path, &g_app.cfg);

    MonInfo mons[MAX_MONITORS];
    g_app.detected_monitors = collect_monitors(mons, MAX_MONITORS);

    /* Parse optional CLI arguments (for scripting, instant test, or CI smoke testing) */
    int argc = 0;
    LPWSTR *argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    bool run_now = false;
    bool run_arm = false;

    for (int i = 1; i < argc; i++) {
        if (wcscmp(argv[i], L"--version") == 0 || wcscmp(argv[i], L"-v") == 0) {
            if (AttachConsole(ATTACH_PARENT_PROCESS)) {
                FILE *out = NULL;
                freopen("CONOUT$", "w", stdout);
                (void)out;
                wprintf(L"bsod-surprise %s (Windows)\n", BSOD_VERSION_W);
            }
            if (argv) LocalFree(argv);
            return 0;
        } else if (wcscmp(argv[i], L"--now") == 0 || wcscmp(argv[i], L"test") == 0) {
            run_now = true;
            g_app.cfg.delay_sec = 0.0;
        } else if (wcscmp(argv[i], L"arm") == 0) {
            run_arm = true;
        } else if ((wcscmp(argv[i], L"--preset") == 0 || wcscmp(argv[i], L"-p") == 0) && i + 1 < argc) {
            const wchar_t *pn = argv[++i];
            for (int p = 0; p < BUILTIN_COUNT; p++) {
                if (_wcsicmp(pn, g_presets[p].name) == 0) apply_preset_defaults(&g_app.cfg, p);
            }
        } else if ((wcscmp(argv[i], L"--delay") == 0 || wcscmp(argv[i], L"-d") == 0) && i + 1 < argc) {
            g_app.cfg.delay_sec = _wtof(argv[++i]);
        } else if ((wcscmp(argv[i], L"--twist-delay") == 0 || wcscmp(argv[i], L"-t") == 0) && i + 1 < argc) {
            g_app.cfg.twist_delay_sec = _wtof(argv[++i]);
        } else if (wcscmp(argv[i], L"--style") == 0 && i + 1 < argc) {
            const wchar_t *st = argv[++i];
            if (_wcsicmp(st, L"marquee") == 0) g_app.cfg.style = STYLE_MARQUEE;
            else if (_wcsicmp(st, L"classic") == 0) g_app.cfg.style = STYLE_CLASSIC;
            else g_app.cfg.style = STYLE_REVEAL;
        } else if (wcscmp(argv[i], L"--monitors") == 0 && i + 1 < argc) {
            const wchar_t *mm = argv[++i];
            if (_wcsicmp(mm, L"mirror") == 0) g_app.cfg.monitor_mode = MON_MIRROR;
            else if (_wcsicmp(mm, L"primary") == 0) g_app.cfg.monitor_mode = MON_PRIMARY;
            else g_app.cfg.monitor_mode = MON_ALL;
        } else if (wcscmp(argv[i], L"--auto-exit") == 0 && i + 1 < argc) {
            g_app.cfg.auto_exit_sec = _wtof(argv[++i]);
        }
    }
    if (argv) LocalFree(argv);

    WNDCLASSEXW ov_wc;
    memset(&ov_wc, 0, sizeof(ov_wc));
    ov_wc.cbSize = sizeof(ov_wc);
    ov_wc.lpfnWndProc = overlay_wnd_proc;
    ov_wc.hInstance = hinst;
    ov_wc.hCursor = NULL;
    ov_wc.lpszClassName = L"BsodSurpriseOverlayClass";
    RegisterClassExW(&ov_wc);

    if (run_now || run_arm) {
        g_app.cli_headless = true;
        if (run_arm && g_app.cfg.delay_sec > 0.0) {
            Sleep((DWORD)lround(g_app.cfg.delay_sec * 1000.0));
        }
        start_bsod_overlay(run_arm ? g_app.cfg.strict_exit : false);
    } else {
        WNDCLASSEXW main_wc;
        memset(&main_wc, 0, sizeof(main_wc));
        main_wc.cbSize = sizeof(main_wc);
        main_wc.lpfnWndProc = main_wnd_proc;
        main_wc.hInstance = hinst;
        main_wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
        main_wc.hIcon = LoadIconW(NULL, IDI_INFORMATION);
        main_wc.hbrBackground = g_app.white_brush;
        main_wc.lpszClassName = L"BsodSurpriseControlPanelClass";
        RegisterClassExW(&main_wc);

        int win_w = sdp(910);
        int win_h = sdp(575);
        int sx = (GetSystemMetrics(SM_CXSCREEN) - win_w) / 2;
        int sy = (GetSystemMetrics(SM_CYSCREEN) - win_h) / 2;
        if (sx < 0) sx = 0;
        if (sy < 0) sy = 0;

        HWND hwnd = CreateWindowExW(
            0, L"BsodSurpriseControlPanelClass",
            L"Control Panel - BSOD Surprise",
            WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
            sx, sy, win_w, win_h,
            NULL, NULL, hinst, NULL);
        if (!hwnd) return 1;

        ShowWindow(hwnd, nshow);
        UpdateWindow(hwnd);
    }

    MSG m;
    while (GetMessageW(&m, NULL, 0, 0) > 0) {
        if (g_app.hwnd_main && IsDialogMessageW(g_app.hwnd_main, &m)) continue;
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    return (int)m.wParam;
}
