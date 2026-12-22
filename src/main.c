#include <cairo/cairo.h>
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <math.h>
#include <pango/pangocairo.h>
#include <poll.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <wayland-client.h>
#include <xkbcommon/xkbcommon.h>

#include "wlr-layer-shell-unstable-v1-client-protocol.h"
#include "xdg-shell-client-protocol.h"

#define BSOD_VERSION "0.0.2"
#define MAX_OUTPUTS 8
#define MAX_STR 512
#define MAX_PATH_LEN 512

typedef enum {
    STYLE_REVEAL = 0,
    STYLE_MARQUEE = 1,
    STYLE_CLASSIC = 2,
} AnimStyle;

typedef enum {
    BACKEND_AUTO = 0,
    BACKEND_LAYER = 1,
    BACKEND_XDG = 2,
} WaylandBackend;

typedef enum {
    MON_ALL = 0,     /* BSOD on primary, matching solid color cover on secondary monitors */
    MON_MIRROR = 1,  /* Full BSOD + synchronized sliding animation on EVERY monitor */
    MON_PRIMARY = 2, /* Overlay on primary monitor only */
} MonitorMode;

typedef enum {
    CMD_RUN = 0,
    CMD_TEST,
    CMD_ARM,
    CMD_TOGGLE,
    CMD_CANCEL,
    CMD_STATUS,
    CMD_PRESETS,
    CMD_INIT,
    CMD_EDIT,
    CMD_USE,
    CMD_SETUP,
    CMD_DOCTOR,
} Command;

typedef struct {
    const char *name;
    const char *desc;
    AnimStyle style;
    double twist_delay_sec;
    const char *face;
    const char *color_hex;
    const char *msg;
    const char *sub;
    const char *stopcode;
    const char *wait_text;
} BuiltinPreset;

static const BuiltinPreset g_presets[] = {
    {
        .name = "mahal",
        .desc = "Windows BSOD -> smooth slide reveal: \"Mahal mo pa ba ako?\" (default)",
        .style = STYLE_REVEAL,
        .twist_delay_sec = 3.0,
        .face = ":(",
        .color_hex = "#0078D7",
        .msg = "Mahal mo pa ba ako?",
        .sub = "Your PC is actually fine. System requires an honest answer\nbefore returning to normal operation.",
        .stopcode = "MAHAL_MO_PA_BA_AKO",
        .wait_text = "Waiting for your answer...",
    },
    {
        .name = "black",
        .desc = "Windows 11 Black Screen (#111111) -> smooth slide reveal: \"Mahal mo pa ba ako?\"",
        .style = STYLE_REVEAL,
        .twist_delay_sec = 3.0,
        .face = ":(",
        .color_hex = "#111111",
        .msg = "Mahal mo pa ba ako?",
        .sub = "Your PC is actually fine. System requires an honest answer\nbefore returning to normal operation.",
        .stopcode = "MAHAL_MO_PA_BA_AKO",
        .wait_text = "Waiting for your answer...",
    },
    {
        .name = "marquee",
        .desc = "Windows BSOD -> smooth continuous sliding ticker: \"Mahal mo pa ba ako?\"",
        .style = STYLE_MARQUEE,
        .twist_delay_sec = 3.0,
        .face = ":(",
        .color_hex = "#0078D7",
        .msg = "Mahal mo pa ba ako?",
        .sub = "",
        .stopcode = "MAHAL_MO_PA_BA_AKO",
        .wait_text = "Waiting for your answer...",
    },
    {
        .name = "lambing",
        .desc = "Windows BSOD -> smooth slide reveal: \"Pahug nga ako :(\"",
        .style = STYLE_REVEAL,
        .twist_delay_sec = 3.0,
        .face = ":(",
        .color_hex = "#0078D7",
        .msg = "Pahug nga ako :(",
        .sub = "Critical shortage of lambing detected.\nPlease hug your boyfriend immediately to continue.",
        .stopcode = "CRITICAL_LAMBING_DEFICIENCY",
        .wait_text = "Waiting for hug...",
    },
    {
        .name = "miss",
        .desc = "Windows BSOD -> smooth slide reveal: \"Miss na kita.\"",
        .style = STYLE_REVEAL,
        .twist_delay_sec = 3.0,
        .face = ":(",
        .color_hex = "#0078D7",
        .msg = "Miss na kita.",
        .sub = "System halted due to excessive missing-you levels.\nNo restart needed, just come here.",
        .stopcode = "MISS_NA_KITA_OVERFLOW",
        .wait_text = "Waiting for you...",
    },
    {
        .name = "classic",
        .desc = "Pure authentic Windows 10/11 BSOD with no twist (stalls at 99%)",
        .style = STYLE_CLASSIC,
        .twist_delay_sec = 6.0,
        .face = ":(",
        .color_hex = "#0078D7",
        .msg = "",
        .sub = "",
        .stopcode = "CRITICAL_PROCESS_DIED",
        .wait_text = "99% complete",
    },
};

#define BUILTIN_PRESET_COUNT ((int)(sizeof(g_presets) / sizeof(g_presets[0])))

#define DEFAULT_FONT_FAMILY "Segoe UI, Noto Sans, Cantarell, Liberation Sans, DejaVu Sans, Sans"
#define DEFAULT_BSOD_MSG \
    "Your PC ran into a problem and needs to restart. We're\n" \
    "just collecting some error info, and then we'll restart for\n" \
    "you."
#define DEFAULT_URL_TEXT \
    "For more information about this issue and possible fixes, visit https://www.windows.com/stopcode"
#define DEFAULT_SUPPORT_TEXT \
    "If you call a support person, give them this info:"
#define DEFAULT_INITIAL_STOPCODE "CRITICAL_PROCESS_DIED"

typedef struct {
    Command cmd;
    WaylandBackend backend;
    MonitorMode monitor_mode;
    double delay_sec;
    double twist_delay_sec;
    double marquee_speed;
    double auto_exit_sec;
    AnimStyle style;
    bool strict_exit;
    bool strict_explicit;
    bool delay_explicit;

    double bg_r;
    double bg_g;
    double bg_b;

    char preset_name[64];
    char config_path[MAX_PATH_LEN];
    char font_family[160];
    char face[32];
    char color_hex[16];
    char bsod_msg[MAX_STR];
    char url_text[MAX_STR];
    char support_text[256];
    char initial_stopcode[128];
    char msg[MAX_STR];
    char sub[MAX_STR];
    char stopcode[128];
    char wait_text[128];
} Config;

typedef struct {
    struct wl_buffer *wl_buf;
    void *data;
    size_t size;
    int width;
    int height;
    int stride;
    bool busy;
    bool bg_copied;
} ShmBuffer;

typedef struct {
    int x;
    int y;
    int w;
    int h;
} Rect;

struct App;

typedef struct OutputSurface {
    struct App *app;
    struct wl_output *wl_output;
    uint32_t wl_name;
    int32_t scale;
    int32_t mode_w;
    int32_t mode_h;

    struct wl_surface *surface;
    struct zwlr_layer_surface_v1 *layer_surface;
    struct xdg_surface *xdg_surface;
    struct xdg_toplevel *xdg_toplevel;
    struct wl_callback *frame_cb;

    int pending_xdg_w;
    int pending_xdg_h;
    int logical_w;
    int logical_h;
    int phys_w;
    int phys_h;
    bool configured;
    bool is_primary;
    bool show_content;
    bool assets_ready;
    bool full_damage;

    ShmBuffer buffers[2];

    /* Pre-rendered text bitmaps for zero-Pango 60fps sliding animation */
    cairo_surface_t *tex_win_msg;
    cairo_surface_t *tex_twist_msg;
    cairo_surface_t *tex_win_stop;
    cairo_surface_t *tex_twist_stop;
    cairo_surface_t *tex_wait_prog;
    cairo_surface_t *tex_prog_cache;
    int cached_pct;

    /* Dynamically measured layout metrics (physical pixels) -- overlap-proof */
    double layout_scale;
    int x0;
    int content_w;
    int y_sad;
    int qr_y;
    int qr_size;
    int info_x;
    int info_w;
    int sup_y;
    Rect rect_msg;
    Rect rect_prog;
    Rect rect_stop;
    int marquee_unit_w;
} OutputSurface;

typedef struct App {
    Config cfg;

    struct wl_display *display;
    struct wl_registry *registry;
    struct wl_compositor *compositor;
    struct wl_shm *shm;
    struct zwlr_layer_shell_v1 *layer_shell;
    struct xdg_wm_base *xdg_wm_base;
    struct wl_seat *seat;
    struct wl_keyboard *keyboard;
    struct wl_pointer *pointer;

    struct xkb_context *xkb_ctx;
    struct xkb_keymap *xkb_keymap;
    struct xkb_state *xkb_state;

    OutputSurface outputs[MAX_OUTPUTS];
    int output_count;
    bool primary_assigned;
    bool using_xdg_fallback;

    double start_time;
    bool running;
    int esc_taps;
    double last_esc_time;
    double mash_times[8];
    int mash_head;
    int mash_count;
    char pid_path[MAX_PATH_LEN];
    bool owns_pidfile;
} App;

static volatile sig_atomic_t g_signal_quit = 0;

static void handle_signal(int sig) {
    (void)sig;
    g_signal_quit = 1;
}

static double now_monotonic(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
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

static void copy_unescaped(char *dst, size_t dst_len, const char *src) {
    if (!dst || dst_len == 0) return;
    if (!src) {
        dst[0] = '\0';
        return;
    }
    size_t j = 0;
    for (size_t i = 0; src[i] != '\0' && j + 1 < dst_len; i++) {
        if (src[i] == '\\' && src[i + 1] == 'n') {
            dst[j++] = '\n';
            i++;
        } else {
            dst[j++] = src[i];
        }
    }
    dst[j] = '\0';
}

static bool parse_hex_color(const char *hex, double *r, double *g, double *b) {
    if (!hex) return false;
    if (hex[0] == '#') hex++;
    if (strlen(hex) != 6) return false;
    char *end = NULL;
    unsigned long v = strtoul(hex, &end, 16);
    if (!end || *end != '\0') return false;
    *r = (double)((v >> 16) & 0xFFU) / 255.0;
    *g = (double)((v >> 8) & 0xFFU) / 255.0;
    *b = (double)(v & 0xFFU) / 255.0;
    return true;
}

static bool parse_style_str(const char *s, AnimStyle *out) {
    if (!s) return false;
    if (strcmp(s, "reveal") == 0) { *out = STYLE_REVEAL; return true; }
    if (strcmp(s, "marquee") == 0) { *out = STYLE_MARQUEE; return true; }
    if (strcmp(s, "classic") == 0) { *out = STYLE_CLASSIC; return true; }
    return false;
}

static const char *style_to_str(AnimStyle st) {
    switch (st) {
        case STYLE_MARQUEE: return "marquee";
        case STYLE_CLASSIC: return "classic";
        default: return "reveal";
    }
}

static bool parse_monitor_mode(const char *s, MonitorMode *out) {
    if (!s) return false;
    if (strcmp(s, "all") == 0) { *out = MON_ALL; return true; }
    if (strcmp(s, "mirror") == 0) { *out = MON_MIRROR; return true; }
    if (strcmp(s, "primary") == 0) { *out = MON_PRIMARY; return true; }
    return false;
}

static const char *monitor_mode_to_str(MonitorMode m) {
    switch (m) {
        case MON_MIRROR: return "mirror";
        case MON_PRIMARY: return "primary";
        default: return "all";
    }
}

/* ---------- XDG Base Directory Paths ---------- */

static void get_xdg_config_dir(char *buf, size_t len) {
    const char *xdg = getenv("XDG_CONFIG_HOME");
    if (xdg && xdg[0] == '/') {
        snprintf(buf, len, "%.420s/bsod-surprise", xdg);
        return;
    }
    const char *home = getenv("HOME");
    if (!home || home[0] == '\0') home = "/tmp";
    snprintf(buf, len, "%.420s/.config/bsod-surprise", home);
}

static void get_default_config_path(char *buf, size_t len) {
    char dir[MAX_PATH_LEN];
    get_xdg_config_dir(dir, sizeof(dir));
    snprintf(buf, len, "%.460s/config.conf", dir);
}

static void get_presets_dir(char *buf, size_t len) {
    char dir[MAX_PATH_LEN];
    get_xdg_config_dir(dir, sizeof(dir));
    snprintf(buf, len, "%.460s/presets", dir);
}

static void get_pid_path(char *buf, size_t len) {
    const char *rt = getenv("XDG_RUNTIME_DIR");
    if (rt && rt[0] == '/') {
        snprintf(buf, len, "%.460s/bsod-surprise.pid", rt);
    } else {
        snprintf(buf, len, "/tmp/bsod-surprise-%u.pid", (unsigned)getuid());
    }
}

static bool mkdir_p(const char *path, mode_t mode) {
    char tmp[MAX_PATH_LEN];
    snprintf(tmp, sizeof(tmp), "%s", path);
    size_t n = strlen(tmp);
    if (n == 0) return false;
    if (tmp[n - 1] == '/') tmp[n - 1] = '\0';
    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = '\0';
            if (mkdir(tmp, mode) != 0 && errno != EEXIST) return false;
            *p = '/';
        }
    }
    return (mkdir(tmp, mode) == 0 || errno == EEXIST);
}

static bool file_exists(const char *path) {
    struct stat st;
    return stat(path, &st) == 0;
}

/* ---------- Presets & Key-Value Config File Loader ---------- */

static void apply_builtin_preset(Config *cfg, const BuiltinPreset *p) {
    snprintf(cfg->preset_name, sizeof(cfg->preset_name), "%s", p->name);
    cfg->style = p->style;
    cfg->twist_delay_sec = p->twist_delay_sec;
    snprintf(cfg->face, sizeof(cfg->face), "%s", p->face);
    snprintf(cfg->color_hex, sizeof(cfg->color_hex), "%s", p->color_hex);
    parse_hex_color(p->color_hex, &cfg->bg_r, &cfg->bg_g, &cfg->bg_b);
    copy_unescaped(cfg->msg, sizeof(cfg->msg), p->msg);
    copy_unescaped(cfg->sub, sizeof(cfg->sub), p->sub);
    snprintf(cfg->stopcode, sizeof(cfg->stopcode), "%s", p->stopcode);
    snprintf(cfg->wait_text, sizeof(cfg->wait_text), "%s", p->wait_text);
}

static const BuiltinPreset *find_builtin_preset(const char *name) {
    for (int i = 0; i < BUILTIN_PRESET_COUNT; i++) {
        if (strcmp(g_presets[i].name, name) == 0) return &g_presets[i];
    }
    return NULL;
}

static bool load_kv_file(const char *path, Config *cfg, bool allow_preset_ref);

static bool apply_preset_by_name(Config *cfg, const char *name) {
    char pdir[MAX_PATH_LEN];
    char ppath[MAX_PATH_LEN];
    get_presets_dir(pdir, sizeof(pdir));
    snprintf(ppath, sizeof(ppath), "%.400s/%.80s.conf", pdir, name);

    const BuiltinPreset *bp = find_builtin_preset(name);
    if (bp) {
        apply_builtin_preset(cfg, bp);
    }
    if (file_exists(ppath)) {
        snprintf(cfg->preset_name, sizeof(cfg->preset_name), "%s", name);
        return load_kv_file(ppath, cfg, false);
    }
    return bp != NULL;
}

static char *trim_whitespace(char *s) {
    while (*s && isspace((unsigned char)*s)) s++;
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) {
        s[--len] = '\0';
    }
    return s;
}

static void strip_quotes(char *s) {
    size_t len = strlen(s);
    if (len >= 2 && ((s[0] == '"' && s[len - 1] == '"') ||
                     (s[0] == '\'' && s[len - 1] == '\''))) {
        memmove(s, s + 1, len - 2);
        s[len - 2] = '\0';
    }
}

static bool load_kv_file(const char *path, Config *cfg, bool allow_preset_ref) {
    FILE *f = fopen(path, "r");
    if (!f) return false;

    char line[1024];
    while (fgets(line, sizeof(line), f)) {
        char *s = trim_whitespace(line);
        if (s[0] == '\0' || s[0] == '#' || s[0] == ';') continue;

        char *eq = strchr(s, '=');
        if (!eq) continue;
        *eq = '\0';

        char *key = trim_whitespace(s);
        char *val = trim_whitespace(eq + 1);
        strip_quotes(val);

        if (allow_preset_ref && strcmp(key, "preset") == 0 && val[0] != '\0') {
            apply_preset_by_name(cfg, val);
        } else if (strcmp(key, "delay") == 0) {
            cfg->delay_sec = atof(val);
            if (cfg->delay_sec < 0.0) cfg->delay_sec = 0.0;
        } else if (strcmp(key, "twist_delay") == 0) {
            cfg->twist_delay_sec = atof(val);
            if (cfg->twist_delay_sec < 0.0) cfg->twist_delay_sec = 0.0;
        } else if (strcmp(key, "marquee_speed") == 0) {
            double sp = atof(val);
            if (sp >= 10.0 && sp <= 2000.0) cfg->marquee_speed = sp;
        } else if (strcmp(key, "style") == 0) {
            AnimStyle st;
            if (parse_style_str(val, &st)) cfg->style = st;
        } else if (strcmp(key, "monitors") == 0) {
            MonitorMode mm;
            if (parse_monitor_mode(val, &mm)) cfg->monitor_mode = mm;
        } else if (strcmp(key, "font") == 0 && val[0] != '\0') {
            snprintf(cfg->font_family, sizeof(cfg->font_family), "%s", val);
        } else if (strcmp(key, "face") == 0) {
            snprintf(cfg->face, sizeof(cfg->face), "%s", val);
        } else if (strcmp(key, "bsod_msg") == 0) {
            copy_unescaped(cfg->bsod_msg, sizeof(cfg->bsod_msg), val);
        } else if (strcmp(key, "url_text") == 0) {
            copy_unescaped(cfg->url_text, sizeof(cfg->url_text), val);
        } else if (strcmp(key, "support_text") == 0) {
            copy_unescaped(cfg->support_text, sizeof(cfg->support_text), val);
        } else if (strcmp(key, "initial_stopcode") == 0) {
            snprintf(cfg->initial_stopcode, sizeof(cfg->initial_stopcode), "%s", val);
        } else if (strcmp(key, "msg") == 0) {
            copy_unescaped(cfg->msg, sizeof(cfg->msg), val);
        } else if (strcmp(key, "sub") == 0) {
            copy_unescaped(cfg->sub, sizeof(cfg->sub), val);
        } else if (strcmp(key, "stopcode") == 0) {
            snprintf(cfg->stopcode, sizeof(cfg->stopcode), "%s", val);
        } else if (strcmp(key, "wait_text") == 0) {
            snprintf(cfg->wait_text, sizeof(cfg->wait_text), "%s", val);
        } else if (strcmp(key, "color") == 0) {
            double r, g, b;
            if (parse_hex_color(val, &r, &g, &b)) {
                snprintf(cfg->color_hex, sizeof(cfg->color_hex), "%s", val);
                cfg->bg_r = r;
                cfg->bg_g = g;
                cfg->bg_b = b;
            }
        } else if (strcmp(key, "strict") == 0) {
            cfg->strict_exit = (strcmp(val, "true") == 0 || strcmp(val, "1") == 0 || strcmp(val, "yes") == 0);
            cfg->strict_explicit = true;
        }
    }

    fclose(f);
    return true;
}

static bool write_starter_config(const char *path, const char *preset_name) {
    char dir[MAX_PATH_LEN];
    get_xdg_config_dir(dir, sizeof(dir));
    if (!mkdir_p(dir, 0755)) return false;

    char pdir[MAX_PATH_LEN];
    get_presets_dir(pdir, sizeof(pdir));
    mkdir_p(pdir, 0755);

    FILE *f = fopen(path, "w");
    if (!f) return false;
    fprintf(f,
        "# bsod-surprise user configuration (XDG Base Directory standard)\n"
        "# Priority: CLI flags > this file > active preset > built-in defaults\n"
        "# Run `bsod-surprise presets` to list built-in and custom presets.\n"
        "\n"
        "# Active preset (mahal, marquee, lambing, miss, classic, or custom name in presets/)\n"
        "preset = %s\n"
        "\n"
        "# Default countdown seconds for `bsod-surprise arm` and `bsod-surprise toggle`\n"
        "delay = 60\n"
        "\n"
        "# Seconds of authentic Windows BSOD before the sliding twist kicks in\n"
        "twist_delay = 3.0\n"
        "\n"
        "# Every visual and text element is editable. Uncomment any key to override:\n"
        "# style = reveal          # reveal | marquee | classic\n"
        "# monitors = all          # all (BSOD+cover) | mirror (BSOD on all) | primary\n"
        "# marquee_speed = 155     # pixels/sec for marquee style\n"
        "# font = Segoe UI, Noto Sans, Cantarell, Liberation Sans, DejaVu Sans, Sans\n"
        "# face = :(\n"
        "# color = #0078D7         # #0078D7 (Win10/11 Blue) | #111111 (Win11 Black)\n"
        "# msg = Mahal mo pa ba ako?\n"
        "# sub = Your PC is actually fine. System requires an honest answer\\nbefore returning to normal operation.\n"
        "# stopcode = MAHAL_MO_PA_BA_AKO\n"
        "# wait_text = Waiting for your answer...\n"
        "# bsod_msg = Your PC ran into a problem and needs to restart. We're\\njust collecting some error info, and then we'll restart for\\nyou.\n"
        "# initial_stopcode = CRITICAL_PROCESS_DIED\n"
        "# url_text = For more information about this issue and possible fixes, visit https://www.windows.com/stopcode\n"
        "# support_text = If you call a support person, give them this info:\n"
        "# strict = true           # require Ctrl+Q or triple-Esc when armed\n",
        preset_name ? preset_name : "mahal");
    fclose(f);
    return true;
}

static bool write_starter_preset(const char *path, const char *name) {
    char pdir[MAX_PATH_LEN];
    get_presets_dir(pdir, sizeof(pdir));
    if (!mkdir_p(pdir, 0755)) return false;

    FILE *f = fopen(path, "w");
    if (!f) return false;
    fprintf(f,
        "# Custom preset: %s\n"
        "# Preview: bsod-surprise test %s\n"
        "# Set as default: bsod-surprise use %s\n"
        "\n"
        "style = reveal\n"
        "twist_delay = 3.0\n"
        "face = :(\n"
        "color = #0078D7\n"
        "msg = Mahal mo pa ba ako?\n"
        "sub = Your PC is actually fine. System requires an honest answer\\nbefore returning to normal operation.\n"
        "stopcode = MAHAL_MO_PA_BA_AKO\n"
        "wait_text = Waiting for your answer...\n",
        name, name, name);
    fclose(f);
    return true;
}

static bool update_config_preset(const char *path, const char *preset_name) {
    if (!file_exists(path)) {
        return write_starter_config(path, preset_name);
    }

    FILE *in = fopen(path, "r");
    if (!in) return false;

    char tmp_path[MAX_PATH_LEN + 16];
    snprintf(tmp_path, sizeof(tmp_path), "%.500s.tmp", path);
    FILE *out = fopen(tmp_path, "w");
    if (!out) {
        fclose(in);
        return false;
    }

    bool replaced = false;
    char line[1024];
    while (fgets(line, sizeof(line), in)) {
        char copy[1024];
        snprintf(copy, sizeof(copy), "%s", line);
        char *s = trim_whitespace(copy);
        if (strncmp(s, "preset", 6) == 0 && (s[6] == ' ' || s[6] == '\t' || s[6] == '=')) {
            fprintf(out, "preset = %s\n", preset_name);
            replaced = true;
        } else {
            fputs(line, out);
        }
    }
    if (!replaced) {
        fprintf(out, "\npreset = %s\n", preset_name);
    }

    fclose(in);
    fclose(out);
    return rename(tmp_path, path) == 0;
}

/* ---------- PID file management ---------- */

static pid_t read_running_pid(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) return -1;
    long pid_val = -1;
    if (fscanf(f, "%ld", &pid_val) != 1 || pid_val <= 1) {
        fclose(f);
        return -1;
    }
    fclose(f);
    if (kill((pid_t)pid_val, 0) == 0) {
        return (pid_t)pid_val;
    }
    unlink(path);
    return -1;
}

static bool write_pidfile(const char *path) {
    FILE *f = fopen(path, "w");
    if (!f) return false;
    fprintf(f, "%ld\n", (long)getpid());
    fclose(f);
    return true;
}

/* ---------- SHM Buffer Helpers ---------- */

static void wl_buffer_release(void *data, struct wl_buffer *wl_buffer) {
    (void)wl_buffer;
    ShmBuffer *buf = (ShmBuffer *)data;
    buf->busy = false;
}

static const struct wl_buffer_listener g_buffer_listener = {
    .release = wl_buffer_release,
};

static void destroy_shm_buffer(ShmBuffer *buf) {
    if (buf->wl_buf) {
        wl_buffer_destroy(buf->wl_buf);
        buf->wl_buf = NULL;
    }
    if (buf->data && buf->data != MAP_FAILED) {
        munmap(buf->data, buf->size);
        buf->data = NULL;
    }
    buf->size = 0;
    buf->width = 0;
    buf->height = 0;
    buf->stride = 0;
    buf->busy = false;
    buf->bg_copied = false;
}

static bool create_shm_buffer(struct wl_shm *shm, ShmBuffer *buf, int width, int height) {
    if (buf->wl_buf && buf->width == width && buf->height == height) {
        return true;
    }
    destroy_shm_buffer(buf);

    int stride = width * 4;
    size_t size = (size_t)stride * (size_t)height;

    int fd = memfd_create("bsod-shm", MFD_CLOEXEC);
    if (fd < 0) {
        perror("memfd_create");
        return false;
    }
    if (ftruncate(fd, (off_t)size) < 0) {
        perror("ftruncate");
        close(fd);
        return false;
    }

    void *data = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (data == MAP_FAILED) {
        perror("mmap");
        close(fd);
        return false;
    }

    struct wl_shm_pool *pool = wl_shm_create_pool(shm, fd, (int32_t)size);
    close(fd);
    if (!pool) {
        munmap(data, size);
        return false;
    }

    struct wl_buffer *wl_buf = wl_shm_pool_create_buffer(
        pool, 0, width, height, stride, WL_SHM_FORMAT_XRGB8888);
    wl_shm_pool_destroy(pool);
    if (!wl_buf) {
        munmap(data, size);
        return false;
    }

    wl_buffer_add_listener(wl_buf, &g_buffer_listener, buf);
    buf->wl_buf = wl_buf;
    buf->data = data;
    buf->size = size;
    buf->width = width;
    buf->height = height;
    buf->stride = stride;
    buf->busy = false;
    buf->bg_copied = false;
    return true;
}

static ShmBuffer *acquire_free_buffer(OutputSurface *os) {
    for (int i = 0; i < 2; i++) {
        if (!os->buffers[i].busy) {
            if (!create_shm_buffer(os->app->shm, &os->buffers[i], os->phys_w, os->phys_h)) {
                return NULL;
            }
            return &os->buffers[i];
        }
    }
    return NULL;
}

/* ---------- Exact-Pixel Pango Layout & Measurement Helpers ---------- */

static void apply_cr_font_options(cairo_t *cr) {
    cairo_font_options_t *fo = cairo_font_options_create();
    cairo_font_options_set_antialias(fo, CAIRO_ANTIALIAS_GRAY);
    cairo_font_options_set_hint_style(fo, CAIRO_HINT_STYLE_SLIGHT);
    cairo_set_font_options(cr, fo);
    cairo_font_options_destroy(fo);
}

static PangoLayout *make_px_layout(
    cairo_t *cr,
    const char *font_family,
    PangoWeight weight,
    double size_px,
    int max_width_px,
    double line_spacing_factor)
{
    PangoLayout *layout = pango_cairo_create_layout(cr);
    PangoFontDescription *desc = pango_font_description_new();
    pango_font_description_set_family(desc, font_family && font_family[0] ? font_family : "Sans");
    pango_font_description_set_weight(desc, weight);
    if (size_px < 8.0) size_px = 8.0;
    pango_font_description_set_absolute_size(desc, size_px * PANGO_SCALE);
    pango_layout_set_font_description(layout, desc);
    pango_font_description_free(desc);

    if (max_width_px > 0) {
        pango_layout_set_width(layout, max_width_px * PANGO_SCALE);
        pango_layout_set_wrap(layout, PANGO_WRAP_WORD_CHAR);
    }
    if (line_spacing_factor > 0.0) {
        pango_layout_set_line_spacing(layout, (float)line_spacing_factor);
    }
    return layout;
}

static void measure_px_text(
    const char *font_family,
    PangoWeight weight,
    double size_px,
    int max_width_px,
    double line_spacing_factor,
    const char *text,
    int *out_w,
    int *out_h)
{
    cairo_surface_t *tmp = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 4, 4);
    cairo_t *cr = cairo_create(tmp);
    apply_cr_font_options(cr);
    PangoLayout *layout = make_px_layout(cr, font_family, weight, size_px, max_width_px, line_spacing_factor);
    pango_layout_set_text(layout, text ? text : "", -1);
    int tw = 0, th = 0;
    pango_layout_get_pixel_size(layout, &tw, &th);
    if (out_w) *out_w = tw;
    if (out_h) *out_h = th;
    g_object_unref(layout);
    cairo_destroy(cr);
    cairo_surface_destroy(tmp);
}

static cairo_surface_t *prerender_text_box(
    int w, int h,
    const char *font_family,
    PangoWeight weight,
    double size_px,
    const char *text,
    double line_spacing_factor,
    int max_width_px)
{
    if (w < 1) w = 1;
    if (h < 1) h = 1;
    cairo_surface_t *surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
    cairo_t *cr = cairo_create(surf);

    cairo_set_operator(cr, CAIRO_OPERATOR_CLEAR);
    cairo_paint(cr);
    cairo_set_operator(cr, CAIRO_OPERATOR_OVER);
    apply_cr_font_options(cr);

    PangoLayout *layout = make_px_layout(cr, font_family, weight, size_px, max_width_px, line_spacing_factor);
    pango_layout_set_text(layout, text ? text : "", -1);

    cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
    cairo_move_to(cr, 0.0, 0.0);
    pango_cairo_show_layout(cr, layout);

    g_object_unref(layout);
    cairo_destroy(cr);
    return surf;
}

static int measure_twist_block_height(
    const char *font_family, int w, double s, const char *headline, const char *subtitle)
{
    int hh = 0;
    measure_px_text(font_family, PANGO_WEIGHT_NORMAL, 52.0 * s, w, 1.15, headline, NULL, &hh);
    int total = hh;
    if (subtitle && subtitle[0] != '\0') {
        int sh = 0;
        measure_px_text(font_family, PANGO_WEIGHT_LIGHT, 26.0 * s, w, 1.32, subtitle, NULL, &sh);
        total += (int)lround(14.0 * s) + sh;
    }
    return total;
}

static cairo_surface_t *prerender_twist_block(
    const char *font_family, int w, int h, double s, const char *headline, const char *subtitle)
{
    if (w < 1) w = 1;
    if (h < 1) h = 1;
    cairo_surface_t *surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
    cairo_t *cr = cairo_create(surf);

    cairo_set_operator(cr, CAIRO_OPERATOR_CLEAR);
    cairo_paint(cr);
    cairo_set_operator(cr, CAIRO_OPERATOR_OVER);
    apply_cr_font_options(cr);

    PangoLayout *l_head = make_px_layout(cr, font_family, PANGO_WEIGHT_NORMAL, 52.0 * s, w, 1.15);
    pango_layout_set_text(l_head, headline ? headline : "", -1);
    int head_w = 0, head_h = 0;
    pango_layout_get_pixel_size(l_head, &head_w, &head_h);

    cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
    cairo_move_to(cr, 0.0, 0.0);
    pango_cairo_show_layout(cr, l_head);
    g_object_unref(l_head);

    if (subtitle && subtitle[0] != '\0') {
        PangoLayout *l_sub = make_px_layout(cr, font_family, PANGO_WEIGHT_LIGHT, 26.0 * s, w, 1.32);
        pango_layout_set_text(l_sub, subtitle, -1);

        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.94);
        cairo_move_to(cr, 0.0, (double)head_h + lround(14.0 * s));
        pango_cairo_show_layout(cr, l_sub);
        g_object_unref(l_sub);
    }

    cairo_destroy(cr);
    return surf;
}

static cairo_surface_t *prerender_marquee_unit(
    const char *font_family, double s, const char *headline, int *out_unit_w, int height)
{
    char text[600];
    snprintf(text, sizeof(text), "%s     /     ", headline);

    int tw = 0, th = 0;
    measure_px_text(font_family, PANGO_WEIGHT_NORMAL, 56.0 * s, 0, 1.0, text, &tw, &th);
    if (tw < 64) tw = 64;
    *out_unit_w = tw;

    cairo_surface_t *surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, tw, height);
    cairo_t *cr = cairo_create(surf);
    cairo_set_operator(cr, CAIRO_OPERATOR_CLEAR);
    cairo_paint(cr);
    cairo_set_operator(cr, CAIRO_OPERATOR_OVER);
    apply_cr_font_options(cr);

    PangoLayout *layout = make_px_layout(cr, font_family, PANGO_WEIGHT_NORMAL, 56.0 * s, 0, 1.0);
    pango_layout_set_text(layout, text, -1);
    cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
    double y_off = ((double)height - (double)th) * 0.42;
    if (y_off < 0.0) y_off = 0.0;
    cairo_move_to(cr, 0.0, y_off);
    pango_cairo_show_layout(cr, layout);

    g_object_unref(layout);
    cairo_destroy(cr);
    return surf;
}

/* Authentic Windows 10/11-style 25x25 QR matrix (Version 2 layout) */
static void draw_bsod_qr(cairo_t *cr, double x, double y, double size, double r_col, double g_col, double b_col) {
    const int N = 25;
    uint8_t m[25][25];
    memset(m, 0, sizeof(m));

    int fx[3] = {0, N - 7, 0};
    int fy[3] = {0, 0, N - 7};
    for (int f = 0; f < 3; f++) {
        for (int r = 0; r < 7; r++) {
            for (int c = 0; c < 7; c++) {
                bool dark = (r == 0 || r == 6 || c == 0 || c == 6 ||
                             (r >= 2 && r <= 4 && c >= 2 && c <= 4));
                m[fy[f] + r][fx[f] + c] = dark ? 1 : 0;
            }
        }
    }

    for (int r = -2; r <= 2; r++) {
        for (int c = -2; c <= 2; c++) {
            bool dark = (abs(r) == 2 || abs(c) == 2 || (r == 0 && c == 0));
            m[18 + r][18 + c] = dark ? 1 : 0;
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
            bool reserved =
                (r < 8 && c < 8) ||
                (r < 8 && c >= N - 8) ||
                (r >= N - 8 && c < 8) ||
                (r == 6 || c == 6) ||
                (r >= 16 && r <= 20 && c >= 16 && c <= 20);
            if (reserved) continue;
            seed = seed * 1664525U + 1013904223U;
            m[r][c] = ((seed >> 24) & 1U) ? 1 : 0;
        }
    }

    cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
    cairo_rectangle(cr, x, y, size, size);
    cairo_fill(cr);

    double pad = floor(size * 0.08);
    double inner = size - 2.0 * pad;
    double cell = inner / (double)N;

    cairo_set_source_rgb(cr, r_col, g_col, b_col);
    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            if (m[r][c]) {
                double rx = x + pad + c * cell;
                double ry = y + pad + r * cell;
                cairo_rectangle(cr, floor(rx), floor(ry),
                                ceil(rx + cell) - floor(rx),
                                ceil(ry + cell) - floor(ry));
            }
        }
    }
    cairo_fill(cr);
}

static void free_output_textures(OutputSurface *os) {
    if (os->tex_win_msg) { cairo_surface_destroy(os->tex_win_msg); os->tex_win_msg = NULL; }
    if (os->tex_twist_msg) { cairo_surface_destroy(os->tex_twist_msg); os->tex_twist_msg = NULL; }
    if (os->tex_win_stop) { cairo_surface_destroy(os->tex_win_stop); os->tex_win_stop = NULL; }
    if (os->tex_twist_stop) { cairo_surface_destroy(os->tex_twist_stop); os->tex_twist_stop = NULL; }
    if (os->tex_wait_prog) { cairo_surface_destroy(os->tex_wait_prog); os->tex_wait_prog = NULL; }
    if (os->tex_prog_cache) { cairo_surface_destroy(os->tex_prog_cache); os->tex_prog_cache = NULL; }
    os->cached_pct = -1;
    os->assets_ready = false;
    os->buffers[0].bg_copied = false;
    os->buffers[1].bg_copied = false;
}

static void paint_static_bsod(OutputSurface *os, cairo_surface_t *target) {
    Config *cfg = &os->app->cfg;
    double s = os->layout_scale;

    cairo_t *cr = cairo_create(target);
    cairo_set_source_rgb(cr, cfg->bg_r, cfg->bg_g, cfg->bg_b);
    cairo_paint(cr);

    if (!os->show_content) {
        cairo_destroy(cr);
        return;
    }

    apply_cr_font_options(cr);

    {
        PangoLayout *layout = make_px_layout(cr, cfg->font_family, PANGO_WEIGHT_LIGHT, 142.0 * s, 0, 1.0);
        pango_layout_set_text(layout, cfg->face, -1);
        cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
        cairo_move_to(cr, (double)os->x0, (double)os->y_sad);
        pango_cairo_show_layout(cr, layout);
        g_object_unref(layout);
    }

    draw_bsod_qr(cr, (double)os->x0, (double)os->qr_y, (double)os->qr_size,
                 cfg->bg_r, cfg->bg_g, cfg->bg_b);

    {
        PangoLayout *l1 = make_px_layout(cr, cfg->font_family, PANGO_WEIGHT_LIGHT, 19.0 * s, os->info_w, 1.28);
        pango_layout_set_text(l1, cfg->url_text, -1);
        cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
        cairo_move_to(cr, (double)os->info_x, (double)os->qr_y - 2.0 * s);
        pango_cairo_show_layout(cr, l1);
        g_object_unref(l1);

        PangoLayout *l2 = make_px_layout(cr, cfg->font_family, PANGO_WEIGHT_LIGHT, 16.5 * s, os->info_w, 1.2);
        pango_layout_set_text(l2, cfg->support_text, -1);
        cairo_move_to(cr, (double)os->info_x, (double)os->sup_y);
        pango_cairo_show_layout(cr, l2);
        g_object_unref(l2);
    }

    cairo_destroy(cr);
}

static void prepare_output_assets(OutputSurface *os) {
    free_output_textures(os);

    Config *cfg = &os->app->cfg;
    int W = os->phys_w;
    int H = os->phys_h;
    double s = (double)H / 1080.0;
    os->layout_scale = s;

    if (!os->show_content) {
        os->assets_ready = true;
        os->full_damage = true;
        return;
    }

    int x0 = (int)lround((double)W * 0.115);
    if (x0 < (int)lround(60.0 * s)) x0 = (int)lround(60.0 * s);
    int content_w = (int)lround(1060.0 * s);
    if (x0 + content_w > W - (int)lround(60.0 * s)) {
        content_w = W - x0 - (int)lround(60.0 * s);
    }
    if (content_w < 320) content_w = 320;

    os->x0 = x0;
    os->content_w = content_w;

    int sad_h = 0;
    measure_px_text(cfg->font_family, PANGO_WEIGHT_LIGHT, 142.0 * s, 0, 1.0, cfg->face, NULL, &sad_h);

    int win_msg_h = 0;
    measure_px_text(cfg->font_family, PANGO_WEIGHT_LIGHT, 30.0 * s, content_w, 1.38, cfg->bsod_msg, NULL, &win_msg_h);

    int twist_msg_h = 0;
    if (cfg->style == STYLE_MARQUEE) {
        measure_px_text(cfg->font_family, PANGO_WEIGHT_NORMAL, 56.0 * s, 0, 1.0, cfg->msg, NULL, &twist_msg_h);
        twist_msg_h += (int)lround(28.0 * s);
    } else if (cfg->style == STYLE_REVEAL) {
        twist_msg_h = measure_twist_block_height(cfg->font_family, content_w, s, cfg->msg, cfg->sub);
    }

    int msg_h = (win_msg_h > twist_msg_h ? win_msg_h : twist_msg_h) + (int)lround(18.0 * s);

    int prog_h1 = 0, prog_h2 = 0;
    measure_px_text(cfg->font_family, PANGO_WEIGHT_LIGHT, 30.0 * s, content_w, 1.0, "100% complete", NULL, &prog_h1);
    measure_px_text(cfg->font_family, PANGO_WEIGHT_LIGHT, 30.0 * s, content_w, 1.0, cfg->wait_text, NULL, &prog_h2);
    int prog_h = (prog_h1 > prog_h2 ? prog_h1 : prog_h2) + (int)lround(12.0 * s);

    int qr_size = (int)lround(118.0 * s);
    int info_x = x0 + qr_size + (int)lround(24.0 * s);
    int info_w = content_w - (info_x - x0);
    if (info_w < 240) info_w = 240;

    int url_h = 0, sup_h = 0, stop_h1 = 0, stop_h2 = 0;
    measure_px_text(cfg->font_family, PANGO_WEIGHT_LIGHT, 19.0 * s, info_w, 1.28, cfg->url_text, NULL, &url_h);
    measure_px_text(cfg->font_family, PANGO_WEIGHT_LIGHT, 16.5 * s, info_w, 1.2, cfg->support_text, NULL, &sup_h);

    char win_stop_buf[256];
    char twist_stop_buf[256];
    snprintf(win_stop_buf, sizeof(win_stop_buf), "Stop code: %s", cfg->initial_stopcode);
    snprintf(twist_stop_buf, sizeof(twist_stop_buf), "Stop code: %s", cfg->stopcode);
    measure_px_text(cfg->font_family, PANGO_WEIGHT_LIGHT, 16.5 * s, info_w, 1.15, win_stop_buf, NULL, &stop_h1);
    measure_px_text(cfg->font_family, PANGO_WEIGHT_LIGHT, 16.5 * s, info_w, 1.15, twist_stop_buf, NULL, &stop_h2);
    int stop_h = (stop_h1 > stop_h2 ? stop_h1 : stop_h2) + (int)lround(10.0 * s);

    int gap_sad_msg  = (int)lround(26.0 * s);
    int gap_msg_prog = (int)lround(26.0 * s);
    int gap_prog_qr  = (int)lround(44.0 * s);
    int gap_url_sup  = (int)lround(20.0 * s);
    int gap_sup_stop = (int)lround(8.0 * s);

    int info_block_h = url_h + gap_url_sup + sup_h + gap_sup_stop + stop_h;
    int bottom_h = info_block_h > qr_size ? info_block_h : qr_size;
    int total_h = sad_h + gap_sad_msg + msg_h + gap_msg_prog + prog_h + gap_prog_qr + bottom_h;

    int y_sad = (int)lround(145.0 * s);
    if (y_sad + total_h > H - (int)lround(48.0 * s)) {
        y_sad = (H - total_h) / 2;
        if (y_sad < (int)lround(24.0 * s)) y_sad = (int)lround(24.0 * s);
    }

    os->y_sad = y_sad;
    os->rect_msg = (Rect){
        .x = x0,
        .y = y_sad + sad_h + gap_sad_msg,
        .w = content_w,
        .h = msg_h,
    };
    os->rect_prog = (Rect){
        .x = x0,
        .y = os->rect_msg.y + os->rect_msg.h + gap_msg_prog,
        .w = content_w,
        .h = prog_h,
    };
    os->qr_y = os->rect_prog.y + os->rect_prog.h + gap_prog_qr;
    os->qr_size = qr_size;
    os->info_x = info_x;
    os->info_w = info_w;
    os->sup_y = os->qr_y + url_h + gap_url_sup;
    os->rect_stop = (Rect){
        .x = info_x,
        .y = os->sup_y + sup_h + gap_sup_stop,
        .w = info_w,
        .h = stop_h,
    };

    os->tex_win_msg = prerender_text_box(
        os->rect_msg.w, os->rect_msg.h, cfg->font_family, PANGO_WEIGHT_LIGHT,
        30.0 * s, cfg->bsod_msg, 1.38, os->rect_msg.w);

    if (cfg->style == STYLE_MARQUEE) {
        os->tex_twist_msg = prerender_marquee_unit(
            cfg->font_family, s, cfg->msg, &os->marquee_unit_w, os->rect_msg.h);
    } else if (cfg->style == STYLE_REVEAL) {
        os->tex_twist_msg = prerender_twist_block(
            cfg->font_family, os->rect_msg.w, os->rect_msg.h, s, cfg->msg, cfg->sub);
    }

    os->tex_win_stop = prerender_text_box(
        os->rect_stop.w, os->rect_stop.h, cfg->font_family, PANGO_WEIGHT_LIGHT,
        16.5 * s, win_stop_buf, 1.15, os->rect_stop.w);

    os->tex_twist_stop = prerender_text_box(
        os->rect_stop.w, os->rect_stop.h, cfg->font_family, PANGO_WEIGHT_LIGHT,
        16.5 * s, twist_stop_buf, 1.15, os->rect_stop.w);

    os->tex_wait_prog = prerender_text_box(
        os->rect_prog.w, os->rect_prog.h, cfg->font_family, PANGO_WEIGHT_LIGHT,
        30.0 * s, cfg->wait_text, 1.0, os->rect_prog.w);

    os->cached_pct = -1;
    os->assets_ready = true;
    os->full_damage = true;
}

static void update_pct_texture(OutputSurface *os, int pct) {
    if (os->cached_pct == pct && os->tex_prog_cache) return;
    if (os->tex_prog_cache) {
        cairo_surface_destroy(os->tex_prog_cache);
        os->tex_prog_cache = NULL;
    }
    char pct_str[64];
    snprintf(pct_str, sizeof(pct_str), "%d%% complete", pct);
    os->tex_prog_cache = prerender_text_box(
        os->rect_prog.w, os->rect_prog.h, os->app->cfg.font_family, PANGO_WEIGHT_LIGHT,
        30.0 * os->layout_scale, pct_str, 1.0, os->rect_prog.w);
    os->cached_pct = pct;
}

static int compute_bsod_percent(double elapsed, double twist_delay) {
    if (twist_delay <= 0.1) return 99;
    double u = clamp01(elapsed / (twist_delay * 0.92));
    static const int stops[] = {0, 0, 12, 24, 38, 53, 67, 82, 94, 99};
    const int count = (int)(sizeof(stops) / sizeof(stops[0]));
    int idx = (int)(u * (double)(count - 1));
    if (idx >= count) idx = count - 1;
    return stops[idx];
}

static void blit_slide_pair(
    cairo_t *cr,
    const Config *cfg,
    Rect r,
    cairo_surface_t *old_tex, double old_dx, double old_dy, double old_alpha,
    cairo_surface_t *new_tex, double new_dx, double new_dy, double new_alpha)
{
    cairo_save(cr);
    cairo_rectangle(cr, r.x, r.y, r.w, r.h);
    cairo_clip(cr);

    cairo_set_operator(cr, CAIRO_OPERATOR_SOURCE);
    cairo_set_source_rgb(cr, cfg->bg_r, cfg->bg_g, cfg->bg_b);
    cairo_paint(cr);

    cairo_set_operator(cr, CAIRO_OPERATOR_OVER);
    if (old_tex && old_alpha > 0.004) {
        cairo_set_source_surface(cr, old_tex, (double)r.x + old_dx, (double)r.y + old_dy);
        cairo_paint_with_alpha(cr, old_alpha);
    }
    if (new_tex && new_alpha > 0.004) {
        cairo_set_source_surface(cr, new_tex, (double)r.x + new_dx, (double)r.y + new_dy);
        cairo_paint_with_alpha(cr, new_alpha);
    }
    cairo_restore(cr);
}

static void render_frame(OutputSurface *os);

static void frame_done(void *data, struct wl_callback *cb, uint32_t time_ms) {
    (void)time_ms;
    OutputSurface *os = (OutputSurface *)data;
    if (cb) wl_callback_destroy(cb);
    os->frame_cb = NULL;
    if (os->app->running && os->configured) {
        render_frame(os);
    }
}

static const struct wl_callback_listener g_frame_listener = {
    .done = frame_done,
};

static void render_frame(OutputSurface *os) {
    if (!os->configured || os->phys_w <= 0 || os->phys_h <= 0) return;

    if (!os->assets_ready) {
        prepare_output_assets(os);
    }

    ShmBuffer *buf = acquire_free_buffer(os);
    if (!buf) {
        if (!os->frame_cb) {
            os->frame_cb = wl_surface_frame(os->surface);
            wl_callback_add_listener(os->frame_cb, &g_frame_listener, os);
            wl_surface_commit(os->surface);
        }
        return;
    }

    cairo_surface_t *dst = cairo_image_surface_create_for_data(
        (unsigned char *)buf->data, CAIRO_FORMAT_RGB24,
        os->phys_w, os->phys_h, buf->stride);

    if (!buf->bg_copied) {
        paint_static_bsod(os, dst);
        buf->bg_copied = true;
        os->full_damage = true;
    }

    bool need_more_frames = false;
    const Config *cfg = &os->app->cfg;

    if (os->show_content) {
        cairo_t *cr = cairo_create(dst);

        double elapsed = now_monotonic() - os->app->start_time;
        double td = cfg->twist_delay_sec;
        int pct = compute_bsod_percent(elapsed, td);
        update_pct_texture(os, pct);

        const double slide_dur = 0.95;

        if (cfg->style == STYLE_CLASSIC) {
            blit_slide_pair(cr, cfg, os->rect_msg,
                            os->tex_win_msg, 0.0, 0.0, 1.0,
                            NULL, 0.0, 0.0, 0.0);
            blit_slide_pair(cr, cfg, os->rect_prog,
                            os->tex_prog_cache, 0.0, 0.0, 1.0,
                            NULL, 0.0, 0.0, 0.0);
            blit_slide_pair(cr, cfg, os->rect_stop,
                            os->tex_win_stop, 0.0, 0.0, 1.0,
                            NULL, 0.0, 0.0, 0.0);
            if (elapsed < td) need_more_frames = true;
        } else if (elapsed < td) {
            blit_slide_pair(cr, cfg, os->rect_msg,
                            os->tex_win_msg, 0.0, 0.0, 1.0,
                            NULL, 0.0, 0.0, 0.0);
            blit_slide_pair(cr, cfg, os->rect_prog,
                            os->tex_prog_cache, 0.0, 0.0, 1.0,
                            NULL, 0.0, 0.0, 0.0);
            blit_slide_pair(cr, cfg, os->rect_stop,
                            os->tex_win_stop, 0.0, 0.0, 1.0,
                            NULL, 0.0, 0.0, 0.0);
            need_more_frames = true;
        } else {
            double t_msg = clamp01((elapsed - td) / slide_dur);
            double e_msg = ease_in_out_cubic(t_msg);
            double t_prog = clamp01((elapsed - (td + 0.18)) / 0.72);
            double e_prog = ease_out_cubic(t_prog);
            double t_stop = clamp01((elapsed - (td + 0.28)) / 0.72);
            double e_stop = ease_out_cubic(t_stop);

            if (cfg->style == STYLE_MARQUEE) {
                double win_dx = -e_msg * (double)os->rect_msg.w * 0.45;
                double win_alpha = 1.0 - clamp01(t_msg * 1.35);

                double marq_alpha = ease_out_cubic(clamp01(t_msg * 1.15));
                double speed = cfg->marquee_speed * os->layout_scale;
                double scroll = fmod((elapsed - td) * speed, (double)os->marquee_unit_w);

                cairo_save(cr);
                cairo_rectangle(cr, os->rect_msg.x, os->rect_msg.y, os->rect_msg.w, os->rect_msg.h);
                cairo_clip(cr);

                cairo_set_operator(cr, CAIRO_OPERATOR_SOURCE);
                cairo_set_source_rgb(cr, cfg->bg_r, cfg->bg_g, cfg->bg_b);
                cairo_paint(cr);

                cairo_set_operator(cr, CAIRO_OPERATOR_OVER);
                if (win_alpha > 0.004) {
                    cairo_set_source_surface(cr, os->tex_win_msg,
                                             (double)os->rect_msg.x + win_dx,
                                             (double)os->rect_msg.y);
                    cairo_paint_with_alpha(cr, win_alpha);
                }

                double start_x = (double)os->rect_msg.x - scroll;
                double end_x = (double)(os->rect_msg.x + os->rect_msg.w);
                for (double mx = start_x; mx < end_x; mx += (double)os->marquee_unit_w) {
                    cairo_set_source_surface(cr, os->tex_twist_msg, mx, (double)os->rect_msg.y);
                    cairo_paint_with_alpha(cr, marq_alpha);
                }
                cairo_restore(cr);

                need_more_frames = true;
            } else {
                double slide_dist = (double)os->rect_msg.w * 0.32;
                double old_dx = -e_msg * slide_dist;
                double old_alpha = 1.0 - clamp01(t_msg * 1.45);
                double new_dx = (1.0 - ease_out_cubic(t_msg)) * slide_dist;
                double new_alpha = ease_out_cubic(clamp01((t_msg - 0.08) / 0.85));

                blit_slide_pair(cr, cfg, os->rect_msg,
                                os->tex_win_msg, old_dx, 0.0, old_alpha,
                                os->tex_twist_msg, new_dx, 0.0, new_alpha);

                if (t_msg < 1.0 || t_prog < 1.0 || t_stop < 1.0) {
                    need_more_frames = true;
                }
            }

            double prog_h = (double)os->rect_prog.h * 0.75;
            blit_slide_pair(cr, cfg, os->rect_prog,
                            os->tex_prog_cache, 0.0, -e_prog * prog_h, 1.0 - e_prog,
                            os->tex_wait_prog, 0.0, (1.0 - e_prog) * prog_h, e_prog);

            double stop_dist = 90.0 * os->layout_scale;
            blit_slide_pair(cr, cfg, os->rect_stop,
                            os->tex_win_stop, -e_stop * stop_dist, 0.0, 1.0 - e_stop,
                            os->tex_twist_stop, (1.0 - e_stop) * stop_dist, 0.0, e_stop);
        }

        cairo_destroy(cr);
    }

    cairo_surface_destroy(dst);

    wl_surface_set_buffer_scale(os->surface, os->scale);
    wl_surface_attach(os->surface, buf->wl_buf, 0, 0);

    if (os->full_damage || !os->show_content) {
        wl_surface_damage_buffer(os->surface, 0, 0, os->phys_w, os->phys_h);
        os->full_damage = false;
    } else {
        wl_surface_damage_buffer(os->surface, os->rect_msg.x, os->rect_msg.y, os->rect_msg.w, os->rect_msg.h);
        wl_surface_damage_buffer(os->surface, os->rect_prog.x, os->rect_prog.y, os->rect_prog.w, os->rect_prog.h);
        wl_surface_damage_buffer(os->surface, os->rect_stop.x, os->rect_stop.y, os->rect_stop.w, os->rect_stop.h);
    }

    buf->busy = true;

    if (need_more_frames && !os->frame_cb) {
        os->frame_cb = wl_surface_frame(os->surface);
        wl_callback_add_listener(os->frame_cb, &g_frame_listener, os);
    }

    wl_surface_commit(os->surface);
}

static void apply_configured_size(OutputSurface *os, int width, int height) {
    if (width <= 0 || height <= 0) return;

    int new_pw = width * os->scale;
    int new_ph = height * os->scale;
    bool size_changed = (os->phys_w != new_pw || os->phys_h != new_ph);

    os->logical_w = width;
    os->logical_h = height;
    os->phys_w = new_pw;
    os->phys_h = new_ph;
    os->configured = true;

    if (size_changed) {
        free_output_textures(os);
    }
    render_frame(os);
}

/* ---------- Layer Shell Listeners (Hyprland, Sway, River, Niri, KWin, COSMIC, ...) ---------- */

static void layer_surface_configure(
    void *data,
    struct zwlr_layer_surface_v1 *layer_surface,
    uint32_t serial,
    uint32_t width,
    uint32_t height)
{
    OutputSurface *os = (OutputSurface *)data;
    zwlr_layer_surface_v1_ack_configure(layer_surface, serial);
    apply_configured_size(os, (int)width, (int)height);
}

static void layer_surface_closed(void *data, struct zwlr_layer_surface_v1 *layer_surface) {
    (void)layer_surface;
    OutputSurface *os = (OutputSurface *)data;
    os->app->running = false;
}

static const struct zwlr_layer_surface_v1_listener g_layer_surface_listener = {
    .configure = layer_surface_configure,
    .closed = layer_surface_closed,
};

/* ---------- XDG Shell Fullscreen Fallback (GNOME/Mutter, Weston, etc.) ---------- */

static void xdg_wm_base_ping(void *data, struct xdg_wm_base *wm_base, uint32_t serial) {
    (void)data;
    xdg_wm_base_pong(wm_base, serial);
}

static const struct xdg_wm_base_listener g_xdg_wm_base_listener = {
    .ping = xdg_wm_base_ping,
};

static void xdg_toplevel_configure(
    void *data, struct xdg_toplevel *toplevel, int32_t width, int32_t height, struct wl_array *states)
{
    (void)toplevel;
    (void)states;
    OutputSurface *os = (OutputSurface *)data;
    if (width > 0 && height > 0) {
        os->pending_xdg_w = width;
        os->pending_xdg_h = height;
    }
}

static void xdg_toplevel_close(void *data, struct xdg_toplevel *toplevel) {
    (void)toplevel;
    OutputSurface *os = (OutputSurface *)data;
    os->app->running = false;
}

static const struct xdg_toplevel_listener g_xdg_toplevel_listener = {
    .configure = xdg_toplevel_configure,
    .close = xdg_toplevel_close,
};

static void xdg_surface_configure(void *data, struct xdg_surface *xdg_surface, uint32_t serial) {
    OutputSurface *os = (OutputSurface *)data;
    xdg_surface_ack_configure(xdg_surface, serial);

    int w = os->pending_xdg_w;
    int h = os->pending_xdg_h;
    if (w <= 0 || h <= 0) {
        w = os->mode_w > 0 ? (os->mode_w / (os->scale > 0 ? os->scale : 1)) : 1920;
        h = os->mode_h > 0 ? (os->mode_h / (os->scale > 0 ? os->scale : 1)) : 1080;
    }
    apply_configured_size(os, w, h);
}

static const struct xdg_surface_listener g_xdg_surface_listener = {
    .configure = xdg_surface_configure,
};

/* ---------- Output Listeners ---------- */

static void output_geometry(void *d, struct wl_output *o, int32_t x, int32_t y, int32_t pw, int32_t ph, int32_t sp, const char *mk, const char *md, int32_t tr) {
    (void)d; (void)o; (void)x; (void)y; (void)pw; (void)ph; (void)sp; (void)mk; (void)md; (void)tr;
}

static void output_mode(void *data, struct wl_output *o, uint32_t flags, int32_t w, int32_t h, int32_t r) {
    (void)o; (void)r;
    OutputSurface *os = (OutputSurface *)data;
    if (flags & WL_OUTPUT_MODE_CURRENT) {
        os->mode_w = w;
        os->mode_h = h;
    }
}

static void output_done(void *d, struct wl_output *o) { (void)d; (void)o; }

static void output_scale(void *data, struct wl_output *o, int32_t factor) {
    (void)o;
    OutputSurface *os = (OutputSurface *)data;
    if (factor < 1) factor = 1;
    if (os->scale != factor) {
        os->scale = factor;
        if (os->configured) {
            os->phys_w = os->logical_w * os->scale;
            os->phys_h = os->logical_h * os->scale;
            free_output_textures(os);
            render_frame(os);
        }
    }
}

static const struct wl_output_listener g_output_listener = {
    .geometry = output_geometry,
    .mode = output_mode,
    .done = output_done,
    .scale = output_scale,
};

/* ---------- Pointer & Keyboard Listeners ---------- */

static void pointer_enter(void *data, struct wl_pointer *pointer, uint32_t serial, struct wl_surface *surface, wl_fixed_t sx, wl_fixed_t sy) {
    (void)data; (void)surface; (void)sx; (void)sy;
    wl_pointer_set_cursor(pointer, serial, NULL, 0, 0);
}
static void pointer_leave(void *d, struct wl_pointer *p, uint32_t s, struct wl_surface *sf) { (void)d; (void)p; (void)s; (void)sf; }
static void pointer_motion(void *d, struct wl_pointer *p, uint32_t t, wl_fixed_t x, wl_fixed_t y) { (void)d; (void)p; (void)t; (void)x; (void)y; }
static void pointer_button(void *d, struct wl_pointer *p, uint32_t s, uint32_t t, uint32_t b, uint32_t st) { (void)d; (void)p; (void)s; (void)t; (void)b; (void)st; }
static void pointer_axis(void *d, struct wl_pointer *p, uint32_t t, uint32_t a, wl_fixed_t v) { (void)d; (void)p; (void)t; (void)a; (void)v; }
static void pointer_frame(void *d, struct wl_pointer *p) { (void)d; (void)p; }
static void pointer_axis_source(void *d, struct wl_pointer *p, uint32_t src) { (void)d; (void)p; (void)src; }
static void pointer_axis_stop(void *d, struct wl_pointer *p, uint32_t t, uint32_t a) { (void)d; (void)p; (void)t; (void)a; }
static void pointer_axis_discrete(void *d, struct wl_pointer *p, uint32_t a, int32_t disc) { (void)d; (void)p; (void)a; (void)disc; }

static const struct wl_pointer_listener g_pointer_listener = {
    .enter = pointer_enter,
    .leave = pointer_leave,
    .motion = pointer_motion,
    .button = pointer_button,
    .axis = pointer_axis,
    .frame = pointer_frame,
    .axis_source = pointer_axis_source,
    .axis_stop = pointer_axis_stop,
    .axis_discrete = pointer_axis_discrete,
};

static void keyboard_keymap(void *data, struct wl_keyboard *kb, uint32_t format, int32_t fd, uint32_t size) {
    (void)kb;
    App *app = (App *)data;
    if (format != WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1) {
        close(fd);
        return;
    }
    char *map_shm = mmap(NULL, size, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);
    if (map_shm == MAP_FAILED) return;

    struct xkb_keymap *keymap = xkb_keymap_new_from_string(
        app->xkb_ctx, map_shm, XKB_KEYMAP_FORMAT_TEXT_V1, XKB_KEYMAP_COMPILE_NO_FLAGS);
    munmap(map_shm, size);
    if (!keymap) return;

    struct xkb_state *state = xkb_state_new(keymap);
    if (!state) {
        xkb_keymap_unref(keymap);
        return;
    }

    if (app->xkb_state) xkb_state_unref(app->xkb_state);
    if (app->xkb_keymap) xkb_keymap_unref(app->xkb_keymap);
    app->xkb_keymap = keymap;
    app->xkb_state = state;
}

static void keyboard_enter(void *d, struct wl_keyboard *k, uint32_t s, struct wl_surface *sf, struct wl_array *ks) { (void)d; (void)k; (void)s; (void)sf; (void)ks; }
static void keyboard_leave(void *d, struct wl_keyboard *k, uint32_t s, struct wl_surface *sf) { (void)d; (void)k; (void)s; (void)sf; }

static void keyboard_key(void *data, struct wl_keyboard *kb, uint32_t serial, uint32_t time_ms, uint32_t key, uint32_t state) {
    (void)kb; (void)serial; (void)time_ms;
    App *app = (App *)data;
    if (state != WL_KEYBOARD_KEY_STATE_PRESSED || !app->xkb_state) return;

    xkb_keysym_t sym = xkb_state_key_get_one_sym(app->xkb_state, key + 8);
    bool ctrl = xkb_state_mod_name_is_active(app->xkb_state, XKB_MOD_NAME_CTRL, XKB_STATE_MODS_EFFECTIVE) > 0;

    if (ctrl && (sym == XKB_KEY_q || sym == XKB_KEY_Q)) {
        app->running = false;
        return;
    }

    if (sym == XKB_KEY_Escape) {
        if (!app->cfg.strict_exit) {
            app->running = false;
            return;
        }
        double t = now_monotonic();
        if (t - app->last_esc_time <= 1.5) {
            app->esc_taps++;
        } else {
            app->esc_taps = 1;
        }
        app->last_esc_time = t;
        if (app->esc_taps >= 3) {
            app->running = false;
            return;
        }
    }

    /* Safety panic auto-close: pressing any keys frantically (8 keys within 1.5s) exits cleanly */
    {
        double t = now_monotonic();
        app->mash_times[app->mash_head] = t;
        app->mash_head = (app->mash_head + 1) % 8;
        if (app->mash_count < 8) app->mash_count++;
        if (app->mash_count == 8) {
            double oldest = app->mash_times[app->mash_head];
            if (t - oldest <= 1.5) {
                app->running = false;
                return;
            }
        }
    }
}

static void keyboard_modifiers(void *data, struct wl_keyboard *kb, uint32_t serial, uint32_t dep, uint32_t lat, uint32_t lck, uint32_t grp) {
    (void)kb; (void)serial;
    App *app = (App *)data;
    if (app->xkb_state) {
        xkb_state_update_mask(app->xkb_state, dep, lat, lck, 0, 0, grp);
    }
}
static void keyboard_repeat_info(void *d, struct wl_keyboard *k, int32_t r, int32_t dl) { (void)d; (void)k; (void)r; (void)dl; }

static const struct wl_keyboard_listener g_keyboard_listener = {
    .keymap = keyboard_keymap,
    .enter = keyboard_enter,
    .leave = keyboard_leave,
    .key = keyboard_key,
    .modifiers = keyboard_modifiers,
    .repeat_info = keyboard_repeat_info,
};

static void seat_capabilities(void *data, struct wl_seat *seat, uint32_t caps) {
    App *app = (App *)data;
    if ((caps & WL_SEAT_CAPABILITY_KEYBOARD) && !app->keyboard) {
        app->keyboard = wl_seat_get_keyboard(seat);
        wl_keyboard_add_listener(app->keyboard, &g_keyboard_listener, app);
    } else if (!(caps & WL_SEAT_CAPABILITY_KEYBOARD) && app->keyboard) {
        wl_keyboard_destroy(app->keyboard);
        app->keyboard = NULL;
    }

    if ((caps & WL_SEAT_CAPABILITY_POINTER) && !app->pointer) {
        app->pointer = wl_seat_get_pointer(seat);
        wl_pointer_add_listener(app->pointer, &g_pointer_listener, app);
    } else if (!(caps & WL_SEAT_CAPABILITY_POINTER) && app->pointer) {
        wl_pointer_destroy(app->pointer);
        app->pointer = NULL;
    }
}

static void seat_name(void *d, struct wl_seat *s, const char *n) { (void)d; (void)s; (void)n; }

static const struct wl_seat_listener g_seat_listener = {
    .capabilities = seat_capabilities,
    .name = seat_name,
};

/* ---------- Registry ---------- */

static void registry_global(void *data, struct wl_registry *reg, uint32_t name, const char *interface, uint32_t version) {
    App *app = (App *)data;
    if (strcmp(interface, wl_compositor_interface.name) == 0) {
        app->compositor = wl_registry_bind(reg, name, &wl_compositor_interface, version < 4 ? version : 4);
    } else if (strcmp(interface, wl_shm_interface.name) == 0) {
        app->shm = wl_registry_bind(reg, name, &wl_shm_interface, 1);
    } else if (strcmp(interface, zwlr_layer_shell_v1_interface.name) == 0) {
        app->layer_shell = wl_registry_bind(reg, name, &zwlr_layer_shell_v1_interface, version < 4 ? version : 4);
    } else if (strcmp(interface, xdg_wm_base_interface.name) == 0) {
        app->xdg_wm_base = wl_registry_bind(reg, name, &xdg_wm_base_interface, version < 2 ? version : 2);
        xdg_wm_base_add_listener(app->xdg_wm_base, &g_xdg_wm_base_listener, app);
    } else if (strcmp(interface, wl_seat_interface.name) == 0) {
        app->seat = wl_registry_bind(reg, name, &wl_seat_interface, version < 5 ? version : 5);
        wl_seat_add_listener(app->seat, &g_seat_listener, app);
    } else if (strcmp(interface, wl_output_interface.name) == 0) {
        if (app->output_count < MAX_OUTPUTS) {
            OutputSurface *os = &app->outputs[app->output_count++];
            memset(os, 0, sizeof(*os));
            os->app = app;
            os->wl_name = name;
            os->scale = 1;
            os->cached_pct = -1;
            os->is_primary = !app->primary_assigned;
            app->primary_assigned = true;

            os->wl_output = wl_registry_bind(reg, name, &wl_output_interface, version < 3 ? version : 3);
            wl_output_add_listener(os->wl_output, &g_output_listener, os);
        }
    }
}

static void registry_global_remove(void *d, struct wl_registry *r, uint32_t n) { (void)d; (void)r; (void)n; }

static const struct wl_registry_listener g_registry_listener = {
    .global = registry_global,
    .global_remove = registry_global_remove,
};

static bool setup_output_surface(OutputSurface *os) {
    App *app = os->app;
    os->surface = wl_compositor_create_surface(app->compositor);
    if (!os->surface) return false;

    if (!app->using_xdg_fallback) {
        os->layer_surface = zwlr_layer_shell_v1_get_layer_surface(
            app->layer_shell, os->surface, os->wl_output,
            ZWLR_LAYER_SHELL_V1_LAYER_OVERLAY, "bsod-surprise");
        if (!os->layer_surface) return false;

        zwlr_layer_surface_v1_set_size(os->layer_surface, 0, 0);
        zwlr_layer_surface_v1_set_anchor(
            os->layer_surface,
            ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP |
            ZWLR_LAYER_SURFACE_V1_ANCHOR_BOTTOM |
            ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT |
            ZWLR_LAYER_SURFACE_V1_ANCHOR_RIGHT);
        zwlr_layer_surface_v1_set_exclusive_zone(os->layer_surface, -1);
        zwlr_layer_surface_v1_set_keyboard_interactivity(
            os->layer_surface,
            os->is_primary
                ? ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_EXCLUSIVE
                : ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_NONE);

        zwlr_layer_surface_v1_add_listener(os->layer_surface, &g_layer_surface_listener, os);
    } else {
        os->xdg_surface = xdg_wm_base_get_xdg_surface(app->xdg_wm_base, os->surface);
        if (!os->xdg_surface) return false;
        xdg_surface_add_listener(os->xdg_surface, &g_xdg_surface_listener, os);

        os->xdg_toplevel = xdg_surface_get_toplevel(os->xdg_surface);
        if (!os->xdg_toplevel) return false;
        xdg_toplevel_add_listener(os->xdg_toplevel, &g_xdg_toplevel_listener, os);
        xdg_toplevel_set_app_id(os->xdg_toplevel, "bsod-surprise");
        xdg_toplevel_set_title(os->xdg_toplevel, "bsod-surprise");
        xdg_toplevel_set_fullscreen(os->xdg_toplevel, os->wl_output);
    }

    wl_surface_commit(os->surface);
    return true;
}

static void cleanup_app(App *app) {
    for (int i = 0; i < app->output_count; i++) {
        OutputSurface *os = &app->outputs[i];
        if (os->frame_cb) { wl_callback_destroy(os->frame_cb); os->frame_cb = NULL; }
        destroy_shm_buffer(&os->buffers[0]);
        destroy_shm_buffer(&os->buffers[1]);
        free_output_textures(os);
        if (os->layer_surface) { zwlr_layer_surface_v1_destroy(os->layer_surface); os->layer_surface = NULL; }
        if (os->xdg_toplevel) { xdg_toplevel_destroy(os->xdg_toplevel); os->xdg_toplevel = NULL; }
        if (os->xdg_surface) { xdg_surface_destroy(os->xdg_surface); os->xdg_surface = NULL; }
        if (os->surface) { wl_surface_destroy(os->surface); os->surface = NULL; }
        if (os->wl_output) { wl_output_destroy(os->wl_output); os->wl_output = NULL; }
    }

    if (app->pointer) { wl_pointer_destroy(app->pointer); app->pointer = NULL; }
    if (app->keyboard) { wl_keyboard_destroy(app->keyboard); app->keyboard = NULL; }
    if (app->seat) { wl_seat_destroy(app->seat); app->seat = NULL; }
    if (app->layer_shell) { zwlr_layer_shell_v1_destroy(app->layer_shell); app->layer_shell = NULL; }
    if (app->xdg_wm_base) { xdg_wm_base_destroy(app->xdg_wm_base); app->xdg_wm_base = NULL; }
    if (app->shm) { wl_shm_destroy(app->shm); app->shm = NULL; }
    if (app->compositor) { wl_compositor_destroy(app->compositor); app->compositor = NULL; }
    if (app->registry) { wl_registry_destroy(app->registry); app->registry = NULL; }

    if (app->xkb_state) { xkb_state_unref(app->xkb_state); app->xkb_state = NULL; }
    if (app->xkb_keymap) { xkb_keymap_unref(app->xkb_keymap); app->xkb_keymap = NULL; }
    if (app->xkb_ctx) { xkb_context_unref(app->xkb_ctx); app->xkb_ctx = NULL; }

    if (app->display) { wl_display_disconnect(app->display); app->display = NULL; }
    if (app->owns_pidfile && app->pid_path[0] != '\0') {
        unlink(app->pid_path);
        app->owns_pidfile = false;
    }
}

static const char *detect_compositor(void) {
    if (getenv("HYPRLAND_INSTANCE_SIGNATURE")) return "Hyprland";
    if (getenv("SWAYSOCK")) return "Sway";
    if (getenv("NIRI_SOCKET")) return "Niri";
    const char *desk = getenv("XDG_CURRENT_DESKTOP");
    if (desk && desk[0] != '\0') return desk;
    const char *sess = getenv("XDG_SESSION_DESKTOP");
    if (sess && sess[0] != '\0') return sess;
    return "Unknown Wayland compositor";
}

typedef struct {
    bool has_compositor;
    bool has_shm;
    bool has_layer_shell;
    bool has_xdg_wm_base;
    bool has_seat;
    int output_count;
} WaylandProbe;

static void probe_global(void *data, struct wl_registry *reg, uint32_t name, const char *iface, uint32_t ver) {
    (void)reg; (void)name; (void)ver;
    WaylandProbe *p = (WaylandProbe *)data;
    if (strcmp(iface, wl_compositor_interface.name) == 0) p->has_compositor = true;
    else if (strcmp(iface, wl_shm_interface.name) == 0) p->has_shm = true;
    else if (strcmp(iface, zwlr_layer_shell_v1_interface.name) == 0) p->has_layer_shell = true;
    else if (strcmp(iface, xdg_wm_base_interface.name) == 0) p->has_xdg_wm_base = true;
    else if (strcmp(iface, wl_seat_interface.name) == 0) p->has_seat = true;
    else if (strcmp(iface, wl_output_interface.name) == 0) p->output_count++;
}

static void probe_global_remove(void *d, struct wl_registry *r, uint32_t n) { (void)d; (void)r; (void)n; }

static const struct wl_registry_listener g_probe_listener = {
    .global = probe_global,
    .global_remove = probe_global_remove,
};

static bool probe_wayland(WaylandProbe *out) {
    memset(out, 0, sizeof(*out));
    struct wl_display *dpy = wl_display_connect(NULL);
    if (!dpy) return false;
    struct wl_registry *reg = wl_display_get_registry(dpy);
    wl_registry_add_listener(reg, &g_probe_listener, out);
    wl_display_roundtrip(dpy);
    wl_registry_destroy(reg);
    wl_display_disconnect(dpy);
    return true;
}

static int cmd_doctor(const Config *cfg) {
    const char *wd = getenv("WAYLAND_DISPLAY");
    const char *comp = detect_compositor();
    const char *rt = getenv("XDG_RUNTIME_DIR");

    printf("bsod-surprise %s -- Environment & Dependency Check\n", BSOD_VERSION);
    printf("------------------------------------------------------------\n");
    printf("  Compositor      : %s\n", comp);
    printf("  WAYLAND_DISPLAY : %s\n", (wd && wd[0]) ? wd : "(unset)");
    printf("  XDG_RUNTIME_DIR : %s\n", (rt && rt[0]) ? rt : "(unset, will use /tmp)");
    printf("  Config file     : %s (%s)\n", cfg->config_path, file_exists(cfg->config_path) ? "exists" : "using built-in defaults");

    WaylandProbe p;
    bool ok = probe_wayland(&p);
    if (!ok) {
        printf("  Wayland socket  : [FAIL] Could not connect to Wayland display\n");
        printf("\nMake sure you are running inside an active Wayland session.\n");
        return 1;
    }

    printf("  Wayland socket  : [OK] Connected (%d monitor%s detected)\n",
           p.output_count, p.output_count == 1 ? "" : "s");
    printf("  wl_compositor   : %s\n", p.has_compositor ? "[OK]" : "[FAIL]");
    printf("  wl_shm          : %s\n", p.has_shm ? "[OK]" : "[FAIL]");
    printf("  wl_seat         : %s\n", p.has_seat ? "[OK] Keyboard/pointer input ready" : "[WARN] No seat detected");

    if (p.has_layer_shell) {
        printf("  Shell backend   : [OK] zwlr_layer_shell_v1 (native overlay on all monitors)\n");
    } else if (p.has_xdg_wm_base) {
        printf("  Shell backend   : [OK] xdg_wm_base (fullscreen fallback for GNOME/Weston)\n");
    } else {
        printf("  Shell backend   : [FAIL] Neither wlr-layer-shell nor xdg-shell found\n");
        return 1;
    }

    /* Quick font rendering check via Pango/Cairo */
    int fw = 0, fh = 0;
    measure_px_text(cfg->font_family, PANGO_WEIGHT_LIGHT, 28.0, 0, 1.0, "Test", &fw, &fh);
    printf("  Pango / Cairo   : %s (font sample %dx%dpx)\n", (fw > 0 && fh > 0) ? "[OK]" : "[WARN]", fw, fh);
    printf("------------------------------------------------------------\n");
    printf("Status: Ready to run.\n");
    return (p.has_compositor && p.has_shm && (p.has_layer_shell || p.has_xdg_wm_base)) ? 0 : 1;
}

static void prompt_line(const char *label, const char *def_val, char *out, size_t out_len) {
    if (def_val && def_val[0] != '\0') {
        printf("  %s [%s]: ", label, def_val);
    } else {
        printf("  %s: ", label);
    }
    fflush(stdout);

    char buf[512];
    if (!fgets(buf, sizeof(buf), stdin)) {
        snprintf(out, out_len, "%s", def_val ? def_val : "");
        return;
    }
    char *t = trim_whitespace(buf);
    if (t[0] == '\0') {
        snprintf(out, out_len, "%s", def_val ? def_val : "");
    } else {
        snprintf(out, out_len, "%s", t);
    }
}

static bool prompt_yes_no(const char *question, bool default_yes) {
    printf("  %s [%s]: ", question, default_yes ? "Y/n" : "y/N");
    fflush(stdout);
    char buf[64];
    if (!fgets(buf, sizeof(buf), stdin)) return default_yes;
    char *t = trim_whitespace(buf);
    if (t[0] == '\0') return default_yes;
    return (t[0] == 'y' || t[0] == 'Y');
}

static void print_keybind_snippet(const char *comp, const char *combo) {
    printf("\nKeybind snippet for %s (copy into your compositor config):\n", comp);
    printf("------------------------------------------------------------\n");
    if (strcasestr(comp, "hypr")) {
        printf("  # hyprland.conf:\n");
        printf("  bind = %s, exec, bsod-surprise toggle\n\n", combo);
        printf("  # hyprland.lua:\n");
        printf("  hl.bind(\"%s\", hl.dsp.exec_cmd(\"bsod-surprise toggle\"))\n", combo);
    } else if (strcasestr(comp, "sway")) {
        printf("  # ~/.config/sway/config:\n");
        printf("  bindsym $mod+Shift+b exec bsod-surprise toggle\n");
    } else if (strcasestr(comp, "niri")) {
        printf("  // ~/.config/niri/config.kdl (inside binds { ... }):\n");
        printf("  Mod+Shift+B { spawn \"bsod-surprise\" \"toggle\"; }\n");
    } else if (strcasestr(comp, "river")) {
        printf("  # ~/.config/river/init:\n");
        printf("  riverctl map normal Super+Shift B spawn 'bsod-surprise toggle'\n");
    } else if (strcasestr(comp, "kde") || strcasestr(comp, "plasma")) {
        printf("  # KDE System Settings -> Keyboard -> Shortcuts -> Add New -> Command:\n");
        printf("  Command : bsod-surprise toggle\n");
        printf("  Shortcut: %s\n", combo);
    } else if (strcasestr(comp, "gnome")) {
        printf("  # GNOME Settings -> Keyboard -> Custom Shortcuts -> Add:\n");
        printf("  Name    : BSOD Surprise\n");
        printf("  Command : bsod-surprise toggle\n");
        printf("  Shortcut: %s\n", combo);
    } else {
        printf("  Bind your preferred shortcut (%s) to run:\n", combo);
        printf("  bsod-surprise toggle\n");
    }
    printf("------------------------------------------------------------\n");
    printf("  (Press once to arm countdown; press again to cancel.\n");
    printf("   Or run `bsod-surprise arm` from any terminal without a keybind.)\n");
}

static bool write_custom_config_file(const char *path, const Config *cfg, const char *preset_ref) {
    char dir[MAX_PATH_LEN];
    get_xdg_config_dir(dir, sizeof(dir));
    if (!mkdir_p(dir, 0755)) return false;

    char pdir[MAX_PATH_LEN];
    get_presets_dir(pdir, sizeof(pdir));
    mkdir_p(pdir, 0755);

    FILE *f = fopen(path, "w");
    if (!f) return false;
    fprintf(f,
        "# bsod-surprise configuration (generated by interactive setup)\n"
        "# Priority: CLI flags > this file > active preset > built-in defaults\n"
        "\n");
    if (preset_ref && preset_ref[0] != '\0') {
        fprintf(f, "preset = %s\n", preset_ref);
    }
    fprintf(f,
        "delay = %.0f\n"
        "twist_delay = %.1f\n"
        "style = %s\n"
        "monitors = %s\n"
        "face = %s\n"
        "color = %s\n",
        cfg->delay_sec, cfg->twist_delay_sec, style_to_str(cfg->style),
        monitor_mode_to_str(cfg->monitor_mode),
        cfg->face, cfg->color_hex);

    if (!preset_ref || preset_ref[0] == '\0') {
        /* Escape newlines back to \n for clean single-line config values */
        fprintf(f, "msg = %s\n", cfg->msg);
        fprintf(f, "sub = ");
        for (const char *p = cfg->sub; *p; p++) {
            if (*p == '\n') fputs("\\n", f);
            else fputc(*p, f);
        }
        fputc('\n', f);
        fprintf(f, "stopcode = %s\n", cfg->stopcode);
        fprintf(f, "wait_text = %s\n", cfg->wait_text);
    }
    fclose(f);
    return true;
}

/* Interactive first-use setup wizard + preset maker. Returns true if user wants instant preview. */
static bool run_setup_wizard(Config *cfg) {
    printf("\n============================================================\n");
    printf("  bsod-surprise %s -- Interactive Setup & Preset Maker\n", BSOD_VERSION);
    printf("============================================================\n\n");

    /* Step 1: Environment check */
    printf("[1/4] Checking Wayland environment...\n");
    WaylandProbe probe;
    const char *comp = detect_compositor();
    if (probe_wayland(&probe) && probe.has_compositor && probe.has_shm && (probe.has_layer_shell || probe.has_xdg_wm_base)) {
        printf("  [OK] %s (%d monitor%s, backend: %s)\n\n",
               comp, probe.output_count, probe.output_count == 1 ? "" : "s",
               probe.has_layer_shell ? "wlr-layer-shell overlay" : "xdg-shell fullscreen");
    } else {
        printf("  [WARN] Wayland display check did not pass. You can still create configs/presets.\n");
        printf("         Run `bsod-surprise doctor` inside a Wayland session for details.\n\n");
    }

    /* Step 2: Choose preset or create custom */
    printf("[2/4] Choose a preset or create your own:\n");
    for (int i = 0; i < BUILTIN_PRESET_COUNT; i++) {
        printf("  %d) %-9s - %s\n", i + 1, g_presets[i].name, g_presets[i].desc);
    }
    printf("  %d) custom    - Build your own message, subtitle, stop code & color\n\n", BUILTIN_PRESET_COUNT + 1);

    char choice_buf[64];
    prompt_line("Select option (1-6)", "1", choice_buf, sizeof(choice_buf));
    int choice = atoi(choice_buf);
    if (choice < 1 || choice > BUILTIN_PRESET_COUNT + 1) choice = 1;

    char saved_preset_name[64] = "";

    if (choice <= BUILTIN_PRESET_COUNT) {
        apply_builtin_preset(cfg, &g_presets[choice - 1]);
        snprintf(saved_preset_name, sizeof(saved_preset_name), "%s", g_presets[choice - 1].name);
    } else {
        printf("\n  Custom Preset Builder (use \\n for line breaks in subtitle):\n");
        char pname[64], msg_in[MAX_STR], sub_in[MAX_STR], stop_in[128], wait_in[128];
        char style_in[32], color_in[16], face_in[32];

        prompt_line("Preset name", "my-surprise", pname, sizeof(pname));
        prompt_line("Twist headline message", "Mahal mo pa ba ako?", msg_in, sizeof(msg_in));
        prompt_line("Subtitle (optional)", "Your PC is actually fine. Answer honestly to unlock.", sub_in, sizeof(sub_in));
        prompt_line("Twist stop code", "MAHAL_MO_PA_BA_AKO", stop_in, sizeof(stop_in));
        prompt_line("Progress replacement text", "Waiting for your answer...", wait_in, sizeof(wait_in));
        prompt_line("Animation style (reveal / marquee / classic)", "reveal", style_in, sizeof(style_in));
        prompt_line("Background hex color (#0078D7 blue, #111111 black)", "#0078D7", color_in, sizeof(color_in));
        prompt_line("Emoticon face", ":(", face_in, sizeof(face_in));

        AnimStyle st;
        if (parse_style_str(style_in, &st)) cfg->style = st;
        double r, g, b;
        if (parse_hex_color(color_in, &r, &g, &b)) {
            cfg->bg_r = r; cfg->bg_g = g; cfg->bg_b = b;
            snprintf(cfg->color_hex, sizeof(cfg->color_hex), "%s", color_in);
        }
        snprintf(cfg->face, sizeof(cfg->face), "%s", face_in);
        copy_unescaped(cfg->msg, sizeof(cfg->msg), msg_in);
        copy_unescaped(cfg->sub, sizeof(cfg->sub), sub_in);
        snprintf(cfg->stopcode, sizeof(cfg->stopcode), "%s", stop_in);
        snprintf(cfg->wait_text, sizeof(cfg->wait_text), "%s", wait_in);
        snprintf(cfg->preset_name, sizeof(cfg->preset_name), "%s", pname);

        char pdir[MAX_PATH_LEN];
        char ppath[MAX_PATH_LEN];
        get_presets_dir(pdir, sizeof(pdir));
        snprintf(ppath, sizeof(ppath), "%.400s/%.80s.conf", pdir, pname);
        if (write_custom_config_file(ppath, cfg, "")) {
            printf("  Saved custom preset to %s\n", ppath);
            snprintf(saved_preset_name, sizeof(saved_preset_name), "%s", pname);
        }
    }

    /* Step 3: Timing & Multi-Monitor */
    printf("\n[3/4] Timing, Multi-Monitor & Config:\n");
    char delay_in[32], twist_in[32], mon_in[32];
    prompt_line("Countdown delay in seconds when armed", "60", delay_in, sizeof(delay_in));
    prompt_line("Seconds of legit BSOD before sliding twist", "3.0", twist_in, sizeof(twist_in));
    prompt_line("Multi-monitor mode (all / mirror / primary)", monitor_mode_to_str(cfg->monitor_mode), mon_in, sizeof(mon_in));
    cfg->delay_sec = atof(delay_in);
    if (cfg->delay_sec < 0.0) cfg->delay_sec = 0.0;
    cfg->twist_delay_sec = atof(twist_in);
    if (cfg->twist_delay_sec < 0.0) cfg->twist_delay_sec = 0.0;
    MonitorMode mm;
    if (parse_monitor_mode(mon_in, &mm)) cfg->monitor_mode = mm;

    if (write_custom_config_file(cfg->config_path, cfg, saved_preset_name)) {
        printf("  Saved default config to %s\n", cfg->config_path);
    }

    /* Step 4: Optional Keybind Helper (compositor-aware, non-destructive) */
    printf("\n[4/4] Keybind & Launch Setup:\n");
    if (prompt_yes_no("Show a ready-to-paste keybind snippet for your compositor?", true)) {
        char combo[64];
        prompt_line("Preferred key combination", "SUPER + SHIFT + B", combo, sizeof(combo));
        print_keybind_snippet(comp, combo);
    } else {
        printf("  No keybind needed -- trigger anytime with `bsod-surprise arm` or `bsod-surprise test`.\n");
    }

    printf("\n");
    if (prompt_yes_no("Preview your BSOD right now? (press Esc to close preview)", true)) {
        cfg->delay_sec = 0.0;
        cfg->strict_exit = false;
        cfg->strict_explicit = true;
        return true;
    }
    printf("Done! Run `bsod-surprise test` to preview or `bsod-surprise arm` to start the countdown.\n");
    return false;
}

/* ---------- Management Subcommands ---------- */

static void cmd_list_presets(const Config *cfg) {
    printf("Built-in presets:\n");
    for (int i = 0; i < BUILTIN_PRESET_COUNT; i++) {
        const char *mark = (strcmp(cfg->preset_name, g_presets[i].name) == 0) ? "*" : " ";
        printf(" %s %-10s (%-7s) - %s\n",
               mark, g_presets[i].name, style_to_str(g_presets[i].style), g_presets[i].desc);
    }

    char pdir[MAX_PATH_LEN];
    get_presets_dir(pdir, sizeof(pdir));
    DIR *d = opendir(pdir);
    if (d) {
        bool any = false;
        struct dirent *ent;
        while ((ent = readdir(d)) != NULL) {
            size_t len = strlen(ent->d_name);
            if (len > 5 && strcmp(ent->d_name + len - 5, ".conf") == 0) {
                if (!any) {
                    printf("\nCustom presets (%s):\n", pdir);
                    any = true;
                }
                char name[256];
                size_t n = len - 5 < sizeof(name) - 1 ? len - 5 : sizeof(name) - 1;
                memcpy(name, ent->d_name, n);
                name[n] = '\0';
                const char *mark = (strcmp(cfg->preset_name, name) == 0) ? "*" : " ";
                printf(" %s %-10s (custom)\n", mark, name);
            }
        }
        closedir(d);
    }
    printf("\nRun `bsod-surprise test <preset>` to preview, or `bsod-surprise use <preset>` to set default.\n");
}

static void cmd_status(const Config *cfg, const char *pid_path) {
    pid_t pid = read_running_pid(pid_path);
    printf("Version     : %s\n", BSOD_VERSION);
    printf("State       : %s", pid > 0 ? "armed/active" : "idle");
    if (pid > 0) printf(" (PID %ld)", (long)pid);
    printf("\n");
    printf("Config file : %s (%s)\n", cfg->config_path, file_exists(cfg->config_path) ? "loaded" : "built-in defaults");
    printf("Preset      : %s\n", cfg->preset_name);
    printf("Style       : %s\n", style_to_str(cfg->style));
    printf("Monitors    : %s\n", monitor_mode_to_str(cfg->monitor_mode));
    printf("Delay       : %.0fs (twist after %.1fs)\n", cfg->delay_sec, cfg->twist_delay_sec);
    printf("Color / Face: %s / %s\n", cfg->color_hex, cfg->face);
    printf("Font        : %s\n", cfg->font_family);
    printf("Message     : %s\n", cfg->msg);
    printf("Stop code   : %s\n", cfg->stopcode);
}

static int cmd_edit(const char *target_preset) {
    char target_path[MAX_PATH_LEN];
    if (target_preset && target_preset[0] != '\0') {
        char pdir[MAX_PATH_LEN];
        get_presets_dir(pdir, sizeof(pdir));
        snprintf(target_path, sizeof(target_path), "%.400s/%.80s.conf", pdir, target_preset);
        if (!file_exists(target_path)) {
            if (!write_starter_preset(target_path, target_preset)) {
                fprintf(stderr, "Failed to create preset file: %s\n", target_path);
                return 1;
            }
            printf("Created custom preset: %s\n", target_path);
        }
    } else {
        get_default_config_path(target_path, sizeof(target_path));
        if (!file_exists(target_path)) {
            if (!write_starter_config(target_path, "mahal")) {
                fprintf(stderr, "Failed to create config file: %s\n", target_path);
                return 1;
            }
            printf("Created config file: %s\n", target_path);
        }
    }

    const char *editor = getenv("VISUAL");
    if (!editor || editor[0] == '\0') editor = getenv("EDITOR");
    if (!editor || editor[0] == '\0') editor = "nano";

    execlp(editor, editor, target_path, (char *)NULL);
    execlp("vi", "vi", target_path, (char *)NULL);
    fprintf(stderr, "Could not launch editor '%s'. Edit manually: %s\n", editor, target_path);
    return 1;
}

/* ---------- CLI Parsing ---------- */

static void print_usage(const char *prog) {
    printf(
        "bsod-surprise %s - Native Wayland BSOD overlay with smooth sliding text twist\n"
        "\n"
        "Usage: %s [COMMAND] [PRESET] [OPTIONS]\n"
        "\n"
        "Commands:\n"
        "  (no args)                  Launch interactive setup & preset maker (in terminal)\n"
        "  setup | wizard             Launch interactive setup & preset maker\n"
        "  doctor | check             Check Wayland display, backend, monitors, and fonts\n"
        "  test [preset]              Preview immediately (0s delay, single Esc exits)\n"
        "  arm [preset]               Arm delayed surprise (default 60s, Ctrl+Q or 3x Esc exits)\n"
        "  toggle [preset]            Toggle armed/active BSOD (bind to a compositor hotkey)\n"
        "  cancel                     Cancel any armed countdown or active BSOD\n"
        "  presets                    List all built-in and custom presets\n"
        "  use <preset>               Set default preset in ~/.config/bsod-surprise/config.conf\n"
        "  init                       Create starter XDG config file\n"
        "  edit [preset]              Edit default config or create/edit a custom preset\n"
        "  status                     Show active state, config path, and settings\n"
        "\n"
        "Options (override config & preset):\n"
        "  -p, --preset <name>        Use named preset (mahal, marquee, lambing, miss, classic, or custom)\n"
        "  -c, --config <path>        Load a specific config file\n"
        "  -n, --now                  Trigger immediately (delay = 0s, single Esc exits)\n"
        "  -d, --delay <sec>          Countdown seconds before BSOD appears (default: 60)\n"
        "  -t, --twist-delay <sec>    Seconds of legit BSOD before sliding twist (default: 3.0)\n"
        "  -s, --style <mode>         reveal | marquee | classic\n"
        "      --marquee-speed <px>   Marquee scroll speed in px/sec (default: 155)\n"
        "  -m, --msg <text>           Twist headline message\n"
        "      --sub <text>           Twist subtitle (supports \\n for line breaks)\n"
        "      --stopcode <text>      Twist stop code\n"
        "      --wait-text <text>     Progress replacement text\n"
        "      --bsod-msg <text>      Initial BSOD message before twist (supports \\n)\n"
        "      --initial-stopcode <s> Initial BSOD stop code before twist\n"
        "      --url-text <text>      Bottom QR URL info line\n"
        "      --support-text <text>  Bottom support prompt line\n"
        "      --face <text>          Emoticon face (default: \":(\")\n"
        "      --color <#RRGGBB>      Background hex color (default: #0078D7)\n"
        "      --font <family>        Font family list (default: Segoe UI / Noto Sans / Sans)\n"
        "      --monitors <mode>      Multi-monitor mode: all | mirror | primary (default: all)\n"
        "      --backend <mode>       Wayland shell backend: auto | layer | xdg\n"
        "      --strict               Require Ctrl+Q or 3x Esc to dismiss\n"
        "      --easy-exit            Allow single Esc to dismiss\n"
        "      --auto-exit <sec>      Automatically exit after N seconds\n"
        "  -v, --version              Print version and exit\n"
        "  -h, --help                 Show this help\n",
        BSOD_VERSION, prog);
}

static bool parse_args(int argc, char **argv, Config *cfg, char *edit_or_use_arg, size_t arg_len) {
    memset(cfg, 0, sizeof(*cfg));
    cfg->cmd = CMD_RUN;
    cfg->backend = BACKEND_AUTO;
    cfg->delay_sec = 60.0;
    cfg->marquee_speed = 155.0;
    snprintf(cfg->font_family, sizeof(cfg->font_family), "%s", DEFAULT_FONT_FAMILY);
    copy_unescaped(cfg->bsod_msg, sizeof(cfg->bsod_msg), DEFAULT_BSOD_MSG);
    snprintf(cfg->url_text, sizeof(cfg->url_text), "%s", DEFAULT_URL_TEXT);
    snprintf(cfg->support_text, sizeof(cfg->support_text), "%s", DEFAULT_SUPPORT_TEXT);
    snprintf(cfg->initial_stopcode, sizeof(cfg->initial_stopcode), "%s", DEFAULT_INITIAL_STOPCODE);
    apply_builtin_preset(cfg, &g_presets[0]);
    get_default_config_path(cfg->config_path, sizeof(cfg->config_path));
    edit_or_use_arg[0] = '\0';

    int idx = 1;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            exit(0);
        }
        if (strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--version") == 0) {
            printf("bsod-surprise %s\n", BSOD_VERSION);
            exit(0);
        }
        if ((strcmp(argv[i], "-c") == 0 || strcmp(argv[i], "--config") == 0) && i + 1 < argc) {
            snprintf(cfg->config_path, sizeof(cfg->config_path), "%s", argv[++i]);
        }
    }

    if (file_exists(cfg->config_path)) {
        load_kv_file(cfg->config_path, cfg, true);
    }

    /* No arguments in an interactive terminal -> launch friendly setup / preset wizard */
    if (argc == 1) {
        if (isatty(STDIN_FILENO)) {
            cfg->cmd = CMD_SETUP;
            return true;
        }
        print_usage(argv[0]);
        exit(0);
    }

    if (idx < argc && argv[idx][0] != '-') {
        const char *sub = argv[idx];
        if (strcmp(sub, "test") == 0) { cfg->cmd = CMD_TEST; idx++; }
        else if (strcmp(sub, "arm") == 0) { cfg->cmd = CMD_ARM; idx++; }
        else if (strcmp(sub, "toggle") == 0) { cfg->cmd = CMD_TOGGLE; idx++; }
        else if (strcmp(sub, "cancel") == 0) { cfg->cmd = CMD_CANCEL; idx++; }
        else if (strcmp(sub, "status") == 0) { cfg->cmd = CMD_STATUS; idx++; }
        else if (strcmp(sub, "presets") == 0 || strcmp(sub, "list") == 0) { cfg->cmd = CMD_PRESETS; idx++; }
        else if (strcmp(sub, "init") == 0) { cfg->cmd = CMD_INIT; idx++; }
        else if (strcmp(sub, "edit") == 0) { cfg->cmd = CMD_EDIT; idx++; }
        else if (strcmp(sub, "use") == 0) { cfg->cmd = CMD_USE; idx++; }
        else if (strcmp(sub, "setup") == 0 || strcmp(sub, "wizard") == 0) { cfg->cmd = CMD_SETUP; idx++; }
        else if (strcmp(sub, "doctor") == 0 || strcmp(sub, "check") == 0) { cfg->cmd = CMD_DOCTOR; idx++; }
    }

    if (idx < argc && argv[idx][0] != '-') {
        if (cfg->cmd == CMD_EDIT || cfg->cmd == CMD_USE) {
            snprintf(edit_or_use_arg, arg_len, "%s", argv[idx++]);
        } else if (cfg->cmd == CMD_TEST || cfg->cmd == CMD_ARM || cfg->cmd == CMD_TOGGLE || cfg->cmd == CMD_RUN) {
            if (!apply_preset_by_name(cfg, argv[idx])) {
                fprintf(stderr, "Unknown preset: '%s'. Run `bsod-surprise presets` to list available presets.\n", argv[idx]);
                return false;
            }
            idx++;
        }
    }

    if (cfg->cmd == CMD_TEST) {
        cfg->delay_sec = 0.0;
        cfg->delay_explicit = true;
    }

    for (int i = idx; i < argc; i++) {
        if ((strcmp(argv[i], "-c") == 0 || strcmp(argv[i], "--config") == 0) && i + 1 < argc) {
            i++;
        } else if ((strcmp(argv[i], "-p") == 0 || strcmp(argv[i], "--preset") == 0) && i + 1 < argc) {
            const char *pname = argv[++i];
            if (!apply_preset_by_name(cfg, pname)) {
                fprintf(stderr, "Unknown preset: '%s'. Run `bsod-surprise presets` to list available presets.\n", pname);
                return false;
            }
        } else if (strcmp(argv[i], "-n") == 0 || strcmp(argv[i], "--now") == 0) {
            cfg->delay_sec = 0.0;
            cfg->delay_explicit = true;
        } else if ((strcmp(argv[i], "-d") == 0 || strcmp(argv[i], "--delay") == 0) && i + 1 < argc) {
            cfg->delay_sec = atof(argv[++i]);
            if (cfg->delay_sec < 0.0) cfg->delay_sec = 0.0;
            cfg->delay_explicit = true;
        } else if ((strcmp(argv[i], "-t") == 0 || strcmp(argv[i], "--twist-delay") == 0) && i + 1 < argc) {
            cfg->twist_delay_sec = atof(argv[++i]);
            if (cfg->twist_delay_sec < 0.0) cfg->twist_delay_sec = 0.0;
        } else if (strcmp(argv[i], "--marquee-speed") == 0 && i + 1 < argc) {
            double sp = atof(argv[++i]);
            if (sp >= 10.0 && sp <= 2000.0) cfg->marquee_speed = sp;
        } else if ((strcmp(argv[i], "-s") == 0 || strcmp(argv[i], "--style") == 0) && i + 1 < argc) {
            const char *st = argv[++i];
            if (!parse_style_str(st, &cfg->style)) {
                fprintf(stderr, "Unknown style: '%s' (expected reveal, marquee, or classic)\n", st);
                return false;
            }
        } else if ((strcmp(argv[i], "-m") == 0 || strcmp(argv[i], "--msg") == 0) && i + 1 < argc) {
            copy_unescaped(cfg->msg, sizeof(cfg->msg), argv[++i]);
        } else if (strcmp(argv[i], "--sub") == 0 && i + 1 < argc) {
            copy_unescaped(cfg->sub, sizeof(cfg->sub), argv[++i]);
        } else if (strcmp(argv[i], "--stopcode") == 0 && i + 1 < argc) {
            snprintf(cfg->stopcode, sizeof(cfg->stopcode), "%s", argv[++i]);
        } else if (strcmp(argv[i], "--wait-text") == 0 && i + 1 < argc) {
            snprintf(cfg->wait_text, sizeof(cfg->wait_text), "%s", argv[++i]);
        } else if (strcmp(argv[i], "--bsod-msg") == 0 && i + 1 < argc) {
            copy_unescaped(cfg->bsod_msg, sizeof(cfg->bsod_msg), argv[++i]);
        } else if (strcmp(argv[i], "--initial-stopcode") == 0 && i + 1 < argc) {
            snprintf(cfg->initial_stopcode, sizeof(cfg->initial_stopcode), "%s", argv[++i]);
        } else if (strcmp(argv[i], "--url-text") == 0 && i + 1 < argc) {
            copy_unescaped(cfg->url_text, sizeof(cfg->url_text), argv[++i]);
        } else if (strcmp(argv[i], "--support-text") == 0 && i + 1 < argc) {
            copy_unescaped(cfg->support_text, sizeof(cfg->support_text), argv[++i]);
        } else if (strcmp(argv[i], "--face") == 0 && i + 1 < argc) {
            snprintf(cfg->face, sizeof(cfg->face), "%s", argv[++i]);
        } else if (strcmp(argv[i], "--font") == 0 && i + 1 < argc) {
            snprintf(cfg->font_family, sizeof(cfg->font_family), "%s", argv[++i]);
        } else if (strcmp(argv[i], "--color") == 0 && i + 1 < argc) {
            const char *hex = argv[++i];
            if (!parse_hex_color(hex, &cfg->bg_r, &cfg->bg_g, &cfg->bg_b)) {
                fprintf(stderr, "Invalid hex color: '%s' (expected #RRGGBB)\n", hex);
                return false;
            }
            snprintf(cfg->color_hex, sizeof(cfg->color_hex), "%s", hex);
        } else if (strcmp(argv[i], "--monitors") == 0 && i + 1 < argc) {
            const char *m = argv[++i];
            if (!parse_monitor_mode(m, &cfg->monitor_mode)) {
                fprintf(stderr, "Unknown monitor mode: '%s' (expected all, mirror, or primary)\n", m);
                return false;
            }
        } else if (strcmp(argv[i], "--backend") == 0 && i + 1 < argc) {
            const char *b = argv[++i];
            if (strcmp(b, "auto") == 0) cfg->backend = BACKEND_AUTO;
            else if (strcmp(b, "layer") == 0) cfg->backend = BACKEND_LAYER;
            else if (strcmp(b, "xdg") == 0) cfg->backend = BACKEND_XDG;
            else {
                fprintf(stderr, "Unknown backend: '%s' (expected auto, layer, or xdg)\n", b);
                return false;
            }
        } else if (strcmp(argv[i], "--toggle") == 0) {
            cfg->cmd = CMD_TOGGLE;
        } else if (strcmp(argv[i], "--cancel") == 0) {
            cfg->cmd = CMD_CANCEL;
        } else if (strcmp(argv[i], "--strict") == 0) {
            cfg->strict_exit = true;
            cfg->strict_explicit = true;
        } else if (strcmp(argv[i], "--easy-exit") == 0) {
            cfg->strict_exit = false;
            cfg->strict_explicit = true;
        } else if (strcmp(argv[i], "--auto-exit") == 0 && i + 1 < argc) {
            cfg->auto_exit_sec = atof(argv[++i]);
        } else {
            fprintf(stderr, "Unknown argument: %s (try --help)\n", argv[i]);
            return false;
        }
    }

    if (!cfg->strict_explicit) {
        cfg->strict_exit = (cfg->delay_sec > 0.0);
    }
    return true;
}

static bool sleep_interruptible(double seconds) {
    if (seconds <= 0.0) return true;
    struct timespec req;
    req.tv_sec = (time_t)seconds;
    req.tv_nsec = (long)((seconds - (double)req.tv_sec) * 1e9);

    while (!g_signal_quit) {
        struct timespec rem = {0, 0};
        if (nanosleep(&req, &rem) == 0) return true;
        if (errno == EINTR) {
            if (g_signal_quit) return false;
            req = rem;
            continue;
        }
        return false;
    }
    return false;
}

int main(int argc, char **argv) {
    App app;
    memset(&app, 0, sizeof(app));
    char target_arg[128];

    if (!parse_args(argc, argv, &app.cfg, target_arg, sizeof(target_arg))) {
        return 1;
    }

    get_pid_path(app.pid_path, sizeof(app.pid_path));

    if (app.cfg.cmd == CMD_DOCTOR) {
        return cmd_doctor(&app.cfg);
    }
    if (app.cfg.cmd == CMD_SETUP) {
        if (!run_setup_wizard(&app.cfg)) {
            return 0;
        }
        app.cfg.cmd = CMD_TEST;
    }
    if (app.cfg.cmd == CMD_PRESETS) {
        cmd_list_presets(&app.cfg);
        return 0;
    }
    if (app.cfg.cmd == CMD_STATUS) {
        cmd_status(&app.cfg, app.pid_path);
        return 0;
    }
    if (app.cfg.cmd == CMD_INIT) {
        if (file_exists(app.cfg.config_path)) {
            printf("Config already exists: %s\n", app.cfg.config_path);
            return 0;
        }
        if (!write_starter_config(app.cfg.config_path, app.cfg.preset_name)) {
            fprintf(stderr, "Failed to write config: %s\n", app.cfg.config_path);
            return 1;
        }
        printf("Created config: %s\n", app.cfg.config_path);
        return 0;
    }
    if (app.cfg.cmd == CMD_EDIT) {
        return cmd_edit(target_arg);
    }
    if (app.cfg.cmd == CMD_USE) {
        if (target_arg[0] == '\0') {
            fprintf(stderr, "Usage: %s use <preset>\n", argv[0]);
            return 1;
        }
        Config check = app.cfg;
        if (!apply_preset_by_name(&check, target_arg)) {
            fprintf(stderr, "Unknown preset: '%s'. Run `bsod-surprise presets` to list available presets.\n", target_arg);
            return 1;
        }
        if (!update_config_preset(app.cfg.config_path, target_arg)) {
            fprintf(stderr, "Failed to update config: %s\n", app.cfg.config_path);
            return 1;
        }
        printf("Default preset set to '%s' in %s\n", target_arg, app.cfg.config_path);
        return 0;
    }

    pid_t existing = read_running_pid(app.pid_path);

    if (app.cfg.cmd == CMD_CANCEL) {
        if (existing > 0) {
            kill(existing, SIGTERM);
            unlink(app.pid_path);
            printf("Cancelled bsod-surprise (PID %ld).\n", (long)existing);
        } else {
            printf("No active bsod-surprise instance.\n");
        }
        return 0;
    }

    if (existing > 0) {
        if (app.cfg.cmd == CMD_TOGGLE) {
            kill(existing, SIGTERM);
            unlink(app.pid_path);
            return 0;
        }
        kill(existing, SIGTERM);
        usleep(50000);
    }

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_signal;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    app.owns_pidfile = write_pidfile(app.pid_path);

    if (!sleep_interruptible(app.cfg.delay_sec)) {
        cleanup_app(&app);
        return 0;
    }

    app.xkb_ctx = xkb_context_new(XKB_CONTEXT_NO_FLAGS);
    if (!app.xkb_ctx) {
        fprintf(stderr, "Failed to create xkb context\n");
        cleanup_app(&app);
        return 1;
    }

    app.display = wl_display_connect(NULL);
    if (!app.display) {
        fprintf(stderr, "Failed to connect to Wayland display (is WAYLAND_DISPLAY set?)\n");
        cleanup_app(&app);
        return 1;
    }

    app.registry = wl_display_get_registry(app.display);
    wl_registry_add_listener(app.registry, &g_registry_listener, &app);
    wl_display_roundtrip(app.display);
    wl_display_roundtrip(app.display);

    if (!app.compositor || !app.shm) {
        fprintf(stderr, "Missing core Wayland globals (wl_compositor / wl_shm)\n");
        cleanup_app(&app);
        return 1;
    }

    if (app.cfg.backend == BACKEND_LAYER) {
        if (!app.layer_shell) {
            fprintf(stderr, "Compositor does not support zwlr_layer_shell_v1 (try --backend xdg)\n");
            cleanup_app(&app);
            return 1;
        }
        app.using_xdg_fallback = false;
    } else if (app.cfg.backend == BACKEND_XDG) {
        if (!app.xdg_wm_base) {
            fprintf(stderr, "Compositor does not support xdg_wm_base\n");
            cleanup_app(&app);
            return 1;
        }
        app.using_xdg_fallback = true;
    } else {
        if (app.layer_shell) {
            app.using_xdg_fallback = false;
        } else if (app.xdg_wm_base) {
            app.using_xdg_fallback = true;
        } else {
            fprintf(stderr, "Compositor supports neither zwlr_layer_shell_v1 nor xdg_wm_base\n");
            cleanup_app(&app);
            return 1;
        }
    }

    if (app.output_count == 0) {
        OutputSurface *os = &app.outputs[app.output_count++];
        memset(os, 0, sizeof(*os));
        os->app = &app;
        os->scale = 1;
        os->cached_pct = -1;
        os->is_primary = true;
    }

    app.start_time = now_monotonic();
    app.running = true;

    int surfaces_to_create = app.output_count;
    if (app.cfg.monitor_mode == MON_PRIMARY && surfaces_to_create > 1) {
        surfaces_to_create = 1;
    }

    for (int i = 0; i < surfaces_to_create; i++) {
        app.outputs[i].show_content =
            app.outputs[i].is_primary || (app.cfg.monitor_mode == MON_MIRROR);
        if (!setup_output_surface(&app.outputs[i])) {
            fprintf(stderr, "Failed to create Wayland overlay surface\n");
            cleanup_app(&app);
            return 1;
        }
    }

    wl_display_flush(app.display);

    int wl_fd = wl_display_get_fd(app.display);
    while (app.running && !g_signal_quit) {
        while (wl_display_prepare_read(app.display) != 0) {
            if (wl_display_dispatch_pending(app.display) < 0) {
                app.running = false;
                break;
            }
        }
        if (!app.running || g_signal_quit) {
            wl_display_cancel_read(app.display);
            break;
        }

        if (wl_display_flush(app.display) < 0 && errno != EAGAIN) {
            wl_display_cancel_read(app.display);
            break;
        }

        int timeout_ms = -1;
        if (app.cfg.auto_exit_sec > 0.0) {
            double rem = app.cfg.auto_exit_sec - (now_monotonic() - app.start_time);
            if (rem <= 0.0) {
                wl_display_cancel_read(app.display);
                break;
            }
            timeout_ms = (int)ceil(rem * 1000.0);
        }

        struct pollfd pfd = {.fd = wl_fd, .events = POLLIN};
        int ret = poll(&pfd, 1, timeout_ms);
        if (ret < 0) {
            wl_display_cancel_read(app.display);
            if (errno == EINTR) continue;
            break;
        } else if (ret == 0) {
            wl_display_cancel_read(app.display);
            if (app.cfg.auto_exit_sec > 0.0) break;
            continue;
        }

        if (pfd.revents & POLLIN) {
            if (wl_display_read_events(app.display) < 0) break;
            if (wl_display_dispatch_pending(app.display) < 0) break;
        } else {
            wl_display_cancel_read(app.display);
            if (pfd.revents & (POLLERR | POLLHUP)) break;
        }
    }

    cleanup_app(&app);
    return 0;
}
