/* SPDX-License-Identifier: MPL-2.0
 * Dusk & Dawn v2.0.0 — "The Hero Is Lost" Atmospheric 240x240 IPS Renderer (RGB565)
 *
 * Pure 32-bit integer graphics @ 30 FPS (zero float, zero heap, zero 64-bit mul):
 *   - Living procedural "Lost Hero" landscape driven deterministically by the 6-digit Seed:
 *     twilight sky, twinkling stars, seeded moon/eclipse, 3-layer parallax mountains & ruins,
 *     drifting translucent mist ribbons, cloaked wanderer with LFO-breathing golden lantern,
 *     16 audio-reactive embers/fireflies/rain particles, and moonlit oscilloscope water reflection!
 *   - 4 customizable Visual Atmosphere Themes (LANTERN, BLOODMOON, GHOSTMIST, MOSSRUIN)
 *   - Smooth 150ms ease-out transitions, knob-turn glow flashes & slide-up drain toasts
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
    uint8_t  theme;            /* 0..3 THEME_* */
    uint8_t  led_mode;         /* 0..3 LED_* */
    uint8_t  auto_play;        /* 1 = auto-play on boot */
    uint8_t  pfx_latch_mode;   /* 0 = momentary perf FX, 1 = toggle latch */
    uint8_t  flash_ok;
    uint32_t flash_jedec;
    uint8_t  usb_connected;
    uint32_t splash_start_ms;
    uint32_t moon_epoch_ms;    /* 3-day 6-phase Dawn/Dusk cycle origin (270 s = 6 phases) */
    uint8_t  prev_cycle_phase; /* tracks last announced phase (0..5) */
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
    } else if (g->hold_latch) {
        ui_rect(130, 5, 34, 16, COL_AMBER);
        ui_text(133, 9, "HOLD", COL_BG, 1);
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

/* ---- Ominous 3-Day Looming Moon (Cratered Stone, Glowing Eyes & Wide Grimacing Smile) ---- */
static void ui_draw_ominous_moon(int32_t mx, int32_t my, int32_t r, uint32_t prog,
                                 const ui_theme_t *th, uint32_t now_ms, int32_t audio_pk)
{
    uint32_t pulse = ui_pulse16(now_ms, 4u); /* 0..16 fiery eye flicker */
    uint32_t dread = (prog * 16u) / 1000u;   /* 0..16 intensifies from Day 1 -> Final Day */

    /* 1. Looming Atmospheric Halo (shifts pale lunar -> ominous fiery crimson-amber on Day 3!) */
    uint16_t aura_col = ui_blend565(th->moon, COL_ROSE, (dread * 12u) >> 4);
    ui_halo(mx, my, r + 11 + (int32_t)(dread >> 2), aura_col, 5u + (dread >> 3));

    /* 2. 3D Shaded Cratered Moon Sphere */
    uint16_t stone_dk  = ui_blend565(COL_BG, th->moon, 6u);
    uint16_t stone_mid = ui_blend565(th->mtn_far, th->moon, 11u);
    uint16_t stone_hi  = ui_blend565(stone_mid, th->moon, 11u);
    uint16_t cavity    = RGB565(12, 6, 18); /* deep shadowy sockets & mouth recess */

    ui_circle_fill(mx, my, r, stone_dk);
    ui_circle_fill(mx - (r >> 4), my - (r >> 4), r - 1, stone_mid);
    if (r >= 14) {
        ui_circle_fill(mx - (r >> 3), my - (r >> 2), (r * 2) / 3, stone_hi);
    }

    /* Organic asymmetric lunar stone craters on forehead & temples */
    int32_t cr1 = r / 6;
    if (cr1 >= 2) {
        uint16_t cr_in = ui_blend565(stone_dk, stone_mid, 6u);
        /* Upper-left crown crater */
        ui_circle_fill(mx - (r * 2) / 5, my - (r * 3) / 5, cr1, stone_dk);
        if (cr1 >= 3) ui_circle_fill(mx - (r * 2) / 5 + 1, my - (r * 3) / 5 + 1, cr1 - 2, cr_in);
        /* Upper-right small crater */
        ui_circle_fill(mx + (r * 1) / 3, my - (r * 5) / 8, cr1 - 1, stone_dk);
        /* Left temple crater */
        ui_circle_fill(mx - (r * 7) / 10, my - (r * 1) / 10, cr1 - 1, stone_dk);
        /* Right lower cheek crater */
        ui_circle_fill(mx + (r * 2) / 3, my + (r * 1) / 7, cr1 - 1, stone_dk);
        /* High forehead pockmark */
        if (r >= 20) ui_circle_fill(mx + (r * 1) / 12, my - (r * 7) / 10, 2, stone_dk);
    }

    /* 3. Deep Furrowed V-Brows & Glowing Menacing Eyes */
    int32_t ex = (r * 3) / 8;
    int32_t ey = my - (r / 5);
    int32_t ew = (r >= 16) ? ((r / 5) + 1) : (r / 5); /* eye half-width */
    int32_t eh = (r >= 16) ? ((r / 6) + 1) : (r / 6); /* eye half-height */
    if (ew < 2) ew = 2;
    if (eh < 2) eh = 2;

    /* Sunken dark eye sockets */
    ui_circle_fill(mx - ex, ey, eh + (r >= 18 ? 1 : 0), cavity);
    ui_circle_fill(mx + ex, ey, eh + (r >= 18 ? 1 : 0), cavity);
    ui_rect(mx - ex - ew, ey - eh + 1, ew * 2 + 1, eh * 2 - 1, cavity);
    ui_rect(mx + ex - ew, ey - eh + 1, ew * 2 + 1, eh * 2 - 1, cavity);

    /* Burning fiery amber/crimson sclera pulsing with audio + LFO */
    uint32_t eye_glow = (pulse >> 2) + ((uint32_t)(audio_pk > 0 ? audio_pk : 0) >> 13);
    if (eye_glow > 16u) eye_glow = 16u;
    uint16_t eye_col = ui_blend565(COL_PEACH, COL_AMBER, eye_glow);
    if (dread >= 10u) eye_col = ui_blend565(COL_ROSE, COL_AMBER, 10u + (pulse >> 3));

    int32_t er = eh > 1 ? eh - 1 : 1;
    ui_circle_fill(mx - ex, ey, er, eye_col);
    ui_circle_fill(mx + ex, ey, er, eye_col);
    /* Piercing glowing pinpoint pupils staring slightly down-left toward the Lost Hero! */
    int32_t px_off = (r >= 18) ? -1 : 0;
    int32_t py_off = (r >= 20) ? 1 : 0;
    ui_pset(mx - ex + px_off, ey + py_off, COL_TEXT);
    ui_pset(mx + ex + px_off, ey + py_off, COL_TEXT);
    if (r >= 24) {
        ui_pset(mx - ex + px_off + 1, ey + py_off, COL_TEXT);
        ui_pset(mx + ex + px_off + 1, ey + py_off, COL_TEXT);
    }

    /* Heavy slanted V-scowl brow ridges overhanging the eyes (classic Majora intensity!) */
    int32_t b;
    int32_t brow_len = ew + (r / 6) + 2;
    for (b = 0; b < brow_len; b++) {
        int32_t drop = (b * (eh + 1)) / (brow_len > 1 ? brow_len : 1);
        /* Left brow slants down-right toward bridge; Right brow slants down-left toward bridge */
        int32_t lx_b = (mx - ex - ew - 1) + b;
        int32_t rx_b = (mx + ex + ew + 1) - b;
        int32_t by_b = (ey - eh - 2) + drop;
        ui_rect(lx_b, by_b, 2, (r >= 22) ? 3 : 2, cavity);
        ui_rect(rx_b - 1, by_b, 2, (r >= 22) ? 3 : 2, cavity);
        /* Lit stone ridge just above furrowed brow */
        ui_pset(lx_b, by_b - 1, stone_hi);
        ui_pset(rx_b, by_b - 1, stone_hi);
    }

    /* Sculpted Nose Bridge & Shadowed Nostrils */
    int32_t ny = my + (r / 14);
    if (r >= 15) {
        ui_rect(mx - 1, ey + 1, 2, (ny - ey) + 2, stone_dk);
        ui_pset(mx - 2, ny + 1, cavity);
        ui_pset(mx + 2, ny + 1, cavity);
    }

    /* 4. Wide Unsettling Smiling Grimace with Clenched Teeth! */
    int32_t sy = my + (r * 3) / 7;
    int32_t mw = (r * 5) / 8;
    int32_t tooth_h = (r >= 26) ? 4 : ((r >= 18) ? 3 : 2);
    int32_t tooth_step = (r >= 24) ? 4 : 3;
    uint16_t teeth_col = ui_blend565(th->moon, COL_TEXT, 10u);

    int32_t dx;
    for (dx = -mw; dx <= mw; dx++) {
        /* Upward-curving smile cheeks */
        int32_t adx = dx < 0 ? -dx : dx;
        int32_t curve = (dx * dx) / (r + 5);
        int32_t cy = sy - curve;
        /* Taper height gracefully at the upturned smile corners */
        int32_t th_local = tooth_h - (adx * tooth_h) / (mw + 4);
        if (th_local < 1) th_local = 1;

        /* Dark recessed grimace outline */
        ui_rect(mx + dx, cy - th_local - 1, 1, th_local * 2 + 2, cavity);

        /* Clenched ivory teeth with vertical gap seams & horizontal bite line */
        if (adx < mw - 1) {
            uint8_t is_gap = ((adx % tooth_step) == 0 && adx > 0) ? 1u : 0u;
            if (!is_gap) {
                ui_rect(mx + dx, cy - th_local + 1, 1, th_local * 2 - 1, teeth_col);
                if (th_local >= 3) ui_pset(mx + dx, cy, cavity); /* clenched bite seam! */
            }
        }
    }

    /* Subtle sculpted chin crease below the grin */
    if (r >= 20) {
        int32_t cw = mw / 2;
        ui_rect(mx - (cw >> 1), sy + tooth_h + 2, cw, 1, stone_dk);
    }
}

/* ---- Mode 1 (HOME): Living Procedural "Lost Hero" Landscape Canvas! ---- */
static void ui_draw_world(const synth_t *sy, const gen_engine_t *g, const ui_state_t *us,
                          int32_t ox, uint32_t now_ms)
{
    const ui_theme_t *th = &UI_THEMES[us->theme % THEME_COUNT];
    uint32_t i, y, x;
    int32_t horizon_y = 132;

    /* 6-Phase Escalating 3-Day Dawn/Dusk Cycle:
     * 0: DAWN 1 -> 1: DUSK 1 -> 2: DAWN 2 -> 3: DUSK 2 -> 4: DAWN 3 -> 5: DUSK 3
     * Moon position & size change ONLY with these 6 phases — NEVER when switching presets! */
    uint32_t elapsed = (now_ms - us->moon_epoch_ms) % CYCLE_TOTAL_MS;
    uint32_t phase   = elapsed / CYCLE_PHASE_MS;
    if (phase >= CYCLE_PHASE_COUNT) phase = CYCLE_PHASE_COUNT - 1u;
    uint8_t  is_dawn = ((phase & 1u) == 0u) ? 1u : 0u;
    uint32_t moon_prog = (phase * 1000u) / (CYCLE_PHASE_COUNT - 1u); /* 0, 200, 400, 600, 800, 1000 */
    uint32_t dread16   = phase * 2u;                                 /* 0..10 escalating sky dread */

    /* Distinct Dawn vs Dusk Atmospheric Sky Gradient (warm golden Dawn 1 -> crimson Final Dusk 3!) */
    static const uint16_t DAWN_TOP[3] = {
        RGB565(28, 34, 68),   /* Dawn 1: crisp nostalgic morning indigo */
        RGB565(24, 22, 50),   /* Dawn 2: cooler muted morning slate */
        RGB565(26, 12, 26)    /* Dawn 3: bruised blood-dawn sky */
    };
    static const uint16_t DAWN_BOT[3] = {
        RGB565(132, 74, 62),  /* Dawn 1: warm rose-gold sunrise glow */
        RGB565(104, 52, 64),  /* Dawn 2: wistful dusty peach-plum */
        RGB565(126, 36, 36)   /* Dawn 3: ominous burning orange-crimson */
    };
    uint32_t day_idx = phase >> 1; /* 0, 1, or 2 */
    uint16_t sky_hi, sky_lo;
    if (is_dawn) {
        /* Blend theme sky into unmistakable Dawn sunrise warmth */
        sky_hi = ui_blend565(th->sky_top, DAWN_TOP[day_idx], 10u);
        sky_lo = ui_blend565(th->sky_bot, DAWN_BOT[day_idx], 11u);
    } else {
        /* Deep twilight/night Dusk escalating toward smoldering Final Dusk crimson */
        sky_hi = ui_blend565(th->sky_top, COL_BG, (day_idx == 2u) ? 6u : 2u);
        sky_lo = ui_blend565(th->sky_bot, COL_ROSE, (day_idx == 0u) ? 1u : ((day_idx == 1u) ? 4u : 7u));
    }
    for (y = 27u; y < (uint32_t)horizon_y; y++) {
        uint32_t t = ((y - 27u) * 16u) / 105u;
        ui_rect(0, (int32_t)y, 240, 1, ui_blend565(sky_hi, sky_lo, t));
    }

    /* 2. Seeded Twinkling Constellation Stars (softer during Dawn 1 morning, vivid at Dusk!) */
    uint32_t star_cnt = is_dawn ? (day_idx == 0u ? 6u : 10u) : 14u;
    for (i = 0; i < star_cnt; i++) {
        uint32_t hs = gen_hash(g->seed, 500u + i);
        int32_t sx = (int32_t)(hs % 232u) + 4 + ox;
        int32_t sy_p = 30 + (int32_t)((hs >> 8) % 58u);
        ui_star(sx, sy_p, now_ms + i * 211u, (i & 3u) == 0u ? th->lantern : th->moon);
    }

    /* 3. 6-Phase Looming Smiling Moon — FIXED X/Y/R per Phase (NEVER jumps when changing presets!) */
    static const int16_t PHASE_MY[CYCLE_PHASE_COUNT] = { 41, 47, 53, 60, 66, 71 };
    static const int16_t PHASE_MR[CYCLE_PHASE_COUNT] = { 11, 15, 19, 23, 28, 32 };
    int32_t mx = 134 + ox;
    int32_t my = PHASE_MY[phase];
    int32_t mr = PHASE_MR[phase];
    /* Apocalyptic subtle tremor during Final Dusk (Phase 5)! */
    if (phase == 5u && ((now_ms >> 5) & 1u)) {
        mx += ((now_ms >> 6) & 1u) ? 1 : -1;
    }
    ui_draw_ominous_moon(mx, my, mr, moon_prog, th, now_ms, (int32_t)sy->peak_l + (int32_t)sy->peak_r);

    /* Crisp Majora-inspired Dawn/Dusk phase badge in top-right sky */
    static const char *const PHASE_BADGE[CYCLE_PHASE_COUNT] = {
        "DAWN 1", "DUSK 1", "DAWN 2", "DUSK 2", "DAWN 3", "DUSK 3"
    };
    uint32_t dpulse = ui_pulse16(now_ms, 4u);
    uint16_t dcol = (phase == 0u) ? COL_PEACH :
                    (phase == 1u) ? COL_CYAN :
                    (phase == 2u) ? COL_AMBER :
                    (phase == 3u) ? COL_VIOLET :
                    (phase == 4u) ? COL_PEACH :
                                    ui_blend565(COL_ROSE, COL_AMBER, dpulse >> 1);
    ui_text(198 + ox, 31, PHASE_BADGE[phase], dcol, 1);

    /* 4. Far Parallax Mountain Silhouette (interpolated from g->mtn_far[32]) */
    for (x = 0; x < 240u; x++) {
        uint32_t seg = (x * 31u) / 240u;
        uint32_t rem = (x * 31u) % 240u;
        int32_t h0 = g->mtn_far[seg];
        int32_t h1 = g->mtn_far[seg + 1u];
        int32_t h  = h0 + (((h1 - h0) * (int32_t)rem) / 240);
        int32_t top = horizon_y - h;
        if (top < 28) top = 28;
        ui_rect((int32_t)x + ox, top, 1, horizon_y - top, th->mtn_far);
    }

    /* 5. Ancient Distant Ruins / Dead Pines Silhouette (derived from seed!) */
    int32_t rx = (int32_t)g->ruin_x + ox;
    int32_t rb = horizon_y - 16;
    if (g->ruin_style == 0u) {
        /* Sunken Gothic Cathedral Spire */
        ui_rect(rx - 8, rb - 22, 16, 26, th->mtn_far);
        ui_rect(rx - 3, rb - 38,  6, 18, th->mtn_far);
        ui_rect(rx - 1, rb - 44,  2,  8, th->mtn_far);
        ui_rect(rx - 3, rb - 16,  6,  9, th->sky_bot); /* broken lancet window */
        /* Tiny distant flickering beacon window */
        ui_pset(rx, rb - 28, ui_blend565(th->mtn_far, th->lantern, ui_pulse16(now_ms, 5u)));
    } else if (g->ruin_style == 1u) {
        /* Broken Stone Aqueduct Arch */
        ui_rect(rx - 18, rb - 24, 5, 28, th->mtn_far);
        ui_rect(rx - 3,  rb - 24, 5, 28, th->mtn_far);
        ui_rect(rx + 12, rb - 19, 5, 23, th->mtn_far);
        ui_rect(rx - 18, rb - 26, 24, 4, th->mtn_far);
    } else if (g->ruin_style == 2u) {
        /* Foreboding Standing Monoliths */
        ui_rect(rx - 14, rb - 28, 6, 32, th->mtn_far);
        ui_rect(rx,      rb - 36, 7, 40, th->mtn_far);
        ui_rect(rx + 13, rb - 20, 5, 24, th->mtn_far);
    } else {
        /* Barren Dead Pines */
        for (i = 0; i < 3u; i++) {
            int32_t tx = rx - 14 + (int32_t)i * 14;
            int32_t th_p = 20 + (int32_t)(i == 1u ? 10 : 0);
            ui_rect(tx, rb - th_p, 2, th_p + 4, th->mtn_far);
            ui_rect(tx - 4, rb - th_p + 6, 10, 1, th->mtn_far);
            ui_rect(tx - 6, rb - th_p + 12, 14, 1, th->mtn_far);
        }
    }

    /* 6. Drifting Volumetric Valley Mist Ribbons (behind ridge, reacts to Verb Mix!) */
    uint32_t mist_a = 2u + ((uint32_t)sy->fx.verb_mix >> 5);
    int32_t m1 = (int32_t)((now_ms >> 5) % 280u) - 40;
    int32_t m2 = 240 - (int32_t)((now_ms >> 6) % 280u);
    ui_blend_rect(0, horizon_y - 22, 240, 22, th->mist, mist_a);
    ui_blend_rect(m1 + ox, horizon_y - 16, 110, 7, th->mist, mist_a + 2u);
    ui_blend_rect(m2 + ox, horizon_y - 9,  130, 6, th->mist, mist_a + 1u);

    /* 7. Mid Valley Ridge & Hero's Foreground Cliff */
    for (x = 0; x < 240u; x++) {
        uint32_t seg = (x * 31u) / 240u;
        uint32_t rem = (x * 31u) % 240u;
        int32_t h0 = g->mtn_mid[seg];
        int32_t h1 = g->mtn_mid[seg + 1u];
        int32_t h  = h0 + (((h1 - h0) * (int32_t)rem) / 240);
        int32_t top = horizon_y - h;
        ui_rect((int32_t)x + ox, top, 1, horizon_y - top, th->mtn_mid);
    }

    /* 8. THE LOST HERO & BREATHING GOLDEN LANTERN (cliff x = 62, grounded cleanly on ridge!) */
    int32_t hx = 62 + ox;
    int32_t hy = horizon_y - 28;
    /* Solid cliff promontory rock directly beneath hero's boots */
    ui_rect(hx - 14, hy + 2, 24, horizon_y - (hy + 2), th->mtn_mid);
    ui_rect(hx - 10, hy,     18, 3, th->mtn_mid);
    ui_rect(hx + 8,  hy + 4,  6, horizon_y - (hy + 4), th->mtn_mid);

    /* Lantern light breathes with Drone LFO + audio peak! */
    int32_t lfo_r = (sy->drone_lfo_q15 >> 13); /* -4..+4 px */
    int32_t pk_r  = (sy->peak_l + sy->peak_r) >> 14;
    if (pk_r > 4) pk_r = 4;
    int32_t lx = hx + 11;
    int32_t ly = hy - 9;
    int32_t halo_rad = 19 + lfo_r + pk_r;
    if (halo_rad < 12) halo_rad = 12;
    /* Seed-roll golden flash! */
    int32_t sflash = ui_ease_out(now_ms, us->seed_flash_ms, 240u, 14);
    ui_halo(lx, ly, halo_rad + sflash, th->lantern, 9u);
    ui_halo(lx, ly, (halo_rad >> 1) + 2, COL_TEXT, 6u);

    /* Cloaked Hero Silhouette (pointed traveler hood, fluttering cape, boots planted on rock) */
    int32_t wind_sway = (int32_t)(ui_pulse16(now_ms, 5u) >> 3) - 1; /* -1..+1 cloak flutter */
    ui_pset(hx - 1, hy - 19, th->mtn_mid);                  /* pointed hood tip */
    ui_circle_fill(hx, hy - 15, 3, th->mtn_mid);            /* hooded head */
    ui_rect(hx - 3, hy - 12, 7, 13, th->mtn_mid);           /* torso + cloak */
    ui_rect(hx - 6 + wind_sway, hy - 7, 5, 9, th->mtn_mid); /* billowing cloak tail */
    ui_rect(hx - 2, hy - 1, 5, 3, th->mtn_mid);             /* boots planted into cliff */
    ui_rect(hx + 3, hy - 11, 7, 2, th->mtn_mid);            /* outstretched arm */
    ui_rect(lx, ly - 3, 1, 3, th->mtn_mid);                 /* lantern handle */
    ui_rect(lx - 1, ly, 3, 4, th->lantern);                 /* warm lantern core */
    ui_pset(lx, ly + 1, COL_TEXT);                          /* bright flame spark */
    /* Warm rim-light on hero's cloak & cliff edge facing the lantern! */
    ui_rect(hx + 3, hy - 10, 1, 9, ui_blend565(th->mtn_mid, th->lantern, 11u));
    ui_rect(hx + 2, hy, 7, 1, ui_blend565(th->mtn_mid, th->lantern, 8u));

    /* 9. Moonlit Dark Water Reflection + Live Audio Oscilloscope Ripple (y = 132..155) */
    ui_rect(0, horizon_y, 240, 24, th->water);
    ui_rect(0, horizon_y, 240, 1, ui_blend565(th->water, th->mist, 8u));
    /* Shimmering moon column on water (widens & turns blood-tinted on Day 3!) */
    uint16_t refl_col = ui_blend565(th->moon, COL_ROSE, dread16 >> 1);
    int32_t refl_base = 16 + (int32_t)(moon_prog / 50u);
    for (i = 0; i < 6u; i++) {
        int32_t wy = horizon_y + 3 + (int32_t)i * 3;
        int32_t wshift = (int32_t)ui_pulse16(now_ms + i * 190u, 5u) - 8;
        int32_t ww = refl_base - (int32_t)i * 2;
        if (ww < 6) ww = 6;
        ui_blend_rect(mx - (ww >> 1) + (wshift >> 2), wy, ww, 1, refl_col, 6u);
        /* Golden lantern shimmer reflected on the water below the cliff */
        ui_blend_rect(lx - 5 + (wshift >> 3), wy, 10 - (int32_t)i, 1, th->lantern, 5u);
    }
    /* Delicate full-width live oscilloscope wave rippling across the dark water */
    int32_t prev_wy = horizon_y + 12;
    for (i = 0; i < SCOPE_LEN; i++) {
        int32_t s = sy->scope[i];
        int32_t py = horizon_y + 12 - ((s * 9) >> 15);
        if (py < horizon_y + 2)  py = horizon_y + 2;
        if (py > horizon_y + 22) py = horizon_y + 22;
        int32_t px = 6 + ox + (int32_t)((i * 228u) / SCOPE_LEN);
        int32_t y0 = prev_wy < py ? prev_wy : py;
        int32_t y1 = prev_wy > py ? prev_wy : py;
        ui_blend_rect(px, y0, 3, y1 - y0 + 1, th->accent2, 10u);
        prev_wy = py;
    }

    /* 10. 16 Audio-Reactive Floating Embers / Fireflies / Falling Rain */
    uint8_t is_rain = (sy->lay[LAY_ATMOS].engine == 1u && !sy->lay[LAY_ATMOS].mute) ? 1u : 0u;
    uint32_t bell_boost = (uint32_t)(sy->bell_flash >> 12); /* 0..7 flare on bell chimes! */
    for (i = 0; i < 16u; i++) {
        uint32_t hp = gen_hash(g->seed, 700u + i);
        uint32_t spd = 16u + (hp & 15u);
        int32_t px, py;
        if (is_rain) {
            /* Slanted dark silver/cyan rain streaks */
            uint32_t t = (now_ms / 10u + (hp & 255u)) % 126u;
            py = 28 + (int32_t)t;
            px = (int32_t)((hp >> 8) % 240u) - (int32_t)(t >> 2) + ox;
            if (px < 0) px += 240;
            ui_pblend(px, py, th->accent2, 9u);
            ui_pblend(px + 1, py - 2, th->accent2, 5u);
        } else {
            /* Rising warm embers / wandering ghost fireflies */
            uint32_t t = (now_ms / spd + (hp & 255u)) % 118u;
            py = 148 - (int32_t)t;
            int32_t drift_x = (int32_t)ui_pulse16(now_ms + i * 270u, 6u) - 8;
            px = (int32_t)((hp >> 8) % 228u) + 6 + drift_x + ox;
            uint32_t a = 5u + (ui_pulse16(now_ms + i * 180u, 4u) >> 1) + bell_boost;
            if (a > 16u) a = 16u;
            uint16_t pcol = (i & 3u) == 0u ? th->lantern : th->particle;
            ui_pblend(px, py, pcol, a);
            if (a >= 11u) ui_pblend(px, py + 1, pcol, a >> 1);
        }
    }

    /* 11. World Info & 4-Layer Breathing Activity Strip (y = 156..192) */
    ui_rect(0, 156, 240, 37, COL_BG);
    ui_rect(0, 156, 240, 1, COL_BORDER);
    /* Top info line: Realm Name + 6-Digit Seed + Director Phase */
    ui_text(6 + ox, 160, DARK_REALMS[g->realm % REALM_COUNT].name, COL_TEXT, 1);
    ui_seed6(82 + ox, 160, g->seed, sflash > 0 ? COL_TEXT : th->lantern, 1);
    uint32_t mood_idx = (phase < 2u) ? 0u : ((phase < 4u) ? 1u : ((phase == 4u) ? 2u : 3u));
    ui_text(132 + ox, 160, DIRECTOR_PHASES[mood_idx], mood_idx == 3u ? COL_ROSE : th->accent2, 1);
    if (us->last_note[0]) ui_text(184 + ox, 160, us->last_note, th->accent, 1);

    /* 4 Miniature Layer Activity Meters (DRON / SHAD / BELL / ATMO) */
    for (i = 0; i < LAY_COUNT; i++) {
        int32_t lx_m = 6 + ox + (int32_t)i * 58;
        uint8_t sel = (g->active_layer == i);
        ui_box(lx_m, 172, 54, 17, sel ? COL_PANEL2 : COL_PANEL, sel ? LAYER_COLS[i] : COL_BORDER);
        ui_text(lx_m + 3, 174, LAYER_NAMES[i], sy->lay[i].mute ? COL_DIM : LAYER_COLS[i], 1);
        int32_t mw = sy->lay[i].mute ? 0 : (((int32_t)sy->lay_meter[i] * 48) / 127);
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

/* ---- Mode 2 (SEQ): Seed Lab & 4 Unequal Brian-Eno Tape Loops ---- */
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

/* ---- Mode 5 (GLO): 4-Stem Mixer & Deep Visual/LED Customization ---- */
static void ui_draw_custom(const synth_t *sy, const gen_engine_t *g, const ui_state_t *us,
                           int32_t ox, uint32_t now_ms)
{
    const ui_theme_t *th = &UI_THEMES[us->theme % THEME_COUNT];
    uint32_t i;

    ui_text(8 + ox, 31, "W-KEYS 1-4:MUTE  5-8:SOLO", COL_DIM, 1);

    /* 4-Stem Animated Faders */
    for (i = 0; i < LAY_COUNT; i++) {
        int32_t x = 10 + ox + (int32_t)i * 56;
        uint8_t sel = (g->active_layer == i);
        ui_box(x, 44, 50, 86, COL_PANEL, sel ? LAYER_COLS[i] : COL_BORDER);
        ui_text(x + 12, 48, LAYER_NAMES[i], LAYER_COLS[i], 1);

        int32_t fh = ((int32_t)sy->lay[i].level * 48) / 127;
        ui_rect(x + 16, 60, 18, 48, COL_BG);
        if (fh > 0) {
            uint16_t fc = sy->lay[i].mute ? COL_DIM : LAYER_COLS[i];
            ui_rect(x + 16, 60 + 48 - fh, 18, fh, fc);
            ui_rect(x + 14, 60 + 48 - fh, 22, 3, sy->lay[i].mute ? COL_BORDER : COL_TEXT);
            if (!sy->lay[i].mute && sy->lay_meter[i] > 4u) {
                int32_t ah = ((int32_t)sy->lay_meter[i] * fh) / 127;
                if (ah > 2) ui_rect(x + 22, 60 + 48 - ah, 6, ah, ui_blend565(fc, COL_TEXT, 8u));
            }
        }
        ui_rect(x + 6, 113, 38, 12, sy->lay[i].mute ? COL_ROSE : COL_GREEN);
        ui_text(x + 12, 116, sy->lay[i].mute ? "MUTE" : " ON ", COL_BG, 1);
    }

    /* Customization Panel: Theme, LEDs, Scale Lock, Auto-Play */
    ui_box(8 + ox, 136, 224, 42, COL_PANEL2, th->accent);
    ui_text(14 + ox, 142, "THEME:", COL_DIM, 1);
    ui_text(54 + ox, 142, th->name, th->lantern, 1);
    ui_text(122 + ox, 142, "LEDS:", COL_DIM, 1);
    ui_text(156 + ox, 142, LED_MODE_NAMES[us->led_mode % LED_COUNT], th->accent2, 1);

    ui_text(14 + ox, 158, "KEYS:", COL_DIM, 1);
    ui_text(48 + ox, 158, g->scale_lock ? "LOCK" : "FREE", g->scale_lock ? COL_VIOLET : COL_GREEN, 1);
    ui_text(86 + ox, 158, "CHRD:", COL_DIM, 1);
    ui_text(120 + ox, 158, g->chord_assist ? "1F " : "OFF", g->chord_assist ? COL_AMBER : COL_DIM, 1);
    ui_text(148 + ox, 158, "AUTO:", COL_DIM, 1);
    ui_text(182 + ox, 158, us->auto_play ? "ON " : "OFF", us->auto_play ? COL_GREEN : COL_DIM, 1);

    ui_text(6 + ox, 181, "EDIT:LOCK W9:AUTO SAVE:FLASH", COL_DIM, 1);

    static const char *const CLBL[4] = { "LEVEL ", "THEME ", "LEDS  ", "ROOT  " };
    int32_t cval[4] = { sy->lay[g->active_layer].level, us->theme, us->led_mode, g->root };
    int32_t cmax[4] = { 127, THEME_COUNT - 1, LED_COUNT - 1, 11 };
    uint16_t ccol[4] = { LAYER_COLS[g->active_layer % LAY_COUNT], th->lantern, th->accent2, COL_MAGENTA };
    ui_draw_knob_bar(CLBL, cval, cmax, ccol, us, now_ms);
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
