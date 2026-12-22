/* SPDX-License-Identifier: MPL-2.0
 * Dusk & Dawn v0.5.0 — "The Hero Is Lost" Atmospheric 240x240 IPS Renderer (RGB565)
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

/* ---- Unique 7-Phase Sad Weeping Moon (Clean Sphere, Sorrowful Face & Profuse Bloody Tears) ---- */
static void ui_draw_ominous_moon(int32_t mx, int32_t my, int32_t r, uint32_t prog,
                                 uint32_t phase, uint8_t culm,
                                 const ui_theme_t *th, uint32_t now_ms, int32_t audio_pk)
{
    uint32_t pulse  = ui_pulse16(now_ms, 4u); /* 0..16 gentle glow & tear shimmer */
    uint32_t dread  = (prog * 16u) / 1000u;   /* 0..16 intensifies Dawn 1 -> Final Hour */
    uint32_t culm16 = (uint32_t)culm >> 3;    /* 0..15 golden-white climax flare */

    /* 1. Solemn Atmospheric Halo (clean celestial aura — zero side rings/arms!) */
    uint16_t aura_col = ui_blend565(th->moon, COL_ROSE, (dread * 12u) >> 4);
    if (culm16 > 0u) aura_col = ui_blend565(aura_col, COL_TEXT, culm16);
    ui_halo(mx, my, r + 12 + (int32_t)(dread >> 2) + (int32_t)culm16, aura_col, 5u + (dread >> 3));

    /* 2. 3D Shaded Cratered Stone Sphere */
    uint16_t stone_dk  = ui_blend565(COL_BG, th->moon, 6u);
    uint16_t stone_mid = ui_blend565(th->mtn_far, th->moon, 11u);
    uint16_t stone_hi  = ui_blend565(stone_mid, th->moon, 11u);
    uint16_t cavity    = RGB565(14, 6, 18);  /* deep shadowed eye sockets & sorrowful mouth */
    uint16_t blood_dk  = RGB565(132, 10, 24);
    uint16_t blood_mid = RGB565(208, 20, 44);
    uint16_t blood_hi  = RGB565(250, 74, 96);

    ui_circle_fill(mx, my, r, stone_dk);
    ui_circle_fill(mx - (r >> 4), my - (r >> 4), r - 1, stone_mid);
    if (r >= 14) {
        ui_circle_fill(mx - (r >> 3), my - (r >> 2), (r * 2) / 3, stone_hi);
    }

    /* Organic asymmetric lunar stone craters on forehead & temples */
    int32_t cr1 = r / 6;
    if (cr1 >= 2) {
        uint16_t cr_in = ui_blend565(stone_dk, stone_mid, 6u);
        ui_circle_fill(mx - (r * 2) / 5, my - (r * 3) / 5, cr1, stone_dk);
        if (cr1 >= 3) ui_circle_fill(mx - (r * 2) / 5 + 1, my - (r * 3) / 5 + 1, cr1 - 2, cr_in);
        ui_circle_fill(mx + (r * 1) / 3, my - (r * 5) / 8, cr1 - 1, stone_dk);
        ui_circle_fill(mx - (r * 7) / 10, my - (r * 1) / 10, cr1 - 1, stone_dk);
        ui_circle_fill(mx + (r * 2) / 3, my + (r * 1) / 7, cr1 - 1, stone_dk);
        if (r >= 20) ui_circle_fill(mx + (r * 1) / 12, my - (r * 7) / 10, 2, stone_dk);
    }

    /* 3. Weathered Lunar Fractures (deepen into crimson grief veins on Day 3 & Final Hour) */
    if (r >= 15) {
        uint16_t crack_col = stone_dk;
        if (phase >= 4u) {
            uint16_t vein = (phase >= 6u) ? ui_blend565(blood_mid, COL_AMBER, 4u + (pulse >> 2))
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

    /* Deep shadowed sad eye hollows */
    ui_circle_fill(mx - ex, ey, eh + (r >= 18 ? 1 : 0), cavity);
    ui_circle_fill(mx + ex, ey, eh + (r >= 18 ? 1 : 0), cavity);
    ui_rect(mx - ex - ew, ey - eh + 1, ew * 2 + 1, eh * 2 - 1, cavity);
    ui_rect(mx + ex - ew, ey - eh + 1, ew * 2 + 1, eh * 2 - 1, cavity);

    /* Soulful grieving eyes (pale tearful silver-amber -> bloodshot crimson grief) */
    uint32_t eye_glow = (pulse >> 2) + ((uint32_t)(audio_pk > 0 ? audio_pk : 0) >> 13);
    if (eye_glow > 16u) eye_glow = 16u;
    uint16_t eye_col = ui_blend565(th->moon, blood_hi, 6u + (dread >> 1));
    if (phase >= 4u) eye_col = ui_blend565(blood_mid, COL_AMBER, 5u + (eye_glow >> 2));
    if (culm16 > 0u) eye_col = ui_blend565(eye_col, COL_TEXT, culm16);

    int32_t er = eh > 1 ? eh - 1 : 1;
    ui_circle_fill(mx - ex, ey + 1, er, eye_col);
    ui_circle_fill(mx + ex, ey + 1, er, eye_col);
    /* Glistening tear catch-light in lower corners of both eyes */
    ui_pset(mx - ex + (er > 1 ? 1 : 0), ey + 1, COL_TEXT);
    ui_pset(mx + ex - (er > 1 ? 1 : 0), ey + 1, COL_TEXT);

    /* Heavy drooping upper eyelids + upturned-inner sad brows (/  \) */
    int32_t b;
    int32_t brow_len = ew * 2 + 2;
    for (b = 0; b < brow_len; b++) {
        /* b=0 is outer temple (LOW), b=brow_len-1 is inner nose bridge (HIGH) -> heartbreaking sad slant! */
        int32_t lift = (b * (eh + 2)) / (brow_len > 1 ? brow_len : 1);
        int32_t lx_b = (mx - ex - ew - 1) + b;
        int32_t rx_b = (mx + ex + ew + 1) - b;
        int32_t by_b = (ey - 1) - lift;
        /* Soft stone upper eyelid hooding the eye sadly */
        ui_rect(lx_b, by_b, 2, (r >= 22) ? 2 : 1, cavity);
        ui_rect(rx_b - 1, by_b, 2, (r >= 22) ? 2 : 1, cavity);
        ui_pset(lx_b, by_b - 1, stone_hi);
        ui_pset(rx_b, by_b - 1, stone_hi);
    }

    /* Subtle sorrowful nose bridge */
    int32_t ny = my + (r / 8);
    if (r >= 15) {
        ui_rect(mx - 1, ey + 1, 2, (ny - ey) + 1, stone_dk);
    }

    /* 5. PROFUSE BLOODY TEARS — Streaming Twin Crimson Rivers Down Cheeks & Falling Blood Drops! */
    {
        int32_t tear_w = (phase >= 4u && r >= 22) ? 3 : ((r >= 15) ? 2 : 1);
        int32_t stream_len = (r * 7) / 8 + (int32_t)phase * 2;
        int32_t t;
        /* Thick continuous crimson tear streams pouring down from BOTH eyes across the moon's face */
        for (t = 0; t < stream_len; t++) {
            int32_t ty = ey + eh + t;
            int32_t sway = ((t >> 2) + (int32_t)((now_ms / 180u) & 1u)) & 1;
            int32_t lx_t = mx - ex - (t / 7) + sway;
            int32_t rx_t = mx + ex + (t / 7) - sway;
            /* Check if inside moon disc (solid stained blood) or dripping below rim (falling tear!) */
            int32_t dy_c = ty - my;
            int32_t dxl  = lx_t - mx;
            int32_t dxr  = rx_t - mx;
            uint8_t in_l = (dxl * dxl + dy_c * dy_c <= r * r) ? 1u : 0u;
            uint8_t in_r = (dxr * dxr + dy_c * dy_c <= r * r) ? 1u : 0u;
            uint16_t c_main = (t & 3) == 0 ? blood_hi : blood_mid;
            if (in_l) {
                ui_rect(lx_t, ty, tear_w, 1, c_main);
                if (tear_w >= 2) ui_pset(lx_t - 1, ty, blood_dk);
            }
            if (in_r) {
                ui_rect(rx_t - tear_w + 1, ty, tear_w, 1, c_main);
                if (tear_w >= 2) ui_pset(rx_t + 1, ty, blood_dk);
            }
            /* Secondary inner crimson rivulet pouring from inner corners of both eyes! */
            if (r >= 14 && t < (stream_len * 3) / 4) {
                int32_t lx2 = mx - ex + (ew >> 1) + ((t >> 3) & 1);
                int32_t rx2 = mx + ex - (ew >> 1) - ((t >> 3) & 1);
                int32_t d2l = lx2 - mx, d2r = rx2 - mx;
                if (d2l * d2l + dy_c * dy_c <= r * r) ui_rect(lx2, ty, (phase >= 3u) ? 2 : 1, 1, blood_dk);
                if (d2r * d2r + dy_c * dy_c <= r * r) ui_rect(rx2, ty, (phase >= 3u) ? 2 : 1, 1, blood_dk);
            }
        }

        /* Profuse animated crimson blood droplets cascading continuously below the weeping Moon! */
        uint32_t drop_cnt = 4u + (phase >= 2u ? 2u : 0u) + (phase >= 4u ? 2u : 0u);
        uint32_t k;
        for (k = 0; k < drop_cnt; k++) {
            int32_t side = (k & 1u) ? 1 : -1;
            int32_t x_off = side * (ex + (int32_t)((k >> 1) * 3) - 2);
            if (x_off > r - 2) x_off = r - 2;
            if (x_off < -(r - 2)) x_off = -(r - 2);
            uint32_t fall_span = 26u + (uint32_t)r + phase * 4u;
            uint32_t spd = 34u + (k & 3u) * 7u;
            uint32_t dt = (now_ms / spd + k * 19u) % fall_span;
            int32_t dx_p = mx + x_off;
            int32_t dy_p = ey + eh + (int32_t)dt;
            /* Blood drop head + crimson tail streaking downward */
            ui_pset(dx_p, dy_p, blood_hi);
            ui_pset(dx_p, dy_p + 1, blood_mid);
            if (r >= 18) ui_pset(dx_p + side, dy_p + 1, blood_dk);
            ui_pblend(dx_p, dy_p - 1, blood_mid, 11u);
            ui_pblend(dx_p, dy_p - 2, blood_dk, 7u);
            if (phase >= 4u) ui_pblend(dx_p, dy_p - 3, blood_dk, 4u);
        }
    }

    /* 6. Mournful Downturned Weeping Mouth (︵ — heartbroken trembling sigh, zero teeth!) */
    int32_t sy = my + (r * 3) / 8;
    int32_t mw = (r * 2) / 5;
    if (mw < 3) mw = 3;
    int32_t m_thick = (r >= 24) ? 3 : ((r >= 15) ? 2 : 1);
    int32_t dx;
    for (dx = -mw; dx <= mw; dx++) {
        /* Positive curve (+dx*dx) bows DOWNWARD at the corners -> deeply sad frown! */
        int32_t curve = (dx * dx) / (r > 12 ? (r / 2 + 2) : 6);
        int32_t cy = sy + curve;
        int32_t adx = dx < 0 ? -dx : dx;
        int32_t local_h = m_thick - (adx * m_thick) / (mw + 3);
        if (local_h < 1) local_h = 1;
        ui_rect(mx + dx, cy, 1, local_h + 1, cavity);
        /* Pale shadowed lower lip highlight beneath the weeping frown */
        if (adx < (mw * 3) / 4) ui_pset(mx + dx, cy + local_h + 1, stone_dk);
    }
}

/* ---- Distant Ancient Clock Tower (Far Horizon Spire with Live Moving Dial Hands!) ---- */
static void ui_draw_clock_tower(int32_t tx, int32_t horizon_y, uint32_t moon_time_ms,
                                uint32_t phase, uint8_t culm, const ui_theme_t *th, uint32_t now_ms)
{
    uint16_t tower_col = ui_blend565(th->mtn_far, COL_BG, 5u);
    uint16_t edge_col  = ui_blend565(th->mtn_far, th->moon, 4u);
    uint32_t pulse     = ui_pulse16(now_ms, 5u);
    uint32_t culm16    = (uint32_t)culm >> 3;

    /* Tall tapered spire rising out of the distant valley mist */
    int32_t base_y = horizon_y;
    ui_rect(tx - 9, base_y - 16, 18, 16, tower_col); /* wide stone foundation */
    ui_rect(tx - 7, base_y - 54, 14, 38, tower_col); /* main clock shaft */
    ui_rect(tx - 8, base_y - 56, 16,  3, tower_col); /* upper belfry ledge */
    ui_rect(tx - 5, base_y - 68, 10, 12, tower_col); /* belfry chamber */

    /* Steep gothic gable roof & needle spire pinnacle (y ~ base_y - 84, cleanly below badge!) */
    int32_t k;
    for (k = 0; k < 12; k++) {
        int32_t hw = 6 - (k / 2);
        if (hw < 1) hw = 1;
        ui_rect(tx - hw, base_y - 68 - k, hw * 2, 1, tower_col);
    }
    ui_rect(tx, base_y - 85, 1, 7, tower_col); /* finial needle */

    /* Subtle moonlit stone edge highlight facing the moon (left rim) */
    ui_rect(tx - 7, base_y - 53, 1, 35, edge_col);

    /* Tiny warm slit windows in belfry & lower shaft */
    uint16_t slit_c = ui_blend565(th->lantern, COL_ROSE, phase >= 5u ? 7u : 2u);
    ui_rect(tx - 2, base_y - 65, 1, 4, slit_c);
    ui_rect(tx + 1, base_y - 65, 1, 4, slit_c);
    ui_pset(tx, base_y - 34, ui_blend565(tower_col, th->lantern, 8u + (pulse >> 2)));
    ui_pset(tx, base_y - 25, ui_blend565(tower_col, th->lantern, 6u));

    /* Luminous Clock Face centered at (tx, base_y - 45), radius 5 */
    int32_t dy = base_y - 45;
    uint16_t dial_halo = (culm16 > 0u) ? ui_blend565(th->lantern, COL_TEXT, culm16)
                                       : ((phase >= 5u) ? COL_PEACH : th->lantern);
    ui_halo(tx, dy, 10 + (int32_t)(culm16 >> 1), dial_halo, 5u + (culm16 >> 2));
    ui_circle_fill(tx, dy, 6, COL_BG);
    uint16_t face_col = (culm16 > 0u) ? ui_blend565(COL_AMBER, COL_TEXT, 6u + (culm16 >> 1))
                                      : ui_blend565(th->lantern, COL_TEXT, 6u);
    ui_circle_fill(tx, dy, 5, face_col);
    /* Subtle antique bronze cardinal ticks (keeps the glowing clock circle crisp and round!) */
    uint16_t tick_c = ui_blend565(COL_BG, face_col, 6u);
    ui_pset(tx, dy - 4, tick_c);
    ui_pset(tx + 4, dy, tick_c);
    ui_pset(tx, dy + 4, tick_c);
    ui_pset(tx - 4, dy, tick_c);

    /* Live Clock Hand: sweeps from 6 o'clock (Dawn 1) clockwise to 12 o'clock midnight (Final Hour)! */
    static const int8_t HDX[12] = {  0,  2,  3,  4,  3,  2,  0, -2, -3, -4, -3, -2 };
    static const int8_t HDY[12] = { -4, -3, -2,  0,  2,  3,  4,  3,  2,  0, -2, -3 };
    uint32_t cyc_pos = (moon_time_ms % CYCLE_TOTAL_MS);
    /* 0 -> index 6 (6:00 sunrise), sweeping clockwise 6->7->8->9->10->11->0 (12:00 midnight!) */
    uint32_t h_idx = (6u + (cyc_pos * 6u) / CYCLE_TOTAL_MS) % 12u;
    if (phase == 6u && culm > 48u) h_idx = 0u; /* strikes 12:00 at Final Culmination! */
    int32_t hx_end = HDX[h_idx];
    int32_t hy_end = HDY[h_idx];
    ui_pset(tx, dy, COL_BG);
    ui_pset(tx + (hx_end / 2), dy + (hy_end / 2), COL_BG);
    ui_pset(tx + hx_end, dy + hy_end, COL_BG);

    /* Expanding golden chime pulse ring when the tower tolls during Final Culmination! */
    if (culm > 16u) {
        int32_t rr = 8 + (int32_t)((now_ms / 24u) % 20u);
        uint16_t chime_c = ui_blend565(COL_AMBER, COL_TEXT, culm16);
        int32_t a;
        for (a = -rr; a <= rr; a += 2) {
            ui_pblend(tx + a, dy - (rr - (a < 0 ? -a : a)), chime_c, 7u);
            ui_pblend(tx + a, dy + (rr - (a < 0 ? -a : a)), chime_c, 7u);
        }
    }
}

/* ---- 4-Stage Progressively Tired & Beat-Up Hooded Knight (Day 1 -> Final Hour) ---- */
static void ui_draw_hooded_knight(int32_t hx, int32_t hy, int32_t horizon_y, uint32_t phase,
                                  uint8_t culm, const synth_t *sy, const ui_theme_t *th,
                                  const ui_state_t *us, uint32_t now_ms, int32_t *out_lx)
{
    uint32_t stage = (phase < 2u) ? 0u : ((phase < 4u) ? 1u : ((phase < 6u) ? 2u : 3u));
    uint16_t body  = th->mtn_mid;
    uint16_t steel = ui_blend565(th->mtn_mid, th->moon, 9u);   /* steel armor & greatsword glint */
    uint16_t wound = ui_blend565(th->mtn_mid, COL_ROSE, 10u);  /* subtle battle-worn scar on Day 3+ */
    int32_t wind   = (int32_t)(ui_pulse16(now_ms, 5u) >> 3) - 1;
    int32_t lfo_r  = (sy->drone_lfo_q15 >> 13);
    int32_t pk_r   = (sy->peak_l + sy->peak_r) >> 14;
    if (pk_r > 4) pk_r = 4;
    int32_t sflash = ui_ease_out(now_ms, us->seed_flash_ms, 240u, 14);
    uint32_t culm16 = (uint32_t)culm >> 3;

    /* Solid cliff promontory rock beneath the Hooded Knight */
    ui_rect(hx - 15, hy + 2, 28, horizon_y - (hy + 2), body);
    ui_rect(hx - 11, hy,     21, 3, body);
    ui_rect(hx + 9,  hy + 4,  7, horizon_y - (hy + 4), body);
    if (stage == 3u) {
        /* Jagged stone backrest rock on left for the collapsed Knight in The Final Hour */
        ui_rect(hx - 13, hy - 9, 6, 11, body);
        ui_rect(hx - 11, hy - 12, 4, 4, body);
    }

    int32_t lx, ly, halo_rad;
    uint32_t halo_alpha;
    uint16_t l_col = th->lantern;

    if (stage == 0u) {
        /* STAGE 0 (DAY 1): Tall, vigilant Hooded Knight with back-strapped sword & raised bright lantern */
        lx = hx + 12;
        ly = hy - 10;
        halo_rad   = 20 + lfo_r + pk_r + sflash;
        halo_alpha = 9u;
        if (halo_rad < 13) halo_rad = 13;
        ui_halo(lx, ly, halo_rad, l_col, halo_alpha);
        ui_halo(lx, ly, (halo_rad >> 1) + 2, COL_TEXT, 6u);

        /* Greatsword strapped diagonally across back (pommel over left shoulder!) */
        ui_pset(hx - 6, hy - 20, steel);
        ui_rect(hx - 5, hy - 19, 2, 2, steel); /* pommel */
        ui_rect(hx - 6, hy - 17, 4, 1, steel); /* crossguard */
        ui_pset(hx + 3, hy - 3, steel);        /* lower scabbard tip */

        /* Tall Hooded Knight silhouette */
        ui_pset(hx - 1, hy - 21, body);                  /* pointed hood peak */
        ui_rect(hx - 2, hy - 20, 4, 2, body);            /* hood crest */
        ui_circle_fill(hx, hy - 16, 3, body);            /* hooded helm */
        ui_pset(hx + 2, hy - 16, steel);                 /* faint steel visor glint */
        ui_rect(hx - 3, hy - 13, 7, 14, body);           /* armored torso + cloak */
        ui_rect(hx + 1, hy - 12, 3, 2, steel);           /* steel pauldron glint */
        ui_rect(hx - 6 + wind, hy - 8, 5, 9, body);      /* full sweeping cape */
        ui_rect(hx - 2, hy - 1, 5, 3, body);             /* firm boots */
        ui_rect(hx + 3, hy - 11, 8, 2, body);            /* steady outstretched lantern arm */
        ui_rect(lx, ly - 3, 1, 3, body);                 /* lantern handle */
        ui_rect(lx - 1, ly, 3, 4, l_col);
        ui_pset(lx, ly + 1, COL_TEXT);
        /* Warm rim-light facing lantern */
        ui_rect(hx + 3, hy - 10, 1, 9, ui_blend565(body, l_col, 11u));
        ui_rect(hx + 2, hy, 8, 1, ui_blend565(body, l_col, 8u));
    } else if (stage == 1u) {
        /* STAGE 1 (DAY 2): Weary hunched Hooded Knight leaning on sword planted in cliff stone */
        lx = hx + 11;
        ly = hy - 5;
        halo_rad   = 16 + lfo_r + (pk_r >> 1) + sflash;
        halo_alpha = 7u;
        if (halo_rad < 10) halo_rad = 10;
        ui_halo(lx, ly, halo_rad, l_col, halo_alpha);
        ui_halo(lx, ly, (halo_rad >> 1) + 1, COL_TEXT, 4u);

        /* Greatsword planted tip-down in front of knight */
        ui_rect(hx + 6, hy - 12, 2, 13, steel); /* blade planted into rock */
        ui_rect(hx + 4, hy - 12, 6, 1, steel);  /* crossguard */
        ui_rect(hx + 6, hy - 15, 2, 3, body);   /* hilt */

        /* Hunched weary posture & frayed tattered cape */
        ui_pset(hx, hy - 18, body);                       /* lowered hood tip */
        ui_circle_fill(hx + 1, hy - 14, 3, body);         /* head bowed forward */
        ui_rect(hx - 3, hy - 11, 7, 12, body);            /* slumped torso */
        ui_rect(hx + 1, hy - 10, 2, 2, steel);            /* scuffed pauldron */
        ui_rect(hx - 6 + wind, hy - 6, 4, 6, body);       /* frayed cloak (notched hem) */
        ui_pset(hx - 6 + wind, hy, body);                 /* torn cape strip */
        ui_rect(hx + 3, hy - 10, 4, 2, body);             /* hand bracing on sword hilt */
        ui_rect(hx + 4, hy - 8, 7, 1, body);              /* lowered tired lantern arm */
        ui_rect(lx, ly - 3, 1, 3, body);
        ui_rect(lx - 1, ly, 3, 4, l_col);
        ui_pset(lx, ly + 1, COL_TEXT);
        ui_rect(hx + 3, hy - 9, 1, 8, ui_blend565(body, l_col, 8u));
        ui_rect(hx + 2, hy, 8, 1, ui_blend565(body, l_col, 6u));
    } else if (stage == 2u) {
        /* STAGE 2 (DAY 3): Beat-up & kneeling on one knee, clutching sword hilt, dimmer shuddering lantern */
        lx = hx + 11;
        ly = hy - 2;
        int32_t shudder = ((now_ms >> 6) & 1u) ? -1 : 0;
        halo_rad   = 13 + (lfo_r >> 1) + shudder + sflash;
        halo_alpha = 6u;
        if (halo_rad < 8) halo_rad = 8;
        l_col = ui_blend565(th->lantern, COL_PEACH, 6u);
        ui_halo(lx, ly, halo_rad, l_col, halo_alpha);
        ui_halo(lx, ly, halo_rad >> 1, COL_AMBER, 4u);

        /* Planted greatsword supporting the wounded kneeling knight */
        ui_rect(hx + 5, hy - 11, 2, 12, steel);
        ui_rect(hx + 3, hy - 11, 6, 1, steel);
        ui_rect(hx + 5, hy - 14, 2, 3, body);

        /* Kneeling, head bowed low, tattered cloak & subtle crimson wound glint */
        ui_circle_fill(hx + 1, hy - 10, 3, body);         /* bowed hooded head */
        ui_rect(hx - 3, hy - 7, 7, 8, body);              /* kneeling torso */
        ui_rect(hx - 1, hy - 6, 2, 2, wound);             /* battle-worn crimson scar glint */
        ui_rect(hx - 7 + (wind >> 1), hy - 4, 5, 5, body);/* tattered cloak dragging on stone */
        ui_pset(hx - 8, hy, body);
        ui_rect(hx + 3, hy - 8, 4, 2, body);              /* hands clinging to sword guard */
        ui_rect(lx - 1, ly - 1, 3, 3, l_col);             /* low resting lantern */
        ui_pset(lx, ly, COL_TEXT);
        ui_rect(hx + 3, hy - 6, 1, 5, ui_blend565(body, l_col, 6u));
    } else {
        /* STAGE 3 (THE FINAL HOUR): Collapsed resting back against cliff rock beside upright sword!
         * Lantern sits guttering on the rock with rising ember wisps — flares golden at Final Culmination! */
        lx = hx + 11;
        ly = hy - 2;
        uint32_t gut = ui_pulse16(now_ms, 3u);
        halo_rad   = 9 + (int32_t)(gut >> 3) + (int32_t)culm16 + sflash;
        halo_alpha = 4u + (culm16 >> 1);
        l_col = (culm16 > 4u) ? ui_blend565(COL_AMBER, COL_TEXT, culm16)
                              : ui_blend565(COL_PEACH, COL_ROSE, 5u);
        ui_halo(lx, ly, halo_rad, l_col, halo_alpha);
        if (culm16 > 4u) ui_halo(lx, ly, halo_rad >> 1, COL_TEXT, 8u);

        /* Upright planted greatsword standing vigil beside the fallen knight */
        ui_rect(hx + 5, hy - 13, 2, 14, steel);
        ui_rect(hx + 3, hy - 13, 6, 1, steel);
        ui_rect(hx + 5, hy - 16, 2, 3, body);

        /* Slumped/collapsed hooded knight leaning back against the cliff boulder */
        uint16_t rim_moon = ui_blend565(body, th->moon, 7u);
        uint16_t rim_glow = ui_blend565(body, l_col, 9u);
        ui_circle_fill(hx - 4, hy - 9, 3, body);          /* head slumped down against rock */
        ui_rect(hx - 6, hy - 12, 4, 1, rim_moon);         /* moonlit hood crest rim */
        ui_pset(hx - 1, hy - 9, rim_glow);                /* faint lantern edge on bowed hood */
        ui_rect(hx - 7, hy - 6, 8, 7, body);              /* collapsed cloaked torso */
        ui_rect(hx - 2, hy - 3, 6, 4, body);              /* outstretched resting legs */
        ui_rect(hx - 5, hy - 5, 2, 2, wound);             /* faint crimson scar */
        ui_rect(hx,     hy - 5, 1, 4, rim_glow);          /* warm lantern rim along cloak fold */
        ui_rect(hx + 2, hy - 3, 2, 1, rim_glow);          /* lantern catch-light on knee */
        ui_rect(lx - 1, ly - 1, 3, 3, l_col);             /* lantern resting on cliff rock */
        ui_pset(lx, ly, (culm16 > 2u || gut > 8u) ? COL_TEXT : COL_AMBER);

        /* Faint rising smoke/ember wisp curling upward from the guttering lantern */
        int32_t wy = (int32_t)((now_ms / 55u) % 14u);
        int32_t wx = lx + ((wy & 4) ? 1 : -1);
        ui_pblend(wx, ly - 3 - wy, (culm16 > 4u) ? COL_AMBER : th->mist, 7u);
        ui_pblend(lx, ly - 2 - ((wy + 6) % 14), COL_PEACH, 5u);
    }

    if (out_lx) *out_lx = lx;
}

/* ---- Mode 1 (HOME): Living Procedural Landscape Canvas! ---- */
static void ui_draw_world(const synth_t *sy, const gen_engine_t *g, const ui_state_t *us,
                          int32_t ox, uint32_t now_ms)
{
    const ui_theme_t *th = &UI_THEMES[us->theme % THEME_COUNT];
    uint32_t i, y, x;
    int32_t horizon_y = 132;

    /* 7-Phase Escalating Cycle:
     * 0: DAWN 1 -> 1: DUSK 1 -> 2: DAWN 2 -> 3: DUSK 2 -> 4: DAWN 3 -> 5: DUSK 3 -> 6: THE FINAL HOUR
     * Moon track changes ONLY with these 7 phases — NEVER when switching presets! */
    uint32_t elapsed = us->moon_time_ms % CYCLE_TOTAL_MS;
    uint32_t phase   = elapsed / CYCLE_PHASE_MS;
    if (phase >= CYCLE_PHASE_COUNT) phase = CYCLE_PHASE_COUNT - 1u;
    uint8_t  is_dawn = (phase < 6u && (phase & 1u) == 0u) ? 1u : 0u;
    uint32_t moon_prog = (phase * 1000u) / (CYCLE_PHASE_COUNT - 1u);
    uint32_t dread16   = (phase * 12u) / 6u; /* 0..12 escalating dread */
    uint8_t  culm      = (phase == 6u) ? us->culmination : 0u;

    /* Distinct Dawn vs Dusk vs Eclipse-Black Final Hour Atmospheric Sky Gradient */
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
    uint32_t day_idx = phase >> 1; /* 0, 1, 2, or 3 (Final Hour) */
    uint16_t sky_hi, sky_lo;
    if (phase == 6u) {
        /* THE FINAL HOUR: eclipse-black zenith melting into smoldering crimson-ember horizon! */
        sky_hi = RGB565(6, 2, 8);
        sky_lo = ui_blend565(RGB565(88, 18, 28), COL_AMBER, (uint32_t)culm >> 4);
    } else if (is_dawn) {
        sky_hi = ui_blend565(th->sky_top, DAWN_TOP[day_idx], 10u);
        sky_lo = ui_blend565(th->sky_bot, DAWN_BOT[day_idx], 11u);
    } else {
        sky_hi = ui_blend565(th->sky_top, COL_BG, (day_idx == 2u) ? 6u : 2u);
        sky_lo = ui_blend565(th->sky_bot, COL_ROSE, (day_idx == 0u) ? 1u : ((day_idx == 1u) ? 4u : 7u));
    }
    for (y = 27u; y < (uint32_t)horizon_y; y++) {
        uint32_t t = ((y - 27u) * 16u) / 105u;
        ui_rect(0, (int32_t)y, 240, 1, ui_blend565(sky_hi, sky_lo, t));
    }

    /* 2. Seeded Twinkling Constellation Stars */
    uint32_t star_cnt = is_dawn ? (day_idx == 0u ? 6u : 10u) : 14u;
    for (i = 0; i < star_cnt; i++) {
        uint32_t hs = gen_hash(g->seed, 500u + i);
        int32_t sx = (int32_t)(hs % 232u) + 4 + ox;
        int32_t sy_p = 30 + (int32_t)((hs >> 8) % 58u);
        ui_star(sx, sy_p, now_ms + i * 211u, (i & 3u) == 0u ? th->lantern : th->moon);
    }

    /* 3. 7-Phase Unique Looming Moon — FIXED X=134 across presets, descends gently in Final Culmination! */
    static const int16_t PHASE_MY[CYCLE_PHASE_COUNT] = { 39, 44, 49, 55, 61, 66, 71 };
    static const int16_t PHASE_MR[CYCLE_PHASE_COUNT] = { 10, 13, 17, 21, 25, 29, 33 };
    int32_t mx = 134 + ox;
    int32_t my = PHASE_MY[phase] + ((int32_t)culm / 18);
    int32_t mr = PHASE_MR[phase];
    /* Apocalyptic tremor on Dusk 3 & The Final Hour (intensifies in Final Culmination!) */
    if (phase >= 5u && ((now_ms >> (phase == 6u ? 4u : 5u)) & 1u)) {
        int32_t amp = (culm > 40u) ? 2 : 1;
        mx += ((now_ms >> 5) & 1u) ? amp : -amp;
    }
    ui_draw_ominous_moon(mx, my, mr, moon_prog, phase, culm, th, now_ms,
                         (int32_t)sy->peak_l + (int32_t)sy->peak_r);

    /* Crisp 7-Phase badge in top-right sky (+ FROZN indicator if time paused!) */
    static const char *const PHASE_BADGE[CYCLE_PHASE_COUNT] = {
        "DAWN 1", "DUSK 1", "DAWN 2", "DUSK 2", "DAWN 3", "DUSK 3", "FINAL!"
    };
    uint32_t dpulse = ui_pulse16(now_ms, 4u);
    uint16_t dcol = (phase == 0u) ? COL_PEACH :
                    (phase == 1u) ? COL_CYAN :
                    (phase == 2u) ? COL_AMBER :
                    (phase == 3u) ? COL_VIOLET :
                    (phase == 4u) ? COL_PEACH :
                    (phase == 5u) ? COL_ROSE :
                                    ui_blend565(COL_ROSE, COL_TEXT, dpulse >> 1);
    ui_text(198 + ox, 31, PHASE_BADGE[phase], dcol, 1);
    if (us->time_speed == 0u) {
        ui_text(204 + ox, 40, "HOLD", COL_CYAN, 1);
    }

    /* 4. Far Parallax Mountain Silhouette */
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

    /* 5a. Ancient Distant Ruins / Dead Pines on far-left horizon (balances the Clock Tower!) */
    int32_t rx = 20 + (int32_t)(g->ruin_x % 18u) + ox;
    int32_t rb = horizon_y - 16;
    if (g->ruin_style == 0u) {
        ui_rect(rx - 7, rb - 20, 14, 24, th->mtn_far);
        ui_rect(rx - 3, rb - 34,  6, 16, th->mtn_far);
        ui_rect(rx - 1, rb - 40,  2,  8, th->mtn_far);
        ui_pset(rx, rb - 25, ui_blend565(th->mtn_far, th->lantern, ui_pulse16(now_ms, 5u)));
    } else if (g->ruin_style == 1u) {
        ui_rect(rx - 14, rb - 22, 4, 26, th->mtn_far);
        ui_rect(rx - 2,  rb - 22, 4, 26, th->mtn_far);
        ui_rect(rx + 10, rb - 18, 4, 22, th->mtn_far);
        ui_rect(rx - 14, rb - 24, 18, 3, th->mtn_far);
    } else if (g->ruin_style == 2u) {
        ui_rect(rx - 11, rb - 26, 5, 30, th->mtn_far);
        ui_rect(rx,      rb - 34, 6, 38, th->mtn_far);
        ui_rect(rx + 10, rb - 19, 4, 23, th->mtn_far);
    } else {
        for (i = 0; i < 3u; i++) {
            int32_t tx_p = rx - 10 + (int32_t)i * 11;
            int32_t th_p = 18 + (int32_t)(i == 1u ? 9 : 0);
            ui_rect(tx_p, rb - th_p, 2, th_p + 4, th->mtn_far);
            ui_rect(tx_p - 4, rb - th_p + 5, 10, 1, th->mtn_far);
            ui_rect(tx_p - 5, rb - th_p + 11, 12, 1, th->mtn_far);
        }
    }

    /* 5b. DISTANT CLOCK TOWER rising on far-right horizon (x = 198, live ticking dial!) */
    ui_draw_clock_tower(198 + ox, horizon_y, us->moon_time_ms, phase, culm, th, now_ms);

    /* 6. Drifting Volumetric Valley Mist Ribbons */
    uint32_t mist_a = 2u + ((uint32_t)sy->fx.verb_mix >> 5);
    int32_t m1 = (int32_t)((now_ms >> 5) % 280u) - 40;
    int32_t m2 = 240 - (int32_t)((now_ms >> 6) % 280u);
    ui_blend_rect(0, horizon_y - 22, 240, 22, th->mist, mist_a);
    ui_blend_rect(m1 + ox, horizon_y - 16, 110, 7, th->mist, mist_a + 2u);
    ui_blend_rect(m2 + ox, horizon_y - 9,  130, 6, th->mist, mist_a + 1u);

    /* 7. Mid Valley Ridge & Knight's Foreground Cliff */
    for (x = 0; x < 240u; x++) {
        uint32_t seg = (x * 31u) / 240u;
        uint32_t rem = (x * 31u) % 240u;
        int32_t h0 = g->mtn_mid[seg];
        int32_t h1 = g->mtn_mid[seg + 1u];
        int32_t h  = h0 + (((h1 - h0) * (int32_t)rem) / 240);
        int32_t top = horizon_y - h;
        ui_rect((int32_t)x + ox, top, 1, horizon_y - top, th->mtn_mid);
    }

    /* 8. THE HOODED KNIGHT (4-Stage Progressive Exhaustion from Day 1 -> The Final Hour!) */
    int32_t hx = 62 + ox;
    int32_t hy = horizon_y - 28;
    int32_t lx = hx + 11;
    ui_draw_hooded_knight(hx, hy, horizon_y, phase, culm, sy, th, us, now_ms, &lx);

    /* 9. Moonlit Dark Water Reflection + Live Audio Oscilloscope Ripple (y = 132..155) */
    ui_rect(0, horizon_y, 240, 24, th->water);
    ui_rect(0, horizon_y, 240, 1, ui_blend565(th->water, th->mist, 8u));
    uint16_t refl_col = ui_blend565(th->moon, COL_ROSE, dread16 >> 1);
    int32_t refl_base = 16 + (int32_t)(moon_prog / 50u);
    for (i = 0; i < 6u; i++) {
        int32_t wy = horizon_y + 3 + (int32_t)i * 3;
        int32_t wshift = (int32_t)ui_pulse16(now_ms + i * 190u, 5u) - 8;
        int32_t ww = refl_base - (int32_t)i * 2;
        if (ww < 6) ww = 6;
        ui_blend_rect(mx - (ww >> 1) + (wshift >> 2), wy, ww, 1, refl_col, 6u);
        ui_blend_rect(lx - 5 + (wshift >> 3), wy, 10 - (int32_t)i, 1, th->lantern, 5u);
        /* Faint distant clock tower golden reflection in the dark water */
        ui_blend_rect(198 + ox - 3 + (wshift >> 3), wy, 6 - (int32_t)(i >> 1), 1, th->lantern, 3u);
    }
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

    /* 10. 16 Audio-Reactive Floating Embers / Rain / Falling Final-Hour Ash */
    uint8_t is_rain = (sy->lay[LAY_ATMOS].engine == 1u && !sy->lay[LAY_ATMOS].mute) ? 1u : 0u;
    uint32_t bell_boost = (uint32_t)(sy->bell_flash >> 12);
    for (i = 0; i < 16u; i++) {
        uint32_t hp = gen_hash(g->seed, 700u + i);
        uint32_t spd = 16u + (hp & 15u);
        int32_t px, py;
        if (phase == 6u) {
            /* Drifting burning ash & crimson embers descending in The Final Hour */
            uint32_t t = (now_ms / (spd - 4u) + (hp & 255u)) % 124u;
            py = 28 + (int32_t)t;
            int32_t drift_x = (int32_t)ui_pulse16(now_ms + i * 190u, 6u) - 8;
            px = (int32_t)((hp >> 8) % 232u) + 4 + drift_x + ox;
            uint16_t ash_c = (i & 1u) ? COL_PEACH : COL_ROSE;
            ui_pblend(px, py, ash_c, 11u);
            if ((i & 3u) == 0u) ui_pblend(px, py - 1, COL_AMBER, 6u);
        } else if (is_rain) {
            uint32_t t = (now_ms / 10u + (hp & 255u)) % 126u;
            py = 28 + (int32_t)t;
            px = (int32_t)((hp >> 8) % 240u) - (int32_t)(t >> 2) + ox;
            if (px < 0) px += 240;
            ui_pblend(px, py, th->accent2, 9u);
            ui_pblend(px + 1, py - 2, th->accent2, 5u);
        } else {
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

    /* 10b. SEAMLESS FINAL MOMENT CULMINATION -> DAWN OF THE FIRST DAY WHITE-GOLD DISSOLVE! */
    if (culm > 0u) {
        /* Expanding golden-white radiance blooms outward from Moon & Clock Tower */
        uint16_t rad_col = ui_blend565(COL_AMBER, COL_TEXT, (uint32_t)culm >> 3);
        int32_t bloom_r = mr + 14 + (((int32_t)culm * 150) >> 7);
        ui_halo(mx, my, bloom_r, rad_col, 4u + ((uint32_t)culm >> 4));
        if (culm > 56u) {
            uint32_t wash_a = ((uint32_t)(culm - 56u) * 16u) / 71u;
            if (wash_a > 16u) wash_a = 16u;
            ui_blend_rect(0, 27, 240, 129, ui_blend565(COL_AMBER, COL_TEXT, 12u), wash_a);
        }
    } else if (us->rebirth_flash_ms > 0u) {
        /* Seamless sunrise fade-in right after wrapping from The Final Hour -> Dawn 1! */
        int32_t rb_a = ui_ease_out(now_ms, us->rebirth_flash_ms, 2200u, 16);
        if (rb_a > 0) {
            ui_blend_rect(0, 27, 240, 129, ui_blend565(COL_AMBER, COL_TEXT, 12u), (uint32_t)rb_a);
        }
    }

    /* 11. World Info & 4-Layer Breathing Activity Strip (y = 156..192) */
    int32_t sflash = ui_ease_out(now_ms, us->seed_flash_ms, 240u, 14);
    ui_rect(0, 156, 240, 37, COL_BG);
    ui_rect(0, 156, 240, 1, COL_BORDER);
    ui_text(6 + ox, 160, DARK_REALMS[g->realm % REALM_COUNT].name, COL_TEXT, 1);
    ui_seed6(82 + ox, 160, g->seed, sflash > 0 ? COL_TEXT : th->lantern, 1);
    uint32_t mood_idx = (phase < 2u) ? 0u : ((phase < 4u) ? 1u : ((phase < 6u) ? 2u : 3u));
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
