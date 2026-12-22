/* SPDX-License-Identifier: MPL-2.0
 * Dusk & Dawn v0.6.0 — "The Hero Is Lost" Atmospheric 240x240 IPS Renderer (RGB565)
 *
 * Pure 32-bit integer graphics @ 30 FPS (zero float, zero heap, zero 64-bit mul):
 *   - 10-Phase Dawn/Day/Dusk/Final Hour Journey across 4 Biomes (Fields -> Swamp -> Volcano -> Graveyard)
 *   - Always-visible Sad Blood-Weeping Moon (no arms) & Always-visible Clock Tower
 *   - Clear 8-pose Hooded Knight progression: campfires, daytime lantern travel, graveyard prayer & giving up
 *   - Diagonal multi-layer Blood Rain with ground splashes on Day 3 & The Final Hour (water effect cleared)
 *   - 4 customizable Visual Atmosphere Themes (LANTERN, BLOODMOON, GHOSTMIST, MOSSRUIN)
 *   - Deep customizable menus: WORLD (HOME), SEED LAB (SEQ), SOUND LAB (ENV), FX RACK (FX), CUSTOM (GLO)
 */
#pragma once
#include <stdint.h>
#include "nocturne_config.h"
#include "ui_font.h"
#include "synth.h"
#include "gen_engine.h"

#define UI_W 240u
#define UI_H 240u

#define RGB565(r, g, b) ((uint16_t)((((uint32_t)(r) & 0xF8u) << 8) | (((uint32_t)(g) & 0xFCu) << 3) | ((uint32_t)(b) >> 3)))

/* ---- Base Semantic Colors ---- */
enum {
    COL_BG      = RGB565( 8,   6,  16),
    COL_PANEL   = RGB565(18,  14,  34),
    COL_PANEL2  = RGB565(30,  22,  54),
    COL_BORDER  = RGB565(62,  46, 102),
    COL_TEXT    = RGB565(242, 238, 252),
    COL_DIM     = RGB565(132, 122, 166),
    COL_AMBER   = RGB565(251, 191,  36),
    COL_PEACH   = RGB565(249, 115,  22),
    COL_ROSE    = RGB565(244,  63,  94),
    COL_MAGENTA = RGB565(217,  70, 239),
    COL_VIOLET  = RGB565(168,  85, 247),
    COL_CYAN    = RGB565( 34, 211, 238),
    COL_GREEN   = RGB565( 52, 211, 153),
};

/* ---- 4 Selectable Visual Atmosphere Themes ---- */
typedef struct {
    const char *name;
    uint16_t sky_top;
    uint16_t sky_bot;
    uint16_t moon;
    uint16_t mtn_far;
    uint16_t mtn_mid;
    uint16_t mist;
    uint16_t lantern;
    uint16_t accent;
    uint16_t accent2;
    uint16_t particle;
    uint16_t water;
} ui_theme_t;

static const ui_theme_t UI_THEMES[THEME_COUNT] = {
    /* 0: LANTERN (Midnight Twilight Indigo + Warm Golden Lantern) */
    { "LANTERN  ",
      RGB565( 8,  7, 22), RGB565(38, 18, 56), RGB565(232, 226, 255),
      RGB565(24, 16, 44), RGB565(12,  9, 24), RGB565( 96,  72, 140),
      RGB565(251,191, 36), RGB565(217, 70,239), RGB565( 34, 211, 238),
      RGB565(251,146, 60), RGB565( 14, 12, 32) },
    /* 1: BLOOD MOON (Foreboding Obsidian + Crimson Eclipse + Rising Ash) */
    { "BLOODMOON",
      RGB565(12,  4, 10), RGB565(56, 12, 24), RGB565(244,  63,  94),
      RGB565(34, 10, 18), RGB565(16,  6, 10), RGB565(128,  42,  62),
      RGB565(251,146, 60), RGB565(244, 63, 94), RGB565(251, 191,  36),
      RGB565(248,113,113), RGB565( 22,  7, 14) },
    /* 2: GHOST MIST (Cold Glacial Abyss + Spectral Cyan Phantom Light) */
    { "GHOSTMIST",
      RGB565( 4, 12, 22), RGB565(14, 44, 60), RGB565(204, 251, 255),
      RGB565(10, 28, 42), RGB565( 5, 14, 24), RGB565( 64, 148, 174),
      RGB565(103,232,249), RGB565( 34,211,238), RGB565(168,  85, 247),
      RGB565(165,243,252), RGB565(  8, 22, 34) },
    /* 3: MOSS RUIN (Ancient Sunken Crypt Emerald + Amber Fireflies) */
    { "MOSS RUIN",
      RGB565( 5, 14, 14), RGB565(18, 46, 38), RGB565(214, 248, 232),
      RGB565(12, 30, 26), RGB565( 6, 16, 14), RGB565( 58, 120, 102),
      RGB565(251,191, 36), RGB565( 52,211,153), RGB565(251, 191,  36),
      RGB565(253,224, 71), RGB565(  8, 22, 20) },
};

static const char *const LED_MODE_NAMES[LED_COUNT] = {
    "LANTERN", "THEORY ", "NIGHT  ", "STEALTH"
};

static const char *const TIME_SPEED_NAMES[TIME_SPEED_COUNT] = {
    "FROZN", "SLOW ", "NORM ", "SWIFT", "HASTE"
};

static const uint16_t LAYER_COLS[LAY_COUNT] = {
    COL_ROSE,    /* LAY_DRONE */
    COL_VIOLET,  /* LAY_SHADE */
    COL_AMBER,   /* LAY_BELLS */
    COL_CYAN     /* LAY_ATMOS */
};

/* Full 240x240 RGB565 framebuffer in .pool SRAM (115,200 bytes) */
static uint16_t ui_fb[UI_W * UI_H] NOCT_POOL;

/* ---- Ultra-Fast 32-Bit Integer Color & Animation Primitives ---- */

static uint16_t ui_blend565(uint16_t a, uint16_t b, uint32_t t)
{
    if (t == 0u)  return a;
    if (t >= 16u) return b;
    uint32_t it = 16u - t;
    uint32_t ra = (a >> 11) & 0x1Fu, ga = (a >> 5) & 0x3Fu, ba = a & 0x1Fu;
    uint32_t rb = (b >> 11) & 0x1Fu, gb = (b >> 5) & 0x3Fu, bb = b & 0x1Fu;
    uint32_t r  = (ra * it + rb * t) >> 4;
    uint32_t g  = (ga * it + gb * t) >> 4;
    uint32_t bl = (ba * it + bb * t) >> 4;
    return (uint16_t)((r << 11) | (g << 5) | bl);
}

static uint32_t ui_pulse16(uint32_t now_ms, uint32_t shift)
{
    uint32_t mask = (1u << (shift + 5u)) - 1u;
    uint32_t half = 1u << (shift + 4u);
    uint32_t ph   = now_ms & mask;
    if (ph >= half) ph = (mask + 1u) - ph;
    return ph >> shift;
}

static int32_t ui_ease_out(uint32_t now_ms, uint32_t start_ms, uint32_t dur_ms, int32_t max_px)
{
    if (start_ms == 0u || dur_ms == 0u) return 0;
    int32_t diff = (int32_t)(now_ms - start_ms);
    if (diff < 0 || (uint32_t)diff >= dur_ms) return 0;
    uint32_t rem = dur_ms - (uint32_t)diff;
    int32_t num  = (int32_t)(rem * rem) * max_px;
    return num / (int32_t)(dur_ms * dur_ms);
}

static int32_t ui_lerp_step(int32_t cur, int32_t tgt)
{
    int32_t d = tgt - cur;
    if (d > -2 && d < 2) return tgt;
    return cur + (d / 2);
}

static void ui_clear(uint16_t col)
{
    uint32_t i;
    for (i = 0; i < UI_W * UI_H; i++) ui_fb[i] = col;
}

static inline void ui_pset(int32_t x, int32_t y, uint16_t col)
{
    if ((uint32_t)x < UI_W && (uint32_t)y < UI_H)
        ui_fb[(uint32_t)y * UI_W + (uint32_t)x] = col;
}

static inline void ui_pblend(int32_t x, int32_t y, uint16_t col, uint32_t alpha16)
{
    if ((uint32_t)x < UI_W && (uint32_t)y < UI_H) {
        uint32_t idx = (uint32_t)y * UI_W + (uint32_t)x;
        ui_fb[idx] = ui_blend565(ui_fb[idx], col, alpha16);
    }
}

static void ui_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t col)
{
    if (w <= 0 || h <= 0) return;
    int32_t x0 = x < 0 ? 0 : x;
    int32_t y0 = y < 0 ? 0 : y;
    int32_t x1 = x + w > (int32_t)UI_W ? (int32_t)UI_W : x + w;
    int32_t y1 = y + h > (int32_t)UI_H ? (int32_t)UI_H : y + h;
    int32_t yy, xx;
    for (yy = y0; yy < y1; yy++) {
        uint16_t *row = &ui_fb[(uint32_t)yy * UI_W];
        for (xx = x0; xx < x1; xx++) row[xx] = col;
    }
}

static void ui_blend_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t col, uint32_t alpha16)
{
    if (w <= 0 || h <= 0 || alpha16 == 0u) return;
    int32_t x0 = x < 0 ? 0 : x;
    int32_t y0 = y < 0 ? 0 : y;
    int32_t x1 = x + w > (int32_t)UI_W ? (int32_t)UI_W : x + w;
    int32_t y1 = y + h > (int32_t)UI_H ? (int32_t)UI_H : y + h;
    int32_t yy, xx;
    for (yy = y0; yy < y1; yy++) {
        uint16_t *row = &ui_fb[(uint32_t)yy * UI_W];
        for (xx = x0; xx < x1; xx++) row[xx] = ui_blend565(row[xx], col, alpha16);
    }
}

static void ui_box(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t fill, uint16_t border)
{
    ui_rect(x, y, w, h, fill);
    ui_rect(x, y, w, 1, border);
    ui_rect(x, y + h - 1, w, 1, border);
    ui_rect(x, y, 1, h, border);
    ui_rect(x + w - 1, y, 1, h, border);
}

static void ui_circle_fill(int32_t cx, int32_t cy, int32_t r, uint16_t col)
{
    int32_t dy, dx, r2 = r * r;
    for (dy = -r; dy <= r; dy++) {
        for (dx = -r; dx <= r; dx++) {
            if (dx * dx + dy * dy <= r2) ui_pset(cx + dx, cy + dy, col);
        }
    }
}

/* Soft translucent radial glow halo (lantern light & moon aura) */
static void ui_halo(int32_t cx, int32_t cy, int32_t r, uint16_t col, uint32_t max_alpha)
{
    int32_t dy, dx, r2 = r * r;
    if (r2 <= 0) return;
    for (dy = -r; dy <= r; dy++) {
        int32_t py = cy + dy;
        if ((uint32_t)py >= UI_H) continue;
        int32_t dy2 = dy * dy;
        for (dx = -r; dx <= r; dx++) {
            int32_t px = cx + dx;
            if ((uint32_t)px >= UI_W) continue;
            int32_t d2 = dx * dx + dy2;
            if (d2 < r2) {
                uint32_t a = ((uint32_t)(r2 - d2) * max_alpha) / (uint32_t)r2;
                if (a > 0u) {
                    uint32_t idx = (uint32_t)py * UI_W + (uint32_t)px;
                    ui_fb[idx] = ui_blend565(ui_fb[idx], col, a);
                }
            }
        }
    }
}

static void ui_star(int32_t x, int32_t y, uint32_t phase, uint16_t col)
{
    uint32_t b = ui_pulse16(phase, 4u);
    if (b < 3u) return;
    ui_pblend(x, y, col, b);
    if (b >= 11u) {
        uint32_t arm = b >> 2;
        ui_pblend(x - 1, y, col, arm);
        ui_pblend(x + 1, y, col, arm);
        ui_pblend(x, y - 1, col, arm);
        ui_pblend(x, y + 1, col, arm);
    }
}

static void ui_char(int32_t x, int32_t y, char ch, uint16_t col, uint32_t scale)
{
    const uint8_t *g;
    if (ch == 'b')      g = GLYPH_FLAT_B;
    else if (ch == 'm') g = GLYPH_MINOR_M;
    else {
        if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 32);
        if (ch < 32 || ch > 95) ch = '?';
        g = FONT5X7[ch - 32];
    }
    uint32_t cx, cy;
    for (cx = 0; cx < 5u; cx++) {
        uint8_t bits = g[cx];
        for (cy = 0; cy < 7u; cy++) {
            if (bits & (1u << cy)) {
                if (scale == 1u)
                    ui_pset(x + (int32_t)cx, y + (int32_t)cy, col);
                else
                    ui_rect(x + (int32_t)(cx * scale), y + (int32_t)(cy * scale), (int32_t)scale, (int32_t)scale, col);
            }
        }
    }
}

static void ui_text(int32_t x, int32_t y, const char *s, uint16_t col, uint32_t scale)
{
    int32_t step = (int32_t)(6u * scale);
    while (*s) {
        ui_char(x, y, *s++, col, scale);
        x += step;
    }
}

static void ui_num(int32_t x, int32_t y, int32_t val, uint16_t col, uint32_t scale)
{
    char buf[12];
    uint32_t i = 0, j;
    if (val < 0) { ui_char(x, y, '-', col, scale); x += (int32_t)(6u * scale); val = -val; }
    do { buf[i++] = (char)('0' + (val % 10)); val /= 10; } while (val > 0 && i < 10u);
    for (j = 0; j < i; j++) {
        ui_char(x, y, buf[i - 1u - j], col, scale);
        x += (int32_t)(6u * scale);
    }
}

static void ui_seed6(int32_t x, int32_t y, uint32_t seed, uint16_t col, uint32_t scale)
{
    char buf[8];
    uint32_t v = seed % 1000000u;
    int32_t i;
    buf[0] = '#';
    for (i = 6; i >= 1; i--) {
        buf[i] = (char)('0' + (v % 10u));
        v /= 10u;
    }
    buf[7] = '\0';
    ui_text(x, y, buf, col, scale);
}

/* ---- Shared UI & Customization State ---- */
typedef struct {
    uint8_t  mode;
    uint8_t  sound_page;       /* 0 = TONE, 1 = ENV/LFO */
    uint8_t  fx_page;          /* 0 = CATHEDRAL, 1 = TAPE/MSTR */
    uint8_t  custom_page;      /* 0 = INSTRUMENT FREQ (KNOB 1-4), 1 = MIX/THEME/LEDS/ROOT */
    uint8_t  theme;            /* 0..3 THEME_* */
    uint8_t  led_mode;         /* 0..3 LED_* */
    uint8_t  auto_play;        /* 1 = auto-play on boot */
    uint8_t  pfx_latch_mode;   /* 0 = momentary perf FX, 1 = toggle latch */
    uint8_t  flash_ok;
    uint32_t flash_jedec;
    uint8_t  usb_connected;
    uint32_t splash_start_ms;
    uint32_t moon_time_ms;     /* virtual cycle clock (0..CYCLE_TOTAL_MS-1), scaled by time_speed */
    uint32_t last_tick_ms;     /* last wall-clock timestamp for smooth delta accumulation */
    uint8_t  time_speed;       /* 0=FROZEN, 1=SLOW, 2=NORMAL, 3=SWIFT, 4=HASTE */
    uint8_t  prev_cycle_phase; /* tracks last announced phase (0..6) */
    uint8_t  culmination;      /* 0..127 final-moment bloom before Dawn 1 rebirth */
    uint32_t rebirth_flash_ms; /* white-gold seamless sunrise dissolve timestamp */
    uint32_t scale_flash_until;
    uint32_t seed_flash_ms;    /* golden flare when rolling a new seed */
    uint32_t mode_anim_ms;
    int8_t   mode_anim_dir;
    uint32_t knob_anim_ms[4];
    uint32_t step_flash_ms;
    uint8_t  step_flash_idx;
    char     last_note[8];
    char     toast[30];
    uint32_t toast_start_ms;
    uint32_t toast_until;
    uint16_t toast_col;
} ui_state_t;

typedef struct {
    uint8_t init;
    int32_t seed_row_y;
    int32_t engine_x;
    int32_t vu_l, vu_r;
} ui_anim_t;

static ui_state_t g_ui;
static ui_anim_t  g_ui_anim;

static void ui_anim_reset(void)
{
    g_ui_anim.init       = 1;
    g_ui_anim.seed_row_y = 78;
    g_ui_anim.engine_x   = 8;
    g_ui_anim.vu_l       = 0;
    g_ui_anim.vu_r       = 0;
}

static void ui_set_mode(uint8_t new_mode, uint32_t now_ms)
{
    if (new_mode != g_ui.mode) {
        g_ui.mode_anim_dir = (new_mode > g_ui.mode) ? 1 : -1;
        g_ui.mode_anim_ms  = now_ms ? now_ms : 1u;
        g_ui.mode          = new_mode;
    }
}

static void ui_toast(const char *msg, uint16_t col, uint32_t now_ms, uint32_t dur_ms)
{
    uint32_t i = 0;
    while (msg[i] && i + 1u < sizeof(g_ui.toast)) { g_ui.toast[i] = msg[i]; i++; }
    g_ui.toast[i]       = '\0';
    g_ui.toast_col      = col;
    g_ui.toast_start_ms = now_ms ? now_ms : 1u;
    g_ui.toast_until    = now_ms + dur_ms;
}

/* ---- Mode 0: Animated "Lost Hero" Lantern Ignition Boot Splash ---- */
static void ui_draw_splash(const ui_state_t *us, uint32_t now_ms)
{
    const ui_theme_t *th = &UI_THEMES[us->theme % THEME_COUNT];
    uint32_t elapsed = now_ms - us->splash_start_ms;
    uint32_t prog = elapsed > 1500u ? 1500u : elapsed;
    uint32_t y, i;

    /* Deep twilight sky gradient */
    for (y = 0; y < 164u; y++) {
        uint32_t t = (y * 16u) / 164u;
        ui_rect(0, (int32_t)y, 240, 1, ui_blend565(th->sky_top, th->sky_bot, t));
    }
    ui_rect(0, 164, 240, 76, th->mtn_mid);

    /* Twinkling stars */
    static const uint8_t ST[10][2] = {
        {22,18},{62,32},{118,14},{176,24},{218,36},
        {36,68},{92,58},{154,62},{204,74},{14,98}
    };
    for (i = 0; i < 10u; i++) ui_star(ST[i][0], ST[i][1], now_ms + i * 173u, th->moon);

    /* Igniting Hero Lantern in the center of the mist (radius blooms from 6 -> 44 px!) */
    int32_t halo_r = 8 + (int32_t)((prog * 38u) / 1500u);
    ui_halo(120, 134, halo_r, th->lantern, 10u);
    ui_halo(120, 134, halo_r >> 1, COL_TEXT, 7u);
    /* Silhouetted lantern cage & tiny cloaked hero silhouette beside it */
    ui_rect(118, 129, 5, 9, th->lantern);
    ui_box(117, 128, 7, 11, th->lantern, COL_TEXT);
    /* Hero silhouette left of lantern */
    ui_rect(103, 126, 7, 24, th->mtn_mid);
    ui_circle_fill(106, 123, 4, th->mtn_mid);
    ui_rect(109, 130, 8, 2, th->mtn_mid); /* arm holding lantern */
    /* Gentle mist sweeping over base */
    int32_t mx = (int32_t)((elapsed >> 4) % 240u);
    ui_blend_rect(0, 152, 240, 14, th->mist, 4u);
    ui_blend_rect(mx - 80, 156, 120, 6, th->mist, 5u);

    int32_t dy = ui_ease_out(elapsed, 1u, 360u, -12);
    ui_text(30, 32 + dy, "DUSK & DAWN", COL_TEXT, 3);
    ui_text(64, 64 + dy, "THE HERO IS LOST", th->lantern, 1);
    ui_text(50, 82, "DARK AMBIENT SEED SYNTH", th->accent2, 1);

    ui_text(86, 180, "BY XUNEZA", COL_DIM, 1);

    int32_t bw = (int32_t)((prog * 180u) / 1500u);
    ui_box(30, 198, 180, 8, COL_BG, COL_BORDER);
    if (bw > 0) {
        ui_rect(31, 199, bw, 6, th->accent);
        if (bw > 4) ui_rect(31 + bw - 4, 199, 4, 6, th->lantern);
    }
    const char *fl = (us->flash_jedec == FL_JEDEC_UC25HQ80) ? "FLASH: UC25HQ80 OK" :
                     (us->flash_jedec == FL_JEDEC_PUYA_P25Q80) ? "FLASH: P25Q80 OK" : "FLASH: RAM MODE";
    ui_text(64, 218, fl, us->flash_ok ? COL_GREEN : COL_AMBER, 1);
}

/* ---- Shared Atmospheric Top Header (y = 0..26) ---- */
static void ui_draw_header(const synth_t *sy, const gen_engine_t *g, const ui_state_t *us, uint32_t now_ms)
{
    static const char *const MLBL[MODE_COUNT] = { "BOOT", "WRLD", "SEED", "SND ", "FX  ", "CUST" };
    const ui_theme_t *th = &UI_THEMES[us->theme % THEME_COUNT];
    uint32_t pulse = ui_pulse16(now_ms, 5u);

    ui_rect(0, 0, 240, 26, COL_PANEL);
    ui_rect(0, 26, 240, 1, COL_BORDER);

    /* Animated transition sweep or quiet lantern runner along divider */
    int32_t tr = ui_ease_out(now_ms, us->mode_anim_ms, 170u, 240);
    if (tr > 0) {
        int32_t sx = (us->mode_anim_dir >= 0) ? (240 - tr) : tr - 42;
        ui_rect(sx, 25, 44, 2, th->lantern);
    } else if (g->playing) {
        int32_t rx = (int32_t)((now_ms >> 4) % 240u);
        ui_rect(rx, 26, 22, 1, ui_blend565(COL_BORDER, th->lantern, 9u));
    }

    /* Mode pill */
    ui_rect(4, 4, 34, 18, th->accent);
    ui_text(7, 9, MLBL[us->mode % MODE_COUNT], COL_BG, 1);

    /* Active Layer pill */
    uint8_t lay = g->active_layer % LAY_COUNT;
    ui_box(42, 4, 34, 18, COL_PANEL2, LAYER_COLS[lay]);
    ui_text(46, 9, LAYER_NAMES[lay], LAYER_COLS[lay], 1);

    /* Key + Scale badge (pulses on scale swap) */
    uint8_t sc_fl = ((int32_t)(us->scale_flash_until - now_ms) > 0) ? 1u : 0u;
    uint16_t sc_col = sc_fl ? ui_blend565(th->lantern, COL_TEXT, pulse >> 1) : th->accent2;
    ui_text(80, 9, NOTE_NAMES[g->root % 12u], sc_col, 1);
    ui_text(94, 9, AMBIENT_SCALES[g->scale % SCALE_COUNT].short_name, sc_col, 1);

    /* FREEZE / HOLD / PLAY badge */
    if (sy->fx.freeze || (sy->fx.perf_flags & PFX_FREEZE)) {
        ui_rect(130, 5, 34, 16, ui_blend565(COL_CYAN, COL_TEXT, pulse >> 2));
        ui_text(133, 9, "FRZ!", COL_BG, 1);
    } else if (g->motif_lock) {
        ui_rect(130, 5, 34, 16, COL_AMBER);
        ui_text(133, 9, "LOCK", COL_BG, 1);
    } else if (g->playing) {
        ui_box(130, 5, 34, 16, COL_BG, ui_blend565(th->lantern, COL_GREEN, pulse >> 1));
        ui_text(134, 9, "LIVE", COL_GREEN, 1);
    } else {
        ui_box(130, 5, 34, 16, COL_BG, COL_BORDER);
        ui_text(134, 9, "PAUS", COL_DIM, 1);
    }

    /* BPM */
    ui_num(169, 9, g->bpm, COL_DIM, 1);

    /* Flash chip + USB status */
    const char *fl = (us->flash_jedec == FL_JEDEC_UC25HQ80) ? "UC25" :
                     (us->flash_jedec == FL_JEDEC_PUYA_P25Q80) ? "P25Q" : "RAM!";
    ui_text(196, 9, fl, us->flash_ok ? COL_GREEN : COL_ROSE, 1);
    ui_rect(228, 9, 8, 8, us->usb_connected ? COL_CYAN : COL_BORDER);
}

/* ---- Shared Bottom 4-Knob Tactile Bar (y = 193..239) ---- */
static void ui_draw_knob_bar(const char *const lbl[4], const int32_t val[4],
                             const int32_t maxv[4], const uint16_t cols[4],
                             const ui_state_t *us, uint32_t now_ms)
{
    uint32_t i;
    ui_rect(0, 193, 240, 1, COL_BORDER);
    ui_rect(0, 194, 240, 46, COL_PANEL);
    for (i = 0; i < 4u; i++) {
        int32_t x = 4 + (int32_t)i * 59;
        int32_t glow = ui_ease_out(now_ms, us->knob_anim_ms[i], 240u, 16);
        uint16_t acc = (glow > 0) ? ui_blend565(cols[i], COL_TEXT, (uint32_t)glow >> 1) : cols[i];
        uint16_t brd = (glow > 0) ? ui_blend565(COL_BORDER, cols[i], (uint32_t)glow) : COL_BORDER;
        ui_box(x, 198, 55, 38, (glow > 6) ? COL_PANEL2 : COL_BG, brd);
        ui_text(x + 4, 202, lbl[i], (glow > 4) ? acc : COL_DIM, 1);
        int32_t v = val[i] < 0 ? 0 : (val[i] > maxv[i] ? maxv[i] : val[i]);
        int32_t bw = maxv[i] > 0 ? (v * 47) / maxv[i] : 0;
        ui_rect(x + 4, 213, 47, 8, COL_PANEL2);
        if (bw > 0) {
            ui_rect(x + 4, 213, bw, 8, acc);
            if (bw >= 3) ui_rect(x + 4 + bw - 2, 213, 2, 8, COL_TEXT);
        }
        ui_num(x + 4, 224, val[i], COL_TEXT, 1);
    }
}

/* ---- 10-Phase Always-Visible Sad Weeping Moon (Day & Night Clarity, Zero Arms, Bloody Tears) ---- */
static void ui_draw_ominous_moon(int32_t mx, int32_t my, int32_t r, uint32_t prog,
                                 uint32_t phase, uint8_t is_day, uint8_t culm,
                                 const ui_theme_t *th, uint32_t now_ms, int32_t audio_pk)
{
    uint32_t pulse  = ui_pulse16(now_ms, 4u); /* 0..16 gentle glow & tear shimmer */
    uint32_t dread  = (prog * 16u) / 1000u;   /* 0..16 intensifies Dawn 1 -> Final Hour */
    uint32_t culm16 = (uint32_t)culm >> 3;    /* 0..15 golden-white climax flare */

    /* 1. Soft Celestial Halo (lighter & airy during daytime, eerie rose-amber at dusk/final hour) */
    uint16_t aura_col = is_day ? ui_blend565(COL_TEXT, COL_ROSE, phase >= 6u ? 5u : 1u)
                               : ui_blend565(th->moon, COL_ROSE, (dread * 10u) >> 4);
    if (culm16 > 0u) aura_col = ui_blend565(aura_col, COL_TEXT, culm16);
    ui_halo(mx, my, r + (is_day ? 7 : 11) + (int32_t)(dread >> 2) + (int32_t)culm16,
            aura_col, is_day ? 4u : (4u + (dread >> 3)));

    /* 2. High-Contrast Shaded Lunar Sphere (crisp pale alabaster in daylight, silver-stone at night) */
    uint16_t stone_dk  = is_day ? RGB565(94, 98, 122)  : ui_blend565(COL_BG, th->moon, 7u);
    uint16_t stone_mid = is_day ? RGB565(204, 206, 220) : ui_blend565(th->mtn_far, th->moon, 12u);
    uint16_t stone_hi  = is_day ? RGB565(238, 238, 248) : ui_blend565(stone_mid, th->moon, 11u);
    uint16_t cavity    = RGB565(18, 8, 22);
    uint16_t blood_dk  = RGB565(132, 10, 24);
    uint16_t blood_mid = RGB565(212, 22, 46);
    uint16_t blood_hi  = RGB565(252, 82, 102);

    ui_circle_fill(mx, my, r, stone_dk);
    ui_circle_fill(mx - (r >> 4), my - (r >> 4), r - 1, stone_mid);
    if (r >= 13) {
        ui_circle_fill(mx - (r >> 3), my - (r >> 2), (r * 2) / 3, stone_hi);
    }

    /* Subtle lunar craters on forehead & temples */
    int32_t cr1 = r / 6;
    if (cr1 >= 2) {
        uint16_t cr_in = ui_blend565(stone_dk, stone_mid, 6u);
        ui_circle_fill(mx - (r * 2) / 5, my - (r * 3) / 5, cr1, stone_dk);
        if (cr1 >= 3) ui_circle_fill(mx - (r * 2) / 5 + 1, my - (r * 3) / 5 + 1, cr1 - 2, cr_in);
        ui_circle_fill(mx + (r * 1) / 3, my - (r * 5) / 8, cr1 - 1, stone_dk);
        ui_circle_fill(mx - (r * 7) / 10, my - (r * 1) / 10, cr1 - 1, stone_dk);
        ui_circle_fill(mx + (r * 2) / 3, my + (r * 1) / 7, cr1 - 1, stone_dk);
    }

    /* 3. Weathered Lunar Fractures (crimson grief veins glow on Day 3 & Final Hour) */
    if (r >= 15) {
        uint16_t crack_col = stone_dk;
        if (phase >= 6u) {
            uint16_t vein = (phase >= 9u) ? ui_blend565(blood_mid, COL_AMBER, 4u + (pulse >> 2))
                                          : ui_blend565(stone_dk, blood_mid, 8u + (pulse >> 2));
            if (culm16 > 0u) vein = ui_blend565(vein, COL_TEXT, culm16);
            crack_col = vein;
        }
        int32_t f, flen = r / 2;
        for (f = 0; f < flen; f++) {
            int32_t fx1 = mx - (r / 4) - (f / 2) + ((f & 4) ? 1 : 0);
            int32_t fy1 = my - (r * 4) / 5 + f;
            ui_pset(fx1, fy1, crack_col);
            int32_t fx2 = mx + (r / 3) + (f / 2);
            int32_t fy2 = my - (r / 2) + (f / 2) + ((f & 2) ? 1 : 0);
            ui_pset(fx2, fy2, crack_col);
        }
    }

    /* 4. Sad Heavy-Lidded Weeping Eyes & Drooping Grief Brows (/   \) */
    int32_t ex = (r * 3) / 8;
    int32_t ey = my - (r / 7);
    int32_t ew = (r >= 16) ? ((r / 5) + 1) : (r / 5);
    int32_t eh = (r >= 16) ? ((r / 6) + 1) : (r / 6);
    if (ew < 2) ew = 2;
    if (eh < 2) eh = 2;

    ui_circle_fill(mx - ex, ey, eh + (r >= 18 ? 1 : 0), cavity);
    ui_circle_fill(mx + ex, ey, eh + (r >= 18 ? 1 : 0), cavity);
    ui_rect(mx - ex - ew, ey - eh + 1, ew * 2 + 1, eh * 2 - 1, cavity);
    ui_rect(mx + ex - ew, ey - eh + 1, ew * 2 + 1, eh * 2 - 1, cavity);

    uint32_t eye_glow = (pulse >> 2) + ((uint32_t)(audio_pk > 0 ? audio_pk : 0) >> 13);
    if (eye_glow > 16u) eye_glow = 16u;
    uint16_t eye_col = ui_blend565(stone_hi, blood_hi, 6u + (dread >> 1));
    if (phase >= 6u) eye_col = ui_blend565(blood_mid, COL_AMBER, 5u + (eye_glow >> 2));
    if (culm16 > 0u) eye_col = ui_blend565(eye_col, COL_TEXT, culm16);

    int32_t er = eh > 1 ? eh - 1 : 1;
    ui_circle_fill(mx - ex, ey + 1, er, eye_col);
    ui_circle_fill(mx + ex, ey + 1, er, eye_col);
    ui_pset(mx - ex + (er > 1 ? 1 : 0), ey + 1, COL_TEXT);
    ui_pset(mx + ex - (er > 1 ? 1 : 0), ey + 1, COL_TEXT);

    int32_t b, brow_len = ew * 2 + 2;
    for (b = 0; b < brow_len; b++) {
        int32_t lift = (b * (eh + 2)) / (brow_len > 1 ? brow_len : 1);
        int32_t lx_b = (mx - ex - ew - 1) + b;
        int32_t rx_b = (mx + ex + ew + 1) - b;
        int32_t by_b = (ey - 1) - lift;
        ui_rect(lx_b, by_b, 2, (r >= 22) ? 2 : 1, cavity);
        ui_rect(rx_b - 1, by_b, 2, (r >= 22) ? 2 : 1, cavity);
        ui_pset(lx_b, by_b - 1, stone_hi);
        ui_pset(rx_b, by_b - 1, stone_hi);
    }

    int32_t ny = my + (r / 8);
    if (r >= 15) ui_rect(mx - 1, ey + 1, 2, (ny - ey) + 1, stone_dk);

    /* 5. Profuse Crimson Bloody Tears Streaming Down Cheeks & Dripping Below the Moon */
    {
        int32_t tear_w = (phase >= 6u && r >= 22) ? 3 : ((r >= 15) ? 2 : 1);
        int32_t stream_len = (r * 7) / 8 + (int32_t)(phase >= 6u ? 6 : 2);
        int32_t t;
        for (t = 0; t < stream_len; t++) {
            int32_t ty = ey + eh + t;
            int32_t sway = ((t >> 2) + (int32_t)((now_ms / 180u) & 1u)) & 1;
            int32_t lx_t = mx - ex - (t / 7) + sway;
            int32_t rx_t = mx + ex + (t / 7) - sway;
            int32_t dy_c = ty - my, dxl = lx_t - mx, dxr = rx_t - mx;
            uint16_t c_main = (t & 3) == 0 ? blood_hi : blood_mid;
            if (dxl * dxl + dy_c * dy_c <= r * r) {
                ui_rect(lx_t, ty, tear_w, 1, c_main);
                if (tear_w >= 2) ui_pset(lx_t - 1, ty, blood_dk);
            }
            if (dxr * dxr + dy_c * dy_c <= r * r) {
                ui_rect(rx_t - tear_w + 1, ty, tear_w, 1, c_main);
                if (tear_w >= 2) ui_pset(rx_t + 1, ty, blood_dk);
            }
            if (r >= 14 && t < (stream_len * 3) / 4) {
                int32_t lx2 = mx - ex + (ew >> 1) + ((t >> 3) & 1);
                int32_t rx2 = mx + ex - (ew >> 1) - ((t >> 3) & 1);
                int32_t d2l = lx2 - mx, d2r = rx2 - mx;
                if (d2l * d2l + dy_c * dy_c <= r * r) ui_rect(lx2, ty, (phase >= 5u) ? 2 : 1, 1, blood_dk);
                if (d2r * d2r + dy_c * dy_c <= r * r) ui_rect(rx2, ty, (phase >= 5u) ? 2 : 1, 1, blood_dk);
            }
        }

        uint32_t drop_cnt = 4u + (phase >= 3u ? 2u : 0u) + (phase >= 6u ? 2u : 0u);
        uint32_t k;
        for (k = 0; k < drop_cnt; k++) {
            int32_t side = (k & 1u) ? 1 : -1;
            int32_t x_off = side * (ex + (int32_t)((k >> 1) * 3) - 2);
            if (x_off > r - 2) x_off = r - 2;
            if (x_off < -(r - 2)) x_off = -(r - 2);
            uint32_t fall_span = 26u + (uint32_t)r + (phase >= 6u ? 18u : 6u);
            uint32_t spd = 34u + (k & 3u) * 7u;
            uint32_t dt = (now_ms / spd + k * 19u) % fall_span;
            int32_t dx_p = mx + x_off;
            int32_t dy_p = ey + eh + (int32_t)dt;
            if (dy_p < 144) {
                ui_pset(dx_p, dy_p, blood_hi);
                ui_pset(dx_p, dy_p + 1, blood_mid);
                if (r >= 18) ui_pset(dx_p + side, dy_p + 1, blood_dk);
                ui_pblend(dx_p, dy_p - 1, blood_mid, 11u);
                ui_pblend(dx_p, dy_p - 2, blood_dk, 7u);
            }
        }
    }

    /* 6. Mournful Downturned Weeping Frown (zero teeth) */
    int32_t sy = my + (r * 3) / 8;
    int32_t mw = (r * 2) / 5;
    if (mw < 3) mw = 3;
    int32_t m_thick = (r >= 24) ? 3 : ((r >= 15) ? 2 : 1);
    int32_t dx;
    for (dx = -mw; dx <= mw; dx++) {
        int32_t curve = (dx * dx) / (r > 12 ? (r / 2 + 2) : 6);
        int32_t cy = sy + curve;
        int32_t adx = dx < 0 ? -dx : dx;
        int32_t local_h = m_thick - (adx * m_thick) / (mw + 3);
        if (local_h < 1) local_h = 1;
        ui_rect(mx + dx, cy, 1, local_h + 1, cavity);
        if (adx < (mw * 3) / 4) ui_pset(mx + dx, cy + local_h + 1, stone_dk);
    }
}

/* ---- Always-Visible Ancient Clock Tower (Scales by Distance Across All 4 Biomes!) ---- */
static void ui_draw_clock_tower(int32_t tx, int32_t base_y, uint8_t dist_scale,
                                uint32_t moon_time_ms, uint32_t phase, uint8_t is_day,
                                uint8_t culm, const ui_theme_t *th, uint32_t now_ms)
{
    /* dist_scale: 0 = far distant (Swamp/Volcano), 1 = mid-distance (Fields), 2 = looming close (Graveyard) */
    uint16_t tower_col = is_day ? RGB565(64, 72, 92) : ui_blend565(th->mtn_far, COL_BG, 5u);
    uint16_t edge_col  = is_day ? RGB565(118, 128, 148) : ui_blend565(th->mtn_far, th->moon, 5u);
    uint32_t pulse     = ui_pulse16(now_ms, 5u);
    uint32_t culm16    = (uint32_t)culm >> 3;

    int32_t sh_w = (dist_scale == 2u) ? 16 : ((dist_scale == 1u) ? 14 : 10);
    int32_t sh_h = (dist_scale == 2u) ? 58 : ((dist_scale == 1u) ? 46 : 36);
    int32_t bf_w = sh_w - 4;
    int32_t bf_h = (dist_scale == 2u) ? 14 : ((dist_scale == 1u) ? 11 : 9);
    int32_t roof_h = (dist_scale == 2u) ? 14 : ((dist_scale == 1u) ? 11 : 8);
    int32_t dial_r = (dist_scale == 2u) ? 6 : ((dist_scale == 1u) ? 5 : 4);

    /* Stone base, tower shaft, belfry ledge, belfry chamber & gothic spire */
    ui_rect(tx - (sh_w >> 1) - 2, base_y - 14, sh_w + 4, 16, tower_col);
    ui_rect(tx - (sh_w >> 1), base_y - sh_h, sh_w, sh_h, tower_col);
    ui_rect(tx - (sh_w >> 1) - 1, base_y - sh_h - 2, sh_w + 2, 3, tower_col);
    ui_rect(tx - (bf_w >> 1), base_y - sh_h - bf_h, bf_w, bf_h, tower_col);

    int32_t k;
    for (k = 0; k < roof_h; k++) {
        int32_t hw = (bf_w >> 1) + 1 - ((k * ((bf_w >> 1) + 1)) / (roof_h + 1));
        if (hw < 1) hw = 1;
        ui_rect(tx - hw, base_y - sh_h - bf_h - k, hw * 2, 1, tower_col);
    }
    ui_rect(tx, base_y - sh_h - bf_h - roof_h - 6, 1, 7, tower_col);
    ui_rect(tx - (sh_w >> 1), base_y - sh_h + 1, 1, sh_h - 4, edge_col);

    /* Warm belfry slit windows */
    uint16_t slit_c = ui_blend565(th->lantern, COL_ROSE, phase >= 8u ? 7u : 2u);
    ui_rect(tx - 2, base_y - sh_h - bf_h + 3, 1, 4, slit_c);
    ui_rect(tx + 1, base_y - sh_h - bf_h + 3, 1, 4, slit_c);

    /* Luminous Clock Face */
    int32_t dy = base_y - sh_h + 10;
    uint16_t dial_halo = (culm16 > 0u) ? ui_blend565(th->lantern, COL_TEXT, culm16)
                                       : ((phase >= 8u) ? COL_PEACH : th->lantern);
    if (!is_day || culm16 > 0u) {
        ui_halo(tx, dy, dial_r + 5 + (int32_t)(culm16 >> 1), dial_halo, 5u + (culm16 >> 2));
    }
    ui_circle_fill(tx, dy, dial_r + 1, COL_BG);
    uint16_t face_col = (culm16 > 0u) ? ui_blend565(COL_AMBER, COL_TEXT, 6u + (culm16 >> 1))
                                      : ui_blend565(th->lantern, COL_TEXT, is_day ? 10u : 6u);
    ui_circle_fill(tx, dy, dial_r, face_col);

    uint16_t tick_c = ui_blend565(COL_BG, face_col, 5u);
    ui_pset(tx, dy - (dial_r - 1), tick_c);
    ui_pset(tx + (dial_r - 1), dy, tick_c);
    ui_pset(tx, dy + (dial_r - 1), tick_c);
    ui_pset(tx - (dial_r - 1), dy, tick_c);

    /* Live Clock Hand: sweeps from 6:00 (Dawn 1) clockwise to 12:00 midnight (Final Culmination)! */
    static const int8_t HDX[12] = {  0,  2,  3,  4,  3,  2,  0, -2, -3, -4, -3, -2 };
    static const int8_t HDY[12] = { -4, -3, -2,  0,  2,  3,  4,  3,  2,  0, -2, -3 };
    uint32_t cyc_pos = (moon_time_ms % CYCLE_TOTAL_MS);
    uint32_t h_idx = (6u + (cyc_pos * 6u) / CYCLE_TOTAL_MS) % 12u;
    if (phase == (CYCLE_PHASE_COUNT - 1u) && culm > 48u) h_idx = 0u;
    int32_t hx_end = (HDX[h_idx] * dial_r) / 5;
    int32_t hy_end = (HDY[h_idx] * dial_r) / 5;
    ui_pset(tx, dy, COL_BG);
    ui_pset(tx + (hx_end / 2), dy + (hy_end / 2), COL_BG);
    ui_pset(tx + hx_end, dy + hy_end, COL_BG);

    /* Expanding golden chime pulse ring at Final Culmination */
    if (culm > 16u) {
        int32_t rr = 9 + (int32_t)((now_ms / 24u) % 20u);
        uint16_t chime_c = ui_blend565(COL_AMBER, COL_TEXT, culm16);
        int32_t a;
        for (a = -rr; a <= rr; a += 2) {
            ui_pblend(tx + a, dy - (rr - (a < 0 ? -a : a)), chime_c, 7u);
            ui_pblend(tx + a, dy + (rr - (a < 0 ? -a : a)), chime_c, 7u);
        }
    }
    (void)pulse;
}

/* ---- Warm Crackling Campfire (Dawn & Dusk Rest Stops Across Fields, Swamp & Volcano!) ---- */
static void ui_draw_campfire(int32_t cx, int32_t cy, uint8_t dying, uint8_t is_day, uint32_t now_ms)
{
    uint32_t f1 = ui_pulse16(now_ms, 3u);
    uint32_t f2 = ui_pulse16(now_ms + 90u, 2u);
    int32_t  fh = dying ? (4 + (int32_t)(f1 >> 3)) : (8 + (int32_t)(f1 >> 2));
    int32_t  sw = (int32_t)(f2 >> 3) - 1;

    /* Warm radial campfire glow lighting the earth & knight */
    int32_t halo_r = dying ? 14 : (24 + (int32_t)(f1 >> 2));
    ui_halo(cx, cy - 4, halo_r, dying ? RGB565(214, 72, 34) : COL_AMBER, is_day ? 5u : (dying ? 6u : 10u));
    if (!dying) ui_halo(cx, cy - 3, halo_r >> 1, COL_PEACH, 7u);

    /* Stone fire ring & crossed dark firewood logs */
    uint16_t stone_c = RGB565(74, 68, 78);
    uint16_t log_c   = RGB565(78, 42, 24);
    uint16_t ember_c = RGB565(228, 62, 28);
    ui_rect(cx - 7, cy - 1, 3, 2, stone_c);
    ui_rect(cx + 5, cy - 1, 3, 2, stone_c);
    ui_rect(cx - 2, cy,     5, 2, stone_c);
    ui_rect(cx - 5, cy - 2, 11, 2, log_c);
    ui_pset(cx - 4, cy - 3, log_c);
    ui_pset(cx + 4, cy - 3, log_c);
    ui_rect(cx - 3, cy - 2, 7, 1, ember_c);

    /* Multi-layered flickering flame tongues */
    int32_t k;
    for (k = 0; k < fh; k++) {
        int32_t hw = ((fh - k) * (dying ? 2 : 4)) / (fh + 1);
        if (hw < 1) hw = 1;
        int32_t fx = cx + ((k * sw) / (fh + 1));
        uint16_t c = (k < fh / 3) ? COL_TEXT : ((k < (fh * 2) / 3) ? COL_AMBER : RGB565(232, 68, 28));
        ui_rect(fx - hw, cy - 3 - k, hw * 2 + 1, 1, c);
    }

    /* Rising glowing campfire sparks */
    uint32_t sp;
    for (sp = 0; sp < (dying ? 2u : 4u); sp++) {
        uint32_t st = (now_ms / (28u + sp * 9u) + sp * 17u) % 24u;
        int32_t sx = cx + ((int32_t)((st + sp * 3u) & 3u) - 2);
        int32_t sy = cy - 6 - (int32_t)st;
        ui_pblend(sx, sy, (sp & 1u) ? COL_AMBER : COL_PEACH, st < 16u ? 12u : 6u);
    }
}

/* ---- 4 Distinct Biomes (Zero Water Effect — Full 129px Tall Living Canvas!) ----
 * Biome 0 (Ph 0-1): Fields outside the Clock Tower
 * Biome 1 (Ph 2-4): The Swamp (West)
 * Biome 2 (Ph 5-7): The Mountains / Volcano (North)
 * Biome 3 (Ph 8-9): Creative Gothic Graveyard outside the Clock Tower */
static void ui_draw_biome_landscape(uint8_t biome, uint32_t phase, uint8_t is_day, uint8_t culm,
                                    const gen_engine_t *g, const ui_theme_t *th,
                                    int32_t ox, uint32_t now_ms)
{
    int32_t ground_y = 144;
    uint32_t x, i;

    if (biome == 0u) {
        /* ==================== BIOME 0: FIELDS OUTSIDE THE CLOCK TOWER ==================== */
        uint16_t hill_far = is_day ? RGB565(82, 128, 94)  : RGB565(42, 54, 58);
        uint16_t hill_mid = is_day ? RGB565(58, 108, 66)  : RGB565(28, 44, 42);
        uint16_t grass_hi = is_day ? RGB565(92, 148, 72)  : RGB565(46, 74, 52);
        uint16_t grass_lo = is_day ? RGB565(46, 86, 48)   : RGB565(20, 34, 28);
        uint16_t path_col = is_day ? RGB565(146, 124, 92) : RGB565(64, 52, 46);
        uint16_t town_col = is_day ? RGB565(72, 78, 96)   : RGB565(32, 28, 46);

        /* Soft rolling pastoral meadow hills (kept low so knight & moon stand clear against sky!) */
        for (x = 0; x < 240u; x++) {
            uint32_t seg = (x * 31u) / 240u, rem = (x * 31u) % 240u;
            int32_t h0 = (g->mtn_far[seg] * 2) / 5 + 6;
            int32_t h1 = (g->mtn_far[seg + 1u] * 2) / 5 + 6;
            int32_t h  = h0 + (((h1 - h0) * (int32_t)rem) / 240);
            ui_rect((int32_t)x + ox, ground_y - h, 1, h, hill_far);
        }
        /* Distant town wall & rooftops nestled beside the Clock Tower (right horizon) */
        ui_rect(176 + ox, ground_y - 18, 64, 18, town_col);
        ui_rect(180 + ox, ground_y - 24, 10, 8, town_col);
        ui_rect(218 + ox, ground_y - 26, 12, 10, town_col);
        ui_pset(184 + ox, ground_y - 20, COL_AMBER);
        ui_pset(223 + ox, ground_y - 21, COL_AMBER);

        /* Clock Tower clearly visible above the town horizon */
        ui_draw_clock_tower(204 + ox, ground_y - 12, 1u, g_ui.moon_time_ms, phase, is_day, culm, th, now_ms);

        /* Gentle closer meadow slope */
        for (x = 0; x < 240u; x++) {
            int32_t wave = 8 + ((int32_t)dsp_sin(x * 0x04800000u) >> 13);
            ui_rect((int32_t)x + ox, ground_y - wave, 1, wave, hill_mid);
        }
        /* Foreground grass meadow & sunlit earthen road (y = 142..155) */
        ui_rect(0, ground_y - 2, 240, 14, grass_lo);
        ui_rect(0, ground_y - 2, 240, 2, grass_hi);
        ui_rect(0, ground_y + 2, 240, 6, path_col);
        ui_rect(0, ground_y + 2, 240, 1, ui_blend565(path_col, grass_hi, 6u));

        /* Rustic wooden meadow fence on far left + tiny sunlit wildflowers */
        uint16_t wood_c = is_day ? RGB565(98, 68, 44) : RGB565(50, 34, 28);
        for (i = 0; i < 3u; i++) {
            int32_t fx = 10 + (int32_t)i * 12 + ox;
            ui_rect(fx, ground_y - 10, 2, 11, wood_c);
        }
        ui_rect(8 + ox, ground_y - 8, 28, 1, wood_c);
        ui_rect(8 + ox, ground_y - 4, 28, 1, wood_c);
        for (i = 0; i < 14u; i++) {
            int32_t wx = 12 + (int32_t)((gen_hash(g->seed, 800u + i) % 216u)) + ox;
            ui_pset(wx, ground_y - 1, (i & 1u) ? COL_AMBER : COL_TEXT);
            ui_pset(wx + 2, ground_y + 9, grass_hi);
        }
    } else if (biome == 1u) {
        /* ==================== BIOME 1: THE SWAMP (WEST) ==================== */
        uint16_t bog_far  = is_day ? RGB565(58, 86, 82)  : RGB565(22, 36, 40);
        uint16_t tree_col = is_day ? RGB565(36, 54, 48)  : RGB565(14, 24, 26);
        uint16_t moss_col = is_day ? RGB565(64, 98, 76)  : RGB565(28, 54, 44);
        uint16_t mud_col  = is_day ? RGB565(62, 68, 54)  : RGB565(24, 28, 26);

        /* Low misty swamp hills */
        for (x = 0; x < 240u; x++) {
            uint32_t seg = (x * 31u) / 240u, rem = (x * 31u) % 240u;
            int32_t h0 = (g->mtn_far[seg] / 3) + 5;
            int32_t h1 = (g->mtn_far[seg + 1u] / 3) + 5;
            int32_t h  = h0 + (((h1 - h0) * (int32_t)rem) / 240);
            ui_rect((int32_t)x + ox, ground_y - h, 1, h, bog_far);
        }

        /* Clock Tower gleaming far in the eastern distance above the swamp mist */
        ui_draw_clock_tower(212 + ox, ground_y - 8, 0u, g_ui.moon_time_ms, phase, is_day, culm, th, now_ms);

        /* Gnarled Swamp Cypress / Willow Silhouettes with Organic Arched Canopies & Hanging Moss! */
        static const int16_t TX[3] = { 18, 44, 168 };
        static const int16_t TH[3] = { 46, 35, 39 };
        for (i = 0; i < 3u; i++) {
            int32_t tx = TX[i] + ox, th_t = TH[i];
            /* Tapered gnarled trunk & buttress roots */
            ui_rect(tx - 1, ground_y - th_t + 2, 3, th_t - 2, tree_col);
            ui_rect(tx - 2, ground_y - 16, 5, 16, tree_col);
            ui_rect(tx - 4, ground_y - 6,  9,  6, tree_col);
            /* Organic arched stepped willow/cypress canopy (not boxy!) */
            ui_circle_fill(tx,      ground_y - th_t - 1, 7, tree_col);
            ui_circle_fill(tx - 7,  ground_y - th_t + 2, 6, tree_col);
            ui_circle_fill(tx + 7,  ground_y - th_t + 2, 6, tree_col);
            ui_circle_fill(tx - 12, ground_y - th_t + 5, 4, tree_col);
            ui_circle_fill(tx + 12, ground_y - th_t + 5, 4, tree_col);
            /* Subtle mossy highlights on upper canopy dome */
            ui_rect(tx - 5, ground_y - th_t - 6, 10, 1, moss_col);
            /* Hanging Spanish moss strands swaying gently */
            int32_t m;
            for (m = -13; m <= 13; m += 5) {
                int32_t mlen = 7 + ((m * m) & 7);
                int32_t sway = ((int32_t)((now_ms / 340u + (uint32_t)(m + 16)) & 1u));
                ui_rect(tx + m + sway, ground_y - th_t + 6, 1, mlen, moss_col);
            }
        }

        /* Soft drifting low swamp fog (keeps upper sky & knight completely crisp!) */
        int32_t fm = (int32_t)((now_ms >> 5) % 260u) - 20;
        ui_blend_rect(0, ground_y - 12, 240, 12, is_day ? RGB565(180, 196, 188) : th->mist, is_day ? 4u : 3u);
        ui_blend_rect(fm + ox, ground_y - 8, 96, 5, RGB565(160, 190, 174), 4u);

        /* Marshy ground path & swaying cattail reeds */
        ui_rect(0, ground_y - 1, 240, 13, mud_col);
        ui_rect(0, ground_y - 1, 240, 2, moss_col);
        ui_rect(0, ground_y + 3, 240, 5, is_day ? RGB565(84, 78, 62) : RGB565(36, 34, 30));
        for (i = 0; i < 10u; i++) {
            int32_t rx = 10 + (int32_t)i * 23 + ox;
            if (rx > 54 && rx < 122) continue; /* keep campfire/path clear */
            ui_rect(rx, ground_y - 8, 1, 9, moss_col);
            ui_rect(rx + 2, ground_y - 6, 1, 7, tree_col);
            ui_pset(rx, ground_y - 8, RGB565(96, 58, 36)); /* cattail head */
        }
    } else if (biome == 2u) {
        /* ==================== BIOME 2: MOUNTAINS / VOLCANO (NORTH) ==================== */
        uint16_t mtn_far  = is_day ? RGB565(74, 70, 86)  : RGB565(32, 24, 40);
        uint16_t vol_dark = is_day ? RGB565(56, 48, 60)  : RGB565(24, 16, 26);
        uint16_t vol_rim  = is_day ? RGB565(104, 88, 98) : RGB565(58, 38, 48);
        uint16_t rock_gnd = is_day ? RGB565(72, 62, 66)  : RGB565(28, 22, 28);
        uint16_t lava_col = ui_blend565(RGB565(232, 64, 24), COL_AMBER, ui_pulse16(now_ms, 4u) >> 1);

        /* Jagged far mountain crags (lower in center-left so sky clearly frames the knight!) */
        for (x = 0; x < 240u; x++) {
            uint32_t seg = (x * 31u) / 240u, rem = (x * 31u) % 240u;
            int32_t h0 = (g->mtn_far[seg] * 3) / 5 + 6;
            int32_t h1 = (g->mtn_far[seg + 1u] * 3) / 5 + 6;
            int32_t h  = h0 + (((h1 - h0) * (int32_t)rem) / 240);
            if (x > 184u) h = (h * 2) / 5;
            ui_rect((int32_t)x + ox, ground_y - h, 1, h, mtn_far);
        }

        /* Prominent Smoking Volcano Peak on Far-Left (vx = 36, caldera y = 72 -> leaves glowing sky behind knight!) */
        int32_t vx = 36 + ox;
        int32_t vy = 72;
        int32_t row;
        for (row = 0; row < (ground_y - vy); row++) {
            int32_t hw = 6 + (row * 2) / 3;
            ui_rect(vx - hw, vy + row, hw * 2, 1, vol_dark);
            ui_pset(vx - hw, vy + row, vol_rim);
            ui_pset(vx + hw - 1, vy + row, vol_rim);
        }
        /* Glowing volcanic magma caldera rim & subtle lava fissure */
        ui_halo(vx, vy, 16, RGB565(220, 62, 26), is_day ? 4u : 7u);
        ui_rect(vx - 5, vy, 10, 2, lava_col);
        ui_rect(vx - 3, vy + 2, 6, 1, COL_AMBER);
        ui_pset(vx - 1, vy + 4, lava_col);
        ui_pset(vx,     vy + 7, lava_col);
        ui_pset(vx + 1, vy + 10, RGB565(180, 44, 24));
        /* Rising drifting volcanic ash plume */
        for (i = 0; i < 6u; i++) {
            uint32_t pt = (now_ms / 95u + i * 7u) % 36u;
            int32_t px = vx + (int32_t)(pt >> 1) - 2;
            int32_t py = vy - 3 - (int32_t)pt;
            int32_t pr = 3 + (int32_t)(pt >> 3);
            if (py > 29) ui_halo(px, py, pr, is_day ? RGB565(120, 108, 114) : RGB565(78, 56, 66), 6u);
        }

        /* Clock Tower still clearly visible in the far southern valley on right! */
        ui_draw_clock_tower(210 + ox, ground_y - 8, 0u, g_ui.moon_time_ms, phase, is_day, culm, th, now_ms);

        /* Rocky basalt foreground trail & boulders */
        ui_rect(0, ground_y - 2, 240, 14, rock_gnd);
        ui_rect(0, ground_y - 2, 240, 2, vol_rim);
        ui_rect(0, ground_y + 3, 240, 5, is_day ? RGB565(94, 80, 82) : RGB565(42, 32, 38));
        ui_rect(14 + ox, ground_y - 7, 12, 7, vol_dark);
        ui_rect(16 + ox, ground_y - 9,  7, 3, vol_rim);
        ui_rect(162 + ox, ground_y - 6, 10, 6, vol_dark);
    } else {
        /* ==================== BIOME 3: CREATIVE GRAVEYARD OUTSIDE CLOCK TOWER ==================== */
        uint16_t hill_c   = RGB565(24, 18, 34);
        uint16_t fence_c  = RGB565(14, 10, 20);
        uint16_t stone_dk = RGB565(56, 52, 68);
        uint16_t stone_hi = RGB565(128, 122, 146);
        uint16_t earth_c  = RGB565(28, 22, 32);
        uint16_t moss_dk  = RGB565(34, 44, 42);

        /* Soft dark rolling cemetery hills */
        for (x = 0; x < 240u; x++) {
            int32_t h = 14 + ((int32_t)dsp_sin(x * 0x05200000u) >> 13);
            ui_rect((int32_t)x + ox, ground_y - h, 1, h, hill_c);
        }

        /* Clock Tower looming TALL & CLOSE just beyond the graveyard fence! */
        ui_draw_clock_tower(202 + ox, ground_y - 8, 2u, g_ui.moon_time_ms, phase, is_day, culm, th, now_ms);

        /* Wrought-Iron Spiked Cemetery Fence & Open Gothic Stone Gate Archway (x = 148..172) */
        ui_rect(0, ground_y - 18, 240, 1, fence_c);
        ui_rect(0, ground_y - 11, 240, 1, fence_c);
        for (x = 4; x < 236u; x += 6u) {
            if (x >= 148u && x <= 172u) continue; /* open cemetery gate */
            ui_rect((int32_t)x + ox, ground_y - 22, 1, 21, fence_c);
            ui_pset((int32_t)x + ox, ground_y - 23, stone_dk); /* pointed iron finial glint */
        }
        /* Stone Gate Pillars & Arch */
        ui_rect(147 + ox, ground_y - 28, 5, 28, stone_dk);
        ui_rect(168 + ox, ground_y - 28, 5, 28, stone_dk);
        ui_rect(146 + ox, ground_y - 30, 7, 2, stone_hi);
        ui_rect(167 + ox, ground_y - 30, 7, 2, stone_hi);
        ui_rect(152 + ox, ground_y - 29, 16, 2, fence_c);
        ui_rect(155 + ox, ground_y - 32, 10, 2, fence_c);

        /* Organic Gnarled Bare Weeping Tree on Far Left (curving diagonal limbs!) */
        int32_t tx_g = 17 + ox;
        int32_t k_t;
        for (k_t = 0; k_t < 42; k_t++) {
            int32_t lean = (k_t > 16) ? ((k_t - 16) / 7) : 0;
            int32_t tw   = (k_t < 10) ? (6 - (k_t / 3)) : ((k_t < 28) ? 3 : 2);
            ui_rect(tx_g - (tw >> 1) + lean, ground_y - k_t, tw, 1, fence_c);
        }
        /* Diagonal curving gnarled branches & delicate twigs */
        for (k_t = 0; k_t < 16; k_t++) {
            /* Right arching bough */
            ui_rect(tx_g + 3 + k_t, ground_y - 34 - (k_t / 2) + ((k_t > 10) ? (k_t - 10) : 0), 2, 2, fence_c);
            /* Left crooked bough */
            ui_rect(tx_g - 1 - k_t, ground_y - 30 - ((k_t * 2) / 3) + ((k_t > 11) ? (k_t - 11) : 0), 2, 2, fence_c);
        }
        for (k_t = 0; k_t < 11; k_t++) {
            /* Upper crown fork */
            ui_pset(tx_g + 4 + k_t, ground_y - 41 - (k_t / 2), fence_c);
            ui_pset(tx_g + 2 - (k_t / 2), ground_y - 42 - k_t, fence_c);
            ui_pset(tx_g + 15 + (k_t / 3), ground_y - 34 + k_t, fence_c); /* hanging willow twig */
        }

        /* Scattered Distant Weathered Headstones & Stone Crosses */
        static const int16_t GX[5] = { 34, 46, 126, 138, 180 };
        for (i = 0; i < 5u; i++) {
            int32_t gx = GX[i] + ox;
            int32_t gh = 11 + (int32_t)(i & 1u) * 4;
            if ((i & 1u) == 1u) {
                /* Stone Celtic Cross */
                ui_rect(gx, ground_y - gh - 4, 2, gh + 4, stone_dk);
                ui_rect(gx - 3, ground_y - gh, 8, 2, stone_dk);
                ui_pset(gx, ground_y - gh - 4, stone_hi);
            } else {
                /* Tilted arched tombstone */
                ui_rect(gx - 3, ground_y - gh, 7, gh, stone_dk);
                ui_rect(gx - 2, ground_y - gh - 2, 5, 2, stone_hi);
            }
        }
        /* Flickering amber vigil candles by distant graves + rising pale spirit wisps */
        uint32_t cp = ui_pulse16(now_ms, 3u);
        ui_pset(45 + ox, ground_y - 2, COL_AMBER);
        ui_pblend(45 + ox, ground_y - 3, COL_TEXT, 8u + (cp >> 2));
        ui_pset(137 + ox, ground_y - 2, COL_AMBER);
        ui_pblend(137 + ox, ground_y - 3, COL_TEXT, 8u + (cp >> 2));
        for (i = 0; i < 3u; i++) {
            uint32_t wt = (now_ms / 70u + i * 13u) % 34u;
            int32_t wx = 32 + (int32_t)i * 58 + ((wt & 4u) ? 1 : -1) + ox;
            int32_t wy = ground_y - 6 - (int32_t)wt;
            ui_pblend(wx, wy, COL_CYAN, wt < 22u ? 7u : 3u);
        }

        /* Cemetery Earth Floor (y = 142..155) */
        ui_rect(0, ground_y - 1, 240, 13, earth_c);
        ui_rect(0, ground_y - 1, 240, 2, moss_dk);

        /* PROMINENT FOREGROUND HERO'S GRAVE (Mound x = 54..94, Carved Gothic Headstone x = 96..110)! */
        int32_t mx_g;
        for (mx_g = 54; mx_g <= 94; mx_g++) {
            int32_t d = mx_g - 74;
            int32_t mh = 6 - (d * d) / 72;
            if (mh < 1) mh = 1;
            ui_rect(mx_g + ox, ground_y + 1 - mh, 1, mh + 3, moss_dk);
            ui_pset(mx_g + ox, ground_y + 1 - mh, RGB565(64, 78, 72));
        }
        /* Tall Carved Gothic Headstone at x = 96..110 */
        int32_t hx_st = 96 + ox;
        ui_rect(hx_st - 1, ground_y + 1, 17, 3, stone_dk);      /* stone plinth base */
        ui_rect(hx_st,     ground_y - 23, 15, 24, stone_dk);    /* main stone slab */
        ui_rect(hx_st + 2, ground_y - 26, 11,  4, stone_dk);    /* gothic arch crown */
        ui_rect(hx_st + 4, ground_y - 28,  7,  2, stone_hi);    /* moonlit arch crest */
        ui_rect(hx_st,     ground_y - 23,  1, 23, stone_hi);    /* bright moonlit left bevel */
        ui_rect(hx_st + 2, ground_y - 21, 11, 20, RGB565(38, 34, 48)); /* recessed inscription face */
        /* Carved pale cross on headstone */
        ui_rect(hx_st + 7, ground_y - 19, 1, 9, stone_hi);
        ui_rect(hx_st + 4, ground_y - 16, 7, 1, stone_hi);
        /* Tiny crimson flower & flickering vigil candle at base of headstone */
        ui_pset(hx_st - 2, ground_y, RGB565(212, 32, 54));
        ui_pset(hx_st - 3, ground_y + 1, RGB565(46, 86, 52));
        ui_rect(hx_st + 16, ground_y - 2, 2, 3, COL_TEXT);
        ui_pset(hx_st + 16, ground_y - 3, COL_AMBER);
        ui_halo(hx_st + 16, ground_y - 3, 7, COL_AMBER, 5u);
    }
}

/* ---- Crisp Pointed Medieval Hood Cowl (unmistakable Hooded Knight silhouette!) ---- */
static void ui_draw_knight_hood(int32_t cx, int32_t cy, uint8_t bowed,
                                uint16_t cloak, uint16_t cloak_hi, uint16_t visor_c)
{
    /* Pointed medieval hood tail trailing slightly back-left, recessed face shadow on right */
    ui_circle_fill(cx, cy, 4, cloak);
    ui_rect(cx - 5, cy - 2, 3, 4, cloak);              /* draped hood tail behind neck */
    ui_rect(cx - 4, cy - 4, 5, 2, cloak);              /* pointed hood crown */
    ui_pset(cx - 5, cy - 4, cloak_hi);                 /* crisp hood point rim */
    ui_rect(cx - 4, cy - 5, 5, 1, cloak_hi);           /* bright upper cowl rim */
    ui_pset(cx + 1, cy - 4, cloak_hi);
    /* Recessed dark cowl opening + subtle steel knight visor glint */
    ui_rect(cx + 1, cy - 2 + (bowed ? 1 : 0), 3, 4, RGB565(8, 6, 14));
    ui_pset(cx + 2, cy - 1 + (bowed ? 1 : 0), visor_c);
}

/* ---- Crystal-Clear 8-Pose Hooded Knight (Campfires, Daytime Lantern Travel, Prayer & Giving Up!) ---- */
static void ui_draw_hooded_knight(int32_t ground_y, uint32_t phase, uint32_t in_phase_ms,
                                  uint8_t is_day, uint8_t culm, const synth_t *sy,
                                  const ui_theme_t *th, const ui_state_t *us,
                                  int32_t ox, uint32_t now_ms)
{
    /* Distinct high-contrast knight palette (100% readable in bright daytime AND dark dusk!) */
    uint16_t cloak    = RGB565(24, 24, 44);     /* deep midnight navy-charcoal cloak */
    uint16_t cloak_hi = is_day ? RGB565(120, 138, 176) : RGB565(96, 106, 138); /* crisp rim highlight */
    uint16_t scarf    = RGB565(178, 38, 56);    /* weathered crimson shoulder scarf / hem */
    uint16_t steel    = RGB565(204, 214, 232);  /* bright steel sword & pauldron */
    uint16_t lantern_c = th->lantern;
    uint16_t glow_rim = ui_blend565(cloak, COL_AMBER, 11u);

    int32_t lfo_r = (sy->drone_lfo_q15 >> 13);
    int32_t sflash = ui_ease_out(now_ms, us->seed_flash_ms, 240u, 10);
    uint32_t culm16 = (uint32_t)culm >> 3;
    int32_t wind = (int32_t)(ui_pulse16(now_ms, 5u) >> 3) - 1;

    /* Helper: Day phases animate smooth horizontal travel carrying lantern toward next campfire! */
    int32_t travel_pct = (int32_t)((in_phase_ms * 100u) / CYCLE_PHASE_MS);
    if (travel_pct > 100) travel_pct = 100;
    int32_t walk_x = 46 + (travel_pct * 74) / 100 + ox; /* walks cleanly across x=46..120! */
    int32_t stride = (int32_t)((now_ms / (phase == 1u ? 190u : (phase == 4u ? 260u : 350u))) & 3u);
    int32_t bob    = (stride & 1) ? -1 : 0;
    int32_t leg_dx = (stride == 0) ? 3 : ((stride == 2) ? -3 : 0);

    if (phase == 0u) {
        /* ==================== DAWN 1 (FIELDS CAMPFIRE): Hopeful, Upright & Warm ==================== */
        int32_t hx = 68 + ox, hy = ground_y;
        ui_draw_campfire(96 + ox, ground_y + 1, 0u, is_day, now_ms);

        ui_rect(hx - 6, hy - 5, 9, 6, RGB565(64, 72, 68));
        ui_rect(hx - 6, hy - 22, 2, 16, steel);
        ui_rect(hx - 8, hy - 19, 6, 1, steel);
        ui_rect(hx - 4, hy - 14, 8, 10, cloak);
        ui_rect(hx - 4, hy - 14, 1, 10, cloak_hi);
        ui_rect(hx + 3, hy - 14, 1, 10, glow_rim);
        ui_rect(hx - 3, hy - 14, 7, 2, scarf);
        ui_rect(hx + 1, hy - 6,  6, 3, cloak);
        ui_rect(hx + 5, hy - 4,  3, 5, cloak);
        ui_rect(hx + 4, hy - 12, 6, 2, cloak);
        ui_pset(hx + 10, hy - 12, glow_rim);
        ui_draw_knight_hood(hx, hy - 18, 0u, cloak, cloak_hi, COL_AMBER);
        int32_t lx = hx - 11, ly = hy - 3;
        ui_halo(lx, ly, 10 + sflash, lantern_c, 6u);
        ui_rect(lx - 1, ly - 1, 3, 4, lantern_c);
        ui_pset(lx, ly, COL_TEXT);

    } else if (phase == 1u) {
        /* ==================== DAY 1 (FIELDS -> SWAMP): Tall Upright Walk Carrying Lantern ==================== */
        int32_t hx = walk_x, hy = ground_y + bob;
        ui_rect(148 + ox, ground_y - 9, 2, 10, RGB565(98, 68, 44));
        ui_rect(148 + ox, ground_y - 9, 8, 3, RGB565(120, 86, 54));

        int32_t lx = hx + 13, ly = hy - 14 + (bob ? 1 : 0);
        ui_halo(lx, ly, 16 + lfo_r + sflash, lantern_c, 7u);
        ui_halo(lx, ly, 8, COL_TEXT, 5u);

        ui_rect(hx - 6, hy - 26, 2, 7, steel);
        ui_rect(hx - 8, hy - 22, 6, 1, steel);
        ui_rect(hx - 8 + wind, hy - 16, 6, 12, cloak);
        ui_rect(hx - 8 + wind, hy - 5,  6, 2, scarf);
        ui_rect(hx - 8 + wind, hy - 16, 1, 12, cloak_hi);
        ui_rect(hx - 2 + leg_dx, hy - 8, 3, 9, cloak);
        ui_rect(hx + 1 - leg_dx, hy - 8, 3, 9, cloak);
        ui_pset(hx - 2 + leg_dx, hy - 6, cloak_hi);
        ui_rect(hx - 4, hy - 18, 8, 11, cloak);
        ui_rect(hx - 4, hy - 18, 1, 11, cloak_hi);
        ui_rect(hx + 3, hy - 18, 1, 11, glow_rim);
        ui_rect(hx - 3, hy - 18, 7, 2, scarf);
        ui_rect(hx + 1, hy - 17, 3, 2, steel);
        ui_draw_knight_hood(hx, hy - 22, 0u, cloak, cloak_hi, steel);
        ui_rect(hx + 4, hy - 16, 9, 2, cloak);
        ui_rect(lx, ly - 3, 1, 3, steel);
        ui_rect(lx - 1, ly, 3, 4, lantern_c);
        ui_pset(lx, ly + 1, COL_TEXT);

    } else if (phase == 2u || phase == 3u) {
        /* ==================== DUSK 1 / DAWN 2 (SWAMP CAMPFIRE): Visibly Slouching & Tired ==================== */
        int32_t hx = 68 + ox, hy = ground_y;
        uint8_t deeper = (phase == 3u) ? 1u : 0u;
        ui_draw_campfire(96 + ox, ground_y + 1, 0u, is_day, now_ms);

        ui_rect(hx - 6, hy - 4, 10, 5, RGB565(42, 54, 48));
        ui_rect(hx - 8, hy - 17, 2, 17, steel);
        ui_rect(hx - 10, hy - 15, 6, 1, steel);
        ui_rect(hx - 4, hy - 12 + deeper, 8, 9 - deeper, cloak);
        ui_rect(hx - 4, hy - 12 + deeper, 1, 9 - deeper, cloak_hi);
        ui_rect(hx + 3, hy - 12 + deeper, 1, 8, glow_rim);
        ui_rect(hx - 3, hy - 12 + deeper, 7, 2, scarf);
        ui_rect(hx + 2, hy - 6, 6, 6, cloak);
        if (deeper) ui_rect(hx + 3, hy - 9, 4, 3, cloak_hi);
        ui_draw_knight_hood(hx + 2, hy - 15 + (deeper * 2), 1u, cloak, cloak_hi, glow_rim);
        int32_t lx = hx + 11, ly = hy - 2;
        ui_halo(lx, ly, 11 + sflash, lantern_c, 6u);
        ui_rect(lx - 1, ly - 1, 3, 4, lantern_c);
        ui_pset(lx, ly, COL_TEXT);

    } else if (phase == 4u) {
        /* ==================== DAY 2 (SWAMP -> VOLCANO): Weary Hunched Walk, Lantern Lowered ==================== */
        int32_t hx = walk_x, hy = ground_y + bob;
        int32_t lx = hx + 11, ly = hy - 7;
        ui_halo(lx, ly, 14 + (lfo_r >> 1) + sflash, lantern_c, 6u);

        ui_rect(hx - 7 + (wind >> 1), hy - 13, 6, 10, cloak);
        ui_rect(hx - 7 + (wind >> 1), hy - 4,  4, 2, scarf);
        ui_rect(hx - 7 + (wind >> 1), hy - 13, 1, 10, cloak_hi);
        ui_rect(hx - 5, hy - 21, 2, 7, steel);
        ui_rect(hx - 7, hy - 18, 6, 1, steel);
        ui_rect(hx - 2 + (leg_dx >> 1), hy - 7, 3, 8, cloak);
        ui_rect(hx + 1 - (leg_dx >> 1), hy - 7, 3, 8, cloak);
        ui_rect(hx - 3, hy - 15, 8, 9, cloak);
        ui_rect(hx - 3, hy - 15, 1, 9, cloak_hi);
        ui_rect(hx + 4, hy - 14, 1, 8, glow_rim);
        ui_rect(hx - 2, hy - 15, 7, 2, scarf);
        ui_draw_knight_hood(hx + 3, hy - 18, 1u, cloak, cloak_hi, steel);
        ui_rect(hx + 4, hy - 12, 6, 2, cloak);
        ui_rect(lx, ly - 4, 1, 4, steel);
        ui_rect(lx - 1, ly, 3, 4, lantern_c);
        ui_pset(lx, ly + 1, COL_TEXT);

    } else if (phase == 5u || phase == 6u) {
        /* ==================== DUSK 2 / DAWN 3 (VOLCANO CAMPFIRE): Exhausted & Falling to One Knee ==================== */
        int32_t hx = 68 + ox, hy = ground_y;
        uint8_t dawn3 = (phase == 6u) ? 1u : 0u;
        ui_draw_campfire(96 + ox, ground_y + 1, dawn3, is_day, now_ms);

        ui_rect(hx + 7, hy - 16, 2, 17, steel);
        ui_rect(hx + 4, hy - 16, 8, 1, steel);
        ui_rect(hx + 7, hy - 19, 2, 3, cloak);

        int32_t drop = dawn3 ? 3 : 0;
        ui_rect(hx - 7, hy - 7 + drop, 6, 7 - drop, cloak);
        ui_rect(hx - 7, hy - 2, 4, 1, scarf);
        ui_rect(hx - 3, hy - 12 + drop, 8, 10 - drop, cloak);
        ui_rect(hx - 3, hy - 12 + drop, 1, 9 - drop, cloak_hi);
        ui_rect(hx + 4, hy - 11 + drop, 1, 8 - drop, glow_rim);
        ui_rect(hx - 2, hy - 12 + drop, 6, 2, scarf);
        ui_draw_knight_hood(hx + 2, hy - 14 + drop, 1u, cloak, cloak_hi, glow_rim);
        ui_rect(hx + 4, hy - 12 + drop, 4, 2, cloak);

        int32_t lx = hx + 13, ly = hy - 2;
        ui_halo(lx, ly, (dawn3 ? 8 : 11) + sflash, COL_PEACH, 5u);
        ui_rect(lx - 1, ly - 1, 3, 3, COL_PEACH);
        ui_pset(lx, ly, COL_AMBER);

    } else if (phase == 7u) {
        /* ==================== DAY 3 (VOLCANO -> GRAVEYARD): Heavily Limping Under Blood Rain ==================== */
        int32_t hx = walk_x, hy = ground_y + (stride == 0 ? 1 : 0);
        int32_t sx = hx + 9;
        ui_rect(sx, hy - 15, 2, 16, steel);
        ui_rect(sx - 2, hy - 15, 6, 1, steel);
        ui_rect(sx, hy - 18, 2, 3, cloak);

        int32_t lx = hx - 8, ly = hy - 4;
        ui_halo(lx, ly, 10 + sflash, COL_PEACH, 5u);
        ui_rect(lx, ly - 4, 1, 4, steel);
        ui_rect(lx - 1, ly, 3, 3, COL_PEACH);
        ui_pset(lx, ly + 1, COL_AMBER);

        ui_rect(hx - 7, hy - 9, 6, 8, cloak);
        ui_pset(hx - 8, hy - 1, scarf);
        ui_rect(hx - 3 + (leg_dx >> 2), hy - 6, 3, 7, cloak);
        ui_rect(hx + 1,                 hy - 6, 3, 7, cloak);
        ui_rect(hx - 3, hy - 12, 9, 7, cloak);
        ui_rect(hx - 3, hy - 12, 8, 1, cloak_hi);
        ui_rect(hx - 1, hy - 11, 6, 2, scarf);
        ui_draw_knight_hood(hx + 5, hy - 14, 1u, cloak, cloak_hi, steel);
        ui_rect(hx + 5, hy - 12, 5, 2, cloak);

    } else if (phase == 8u) {
        /* ==================== DUSK 3 (GRAVEYARD): KNEELING & PRAYING ON THE GRAVE ==================== */
        int32_t hx = 80 + ox, hy = ground_y - 3;

        ui_rect(94 + ox, ground_y - 18, 2, 19, steel);
        ui_rect(92 + ox, ground_y - 18, 6, 1, steel);

        int32_t lx = 63 + ox, ly = ground_y - 3;
        ui_halo(lx, ly, 15 + (lfo_r >> 1) + sflash, COL_AMBER, 7u);
        ui_rect(lx - 1, ly - 1, 3, 4, COL_AMBER);
        ui_pset(lx, ly, COL_TEXT);

        ui_rect(hx - 9, hy - 3, 9, 5, cloak);
        ui_rect(hx - 9, hy - 3, 8, 1, cloak_hi);
        ui_rect(hx - 4, hy - 14, 8, 12, cloak);
        ui_rect(hx - 4, hy - 14, 1, 12, glow_rim);
        ui_rect(hx - 3, hy - 14, 7, 2, scarf);
        ui_draw_knight_hood(hx + 2, hy - 17, 1u, cloak, cloak_hi, glow_rim);
        /* Raised forearms & CLASPED PRAYING HANDS clearly silhouetted against the night sky! */
        ui_rect(hx + 3, hy - 12, 5, 2, cloak);
        ui_rect(hx + 6, hy - 15, 3, 4, cloak_hi);
        ui_pset(hx + 8, hy - 15, COL_TEXT);

    } else {
        /* ==================== FINAL HOUR (GRAVEYARD): LYING ON THE GRAVE, GIVING UP ==================== */
        int32_t gy = ground_y - 4;

        ui_rect(112 + ox, ground_y - 20, 2, 21, steel);
        ui_rect(109 + ox, ground_y - 20, 8, 1, steel);
        ui_rect(112 + ox, ground_y - 23, 2, 3, cloak);

        int32_t lx = 52 + ox, ly = ground_y + 1;
        uint32_t gut = ui_pulse16(now_ms, 3u);
        uint16_t lcol = (culm16 > 4u) ? ui_blend565(COL_AMBER, COL_TEXT, culm16)
                                      : ui_blend565(COL_PEACH, COL_ROSE, 5u);
        ui_halo(lx, ly, 8 + (int32_t)(gut >> 3) + (int32_t)culm16 + sflash, lcol, 5u + (culm16 >> 1));
        ui_rect(lx - 2, ly - 1, 4, 3, lcol);
        ui_pset(lx, ly, (culm16 > 2u || gut > 9u) ? COL_TEXT : COL_AMBER);

        /* UNMISTAKABLE SUPINE LYING FIGURE stretched horizontally along the grave mound! */
        ui_rect(58 + ox, gy + 1, 5, 3, cloak);
        ui_rect(58 + ox, gy,     4, 1, cloak_hi);
        ui_rect(63 + ox, gy - 1, 10, 5, cloak);
        ui_rect(63 + ox, gy - 2, 10, 1, cloak_hi);
        ui_rect(73 + ox, gy - 3, 12, 7, cloak);
        ui_rect(73 + ox, gy - 4, 12, 1, cloak_hi);
        ui_rect(81 + ox, gy - 3, 3, 6, scarf);
        ui_rect(76 + ox, gy + 2, 3, 4, cloak);
        ui_pset(77 + ox, gy + 5, cloak_hi);
        ui_circle_fill(89 + ox, gy - 2, 4, cloak);
        ui_rect(86 + ox, gy - 6, 6, 1, cloak_hi);
        ui_pset(92 + ox, gy - 2, steel);
    }
}

/* ---- Dramatic Multi-Layer Diagonal Blood Rain (Day 3 & The Final Hour!) ---- */
static void ui_draw_blood_rain(uint32_t phase, uint8_t is_day, int32_t ox, uint32_t now_ms)
{
    /* Active on Day 3 (Ph 6 Dawn3, Ph 7 Day3, Ph 8 Dusk3) & Ph 9 Final Hour */
    if (phase < 6u) return;

    uint32_t drop_cnt = (phase == 6u) ? 20u : ((phase == 7u) ? 32u : ((phase == 8u) ? 44u : 56u));
    uint16_t col_tail = is_day ? RGB565(132, 22, 36) : RGB565(112, 10, 24);
    uint16_t col_mid  = RGB565(214, 24, 46);
    uint16_t col_tip  = RGB565(252, 92, 112);

    uint32_t i;
    for (i = 0; i < drop_cnt; i++) {
        uint32_t h   = gen_hash(0xB100Du + i * 31u, i + 7u);
        uint32_t spd = 8u + (h & 7u);
        uint32_t t   = (now_ms / spd + (h & 255u)) % 128u;
        int32_t  py  = 27 + (int32_t)t;
        int32_t  px  = (int32_t)((h >> 8) % 240u) - (int32_t)((t * 3u) >> 3) + ox;
        while (px < 0) px += 240;
        while (px >= 240) px -= 240;
        int32_t  len = 4 + (int32_t)((h >> 4) & 3u) + (phase >= 8u ? 2 : 0);

        /* Slanted crimson streak (head bright scarlet -> dark blood tail) */
        int32_t s;
        for (s = 0; s < len; s++) {
            int32_t sx = px + ((s * 3) >> 3);
            int32_t sy = py - s;
            if (sy >= 27 && sy < 154) {
                uint16_t c = (s == 0) ? col_tip : ((s < (len >> 1) + 1) ? col_mid : col_tail);
                ui_pblend(sx, sy, c, (s == 0) ? 15u : ((s < len - 1) ? 12u : 7u));
            }
        }
    }

    /* Animated crimson ground & headstone splashes! */
    uint32_t splash_cnt = (phase == 6u) ? 6u : ((phase == 7u) ? 10u : 15u);
    for (i = 0; i < splash_cnt; i++) {
        uint32_t h  = gen_hash(0x5A1A5u + i * 19u, (now_ms / 110u) + i);
        int32_t  sx = 6 + (int32_t)(h % 228u) + ox;
        int32_t  sy = 143 + (int32_t)((h >> 8) % 10u);
        /* Extra splash droplets bouncing off the grave headstone in Biome 3! */
        if (phase >= 8u && i < 3u) {
            sx = 97 + (int32_t)(i * 5u) + ox;
            sy = 117;
        }
        uint32_t frame = (now_ms / 55u + i) & 3u;
        if (frame < 2u) {
            ui_pset(sx, sy, col_tip);
            ui_pset(sx - 1 - (int32_t)frame, sy - 1 - (int32_t)frame, col_mid);
            ui_pset(sx + 1 + (int32_t)frame, sy - 1 - (int32_t)frame, col_mid);
        }
    }
}

/* ---- Mode 1 (HOME): Living 10-Phase, 4-Biome Journey Canvas (Water-Free!) ---- */
static void ui_draw_world(const synth_t *sy, const gen_engine_t *g, const ui_state_t *us,
                          int32_t ox, uint32_t now_ms)
{
    const ui_theme_t *th = &UI_THEMES[us->theme % THEME_COUNT];
    uint32_t i, y;

    /* 10-Phase Escalating Cycle across 4 Biomes:
     *  0: DAWN 1 (Fields)  1: DAY 1 (Fields->Swamp)   2: DUSK 1 (Swamp)
     *  3: DAWN 2 (Swamp)   4: DAY 2 (Swamp->Volcano)  5: DUSK 2 (Volcano)
     *  6: DAWN 3 (Volcano) 7: DAY 3 (Volcano->Graves) 8: DUSK 3 (Graveyard Prayer)
     *  9: FINAL! (Graveyard — Laying on Grave) -> White-gold rebirth into Dawn 1! */
    uint32_t elapsed     = us->moon_time_ms % CYCLE_TOTAL_MS;
    uint32_t phase       = elapsed / CYCLE_PHASE_MS;
    if (phase >= CYCLE_PHASE_COUNT) phase = CYCLE_PHASE_COUNT - 1u;
    uint32_t in_phase_ms = elapsed % CYCLE_PHASE_MS;

    uint8_t is_day  = (phase == 1u || phase == 4u || phase == 7u) ? 1u : 0u;
    uint8_t biome   = (phase <= 1u) ? 0u : ((phase <= 4u) ? 1u : ((phase <= 7u) ? 2u : 3u));
    uint32_t moon_prog = (phase * 1000u) / (CYCLE_PHASE_COUNT - 1u);
    uint8_t  culm      = (phase == (CYCLE_PHASE_COUNT - 1u)) ? us->culmination : 0u;

    /* 1. Non-Oppressive Atmospheric Sky Gradient (Bright Daytime, Golden Dawns, Rich Dusks!) */
    static const uint16_t SKY_TOP[CYCLE_PHASE_COUNT] = {
        RGB565(46, 64, 118),   /* 0 Dawn 1: crisp nostalgic morning indigo */
        RGB565(74, 138, 206),  /* 1 Day 1: bright open sunlit azure daylight! */
        RGB565(36, 30, 72),    /* 2 Dusk 1: rich twilight plum-indigo */
        RGB565(38, 52, 78),    /* 3 Dawn 2: cool misty swamp morning */
        RGB565(94, 124, 148),  /* 4 Day 2: clear wistful overcast sage daylight! */
        RGB565(34, 22, 54),    /* 5 Dusk 2: dusky mountain twilight */
        RGB565(48, 30, 46),    /* 6 Dawn 3: ash-tinted rose dawn */
        RGB565(118, 98, 114),  /* 7 Day 3: pale crimson-grey daylight (knight crystal clear!) */
        RGB565(22, 12, 34),    /* 8 Dusk 3: solemn graveyard twilight */
        RGB565(12,  5, 16),    /* 9 Final Hour: deep midnight vigil */
    };
    static const uint16_t SKY_BOT[CYCLE_PHASE_COUNT] = {
        RGB565(214, 136, 98),  /* 0 Dawn 1: warm rose-gold sunrise */
        RGB565(222, 204, 164), /* 1 Day 1: warm sunlit golden horizon */
        RGB565(142, 74, 78),   /* 2 Dusk 1: amber-copper sunset */
        RGB565(140, 114, 108), /* 3 Dawn 2: pale dusty peach mist */
        RGB565(184, 192, 182), /* 4 Day 2: pale misty horizon */
        RGB565(152, 68, 50),   /* 5 Dusk 2: glowing volcanic ember dusk */
        RGB565(154, 70, 64),   /* 6 Dawn 3: burning copper-crimson dawn */
        RGB565(184, 132, 130), /* 7 Day 3: pale weeping rose horizon */
        RGB565(108, 32, 48),   /* 8 Dusk 3: smoldering wine-rose horizon */
        RGB565(98,  24, 36),   /* 9 Final Hour: crimson-ember vigil horizon */
    };

    /* Subtle 20% theme tint keeps Visual Themes expressive without darkening Daytime! */
    uint16_t sky_hi = is_day ? SKY_TOP[phase] : ui_blend565(SKY_TOP[phase], th->sky_top, 3u);
    uint16_t sky_lo = is_day ? SKY_BOT[phase] : ui_blend565(SKY_BOT[phase], th->sky_bot, 3u);
    if (culm > 0u) {
        sky_lo = ui_blend565(sky_lo, COL_AMBER, (uint32_t)culm >> 4);
    }
    for (y = 27u; y < 146u; y++) {
        uint32_t t = ((y - 27u) * 16u) / 119u;
        ui_rect(0, (int32_t)y, 240, 1, ui_blend565(sky_hi, sky_lo, t));
    }

    /* 2. Gentle Twinkling Stars (visible at Dawn/Dusk/Final Hour; clear sky during Daytime!) */
    if (!is_day) {
        uint32_t star_cnt = (phase == 0u || phase == 3u || phase == 6u) ? 7u : 14u;
        for (i = 0; i < star_cnt; i++) {
            uint32_t hs = gen_hash(g->seed, 500u + i);
            int32_t sx = (int32_t)(hs % 232u) + 4 + ox;
            int32_t sy_p = 30 + (int32_t)((hs >> 8) % 58u);
            ui_star(sx, sy_p, now_ms + i * 211u, (i & 3u) == 0u ? th->lantern : th->moon);
        }
    }

    /* 3. ALWAYS-VISIBLE Sad Blood-Weeping Moon (clean sphere, zero arms, grows Dawn 1 -> Final Hour!) */
    static const int16_t PHASE_MY[CYCLE_PHASE_COUNT] = { 43, 45, 48, 50, 52, 55, 57, 59, 62, 65 };
    static const int16_t PHASE_MR[CYCLE_PHASE_COUNT] = { 11, 13, 15, 17, 19, 21, 24, 26, 28, 30 };
    int32_t mx = 128 + ox;
    int32_t my = PHASE_MY[phase] + ((int32_t)culm / 18);
    int32_t mr = PHASE_MR[phase];
    if (phase >= 8u && ((now_ms >> (phase == 9u ? 4u : 5u)) & 1u)) {
        int32_t amp = (culm > 40u) ? 2 : 1;
        mx += ((now_ms >> 5) & 1u) ? amp : -amp;
    }
    ui_draw_ominous_moon(mx, my, mr, moon_prog, phase, is_day, culm, th, now_ms,
                         (int32_t)sy->peak_l + (int32_t)sy->peak_r);

    /* Crisp Phase & Biome badge in top-right sky (dark backed in daytime for instant readability!) */
    static const char *const PHASE_BADGE[CYCLE_PHASE_COUNT] = {
        "DAWN 1", "DAY 1 ", "DUSK 1", "DAWN 2", "DAY 2 ", "DUSK 2", "DAWN 3", "DAY 3 ", "DUSK 3", "FINAL!"
    };
    static const char *const BIOME_BADGE[4] = { "FIELDS", "SWAMP ", "VOLCAN", "GRAVES" };
    uint32_t dpulse = ui_pulse16(now_ms, 4u);
    uint16_t dcol = is_day ? COL_TEXT :
                    ((phase == 0u || phase == 3u) ? COL_AMBER :
                    ((phase == 2u || phase == 5u) ? COL_PEACH :
                    ((phase == 6u || phase == 8u) ? COL_ROSE :
                                                    ui_blend565(COL_ROSE, COL_TEXT, dpulse >> 1))));
    if (is_day) ui_blend_rect(194 + ox, 29, 42, 19, COL_BG, 9u);
    ui_text(197 + ox, 31, PHASE_BADGE[phase], dcol, 1);
    ui_text(197 + ox, 40, us->time_speed == 0u ? "HOLD  " : BIOME_BADGE[biome],
            us->time_speed == 0u ? COL_CYAN : (is_day ? COL_AMBER : COL_DIM), 1);

    /* 4. 4 Distinct Biomes + Always-Visible Clock Tower (ZERO water effect — fills y = 27..155!) */
    ui_draw_biome_landscape(biome, phase, is_day, culm, g, th, ox, now_ms);

    /* 5. Expressive 8-Pose Hooded Knight (Campfires, Daytime Lantern Travel, Prayer & Giving Up!) */
    ui_draw_hooded_knight(144, phase, in_phase_ms, is_day, culm, sy, th, us, ox, now_ms);

    /* 6. Biome-Specific Ambient Motes (Day 1 pollen, Swamp fireflies, Volcano ash) + Day 3/Final Blood Rain! */
    if (phase >= 6u) {
        ui_draw_blood_rain(phase, is_day, ox, now_ms);
    } else {
        uint32_t bell_boost = (uint32_t)(sy->bell_flash >> 12);
        for (i = 0; i < 12u; i++) {
            uint32_t hp  = gen_hash(g->seed, 700u + i);
            uint32_t spd = 22u + (hp & 15u);
            uint32_t t   = (now_ms / spd + (hp & 255u)) % 116u;
            int32_t  py  = 148 - (int32_t)t;
            int32_t  drift_x = (int32_t)ui_pulse16(now_ms + i * 270u, 6u) - 8;
            int32_t  px  = (int32_t)((hp >> 8) % 228u) + 6 + drift_x + ox;
            uint32_t a   = 6u + (ui_pulse16(now_ms + i * 180u, 4u) >> 1) + bell_boost;
            if (a > 15u) a = 15u;
            uint16_t pcol = (biome == 0u) ? ((i & 1u) ? COL_TEXT : COL_AMBER) :
                            (biome == 1u) ? RGB565(184, 242, 118) : /* warm glowing swamp fireflies */
                                            ((i & 1u) ? COL_PEACH : COL_AMBER); /* volcano embers */
            ui_pblend(px, py, pcol, a);
        }
    }

    /* 7. SEAMLESS FINAL MOMENT CULMINATION -> DAWN OF THE FIRST DAY WHITE-GOLD DISSOLVE! */
    if (culm > 0u) {
        uint16_t rad_col = ui_blend565(COL_AMBER, COL_TEXT, (uint32_t)culm >> 3);
        int32_t bloom_r = mr + 14 + (((int32_t)culm * 150) >> 7);
        ui_halo(mx, my, bloom_r, rad_col, 4u + ((uint32_t)culm >> 4));
        if (culm > 56u) {
            uint32_t wash_a = ((uint32_t)(culm - 56u) * 16u) / 71u;
            if (wash_a > 16u) wash_a = 16u;
            ui_blend_rect(0, 27, 240, 129, ui_blend565(COL_AMBER, COL_TEXT, 12u), wash_a);
        }
    } else if (us->rebirth_flash_ms > 0u) {
        int32_t rb_a = ui_ease_out(now_ms, us->rebirth_flash_ms, 2200u, 16);
        if (rb_a > 0) {
            ui_blend_rect(0, 27, 240, 129, ui_blend565(COL_AMBER, COL_TEXT, 12u), (uint32_t)rb_a);
        }
    }

    /* 8. World Info & 4-Layer Breathing Activity Strip (y = 156..192) */
    int32_t sflash = ui_ease_out(now_ms, us->seed_flash_ms, 240u, 14);
    ui_rect(0, 156, 240, 37, COL_BG);
    ui_rect(0, 156, 240, 1, COL_BORDER);
    ui_text(6 + ox, 160, DARK_REALMS[g->realm % REALM_COUNT].name, COL_TEXT, 1);
    ui_seed6(82 + ox, 160, g->seed, sflash > 0 ? COL_TEXT : th->lantern, 1);
    uint32_t mood_idx = (phase < 3u) ? 0u : ((phase < 6u) ? 1u : ((phase < 9u) ? 2u : 3u));
    ui_text(132 + ox, 160, DIRECTOR_PHASES[mood_idx], mood_idx == 3u ? COL_ROSE : th->accent2, 1);
    if (g->motif_lock) ui_text(182 + ox, 160, "LOCK", COL_AMBER, 1);
    else if (us->last_note[0]) ui_text(184 + ox, 160, us->last_note, th->accent, 1);

    /* 4 Miniature Layer Activity Meters (DRON / SHAD / BELL / ATMO + Frequency %) */
    for (i = 0; i < LAY_COUNT; i++) {
        int32_t lx_m = 6 + ox + (int32_t)i * 58;
        uint8_t sel = (g->active_layer == i);
        uint8_t silent = (sy->lay[i].mute || g->lay_freq[i] == 0u) ? 1u : 0u;
        ui_box(lx_m, 172, 54, 17, sel ? COL_PANEL2 : COL_PANEL, sel ? LAYER_COLS[i] : COL_BORDER);
        ui_text(lx_m + 3, 174, LAYER_NAMES[i], silent ? COL_DIM : LAYER_COLS[i], 1);
        ui_num(lx_m + 31, 174, g->lay_freq[i], silent ? COL_DIM : COL_TEXT, 1);
        int32_t mw = silent ? 0 : (((int32_t)sy->lay_meter[i] * 48) / 127);
        if (mw > 48) mw = 48;
        ui_rect(lx_m + 3, 183, 48, 3, COL_BG);
        if (mw > 0) ui_rect(lx_m + 3, 183, mw, 3, LAYER_COLS[i]);
    }

    /* Bottom Macro Knobs (WORLD screen) */
    static const char *const WLBL[4] = { "DARK  ", "TENSN ", "SPACE ", "DRIFT " };
    int32_t wval[4] = {
        sy->lay[g->active_layer].cutoff,
        sy->lay[g->active_layer].timbre,
        sy->fx.verb_mix,
        g->density
    };
    int32_t wmax[4] = { 127, 127, 127, 100 };
    uint16_t wcol[4] = { th->accent, COL_ROSE, th->accent2, th->lantern };
    ui_draw_knob_bar(WLBL, wval, wmax, wcol, us, now_ms);
}

/* ---- Mode 2 (SEQ): Seed Lab & 4 Unequal Polyrhythmic Loops ---- */
static void ui_draw_seed(const synth_t *sy, const gen_engine_t *g, const ui_state_t *us,
                         int32_t ox, uint32_t now_ms)
{
    const ui_theme_t *th = &UI_THEMES[us->theme % THEME_COUNT];
    uint32_t l, s;

    /* Seed & Realm Header Card */
    int32_t sf = ui_ease_out(now_ms, us->seed_flash_ms, 220u, 16);
    ui_box(6 + ox, 31, 228, 40, COL_PANEL, sf > 0 ? th->lantern : COL_BORDER);
    ui_text(12 + ox, 36, "SEED", COL_DIM, 1);
    ui_seed6(42 + ox, 34, g->seed, sf > 0 ? COL_TEXT : th->lantern, 2);
    ui_text(138 + ox, 36, DARK_REALMS[g->realm % REALM_COUNT].name, th->accent, 1);
    ui_text(12 + ox, 54, DARK_REALMS[g->realm % REALM_COUNT].lore, th->accent2, 1);
    ui_text(154 + ox, 54, "ARC:", COL_DIM, 1);
    ui_text(180 + ox, 54, DIRECTOR_PHASES[g->director_phase & 3u], COL_AMBER, 1);

    /* Gliding Active-Layer Selection Rail */
    if (!g_ui_anim.init) ui_anim_reset();
    g_ui_anim.seed_row_y = ui_lerp_step(g_ui_anim.seed_row_y, 76 + (int32_t)g->active_layer * 25);
    int32_t st_pop = ui_ease_out(now_ms, us->step_flash_ms, 160u, 16);

    /* 4 Unequal Coprime Tape Loops (editable via 16 white keys!) */
    for (l = 0; l < LAY_COUNT; l++) {
        int32_t ry = 76 + (int32_t)l * 25;
        uint8_t is_sel = (g->active_layer == l);
        uint8_t len = g->loop_len[l];
        ui_box(6 + ox, ry, 228, 22, is_sel ? COL_PANEL2 : COL_PANEL, is_sel ? LAYER_COLS[l] : COL_BORDER);
        ui_text(11 + ox, ry + 7, LAYER_NAMES[l], sy->lay[l].mute ? COL_DIM : LAYER_COLS[l], 1);
        /* Loop length tag (e.g. "13") */
        ui_num(39 + ox, ry + 7, len, COL_DIM, 1);

        for (s = 0; s < MAX_LOOP_STEPS; s++) {
            int32_t cx = 56 + ox + (int32_t)s * 11;
            if (s >= len) {
                ui_rect(cx, ry + 9, 8, 4, COL_BG); /* outside coprime loop */
                continue;
            }
            uint8_t on = (g->gate_mask[l] & (1u << s)) != 0u;
            uint8_t cur = (g->playing && g->loop_step[l] == s);
            uint16_t cc = on ? LAYER_COLS[l] : COL_BG;
            if (cur) cc = on ? COL_TEXT : COL_CYAN;
            if (is_sel && st_pop > 0 && us->step_flash_idx == s)
                cc = ui_blend565(cc, COL_TEXT, (uint32_t)st_pop);
            ui_rect(cx, ry + 4, 8, 14, cc);
        }
    }
    ui_rect(6 + ox, g_ui_anim.seed_row_y, 3, 22, LAYER_COLS[g->active_layer % LAY_COUNT]);

    ui_text(6 + ox, 180, "ARP:SEED REC:MUT W-KEY:GATE OCT:LEN", COL_DIM, 1);

    static const char *const SLBL[4] = { "DENS  ", "DEJAVU", "DRIFT ", "EVOLVE" };
    int32_t sval[4] = { g->density, g->deja_vu, g->drift, g->evolve };
    int32_t smax[4] = { 100, 100, 100, 100 };
    uint16_t scol[4] = { COL_AMBER, COL_VIOLET, COL_CYAN, COL_ROSE };
    ui_draw_knob_bar(SLBL, sval, smax, scol, us, now_ms);
}

/* ---- Mode 3 (ENV): Deep 2-Page Voice Designer (24 DSP Engines!) ---- */
static void ui_draw_sound(const synth_t *sy, const gen_engine_t *g, const ui_state_t *us,
                          int32_t ox, uint32_t now_ms)
{
    uint8_t lay = g->active_layer % LAY_COUNT;
    const layer_params_t *lp = &sy->lay[lay];
    uint32_t i;

    /* Layer + Engine Header */
    ui_box(6 + ox, 31, 228, 34, COL_PANEL, LAYER_COLS[lay]);
    ui_text(12 + ox, 36, LAYER_NAMES[lay], LAYER_COLS[lay], 2);
    ui_text(66 + ox, 36, ENGINE_NAMES[lay][lp->engine % ENGINES_PER_LAYER], COL_TEXT, 2);
    ui_text(12 + ox, 54, us->sound_page == 0u ? "PAGE 1/2: TONE & SEND" : "PAGE 2/2: ENV & LFO  ", COL_AMBER, 1);
    ui_text(162 + ox, 54, "OCT:", COL_DIM, 1);
    ui_num(188 + ox, 54, lp->octave, COL_CYAN, 1);

    /* 6-Engine Visual Selector Grid (turn PRESETS knob to morph engines!) */
    for (i = 0; i < ENGINES_PER_LAYER; i++) {
        int32_t ex = 6 + ox + (int32_t)(i % 3u) * 77;
        int32_t ey = 70 + (int32_t)(i / 3u) * 24;
        uint8_t sel = (lp->engine == i);
        ui_box(ex, ey, 74, 20, sel ? COL_PANEL2 : COL_PANEL, sel ? LAYER_COLS[lay] : COL_BORDER);
        if (sel) ui_rect(ex, ey, 3, 20, LAYER_COLS[lay]);
        ui_text(ex + 6, ey + 6, ENGINE_NAMES[lay][i], sel ? COL_TEXT : COL_DIM, 1);
    }

    /* Live Envelope / LFO Preview Window (y = 122..174) */
    ui_box(6 + ox, 122, 228, 52, COL_BG, COL_BORDER);
    if (us->sound_page == 0u) {
        /* Live oscilloscope colored by active layer */
        ui_rect(8 + ox, 148, 224, 1, COL_PANEL2);
        int32_t py0 = 148;
        for (i = 0; i < SCOPE_LEN; i++) {
            int32_t py = 148 - ((sy->scope[i] * 20) >> 15);
            if (py < 126) py = 126;
            if (py > 170) py = 170;
            int32_t px = 12 + ox + (int32_t)i * 3;
            int32_t a = py0 < py ? py0 : py;
            int32_t b = py0 > py ? py0 : py;
            ui_rect(px, a, 2, b - a + 2, LAYER_COLS[lay]);
            py0 = py;
        }
    } else {
        /* Drawn Attack/Decay Envelope Curve + Breathing LFO Wave! */
        int32_t atk_x = 16 + ((int32_t)lp->attack * 70) / 127;
        int32_t dec_x = atk_x + 24 + ((int32_t)lp->decay * 96) / 127;
        if (dec_x > 224) dec_x = 224;
        for (i = 16u; i < 224u; i += 2u) {
            int32_t ey;
            if ((int32_t)i < atk_x) {
                ey = 168 - (((int32_t)i - 16) * 38) / (atk_x > 16 ? atk_x - 16 : 1);
            } else if ((int32_t)i < dec_x) {
                ey = 130 + (((int32_t)i - atk_x) * 38) / (dec_x > atk_x ? dec_x - atk_x : 1);
            } else {
                ey = 168;
            }
            ui_rect((int32_t)i + ox, ey, 2, 169 - ey, ui_blend565(COL_BG, LAYER_COLS[lay], 6u));
            ui_rect((int32_t)i + ox, ey, 2, 2, LAYER_COLS[lay]);
        }
        /* Animated LFO dot gliding across the curve */
        int32_t lfo_x = 16 + (int32_t)((now_ms >> 3) % 200u);
        int32_t lfo_y = 148 - ((sy->drone_lfo_q15 * 14) >> 15);
        ui_circle_fill(lfo_x + ox, lfo_y, 3, COL_AMBER);
    }

    ui_text(6 + ox, 180, "PRESETS:ENGINE ENV/EDIT:PAGE SEL:LAY", COL_DIM, 1);

    if (us->sound_page == 0u) {
        static const char *const L1[4] = { "CUTOFF", "TIMBRE", "DETUNE", "FX SND" };
        int32_t v1[4] = { lp->cutoff, lp->timbre, lp->detune, lp->fx_send };
        int32_t m1[4] = { 127, 127, 127, 127 };
        uint16_t c1[4] = { LAYER_COLS[lay], COL_AMBER, COL_CYAN, COL_MAGENTA };
        ui_draw_knob_bar(L1, v1, m1, c1, us, now_ms);
    } else {
        static const char *const L2[4] = { "ATTACK", "DECAY ", "LFO DP", "LFO RT" };
        int32_t v2[4] = { lp->attack, lp->decay, lp->lfo_depth, lp->lfo_rate };
        int32_t m2[4] = { 127, 127, 127, 127 };
        uint16_t c2[4] = { COL_GREEN, COL_ROSE, COL_VIOLET, COL_CYAN };
        ui_draw_knob_bar(L2, v2, m2, c2, us, now_ms);
    }
}

/* ---- Mode 4 (FX): 2-Page Abyssal FX Rack + 4 Performance FX Pads ---- */
static void ui_draw_fx(const synth_t *sy, const ui_state_t *us, int32_t ox, uint32_t now_ms)
{
    const ui_theme_t *th = &UI_THEMES[us->theme % THEME_COUNT];
    uint32_t pulse = ui_pulse16(now_ms, 4u);
    uint32_t i;

    ui_box(6 + ox, 31, 228, 22, COL_PANEL, th->accent);
    ui_text(12 + ox, 38, us->fx_page == 0u ? "FX 1/2: CATHEDRAL SHIMMER" : "FX 2/2: TAPE ECHO & MASTER", COL_TEXT, 1);

    /* Animated Cathedral Cloud / Spinning Tape Reels Visualizer (y = 58..118) */
    ui_box(6 + ox, 58, 228, 60, COL_BG, COL_BORDER);
    if (us->fx_page == 0u) {
        /* Concentric breathing cathedral reverb rings + rising shimmer sparks */
        int32_t cr = 10 + ((int32_t)sy->fx.verb_size * 16) / 127;
        uint8_t frz = (sy->fx.freeze || (sy->fx.perf_flags & PFX_FREEZE)) ? 1u : 0u;
        ui_halo(120 + ox, 88, cr + (int32_t)(pulse >> 2), frz ? COL_CYAN : th->accent, 8u);
        ui_halo(120 + ox, 88, cr >> 1, th->lantern, 6u);
        for (i = 0; i < 8u; i++) {
            int32_t sx = 28 + ox + (int32_t)i * 26;
            int32_t sy_p = 110 - (int32_t)((now_ms / 24u + i * 11u) % 44u);
            if (sy->fx.verb_shimmer > 8u) ui_pblend(sx, sy_p, COL_CYAN, 11u);
        }
        ui_text(14 + ox, 64, frz ? "CATHEDRAL FROZEN" : "4-LINE HADAMARD", frz ? COL_CYAN : COL_DIM, 1);
        ui_text(150 + ox, 64, "SHIM:", COL_DIM, 1);
        ui_num(182 + ox, 64, sy->fx.verb_shimmer, COL_CYAN, 1);
    } else {
        /* Dual spinning analog tape reels + echo bounce pips */
        int32_t r1x = 68 + ox, r2x = 172 + ox, ry = 88;
        ui_circle_fill(r1x, ry, 18, COL_PANEL2);
        ui_circle_fill(r2x, ry, 18, COL_PANEL2);
        ui_circle_fill(r1x, ry, 5, COL_BG);
        ui_circle_fill(r2x, ry, 5, COL_BG);
        uint32_t ang = (now_ms >> 5) & 7u;
        static const int8_t SX[8] = { 10, 7, 0, -7, -10, -7, 0, 7 };
        static const int8_t SY[8] = { 0, 7, 10, 7, 0, -7, -10, -7 };
        ui_rect(r1x + SX[ang] - 1, ry + SY[ang] - 1, 3, 3, th->lantern);
        ui_rect(r2x + SX[(ang + 3u) & 7u] - 1, ry + SY[(ang + 3u) & 7u] - 1, 3, 3, th->accent2);
        ui_rect(r1x, ry - 18, r2x - r1x, 1, COL_DIM);
        ui_text(98 + ox, 104, "TAPE WOW", COL_DIM, 1);
    }

    /* 4 Live Performance FX Pads (White Keys 1..4; White Key 5 = Latch Mode!) */
    static const char *const PLBL[4] = { "FREEZE", "DEEPLP", "SHIM+ ", "DROP  " };
    static const uint16_t PCOL[4]    = { COL_CYAN, COL_VIOLET, COL_AMBER, COL_ROSE };
    ui_text(8 + ox, 124, us->pfx_latch_mode ? "WHITE KEYS 1-4: LIVE FX (LATCH)" : "WHITE KEYS 1-4: LIVE FX (HOLD) ", COL_DIM, 1);
    for (i = 0; i < 4u; i++) {
        int32_t px = 6 + ox + (int32_t)i * 58;
        uint8_t on = ((sy->fx.perf_flags & (1u << i)) != 0u) || (i == 0u && sy->fx.freeze);
        ui_box(px, 136, 54, 34, on ? PCOL[i] : COL_PANEL, on ? COL_TEXT : PCOL[i]);
        ui_text(px + 8, 149, PLBL[i], on ? COL_BG : PCOL[i], 1);
    }
    ui_text(6 + ox, 180, "FX/EDIT:PAGE W-KEY5:HOLD/LATCH", COL_DIM, 1);

    if (us->fx_page == 0u) {
        static const char *const F1[4] = { "V-SIZE", "SHIMMR", "DARKNS", "V-MIX " };
        int32_t v1[4] = { sy->fx.verb_size, sy->fx.verb_shimmer, sy->fx.verb_damp, sy->fx.verb_mix };
        int32_t m1[4] = { 127, 127, 127, 127 };
        uint16_t c1[4] = { COL_VIOLET, COL_CYAN, COL_ROSE, COL_AMBER };
        ui_draw_knob_bar(F1, v1, m1, c1, us, now_ms);
    } else {
        static const char *const F2[4] = { "DLY TM", "DLY FB", "WOW/DR", "M-FILT" };
        int32_t v2[4] = { sy->fx.dly_time, sy->fx.dly_fb, sy->fx.tape_wow, sy->fx.master_filt };
        int32_t m2[4] = { 127, 127, 127, 127 };
        uint16_t c2[4] = { COL_CYAN, COL_MAGENTA, COL_AMBER, COL_GREEN };
        ui_draw_knob_bar(F2, v2, m2, c2, us, now_ms);
    }
}

/* ---- Mode 5 (GLO): 2-Page Global Instrument Frequency & 4-Stem Customization ---- */
static void ui_draw_custom(const synth_t *sy, const gen_engine_t *g, const ui_state_t *us,
                           int32_t ox, uint32_t now_ms)
{
    const ui_theme_t *th = &UI_THEMES[us->theme % THEME_COUNT];
    uint32_t i;

    if (us->custom_page == 0u) {
        ui_text(8 + ox, 31, "GLO 1/2: INSTRUMENT FREQ (K1-K4)", COL_AMBER, 1);
    } else {
        ui_text(8 + ox, 31, "GLO 2/2: MIX, THEME, LEDS & ROOT", COL_CYAN, 1);
    }

    /* 4-Stem Animated Faders (Page 1: Global Instrument Frequency 0..100%; Page 2: Mix Level 0..127) */
    for (i = 0; i < LAY_COUNT; i++) {
        int32_t x = 10 + ox + (int32_t)i * 56;
        uint8_t sel = (g->active_layer == i);
        ui_box(x, 44, 50, 86, COL_PANEL, (us->custom_page == 0u || sel) ? LAYER_COLS[i] : COL_BORDER);
        ui_text(x + 12, 48, LAYER_NAMES[i], LAYER_COLS[i], 1);

        int32_t val = (us->custom_page == 0u) ? (int32_t)g->lay_freq[i] : (int32_t)sy->lay[i].level;
        int32_t vmax = (us->custom_page == 0u) ? 100 : 127;
        int32_t fh = (val * 48) / vmax;
        ui_rect(x + 16, 60, 18, 48, COL_BG);
        if (fh > 0) {
            uint16_t fc = (sy->lay[i].mute || g->lay_freq[i] == 0u) ? COL_DIM : LAYER_COLS[i];
            ui_rect(x + 16, 60 + 48 - fh, 18, fh, fc);
            ui_rect(x + 14, 60 + 48 - fh, 22, 3, sy->lay[i].mute ? COL_BORDER : COL_TEXT);
            if (!sy->lay[i].mute && sy->lay_meter[i] > 4u) {
                int32_t ah = ((int32_t)sy->lay_meter[i] * fh) / 127;
                if (ah > 2) ui_rect(x + 22, 60 + 48 - ah, 6, ah, ui_blend565(fc, COL_TEXT, 8u));
            }
        }
        uint8_t silent = (sy->lay[i].mute || g->lay_freq[i] == 0u) ? 1u : 0u;
        ui_rect(x + 6, 113, 38, 12, sy->lay[i].mute ? COL_ROSE : (silent ? COL_DIM : COL_GREEN));
        ui_text(x + 12, 116, sy->lay[i].mute ? "MUTE" : (silent ? " 0% " : " ON "), COL_BG, 1);
    }

    /* Customization Panel: Theme, LEDs, Seed Snap, Auto-Play, Time Speed */
    ui_box(8 + ox, 136, 224, 42, COL_PANEL2, th->accent);
    ui_text(14 + ox, 142, "THEME:", COL_DIM, 1);
    ui_text(54 + ox, 142, th->name, th->lantern, 1);
    ui_text(122 + ox, 142, "LEDS:", COL_DIM, 1);
    ui_text(156 + ox, 142, LED_MODE_NAMES[us->led_mode % LED_COUNT], th->accent2, 1);

    ui_text(14 + ox, 158, "SEED:", COL_DIM, 1);
    ui_text(46 + ox, 158, g->scale_lock ? "SNAP" : "FREE", g->scale_lock ? COL_VIOLET : COL_GREEN, 1);
    ui_text(78 + ox, 158, "AUTO:", COL_DIM, 1);
    ui_text(110 + ox, 158, us->auto_play ? "ON " : "OFF", us->auto_play ? COL_GREEN : COL_DIM, 1);
    ui_text(136 + ox, 158, "TIME:", COL_DIM, 1);
    ui_text(168 + ox, 158, TIME_SPEED_NAMES[us->time_speed % TIME_SPEED_COUNT],
            us->time_speed == 0u ? COL_CYAN : COL_AMBER, 1);

    ui_text(6 + ox, 181, "GLO/EDIT:PG W1-8:M/S W10:TIME", COL_DIM, 1);

    if (us->custom_page == 0u) {
        static const char *const FLBL[4] = { "DRON F", "SHAD F", "BELL F", "ATMO F" };
        int32_t fval[4] = { g->lay_freq[0], g->lay_freq[1], g->lay_freq[2], g->lay_freq[3] };
        int32_t fmax[4] = { 100, 100, 100, 100 };
        uint16_t fcol[4] = { LAYER_COLS[0], LAYER_COLS[1], LAYER_COLS[2], LAYER_COLS[3] };
        ui_draw_knob_bar(FLBL, fval, fmax, fcol, us, now_ms);
    } else {
        static const char *const CLBL[4] = { "LEVEL ", "THEME ", "LEDS  ", "ROOT  " };
        int32_t cval[4] = { sy->lay[g->active_layer].level, us->theme, us->led_mode, g->root };
        int32_t cmax[4] = { 127, THEME_COUNT - 1, LED_COUNT - 1, 11 };
        uint16_t ccol[4] = { LAYER_COLS[g->active_layer % LAY_COUNT], th->lantern, th->accent2, COL_MAGENTA };
        ui_draw_knob_bar(CLBL, cval, cmax, ccol, us, now_ms);
    }
}

/* ---- Master Frame Renderer ---- */
static void ui_render_frame(const synth_t *sy, const gen_engine_t *g,
                            const ui_state_t *us, uint32_t now_ms)
{
    if (us->mode == MODE_SPLASH) {
        ui_draw_splash(us, now_ms);
        return;
    }

    int32_t ox = ui_ease_out(now_ms, us->mode_anim_ms, 150u, us->mode_anim_dir >= 0 ? 22 : -22);

    ui_clear(COL_BG);

    if (us->mode == MODE_WORLD)       ui_draw_world(sy, g, us, ox, now_ms);
    else if (us->mode == MODE_SEED)   ui_draw_seed(sy, g, us, ox, now_ms);
    else if (us->mode == MODE_SOUND)  ui_draw_sound(sy, g, us, ox, now_ms);
    else if (us->mode == MODE_FX)     ui_draw_fx(sy, us, ox, now_ms);
    else                              ui_draw_custom(sy, g, us, ox, now_ms);

    ui_draw_header(sy, g, us, now_ms);

    /* Animated slide-up toast with remaining-time drain bar */
    if (us->toast[0] && (int32_t)(us->toast_until - now_ms) > 0) {
        int32_t ty = 100 + ui_ease_out(now_ms, us->toast_start_ms, 110u, 12);
        ui_box(16, ty, 208, 28, COL_BG, us->toast_col);
        ui_rect(16, ty, 4, 28, us->toast_col);
        ui_text(26, ty + 9, us->toast, us->toast_col, 1);
        uint32_t total = us->toast_until - us->toast_start_ms;
        uint32_t rem   = us->toast_until - now_ms;
        if (total > 0u && rem <= total) {
            int32_t dw = (int32_t)((rem * 200u) / total);
            if (dw > 0) ui_rect(22, ty + 25, dw, 2, ui_blend565(COL_BG, us->toast_col, 10u));
        }
    }
}

/* ---- OTA Update Overlay Screen ---- */
static void ui_render_ota(uint32_t step, int32_t code)
{
    ui_clear(COL_BG);
    ui_box(14, 58, 212, 124, COL_PANEL, COL_MAGENTA);
    ui_text(28, 76, "DUSK & DAWN OTA", COL_AMBER, 2);
    ui_text(42, 110, "DO NOT UNPLUG USB", COL_TEXT, 1);
    int32_t bw = (step < 9u) ? (int32_t)((step > 6u ? 6u : step) * 30u) : 180;
    ui_box(30, 132, 180, 18, COL_BG, COL_BORDER);
    ui_rect(31, 133, bw, 16, (step >= 9u && code != 1) ? COL_ROSE : COL_CYAN);
}
