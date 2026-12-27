/* SPDX-License-Identifier: MPL-2.0
 * Dusk & Dawn v0.6.1 — "The Hero Is Lost" Atmospheric 240x240 IPS Renderer (RGB565)
 *
 * Pure 32-bit integer graphics @ 30 FPS (zero float, zero heap, zero 64-bit mul):
 *   - 10-Phase Dawn/Noon/Dusk/Final Hour Journey across 4 Biomes (Fields -> Swamp -> Volcano -> Graveyard)
 *   - Smooth multi-layer parallax rolling background during Noon walking phases
 *   - Always-visible Sad Blood-Weeping Moon (no arms) & Always-visible Clock Tower
 *   - Polished animated Hero in Tunic progression: campfires, Noon lantern walk, graveyard prayer & giving up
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
    uint8_t  gen_page;         /* 0 = GENERATION, 1 = FREEZE & TEXTURE */
    uint8_t  sound_page;       /* 0 = TONE, 1 = ENV/LFO */
    uint8_t  fx_page;          /* 0 = CATHEDRAL, 1 = TAPE/WARMTH, 2 = MASTER/SPACE */
    uint8_t  custom_page;      /* 0 = INSTRUMENT FREQ, 1 = MIX/VIBE, 2 = SETTINGS */
    uint8_t  theme;            /* 0..3 THEME_* */
    uint8_t  led_mode;         /* 0..3 LED_* */
    uint8_t  auto_play;        /* 1 = auto-play on boot */
    uint8_t  intro_disabled;   /* 1 = permanently skip dark-forest boot intro (persisted) */
    uint8_t  intro_played;     /* 1 = boot intro already ran this power cycle */
    uint8_t  intro_note_stage; /* 0..6 preset intro notes fired */
    uint32_t intro_start_ms;
    uint8_t  save_sel;         /* 0..SAVE_ARCHIVE_COUNT-1 selected archive slot in MODE_SAVE */
    uint8_t  batt_pct;         /* 0..100 estimated battery percentage */
    uint8_t  batt_valid;       /* 1 once hardware battery ADC has reported */
    uint32_t glo_hold_ms;      /* timestamp when GLO was pressed (hold -> Day 1 random reset) */
    uint8_t  glo_hold_fired;   /* 1 if hold action already fired on current press */
    uint8_t  pfx_latch_mode;   /* 0 = momentary perf FX, 1 = toggle latch */
    uint8_t  flash_ok;
    uint32_t flash_jedec;
    uint8_t  usb_connected;
    uint32_t splash_start_ms;
    uint32_t moon_time_ms;     /* virtual cycle clock (0..CYCLE_TOTAL_MS-1), scaled by time_speed */
    uint32_t last_tick_ms;     /* last wall-clock timestamp for smooth delta accumulation */
    uint8_t  time_speed;       /* 0=FROZEN, 1=SLOW, 2=NORMAL, 3=SWIFT, 4=HASTE */
    uint8_t  prev_cycle_phase; /* tracks last announced phase (0..9) */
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

/* ---- Mode 0: Atmospheric Dark-Forest Boot Loading Screen ---- */
static void ui_draw_splash(const ui_state_t *us, uint32_t now_ms)
{
    uint32_t elapsed = now_ms - us->splash_start_ms;
    uint32_t prog = elapsed > 1400u ? 1400u : elapsed;
    uint32_t y, i;

    /* Moody obsidian-indigo mist sky (no moon, no clock tower — quiet prelude) */
    for (y = 0; y < 174u; y++) {
        uint32_t t = (y * 16u) / 174u;
        ui_rect(0, (int32_t)y, 240, 1, ui_blend565(RGB565(8, 8, 16), RGB565(22, 18, 30), t));
    }
    ui_rect(0, 174, 240, 66, RGB565(10, 10, 16));

    /* Distant dark forest pine silhouettes along the horizon */
    static const uint8_t TR[9] = { 12, 36, 58, 84, 152, 178, 198, 218, 232 };
    for (i = 0; i < 9u; i++) {
        int32_t tx = (int32_t)TR[i];
        int32_t th_h = 34 + (int32_t)((i * 13u) % 24u);
        ui_rect(tx - 1, 174 - th_h, 3, th_h, RGB565(14, 14, 22));
        ui_rect(tx - 6, 174 - th_h + 10, 13, 6, RGB565(14, 14, 22));
        ui_rect(tx - 4, 174 - th_h + 4, 9, 6, RGB565(14, 14, 22));
    }

    /* Warm flickering ember glow & rising golden sparks in the clearing */
    int32_t halo_r = 10 + (int32_t)((prog * 28u) / 1400u);
    ui_halo(120, 144, halo_r, COL_AMBER, 8u);
    ui_halo(120, 144, halo_r >> 1, COL_PEACH, 7u);
    ui_box(117, 138, 7, 11, COL_AMBER, COL_TEXT);
    for (i = 0; i < 8u; i++) {
        int32_t ex = 102 + (int32_t)((i * 19u + (elapsed >> 5)) % 36u);
        int32_t ey = 148 - (int32_t)((elapsed / (26u + i * 5u) + i * 11u) % 44u);
        ui_pblend(ex, ey, (i & 1u) ? COL_AMBER : COL_PEACH, 10u);
    }

    /* Low rolling mist band */
    int32_t mx = (int32_t)((elapsed >> 4) % 240u);
    ui_blend_rect(0, 162, 240, 14, RGB565(34, 30, 48), 5u);
    ui_blend_rect(mx - 80, 166, 110, 6, RGB565(46, 42, 64), 5u);

    /* Crisp centered title + subtle subtitle */
    int32_t dy = ui_ease_out(elapsed, 1u, 380u, -10);
    ui_text(30, 34 + dy, "DUSK & DAWN", COL_TEXT, 3);
    ui_rect(54, 62 + dy, 132, 1, ui_blend565(COL_BORDER, COL_AMBER, 8u));
    ui_text(60, 70 + dy, "A GENERATIVE ELEGY", COL_AMBER, 1);
    ui_text(82, 86, "BY XUNEZA  v" DUSKDAWN_VER, COL_DIM, 1);

    /* Minimal thin loading progress rail */
    int32_t bw = (int32_t)((prog * 164u) / 1400u);
    ui_box(38, 196, 164, 6, RGB565(8, 8, 14), COL_BORDER);
    if (bw > 0) {
        ui_rect(39, 197, bw, 4, COL_AMBER);
        if (bw > 3) ui_rect(39 + bw - 3, 197, 3, 4, COL_TEXT);
    }
    const char *fl = (us->flash_jedec == FL_JEDEC_UC25HQ80) ? "UC25HQ80 READY" :
                     (us->flash_jedec == FL_JEDEC_PUYA_P25Q80) ? "P25Q80 READY" : "RAM MODE";
    ui_text(74, 214, fl, us->flash_ok ? COL_DIM : COL_AMBER, 1);
}

static inline int32_t ui_wrap_span(int32_t base, uint32_t off, int32_t span, int32_t pad);

/* ---- Mode 1: First-Boot Dark Forest Intro Animation (No Moon, No Clock Tower) ----
 * Hero limps through a dark misty forest using his sword as a cane, stumbles, falls dead
 * to the forest floor, fades to black, then a warm Dawn 1 campfire blooms into view! */
static void ui_draw_intro(const ui_state_t *us, uint32_t now_ms)
{
    uint32_t el = now_ms - us->intro_start_ms;
    if (el > INTRO_DURATION_MS) el = INTRO_DURATION_MS;
    uint32_t y, i;
    int32_t ground_y = 166;

    /* Pitch-dark misty woodland sky — NO moon, NO clock tower */
    for (y = 0; y < (uint32_t)ground_y; y++) {
        uint32_t t = (y * 16u) / (uint32_t)ground_y;
        ui_rect(0, (int32_t)y, 240, 1, ui_blend565(RGB565(4, 6, 10), RGB565(14, 18, 22), t));
    }
    ui_rect(0, ground_y, 240, 240 - ground_y, RGB565(12, 16, 14));
    ui_rect(0, ground_y, 240, 2, RGB565(22, 28, 24));

    /* Slow scrolling forest trunks while hero limps (stops when hero stumbles at 3200 ms) */
    uint32_t walk_ms = (el < 3200u) ? el : 3200u;
    int32_t scroll = (int32_t)(walk_ms / 48u);

    /* Far forest trunks */
    for (i = 0; i < 9u; i++) {
        int32_t tx = ui_wrap_span((int32_t)i * 30 + 10, scroll >> 1, 270, -15);
        ui_rect(tx, 34, 5, ground_y - 34, RGB565(9, 12, 15));
        ui_rect(tx - 6, 48 + (int32_t)(i & 1u) * 12, 17, 7, RGB565(9, 12, 15));
    }
    /* Mid twisted dead pines */
    for (i = 0; i < 6u; i++) {
        int32_t tx = ui_wrap_span((int32_t)i * 46 + 18, scroll, 276, -18);
        ui_rect(tx, 18, 7, ground_y - 18, RGB565(6, 9, 11));
        ui_rect(tx - 9, 44 + (int32_t)(i % 3u) * 14, 10, 3, RGB565(6, 9, 11));
        ui_rect(tx + 6, 60 + (int32_t)(i & 1u) * 16, 11, 3, RGB565(6, 9, 11));
    }

    /* Drifting cold forest fog & ash motes */
    ui_blend_rect(0, ground_y - 16, 240, 16, RGB565(30, 38, 42), 5u);
    for (i = 0; i < 10u; i++) {
        int32_t mx = ui_wrap_span((int32_t)i * 27 + 5, (int32_t)(el / 24u), 240, 0);
        int32_t my = 60 + (int32_t)((i * 29u + (el >> 5)) % 98u);
        ui_pblend(mx, my, RGB565(74, 88, 94), 6u);
    }

    /* Hero in tattered dark cerulean tunic limping with sword as cane -> stumbling -> collapsing dead */
    uint16_t tunic = RGB565(26, 48, 74);
    uint16_t tunic_sh = RGB565(16, 30, 50);
    uint16_t skin  = RGB565(188, 154, 134);
    uint16_t hair  = RGB565(66, 42, 26);
    uint16_t belt  = RGB565(90, 54, 30);
    uint16_t boot  = RGB565(28, 22, 20);
    uint16_t blade = RGB565(176, 188, 202);
    uint16_t hilt  = RGB565(130, 96, 44);

    int32_t hx = 34 + (int32_t)((walk_ms * 86u) / 3200u); /* 34 -> 120 */
    if (el < 3200u) {
        /* 6-frame heavy exhausted limp with sword planted ahead as cane */
        uint32_t f = (el / 210u) % 6u;
        static const int8_t BOB[6]  = { 0, 1, 2, 1, 0, 1 };
        static const int8_t LL[6]   = { -2, -1, 0, 1, 2, 0 };
        static const int8_t RL[6]   = { 2, 1, 0, -1, -2, 0 };
        int32_t by = ground_y + BOB[f];
        /* Legs & boots */
        ui_rect(hx - 2 + LL[f], by - 10, 3, 10, boot);
        ui_rect(hx + 2 + RL[f], by - 10, 3, 10, boot);
        /* Hunched torso + pack */
        ui_rect(hx - 5, by - 20, 4, 8, RGB565(68, 46, 28));
        ui_rect(hx - 1, by - 22, 8, 13, tunic);
        ui_rect(hx - 1, by - 22, 2, 13, tunic_sh);
        ui_rect(hx - 1, by - 14, 8, 2, belt);
        /* Bowed head */
        ui_circle_fill(hx + 5, by - 26, 3, skin);
        ui_rect(hx + 2, by - 29, 6, 3, hair);
        /* Arm leaning heavily on sword cane planted in dirt */
        ui_rect(hx + 6, by - 19, 6, 2, tunic);
        ui_rect(hx + 12, by - 21, 2, 21, blade);
        ui_rect(hx + 10, by - 19, 6, 2, hilt);
    } else if (el < 3950u) {
        /* Stumble & drop to one knee */
        int32_t drop = (int32_t)(((el - 3200u) * 7u) / 750u);
        int32_t by = ground_y + drop;
        ui_rect(hx - 3, by - 8, 6, 4, boot);
        ui_rect(hx + 3, by - 9, 3, 9 - (drop >> 1), boot);
        ui_rect(hx - 2, by - 20, 9, 12, tunic);
        ui_rect(hx - 2, by - 13, 9, 2, belt);
        ui_circle_fill(hx + 6, by - 23, 3, skin);
        ui_rect(hx + 3, by - 26, 6, 3, hair);
        /* Sword slipping sideways */
        ui_rect(hx + 12, ground_y - 18 + drop, 2, 18 - drop, blade);
        ui_rect(hx + 10, ground_y - 16 + drop, 6, 2, hilt);
    } else {
        /* Fallen lifeless on the dark forest floor, sword dropped beside him */
        ui_rect(hx - 14, ground_y - 4, 9, 4, boot);
        ui_rect(hx - 5,  ground_y - 7, 14, 7, tunic);
        ui_rect(hx - 5,  ground_y - 3, 14, 3, tunic_sh);
        ui_rect(hx + 1,  ground_y - 7, 2, 7, belt);
        ui_rect(hx + 9,  ground_y - 5, 2, 3, skin);
        ui_circle_fill(hx + 13, ground_y - 4, 3, skin);
        ui_rect(hx + 11, ground_y - 7, 5, 3, hair);
        /* Fallen sword lying flat in the dirt */
        ui_rect(hx + 20, ground_y - 2, 16, 2, blade);
        ui_rect(hx + 22, ground_y - 4, 2, 6, hilt);
    }

    /* Foreground dark silhouetted grass tufts */
    for (i = 0; i < 16u; i++) {
        int32_t gx = ui_wrap_span((int32_t)i * 17, scroll + (scroll >> 1), 256, -8);
        ui_rect(gx, ground_y - 3, 2, 4, RGB565(6, 9, 8));
    }

    /* Cinematic fade to pitch black (4650..5200 ms), then warm Dawn 1 campfire ember bloom (5200..5600 ms) */
    if (el >= 4650u && el < 5250u) {
        uint32_t fa = ((el - 4650u) * 16u) / 600u;
        if (fa > 16u) fa = 16u;
        ui_blend_rect(0, 0, 240, 240, RGB565(0, 0, 0), fa);
    } else if (el >= 5250u) {
        ui_clear(RGB565(0, 0, 0));
        uint32_t wb = ((el - 5250u) * 16u) / 350u;
        if (wb > 16u) wb = 16u;
        ui_halo(96, 142, 8 + (int32_t)(wb * 3u), COL_AMBER, wb > 10u ? 10u : wb);
        ui_blend_rect(0, 0, 240, 240, COL_AMBER, wb >> 2);
    }
}

/* ---- Reworked Atmospheric Top Header (y = 0..24) with Clear Battery Gauge ---- */
static void ui_draw_header(const synth_t *sy, const gen_engine_t *g, const ui_state_t *us, uint32_t now_ms)
{
    static const char *const MLBL[MODE_COUNT] = { "BOOT", "INTR", "WRLD", "GEN ", "SND ", "FX  ", "GLO ", "SAVE" };
    static const char *const SPDLBL[TIME_SPEED_COUNT] = { "0x", ".5", "1x", "3x", "12" };
    const ui_theme_t *th = &UI_THEMES[us->theme % THEME_COUNT];
    uint32_t pulse = ui_pulse16(now_ms, 5u);

    /* Sleek dark slate top bar */
    ui_rect(0, 0, 240, 24, RGB565(12, 12, 20));
    ui_rect(0, 24, 240, 1, COL_BORDER);

    /* Animated transition sweep or quiet lantern runner along divider */
    int32_t tr = ui_ease_out(now_ms, us->mode_anim_ms, 170u, 240);
    if (tr > 0) {
        int32_t sx = (us->mode_anim_dir >= 0) ? (240 - tr) : tr - 42;
        ui_rect(sx, 23, 44, 2, th->lantern);
    } else if (g->playing) {
        int32_t rx = (int32_t)((now_ms >> 4) % 240u);
        ui_rect(rx, 24, 22, 1, ui_blend565(COL_BORDER, th->lantern, 9u));
    }

    /* Mode pill */
    ui_rect(4, 3, 32, 18, th->accent);
    ui_text(7, 8, MLBL[us->mode % MODE_COUNT], COL_BG, 1);

    /* Active Layer pill */
    uint8_t lay = g->active_layer % LAY_COUNT;
    ui_box(39, 3, 32, 18, COL_PANEL2, LAYER_COLS[lay]);
    ui_text(42, 8, LAYER_NAMES[lay], LAYER_COLS[lay], 1);

    /* Key + Scale badge */
    uint8_t sc_fl = ((int32_t)(us->scale_flash_until - now_ms) > 0) ? 1u : 0u;
    uint16_t sc_col = sc_fl ? ui_blend565(th->lantern, COL_TEXT, pulse >> 1) : th->accent2;
    ui_text(75, 8, NOTE_NAMES[g->root % 12u], sc_col, 1);
    ui_text(89, 8, AMBIENT_SCALES[g->scale % SCALE_COUNT].short_name, sc_col, 1);

    /* Status badge (FRZ / LOCK / LIVE / PAUS) */
    if (sy->fx.freeze || (sy->fx.perf_flags & PFX_FREEZE)) {
        ui_rect(126, 4, 32, 16, ui_blend565(COL_CYAN, COL_TEXT, pulse >> 2));
        ui_text(129, 8, "FRZ!", COL_BG, 1);
    } else if (g->motif_lock) {
        ui_rect(126, 4, 32, 16, COL_AMBER);
        ui_text(129, 8, "LOCK", COL_BG, 1);
    } else if (g->playing) {
        ui_box(126, 4, 32, 16, COL_BG, ui_blend565(th->lantern, COL_GREEN, pulse >> 1));
        ui_text(129, 8, "LIVE", COL_GREEN, 1);
    } else {
        ui_box(126, 4, 32, 16, COL_BG, COL_BORDER);
        ui_text(129, 8, "PAUS", COL_DIM, 1);
    }

    /* Compact Time Pacing & BPM indicator */
    ui_text(162, 8, SPDLBL[us->time_speed % TIME_SPEED_COUNT],
            us->time_speed == 0u ? COL_CYAN : COL_AMBER, 1);
    ui_num(178, 8, g->bpm, COL_DIM, 1);

    /* Easily Visible Battery Gauge Icon (x = 204..234, y = 6..18) */
    uint8_t bp = us->batt_valid ? us->batt_pct : 100u;
    uint16_t bcol = us->usb_connected ? COL_GREEN :
                    (bp > 50u ? COL_GREEN : (bp > 20u ? COL_AMBER :
                    ui_blend565(COL_ROSE, COL_TEXT, pulse >> 2)));
    ui_box(205, 6, 26, 12, COL_BG, COL_TEXT);
    ui_rect(231, 9, 3, 6, COL_TEXT); /* positive battery terminal */
    int32_t fill_w = ((int32_t)bp * 22 + 50) / 100;
    if (fill_w < 2 && bp > 0u) fill_w = 2;
    if (fill_w > 22) fill_w = 22;
    if (fill_w > 0) ui_rect(207, 8, fill_w, 8, bcol);
    /* Tiny lightning bolt / USB indicator inside gauge when USB-powered */
    if (us->usb_connected) {
        ui_rect(217, 8, 2, 3, COL_TEXT);
        ui_rect(215, 11, 5, 2, COL_TEXT);
        ui_rect(217, 13, 2, 3, COL_TEXT);
    }
}

/* ---- Reworked Cohesive Bottom 4-Knob Bar (y = 193..239) ---- */
static void ui_draw_knob_bar(const char *const lbl[4], const int32_t val[4],
                             const int32_t maxv[4], const uint16_t cols[4],
                             const ui_state_t *us, uint32_t now_ms)
{
    const ui_theme_t *th = &UI_THEMES[us->theme % THEME_COUNT];
    uint32_t i;
    ui_rect(0, 193, 240, 1, ui_blend565(COL_BORDER, th->lantern, 4u));
    ui_rect(0, 194, 240, 46, RGB565(11, 11, 18));
    for (i = 0; i < 4u; i++) {
        int32_t x = 4 + (int32_t)i * 59;
        int32_t glow = ui_ease_out(now_ms, us->knob_anim_ms[i], 260u, 16);
        uint16_t acc = (glow > 0) ? ui_blend565(cols[i], COL_TEXT, (uint32_t)glow >> 1) : cols[i];
        uint16_t brd = (glow > 0) ? ui_blend565(COL_BORDER, th->lantern, (uint32_t)glow) : RGB565(32, 30, 46);
        ui_box(x, 197, 55, 39, (glow > 6) ? COL_PANEL2 : RGB565(16, 16, 26), brd);
        ui_text(x + 4, 201, lbl[i], (glow > 4) ? COL_TEXT : COL_DIM, 1);
        int32_t v = val[i] < 0 ? 0 : (val[i] > maxv[i] ? maxv[i] : val[i]);
        int32_t bw = maxv[i] > 0 ? (v * 47) / maxv[i] : 0;
        ui_rect(x + 4, 213, 47, 6, RGB565(24, 24, 36));
        if (bw > 0) {
            ui_rect(x + 4, 213, bw, 6, acc);
            if (bw >= 2) ui_rect(x + 4 + bw - 2, 213, 2, 6, COL_TEXT);
        }
        ui_num(x + 4, 224, val[i], (glow > 4) ? th->lantern : COL_TEXT, 1);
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

/* ---- Seamless Horizontal Parallax Wrap Helper (keeps wide sprites gliding cleanly off/on screen!) ---- */
static inline int32_t ui_wrap_span(int32_t base, uint32_t off, int32_t span, int32_t pad)
{
    int32_t m = (int32_t)((off) % (uint32_t)span);
    int32_t v = (base - m) % span;
    if (v < 0) v += span;
    return v - pad;
}

/* ---- Warm Crackling Campfire (Polished Dual Flame Tongues, Glowing Coals & Drifting Embers!) ---- */
static void ui_draw_campfire(int32_t cx, int32_t cy, uint8_t dying, uint8_t is_noon, uint32_t now_ms)
{
    uint32_t f1 = ui_pulse16(now_ms, 3u);
    uint32_t f2 = ui_pulse16(now_ms + 85u, 2u);
    uint32_t f3 = ui_pulse16(now_ms + 170u, 3u);
    int32_t  fh = dying ? (4 + (int32_t)(f1 >> 3)) : (9 + (int32_t)(f1 >> 2));
    int32_t  sw = (int32_t)(f2 >> 3) - 1;

    /* Warm radial campfire glow lighting the earth & hero */
    int32_t halo_r = dying ? (13 + (int32_t)(f1 >> 3)) : (25 + (int32_t)(f1 >> 2));
    ui_halo(cx, cy - 4, halo_r, dying ? RGB565(214, 72, 34) : COL_AMBER, is_noon ? 5u : (dying ? 6u : 10u));
    if (!dying) ui_halo(cx, cy - 3, halo_r >> 1, COL_PEACH, 7u);

    /* Stone fire ring, crossed firewood logs & pulsing hot coal bed */
    uint16_t stone_c = RGB565(78, 72, 82);
    uint16_t stone_h = RGB565(126, 110, 108);
    uint16_t log_c   = RGB565(78, 42, 24);
    uint16_t ember_c = ui_blend565(RGB565(204, 48, 22), COL_AMBER, f3 >> 1);
    ui_rect(cx - 7, cy - 1, 3, 2, stone_c);
    ui_pset(cx - 6, cy - 1, stone_h);
    ui_rect(cx + 5, cy - 1, 3, 2, stone_c);
    ui_pset(cx + 5, cy - 1, stone_h);
    ui_rect(cx - 2, cy,     5, 2, stone_c);
    ui_rect(cx - 5, cy - 2, 11, 2, log_c);
    ui_pset(cx - 4, cy - 3, log_c);
    ui_pset(cx + 4, cy - 3, log_c);
    ui_rect(cx - 3, cy - 2, 7, 1, ember_c);

    /* Primary dancing flame tongue */
    int32_t k;
    for (k = 0; k < fh; k++) {
        int32_t hw = ((fh - k) * (dying ? 2 : 4)) / (fh + 1);
        if (hw < 1) hw = 1;
        int32_t fx = cx + ((k * sw) / (fh + 1));
        uint16_t c = (k < fh / 3) ? COL_TEXT : ((k < (fh * 2) / 3) ? COL_AMBER : RGB565(234, 72, 28));
        ui_rect(fx - hw, cy - 3 - k, hw * 2 + 1, 1, c);
    }
    /* Secondary lively side flame lick when campfire is healthy */
    if (!dying) {
        int32_t sh = 5 + (int32_t)(f3 >> 3);
        int32_t sx0 = cx + ((f3 > 8u) ? -3 : 3);
        for (k = 0; k < sh; k++) {
            int32_t fx = sx0 + ((k * (-sw)) / (sh + 1));
            uint16_t c = (k < 2) ? COL_AMBER : RGB565(228, 66, 26);
            ui_rect(fx, cy - 3 - k, (k < 3) ? 2 : 1, 1, c);
        }
    }

    /* Rising glowing campfire sparks with organic wind drift */
    uint32_t sp, sp_cnt = dying ? 3u : 6u;
    for (sp = 0; sp < sp_cnt; sp++) {
        uint32_t st = (now_ms / (26u + sp * 7u) + sp * 13u) % 28u;
        int32_t sx = cx + ((int32_t)((st + sp * 5u) & 3u) - 2) + ((st > 14u) ? 1 : 0);
        int32_t sy = cy - 6 - (int32_t)st;
        uint32_t sa = (st < 14u) ? 13u : ((st < 22u) ? 8u : 4u);
        ui_pblend(sx, sy, (sp & 1u) ? COL_AMBER : COL_PEACH, sa);
    }
}

/* ---- 4 Distinct Biomes with Smooth Multi-Layer Parallax Rolling on Noon Travel! ----
 * Biome 0 (Ph 0-1): Fields outside the Clock Tower
 * Biome 1 (Ph 2-4): The Swamp (West)
 * Biome 2 (Ph 5-7): The Mountains / Volcano (North)
 * Biome 3 (Ph 8-9): Creative Gothic Graveyard outside the Clock Tower */
static void ui_draw_biome_landscape(uint8_t biome, uint32_t phase, uint8_t is_noon, uint8_t culm,
                                    uint32_t scroll, const gen_engine_t *g, const ui_theme_t *th,
                                    int32_t ox, uint32_t now_ms)
{
    int32_t ground_y = 144;
    uint32_t far_off = scroll >> 2;            /* slow far horizon hills */
    uint32_t mid_off = (scroll * 2u) / 3u;     /* medium trees/fences/crags */
    uint32_t fg_off  = scroll;                 /* fast foreground road texture */
    uint32_t x, i;

    if (biome == 0u) {
        /* ==================== BIOME 0: FIELDS OUTSIDE THE CLOCK TOWER ==================== */
        uint16_t hill_far = is_noon ? RGB565(84, 134, 96)  : RGB565(42, 54, 58);
        uint16_t hill_mid = is_noon ? RGB565(58, 112, 68)  : RGB565(28, 44, 42);
        uint16_t bush_col = is_noon ? RGB565(42, 86, 52)   : RGB565(22, 38, 34);
        uint16_t grass_hi = is_noon ? RGB565(98, 156, 76)  : RGB565(46, 74, 52);
        uint16_t grass_lo = is_noon ? RGB565(46, 88, 48)   : RGB565(20, 34, 28);
        uint16_t path_col = is_noon ? RGB565(152, 128, 94) : RGB565(64, 52, 46);
        uint16_t path_dk  = is_noon ? RGB565(122, 98, 68)  : RGB565(46, 36, 32);
        uint16_t town_col = is_noon ? RGB565(72, 78, 96)   : RGB565(32, 28, 46);

        /* Layer 1: Smoothly rolling pastoral far hills (seamless 240px cyclic wrap!) */
        for (x = 0; x < 240u; x++) {
            uint32_t wx  = (x + far_off) % 240u;
            uint32_t seg = (wx * 32u) / 240u;
            uint32_t rem = (wx * 32u) % 240u;
            int32_t h0 = (g->mtn_far[seg & 31u] * 2) / 5 + 6;
            int32_t h1 = (g->mtn_far[(seg + 1u) & 31u] * 2) / 5 + 6;
            int32_t h  = h0 + (((h1 - h0) * (int32_t)rem) / 240);
            ui_rect((int32_t)x + ox, ground_y - h, 1, h, hill_far);
        }
        /* Distant town wall & Clock Tower anchored clearly on the right horizon */
        ui_rect(176 + ox, ground_y - 18, 64, 18, town_col);
        ui_rect(180 + ox, ground_y - 24, 10, 8, town_col);
        ui_rect(218 + ox, ground_y - 26, 12, 10, town_col);
        ui_pset(184 + ox, ground_y - 20, COL_AMBER);
        ui_pset(223 + ox, ground_y - 21, COL_AMBER);
        /* Clock Tower rises to the East behind the hero as he sets out Westward */
        ui_draw_clock_tower((is_noon ? 24 : 32) + ox, ground_y - 12, is_noon ? 1u : 2u, g_ui.moon_time_ms, phase, is_noon, culm, th, now_ms);

        /* Layer 2: Rolling closer meadow slope (exact periodic wave scrolls cleanly at mid_off!) */
        for (x = 0; x < 240u; x++) {
            uint32_t wx = (x + mid_off) & 255u;
            int32_t wave = 8 + ((int32_t)dsp_sin(wx * 0x04000000u) >> 13);
            ui_rect((int32_t)x + ox, ground_y - wave, 1, wave, hill_mid);
        }

        /* Scrolling midground meadow bushes, rustic wooden fences & trail signpost! */
        static const int16_t BX[3] = { 62, 152, 232 };
        for (i = 0; i < 3u; i++) {
            int32_t bx = ui_wrap_span(BX[i], mid_off, 280, 20) + ox;
            ui_circle_fill(bx,     ground_y - 5, 5, bush_col);
            ui_circle_fill(bx + 6, ground_y - 4, 4, bush_col);
            ui_circle_fill(bx - 5, ground_y - 4, 3, bush_col);
            ui_pset(bx - 1, ground_y - 8, grass_hi);
            ui_pset(bx + 5, ground_y - 7, grass_hi);
        }
        uint16_t wood_c  = is_noon ? RGB565(104, 72, 46) : RGB565(50, 34, 28);
        uint16_t wood_hi = is_noon ? RGB565(138, 98, 62) : RGB565(74, 52, 40);
        int32_t fx0 = ui_wrap_span(16, mid_off, 280, 20) + ox;
        for (i = 0; i < 3u; i++) {
            int32_t fx = fx0 + (int32_t)i * 12;
            ui_rect(fx, ground_y - 10, 2, 11, wood_c);
            ui_pset(fx, ground_y - 10, wood_hi);
        }
        ui_rect(fx0 - 2, ground_y - 8, 28, 1, wood_c);
        ui_rect(fx0 - 2, ground_y - 4, 28, 1, wood_c);
        if (is_noon) {
            /* Passing wooden trail signpost along the road during Noon travel */
            int32_t sx = ui_wrap_span(190, mid_off, 280, 20) + ox;
            ui_rect(sx, ground_y - 12, 2, 13, wood_c);
            ui_rect(sx - 1, ground_y - 12, 9, 3, wood_hi);
            ui_pset(sx + 8, ground_y - 11, wood_hi);
        }

        /* Layer 3: Foreground grass meadow & scrolling earthen road (y = 142..155) */
        ui_rect(0, ground_y - 2, 240, 14, grass_lo);
        ui_rect(0, ground_y - 2, 240, 2, grass_hi);
        ui_rect(0, ground_y + 2, 240, 6, path_col);
        ui_rect(0, ground_y + 2, 240, 1, ui_blend565(path_col, grass_hi, 6u));
        for (i = 0; i < 16u; i++) {
            int32_t base_x = (int32_t)(gen_hash(g->seed, 800u + i) % 240u);
            int32_t wx = ui_wrap_span(base_x, fg_off, 240, 0) + ox;
            int32_t sway = (int32_t)((now_ms / 300u + i) & 1u);
            ui_pset(wx + sway, ground_y - 2, (i & 1u) ? COL_AMBER : COL_TEXT); /* wildflower */
            ui_rect(wx, ground_y + 4 + (int32_t)(i & 3u), 2, 1, path_dk);      /* scrolling pebble */
            ui_pset(wx + 3, ground_y + 9 + (int32_t)(i & 1u), grass_hi);       /* foreground grass tuft */
        }
    } else if (biome == 1u) {
        /* ==================== BIOME 1: THE SWAMP (WEST) ==================== */
        uint16_t bog_far  = is_noon ? RGB565(62, 92, 86)  : RGB565(22, 36, 40);
        uint16_t tree_col = is_noon ? RGB565(36, 56, 48)  : RGB565(14, 24, 26);
        uint16_t moss_col = is_noon ? RGB565(68, 104, 80) : RGB565(28, 54, 44);
        uint16_t mud_col  = is_noon ? RGB565(62, 68, 54)  : RGB565(24, 28, 26);
        uint16_t road_c   = is_noon ? RGB565(88, 82, 64)  : RGB565(36, 34, 30);
        uint16_t road_dk  = is_noon ? RGB565(56, 52, 42)  : RGB565(20, 22, 20);

        /* Layer 1: Low misty swamp hills wrapping smoothly */
        for (x = 0; x < 240u; x++) {
            uint32_t wx  = (x + far_off) % 240u;
            uint32_t seg = (wx * 32u) / 240u;
            uint32_t rem = (wx * 32u) % 240u;
            int32_t h0 = (g->mtn_far[seg & 31u] / 3) + 5;
            int32_t h1 = (g->mtn_far[(seg + 1u) & 31u] / 3) + 5;
            int32_t h  = h0 + (((h1 - h0) * (int32_t)rem) / 240);
            ui_rect((int32_t)x + ox, ground_y - h, 1, h, bog_far);
        }

        /* Clock Tower gleaming far in the eastern distance above the swamp mist */
        ui_draw_clock_tower(212 + ox, ground_y - 8, 0u, g_ui.moon_time_ms, phase, is_noon, culm, th, now_ms);

        /* Layer 2: Gnarled Swamp Cypress / Willow Silhouettes scrolling cleanly on Noon 2! */
        static const int16_t TX[4] = { 18, 46, 152, 228 };
        static const int16_t TH[4] = { 46, 35, 41, 37 };
        uint32_t t_cnt = is_noon ? 4u : 3u;
        for (i = 0; i < t_cnt; i++) {
            int32_t tx = is_noon ? (ui_wrap_span(TX[i], mid_off, 280, 20) + ox) : (TX[i] + ox);
            if (!is_noon && i == 2u) tx = 168 + ox;
            int32_t th_t = TH[i];
            ui_rect(tx - 1, ground_y - th_t + 2, 3, th_t - 2, tree_col);
            ui_rect(tx - 2, ground_y - 16, 5, 16, tree_col);
            ui_rect(tx - 4, ground_y - 6,  9,  6, tree_col);
            ui_circle_fill(tx,      ground_y - th_t - 1, 7, tree_col);
            ui_circle_fill(tx - 7,  ground_y - th_t + 2, 6, tree_col);
            ui_circle_fill(tx + 7,  ground_y - th_t + 2, 6, tree_col);
            ui_circle_fill(tx - 12, ground_y - th_t + 5, 4, tree_col);
            ui_circle_fill(tx + 12, ground_y - th_t + 5, 4, tree_col);
            ui_rect(tx - 5, ground_y - th_t - 6, 10, 1, moss_col);
            int32_t m;
            for (m = -13; m <= 13; m += 5) {
                int32_t mlen = 7 + ((m * m) & 7);
                int32_t sway = ((int32_t)((now_ms / 280u + (uint32_t)(m + 16)) & 1u));
                ui_rect(tx + m + sway, ground_y - th_t + 6, 1, mlen, moss_col);
            }
        }

        /* Soft drifting low swamp fog */
        int32_t fm = ui_wrap_span(80, (now_ms >> 5) + mid_off, 280, 40);
        ui_blend_rect(0, ground_y - 12, 240, 12, is_noon ? RGB565(180, 198, 190) : th->mist, is_noon ? 4u : 3u);
        ui_blend_rect(fm + ox, ground_y - 8, 96, 5, RGB565(160, 192, 176), 4u);

        /* Layer 3: Marshy ground path, scrolling stones & swaying cattail reeds */
        ui_rect(0, ground_y - 1, 240, 13, mud_col);
        ui_rect(0, ground_y - 1, 240, 2, moss_col);
        ui_rect(0, ground_y + 3, 240, 5, road_c);
        for (i = 0; i < 12u; i++) {
            int32_t rx = is_noon ? (ui_wrap_span((int32_t)i * 22, fg_off, 264, 12) + ox)
                                 : (10 + (int32_t)i * 21 + ox);
            if (!is_noon && rx > 54 && rx < 122) continue; /* keep campfire clear */
            int32_t rsway = (int32_t)((now_ms / 320u + i) & 1u);
            if (!is_noon || (i & 1u) == 0u) {
                ui_rect(rx + rsway, ground_y - 8, 1, 9, moss_col);
                ui_rect(rx + 2, ground_y - 6, 1, 7, tree_col);
                ui_pset(rx + rsway, ground_y - 8, RGB565(98, 60, 38));
            }
            ui_rect(rx, ground_y + 4 + (int32_t)(i & 3u), 3, 1, road_dk);
        }
    } else if (biome == 2u) {
        /* ==================== BIOME 2: MOUNTAINS / VOLCANO (NORTH) ==================== */
        uint16_t mtn_far  = is_noon ? RGB565(76, 72, 88)  : RGB565(32, 24, 40);
        uint16_t vol_dark = is_noon ? RGB565(56, 48, 60)  : RGB565(24, 16, 26);
        uint16_t vol_rim  = is_noon ? RGB565(108, 92, 102): RGB565(58, 38, 48);
        uint16_t rock_gnd = is_noon ? RGB565(74, 64, 68)  : RGB565(28, 22, 28);
        uint16_t road_c   = is_noon ? RGB565(96, 82, 84)  : RGB565(42, 32, 38);
        uint16_t lava_col = ui_blend565(RGB565(232, 64, 24), COL_AMBER, ui_pulse16(now_ms, 4u) >> 1);

        /* Layer 1: Jagged far mountain crags scrolling smoothly on Noon 3 */
        for (x = 0; x < 240u; x++) {
            uint32_t wx  = (x + far_off) % 240u;
            uint32_t seg = (wx * 32u) / 240u;
            uint32_t rem = (wx * 32u) % 240u;
            int32_t h0 = (g->mtn_far[seg & 31u] * 3) / 5 + 6;
            int32_t h1 = (g->mtn_far[(seg + 1u) & 31u] * 3) / 5 + 6;
            int32_t h  = h0 + (((h1 - h0) * (int32_t)rem) / 240);
            if (x > 184u) h = (h * 2) / 5;
            ui_rect((int32_t)x + ox, ground_y - h, 1, h, mtn_far);
        }

        /* Prominent Smoking Volcano Peak anchored on far-left horizon */
        int32_t vx = 36 + ox;
        int32_t vy = 72;
        int32_t row;
        for (row = 0; row < (ground_y - vy); row++) {
            int32_t hw = 6 + (row * 2) / 3;
            ui_rect(vx - hw, vy + row, hw * 2, 1, vol_dark);
            ui_pset(vx - hw, vy + row, vol_rim);
            ui_pset(vx + hw - 1, vy + row, vol_rim);
        }
        ui_halo(vx, vy, 16, RGB565(220, 62, 26), is_noon ? 4u : 7u);
        ui_rect(vx - 5, vy, 10, 2, lava_col);
        ui_rect(vx - 3, vy + 2, 6, 1, COL_AMBER);
        ui_pset(vx - 1, vy + 4, lava_col);
        ui_pset(vx,     vy + 7, lava_col);
        ui_pset(vx + 1, vy + 10, RGB565(180, 44, 24));
        for (i = 0; i < 6u; i++) {
            uint32_t pt = (now_ms / 88u + i * 7u) % 38u;
            int32_t px = vx + (int32_t)(pt >> 1) - 2 + (int32_t)((pt >> 3) & 1u);
            int32_t py = vy - 3 - (int32_t)pt;
            int32_t pr = 3 + (int32_t)(pt >> 3);
            if (py > 29) ui_halo(px, py, pr, is_noon ? RGB565(126, 114, 120) : RGB565(78, 56, 66), 6u);
        }

        /* Clock Tower in the far southern valley (grows closer as hero limps South on Noon 3) */
        ui_draw_clock_tower(198 + ox, ground_y - 8, is_noon ? 1u : 0u, g_ui.moon_time_ms, phase, is_noon, culm, th, now_ms);

        /* Layer 2: Scrolling craggy basalt spires, boulders & steaming vents on Noon 3! */
        static const int16_t RKX[4] = { 18, 92, 164, 232 };
        for (i = 0; i < 4u; i++) {
            if (!is_noon && i == 1u) continue; /* keep campfire area clear */
            int32_t rx = is_noon ? (ui_wrap_span(RKX[i], mid_off, 280, 20) + ox) : (RKX[i] + ox);
            int32_t rh = 7 + (int32_t)(i & 1u) * 4;
            ui_rect(rx, ground_y - rh, 12, rh, vol_dark);
            ui_rect(rx + 2, ground_y - rh - 2, 7, 3, vol_rim);
            if (is_noon && (i & 1u) == 1u) {
                /* Rising sulfur steam wisp from cracked basalt rock */
                uint32_t st = (now_ms / 80u + i * 9u) % 16u;
                ui_pblend(rx + 5, ground_y - rh - 3 - (int32_t)st, RGB565(168, 156, 162), 6u);
            }
        }

        /* Layer 3: Rocky basalt foreground trail with scrolling stones & ember cracks */
        ui_rect(0, ground_y - 2, 240, 14, rock_gnd);
        ui_rect(0, ground_y - 2, 240, 2, vol_rim);
        ui_rect(0, ground_y + 3, 240, 5, road_c);
        for (i = 0; i < 14u; i++) {
            int32_t base_x = (int32_t)(gen_hash(g->seed, 840u + i) % 240u);
            int32_t rx = ui_wrap_span(base_x, fg_off, 240, 0) + ox;
            ui_rect(rx, ground_y + 4 + (int32_t)(i & 3u), 3, 1, vol_dark);
            if ((i & 3u) == 0u) ui_pset(rx + 1, ground_y + 9, lava_col);
        }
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
        ui_draw_clock_tower(202 + ox, ground_y - 8, 2u, g_ui.moon_time_ms, phase, is_noon, culm, th, now_ms);

        /* Wrought-Iron Spiked Cemetery Fence & Open Gothic Stone Gate Archway (x = 148..172) */
        ui_rect(0, ground_y - 18, 240, 1, fence_c);
        ui_rect(0, ground_y - 11, 240, 1, fence_c);
        for (x = 4; x < 236u; x += 6u) {
            if (x >= 148u && x <= 172u) continue;
            ui_rect((int32_t)x + ox, ground_y - 22, 1, 21, fence_c);
            ui_pset((int32_t)x + ox, ground_y - 23, stone_dk);
        }
        ui_rect(147 + ox, ground_y - 28, 5, 28, stone_dk);
        ui_rect(168 + ox, ground_y - 28, 5, 28, stone_dk);
        ui_rect(146 + ox, ground_y - 30, 7, 2, stone_hi);
        ui_rect(167 + ox, ground_y - 30, 7, 2, stone_hi);
        ui_rect(152 + ox, ground_y - 29, 16, 2, fence_c);
        ui_rect(155 + ox, ground_y - 32, 10, 2, fence_c);

        /* Organic Gnarled Bare Weeping Tree on Far Left with swaying willow twigs */
        int32_t tx_g = 17 + ox;
        int32_t k_t;
        int32_t twig_sway = (int32_t)(ui_pulse16(now_ms, 5u) >> 3) - 1;
        for (k_t = 0; k_t < 42; k_t++) {
            int32_t lean = (k_t > 16) ? ((k_t - 16) / 7) : 0;
            int32_t tw   = (k_t < 10) ? (6 - (k_t / 3)) : ((k_t < 28) ? 3 : 2);
            ui_rect(tx_g - (tw >> 1) + lean, ground_y - k_t, tw, 1, fence_c);
        }
        for (k_t = 0; k_t < 16; k_t++) {
            ui_rect(tx_g + 3 + k_t, ground_y - 34 - (k_t / 2) + ((k_t > 10) ? (k_t - 10) : 0), 2, 2, fence_c);
            ui_rect(tx_g - 1 - k_t, ground_y - 30 - ((k_t * 2) / 3) + ((k_t > 11) ? (k_t - 11) : 0), 2, 2, fence_c);
        }
        for (k_t = 0; k_t < 11; k_t++) {
            ui_pset(tx_g + 4 + k_t, ground_y - 41 - (k_t / 2), fence_c);
            ui_pset(tx_g + 2 - (k_t / 2), ground_y - 42 - k_t, fence_c);
            ui_pset(tx_g + 15 + (k_t / 3) + ((k_t > 4) ? twig_sway : 0), ground_y - 34 + k_t, fence_c);
        }

        /* Scattered Distant Weathered Headstones & Stone Crosses */
        static const int16_t GX[5] = { 34, 46, 126, 138, 180 };
        for (i = 0; i < 5u; i++) {
            int32_t gx = GX[i] + ox;
            int32_t gh = 11 + (int32_t)(i & 1u) * 4;
            if ((i & 1u) == 1u) {
                ui_rect(gx, ground_y - gh - 4, 2, gh + 4, stone_dk);
                ui_rect(gx - 3, ground_y - gh, 8, 2, stone_dk);
                ui_pset(gx, ground_y - gh - 4, stone_hi);
            } else {
                ui_rect(gx - 3, ground_y - gh, 7, gh, stone_dk);
                ui_rect(gx - 2, ground_y - gh - 2, 5, 2, stone_hi);
            }
        }
        /* Flickering amber vigil candles by distant graves + rising pale spirit wisps */
        uint32_t cp = ui_pulse16(now_ms, 3u);
        ui_halo(45 + ox, ground_y - 3, 5, COL_AMBER, 4u);
        ui_pset(45 + ox, ground_y - 2, COL_AMBER);
        ui_pblend(45 + ox, ground_y - 3, COL_TEXT, 8u + (cp >> 2));
        ui_halo(137 + ox, ground_y - 3, 5, COL_AMBER, 4u);
        ui_pset(137 + ox, ground_y - 2, COL_AMBER);
        ui_pblend(137 + ox, ground_y - 3, COL_TEXT, 8u + (cp >> 2));
        for (i = 0; i < 4u; i++) {
            uint32_t wt = (now_ms / 65u + i * 11u) % 38u;
            int32_t wx = 30 + (int32_t)i * 46 + (((wt >> 2) & 1u) ? 1 : -1) + ox;
            int32_t wy = ground_y - 6 - (int32_t)wt;
            ui_pblend(wx, wy, COL_CYAN, wt < 24u ? 7u : 3u);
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
        int32_t hx_st = 96 + ox;
        ui_rect(hx_st - 1, ground_y + 1, 17, 3, stone_dk);
        ui_rect(hx_st,     ground_y - 23, 15, 24, stone_dk);
        ui_rect(hx_st + 2, ground_y - 26, 11,  4, stone_dk);
        ui_rect(hx_st + 4, ground_y - 28,  7,  2, stone_hi);
        ui_rect(hx_st,     ground_y - 23,  1, 23, stone_hi);
        ui_rect(hx_st + 2, ground_y - 21, 11, 20, RGB565(38, 34, 48));
        ui_rect(hx_st + 7, ground_y - 19, 1, 9, stone_hi);
        ui_rect(hx_st + 4, ground_y - 16, 7, 1, stone_hi);
        ui_pset(hx_st - 2, ground_y, RGB565(212, 32, 54));
        ui_pset(hx_st - 3, ground_y + 1, RGB565(46, 86, 52));
        ui_rect(hx_st + 16, ground_y - 2, 2, 3, COL_TEXT);
        ui_pset(hx_st + 16, ground_y - 3, COL_AMBER);
        ui_halo(hx_st + 16, ground_y - 3, 7 + (int32_t)(cp >> 3), COL_AMBER, 5u);
    }
}

/* ---- Generic Hero Head (Warm Face, Windswept Chestnut Hair — Zero Hood, Zero IP!) ---- */
static void ui_draw_hero_head(int32_t cx, int32_t cy, uint8_t bowed, int32_t hair_sway,
                              uint8_t wear, uint16_t rim_c)
{
    uint16_t skin    = (wear >= 2u) ? RGB565(204, 168, 144) : RGB565(232, 190, 156);
    uint16_t skin_dk = (wear >= 2u) ? RGB565(156, 122, 102) : RGB565(184, 140, 110);
    uint16_t hair    = (wear >= 2u) ? RGB565(58, 36, 24)    : RGB565(82, 50, 32);
    uint16_t hair_hi = (wear >= 2u) ? RGB565(94, 62, 44)    : RGB565(128, 84, 54);
    uint16_t eye_c   = RGB565(20, 16, 28);

    /* Neck & warm face silhouette */
    ui_rect(cx - 1, cy + 3, 3, 2, skin_dk);
    ui_circle_fill(cx, cy, 3, skin);
    ui_rect(cx - 2, cy + 2, 4, 1, skin_dk);

    /* Windswept chestnut hair cap & animated back tuft (bare-headed traveler!) */
    ui_rect(cx - 3, cy - 4, 6, 2, hair);
    ui_rect(cx - 4, cy - 3, 3, 4, hair);
    ui_rect(cx - 5 + hair_sway, cy - 1, 2, 2, hair);   /* fluttering back hair tuft */
    ui_pset(cx - 2, cy - 4, hair_hi);
    ui_rect(cx - 1, cy - 4, 3, 1, hair_hi);
    ui_pset(cx + 3, cy - 2, rim_c);

    if (bowed) {
        /* Head bowed forward/downward: bangs dip low over brow & downcast eye */
        ui_rect(cx, cy - 2, 4, 2, hair);
        ui_pset(cx + 2, cy + 1, eye_c);
        ui_pset(cx + 1, cy + 2, skin_dk);
    } else {
        /* Upright alert face with soft bangs & crisp eye looking forward */
        ui_rect(cx, cy - 3, 4, 1, hair);
        ui_pset(cx + 3, cy - 2, hair);
        ui_pset(cx + 2, cy - 1, eye_c);
        ui_pset(cx + 2, cy + 1, skin);
    }
}

/* ---- Polished Animated Generic Hero Wearing a Tunic (8 Distinct Fatigue/Travel/Prayer Poses!) ---- */
static void ui_draw_tunic_hero(int32_t ground_y, uint32_t phase, uint32_t in_phase_ms,
                               uint8_t is_noon, uint8_t culm, const synth_t *sy,
                               const ui_theme_t *th, const ui_state_t *us,
                               int32_t ox, uint32_t now_ms)
{
    /* Progressive travel weathering across Days 1 -> 2 -> 3 */
    uint8_t wear = (phase >= 6u) ? 2u : ((phase >= 3u) ? 1u : 0u);

    /* Classic generic traveler's slate-cerulean tunic palette (crystal clear against all 4 biomes!) */
    uint16_t tunic    = (wear == 0u) ? RGB565(52, 114, 168) :
                        (wear == 1u) ? RGB565(44,  88, 130) : RGB565(34, 64, 98);
    uint16_t tunic_dk = (wear == 0u) ? RGB565(28,  64, 102) :
                        (wear == 1u) ? RGB565(24,  48,  78) : RGB565(18, 34, 58);
    uint16_t tunic_hi = (wear == 0u) ? RGB565(112, 174, 224) :
                        (wear == 1u) ? RGB565(92,  140, 184) : RGB565(74, 110, 148);
    uint16_t linen    = (wear >= 2u) ? RGB565(178, 170, 160) : RGB565(224, 214, 196);
    uint16_t leather  = RGB565(104, 62, 34);
    uint16_t belt_bkl = COL_AMBER;
    uint16_t pants    = RGB565(34, 36, 52);
    uint16_t boot     = RGB565(78, 44, 26);
    uint16_t skin     = (wear >= 2u) ? RGB565(204, 168, 144) : RGB565(232, 190, 156);
    uint16_t steel    = RGB565(206, 216, 234);
    uint16_t lantern_c = th->lantern;
    uint32_t fire_fl  = ui_pulse16(now_ms, 3u);
    uint16_t glow_rim = ui_blend565(tunic, COL_AMBER, 8u + (fire_fl >> 3));

    int32_t lfo_r   = (sy->drone_lfo_q15 >> 13);
    int32_t sflash  = ui_ease_out(now_ms, us->seed_flash_ms, 240u, 10);
    uint32_t culm16 = (uint32_t)culm >> 3;
    int32_t hair_w  = (int32_t)(ui_pulse16(now_ms, 4u) >> 3) - 1;  /* -1..+1 smooth hair breeze */
    int32_t breath  = (ui_pulse16(now_ms, 6u) > 9u) ? -1 : 0;      /* gentle chest breath */

    /* Side-scrolling walk hero anchor during Noon phases (subtle forward drift 84..104 as world rolls!) */
    int32_t travel_pct = (int32_t)((in_phase_ms * 100u) / CYCLE_PHASE_MS);
    if (travel_pct > 100) travel_pct = 100;
    int32_t walk_x = 84 + (travel_pct * 20) / 100 + ox;

    /* Smooth 6-frame walk cycle tables */
    static const int8_t F_LEG_X[6] = {  4,  2,  0, -3, -2,  1 };
    static const int8_t B_LEG_X[6] = { -3, -2,  1,  4,  2,  0 };
    static const int8_t F_FT_Y[6]  = {  0,  0, -1,  0, -2, -1 };
    static const int8_t B_FT_Y[6]  = {  0, -2, -1,  0,  0, -1 };
    static const int8_t BOB_Y[6]   = {  0, -1, -2,  0, -1, -2 };
    static const int8_t LAN_SW[6]  = { -1,  0,  1,  1,  0, -1 };
    static const int8_t ARM_SW[6]  = { -2, -1,  0,  2,  1,  0 };

    if (phase == 0u) {
        /* ==================== DAWN 1 (FIELDS CAMPFIRE): Hopeful, Upright & Warming Hands ==================== */
        int32_t hx = 68 + ox, hy = ground_y;
        ui_draw_campfire(96 + ox, ground_y + 1, 0u, is_noon, now_ms);
        int32_t warm_h = (ui_pulse16(now_ms, 5u) > 10u) ? 1 : 0;

        /* Mossy boulder seat & resting short-sword behind hero */
        ui_rect(hx - 6, hy - 5, 9, 6, RGB565(64, 74, 68));
        ui_rect(hx - 6, hy - 21, 2, 16, steel);
        ui_rect(hx - 8, hy - 18, 6, 1, leather);
        /* Seated legs & boots */
        ui_rect(hx + 1, hy - 6,  6, 3, pants);
        ui_rect(hx + 5, hy - 4,  3, 4, pants);
        ui_rect(hx + 5, hy - 1,  4, 2, boot);
        /* Travel pack & upright cerulean tunic torso with belt & linen collar */
        ui_rect(hx - 6, hy - 14 + breath, 3, 7, leather);
        ui_rect(hx - 4, hy - 14 + breath, 8, 9, tunic);
        ui_rect(hx - 4, hy - 14 + breath, 1, 9, tunic_hi);
        ui_rect(hx + 3, hy - 14 + breath, 1, 9, glow_rim);
        ui_rect(hx - 2, hy - 14 + breath, 5, 2, linen);
        ui_rect(hx - 4, hy - 8  + breath, 8, 2, leather);
        ui_pset(hx + 1, hy - 8  + breath, belt_bkl);
        /* Outstretched arm & hand warming gently toward campfire */
        ui_rect(hx + 4, hy - 12 + breath, 5, 2, tunic);
        ui_rect(hx + 8, hy - 12 + breath, 2, 2, linen);
        ui_rect(hx + 10, hy - 12 + breath - warm_h, 2, 2, skin);
        /* Bare-headed chestnut hero head */
        ui_draw_hero_head(hx, hy - 18 + breath, 0u, hair_w, wear, glow_rim);
        /* Warm lantern resting beside seat */
        int32_t lx = hx - 11, ly = hy - 3;
        ui_halo(lx, ly, 10 + sflash, lantern_c, 6u);
        ui_rect(lx - 1, ly - 1, 3, 4, lantern_c);
        ui_pset(lx, ly, COL_TEXT);

    } else if (phase == 1u) {
        /* ==================== NOON 1 (FIELDS -> SWAMP): Brisk 6-Frame Upright Walk Carrying Lantern ==================== */
        uint32_t st = (now_ms / 115u) % 6u;
        int32_t bob = BOB_Y[st];
        int32_t hx = walk_x, hy = ground_y + bob;
        int32_t flx = F_LEG_X[st], blx = B_LEG_X[st];
        int32_t ffy = F_FT_Y[st],  bfy = B_FT_Y[st];
        int32_t lsw = LAN_SW[st];

        /* Subtle sunlit dust puff kicking up behind footfall on frames 0 & 3 */
        if (st == 0u || st == 3u) {
            int32_t dx_p = hx - 5;
            ui_pblend(dx_p,     ground_y,     RGB565(214, 198, 168), 8u);
            ui_pblend(dx_p - 2, ground_y - 1, RGB565(214, 198, 168), 5u);
        }

        /* Warm glowing lantern swinging gently ahead of hero */
        int32_t lx = hx + 13 + lsw, ly = hy - 13 + (bob ? 1 : 0);
        ui_halo(lx, ly, 15 + lfo_r + sflash, lantern_c, 6u);
        ui_halo(lx, ly, 7, COL_TEXT, 4u);

        /* Sword hilt peeking over left shoulder + leather travel pack */
        ui_rect(hx - 6, hy - 26, 2, 6, steel);
        ui_rect(hx - 8, hy - 22, 6, 1, leather);
        ui_rect(hx - 7, hy - 18, 4, 8, leather);
        ui_pset(hx - 6, hy - 17, belt_bkl);

        /* Back swinging arm (linen sleeve + skin hand) */
        ui_rect(hx - 4 + ARM_SW[st], hy - 15, 2, 6, tunic_dk);
        ui_pset(hx - 4 + ARM_SW[st], hy - 9, skin);

        /* Animated 6-frame striding legs & leather boots */
        ui_rect(hx - 1 + blx, hy - 8 + bfy, 3, 6, pants);
        ui_rect(hx - 1 + blx, hy - 2 + bfy, 4, 2, boot);
        ui_rect(hx - 1 + flx, hy - 8 + ffy, 3, 6, pants);
        ui_pset(hx - 1 + flx, hy - 6 + ffy, tunic_hi);
        ui_rect(hx - 1 + flx, hy - 2 + ffy, 4, 2, boot);

        /* Crisp Cerulean Tunic Torso, Flared Skirt Hem, Linen Collar & Leather Belt */
        int32_t flare = (st == 0u || st == 3u) ? 1 : 0;
        ui_rect(hx - 4 - flare, hy - 10, 8 + flare * 2, 3, tunic_dk); /* tunic skirt hem */
        ui_rect(hx - 4, hy - 19, 8, 10, tunic);
        ui_rect(hx - 4, hy - 19, 1, 10, tunic_hi);
        ui_rect(hx + 3, hy - 19, 1, 10, glow_rim);
        ui_rect(hx - 2, hy - 19, 5, 2, linen);       /* cream undershirt collar */
        ui_rect(hx - 4, hy - 11, 8, 2, leather);     /* leather belt */
        ui_pset(hx + 1, hy - 11, belt_bkl);          /* brass belt buckle */
        ui_pset(hx - 2, hy - 16, leather);           /* diagonal strap */
        ui_pset(hx - 1, hy - 14, leather);
        ui_pset(hx,     hy - 12, leather);

        /* Bare-headed Hero Head */
        ui_draw_hero_head(hx, hy - 23, 0u, (st & 1u) ? -1 : hair_w, wear, tunic_hi);

        /* Forward extended arm carrying the glowing lantern */
        ui_rect(hx + 4, hy - 16, 6, 2, tunic);
        ui_rect(hx + 9, hy - 16, 2, 2, linen);
        ui_rect(hx + 11, hy - 16, 2, 2, skin);
        ui_rect(lx, ly - 3, 1, 3, steel);
        ui_rect(lx - 1, ly, 3, 4, lantern_c);
        ui_pset(lx, ly + 1, COL_TEXT);

    } else if (phase == 2u || phase == 3u) {
        /* ==================== DUSK 1 / DAWN 2 (SWAMP CAMPFIRE): Visibly Slouching & Weary ==================== */
        int32_t hx = 68 + ox, hy = ground_y;
        uint8_t deeper = (phase == 3u) ? 1u : 0u;
        ui_draw_campfire(96 + ox, ground_y + 1, 0u, is_noon, now_ms);

        /* Damp swamp log seat & sword leaning beside it */
        ui_rect(hx - 6, hy - 4, 10, 5, RGB565(46, 56, 48));
        ui_rect(hx - 8, hy - 17, 2, 17, steel);
        ui_rect(hx - 10, hy - 15, 6, 1, leather);
        /* Drawn-up weary knees & boots */
        ui_rect(hx + 2, hy - 6, 5, 5, pants);
        ui_rect(hx + 4, hy - 1, 4, 2, boot);
        /* Hunched travel pack & muted slate tunic */
        ui_rect(hx - 6, hy - 12 + deeper + breath, 3, 6, leather);
        ui_rect(hx - 4, hy - 12 + deeper + breath, 8, 8 - deeper, tunic);
        ui_rect(hx - 4, hy - 12 + deeper + breath, 1, 8 - deeper, tunic_hi);
        ui_rect(hx + 3, hy - 12 + deeper + breath, 1, 7, glow_rim);
        ui_rect(hx - 2, hy - 12 + deeper + breath, 4, 1, linen);
        ui_rect(hx - 4, hy - 7  + deeper + breath, 8, 2, leather);
        ui_pset(hx + 1, hy - 7  + deeper + breath, belt_bkl);
        /* Arms resting heavily on knees */
        ui_rect(hx + 3, hy - 9 + deeper + breath, 4, 2, tunic);
        ui_pset(hx + 6, hy - 8 + deeper + breath, skin);
        /* Bowed weary head */
        ui_draw_hero_head(hx + 2, hy - 15 + (deeper * 2) + breath, 1u, hair_w, wear, glow_rim);
        int32_t lx = hx + 11, ly = hy - 2;
        ui_halo(lx, ly, 11 + sflash, lantern_c, 6u);
        ui_rect(lx - 1, ly - 1, 3, 4, lantern_c);
        ui_pset(lx, ly, COL_TEXT);

    } else if (phase == 4u) {
        /* ==================== NOON 2 (SWAMP -> VOLCANO): Weary Hunched 6-Frame March, Lantern Low ==================== */
        uint32_t st = (now_ms / 165u) % 6u;
        int32_t bob = (BOB_Y[st] < 0) ? -1 : 0;
        int32_t hx = walk_x, hy = ground_y + bob;
        int32_t flx = F_LEG_X[st] / 2, blx = B_LEG_X[st] / 2;
        int32_t ffy = F_FT_Y[st] / 2,  bfy = B_FT_Y[st] / 2;
        int32_t lsw = LAN_SW[st];

        /* Subtle muddy step puff on footfalls */
        if (st == 0u || st == 3u) {
            ui_pblend(hx - 4, ground_y, RGB565(126, 134, 116), 7u);
        }

        /* Lowered lantern hanging near hip */
        int32_t lx = hx + 11 + lsw, ly = hy - 7;
        ui_halo(lx, ly, 14 + (lfo_r >> 1) + sflash, lantern_c, 6u);

        /* Sword hilt & heavy pack */
        ui_rect(hx - 6, hy - 21, 2, 6, steel);
        ui_rect(hx - 8, hy - 18, 6, 1, leather);
        ui_rect(hx - 6, hy - 15, 4, 7, leather);

        /* Slower heavy striding legs & boots */
        ui_rect(hx - 1 + blx, hy - 7 + bfy, 3, 5, pants);
        ui_rect(hx - 1 + blx, hy - 2 + bfy, 4, 2, boot);
        ui_rect(hx - 1 + flx, hy - 7 + ffy, 3, 5, pants);
        ui_rect(hx - 1 + flx, hy - 2 + ffy, 4, 2, boot);

        /* Hunched weathered tunic torso */
        ui_rect(hx - 3, hy - 9,  8, 3, tunic_dk);
        ui_rect(hx - 3, hy - 16, 8, 8, tunic);
        ui_rect(hx - 3, hy - 16, 1, 8, tunic_hi);
        ui_rect(hx + 4, hy - 15, 1, 7, glow_rim);
        ui_rect(hx - 1, hy - 16, 5, 1, linen);
        ui_rect(hx - 3, hy - 10, 8, 2, leather);
        ui_pset(hx + 2, hy - 10, belt_bkl);

        /* Bowed forward head */
        ui_draw_hero_head(hx + 3, hy - 19, 1u, hair_w, wear, tunic_hi);

        /* Lowered forward arm holding lantern */
        ui_rect(hx + 4, hy - 12, 5, 2, tunic);
        ui_rect(hx + 8, hy - 11, 2, 2, skin);
        ui_rect(lx, ly - 4, 1, 4, steel);
        ui_rect(lx - 1, ly, 3, 4, lantern_c);
        ui_pset(lx, ly + 1, COL_TEXT);

    } else if (phase == 5u || phase == 6u) {
        /* ==================== DUSK 2 / DAWN 3 (VOLCANO CAMPFIRE): Exhausted on One Knee ==================== */
        int32_t hx = 68 + ox, hy = ground_y;
        uint8_t dawn3 = (phase == 6u) ? 1u : 0u;
        ui_draw_campfire(96 + ox, ground_y + 1, dawn3, is_noon, now_ms);

        /* Planted sword propping up the exhausted hero */
        ui_rect(hx + 7, hy - 16, 2, 17, steel);
        ui_rect(hx + 4, hy - 16, 8, 1, leather);
        ui_rect(hx + 7, hy - 19, 2, 3, leather);

        int32_t drop = dawn3 ? 3 : 0;
        ui_rect(hx - 6, hy - 7 + drop, 6, 7 - drop, pants);
        ui_rect(hx - 7, hy - 1, 4, 2, boot);
        ui_rect(hx - 5, hy - 11 + drop + breath, 3, 6, leather);
        ui_rect(hx - 3, hy - 12 + drop + breath, 8, 9 - drop, tunic);
        ui_rect(hx - 3, hy - 12 + drop + breath, 1, 8 - drop, tunic_hi);
        ui_rect(hx + 4, hy - 11 + drop + breath, 1, 7 - drop, glow_rim);
        ui_rect(hx - 3, hy - 6  + drop + breath, 8, 2, leather);
        ui_pset(hx + 2, hy - 6  + drop + breath, belt_bkl);
        ui_draw_hero_head(hx + 2, hy - 15 + drop + breath, 1u, hair_w, wear, glow_rim);
        /* Hand gripping planted sword hilt */
        ui_rect(hx + 4, hy - 12 + drop + breath, 4, 2, tunic);
        ui_pset(hx + 7, hy - 12 + drop + breath, skin);

        int32_t lx = hx + 13, ly = hy - 2;
        ui_halo(lx, ly, (dawn3 ? 8 : 11) + sflash, COL_PEACH, 5u);
        ui_rect(lx - 1, ly - 1, 3, 3, COL_PEACH);
        ui_pset(lx, ly, COL_AMBER);

    } else if (phase == 7u) {
        /* ==================== NOON 3 (VOLCANO -> GRAVEYARD): Asymmetric Heavy Limp Under Blood Rain ==================== */
        uint32_t st = (now_ms / 225u) % 6u;
        static const int8_t LIMP_Y[6]  = {  1,  1,  0,  0,  1,  1 };
        static const int8_t CANE_X[6]  = { 10,  9,  8,  9, 10, 10 };
        static const int8_t DRAG_X[6]  = { -2, -1,  0,  1,  0, -1 };
        int32_t hx = walk_x, hy = ground_y + LIMP_Y[st];

        /* Steel sword planted forward as a walking cane */
        int32_t sx = hx + CANE_X[st];
        ui_rect(sx, hy - 15, 2, 16, steel);
        ui_rect(sx - 2, hy - 15, 6, 1, leather);
        ui_rect(sx, hy - 18, 2, 3, leather);

        /* Dim sputtering peach-amber lantern trailing low behind hero */
        int32_t lx = hx - 8, ly = hy - 4 + (LIMP_Y[st] ? 1 : 0);
        ui_halo(lx, ly, 10 + sflash, COL_PEACH, 5u);
        ui_rect(lx, ly - 4, 1, 4, steel);
        ui_rect(lx - 1, ly, 3, 3, COL_PEACH);
        ui_pset(lx, ly + 1, COL_AMBER);

        /* Limping legs & rain-soaked boots */
        ui_rect(hx - 3 + DRAG_X[st], hy - 6, 3, 5, pants);
        ui_rect(hx - 3 + DRAG_X[st], hy - 1, 4, 2, boot);
        ui_rect(hx + 1,              hy - 6, 3, 5, pants);
        ui_rect(hx + 1,              hy - 1, 4, 2, boot);

        /* Heavily stooped rain-darkened tunic & pack */
        ui_rect(hx - 6, hy - 11, 4, 6, leather);
        ui_rect(hx - 3, hy - 13, 9, 7, tunic);
        ui_rect(hx - 3, hy - 13, 8, 1, tunic_hi);
        ui_rect(hx - 3, hy - 8,  9, 2, leather);
        ui_pset(hx + 2, hy - 8, belt_bkl);
        ui_draw_hero_head(hx + 5, hy - 15, 1u, hair_w, wear, tunic_hi);
        /* Reaching arm leaning weight on sword cane */
        ui_rect(hx + 5, hy - 12, (sx - hx) - 4, 2, tunic);
        ui_pset(sx, hy - 13, skin);

    } else if (phase == 8u) {
        /* ==================== DUSK 3 (GRAVEYARD): KNEELING & PRAYING ON THE GRAVE ==================== */
        int32_t hx = 80 + ox, hy = ground_y - 3;

        /* Sword planted solemnly beside the carved grave headstone */
        ui_rect(94 + ox, ground_y - 18, 2, 19, steel);
        ui_rect(92 + ox, ground_y - 18, 6, 1, leather);

        /* Warm amber lantern resting on the mossy ground behind the kneeling hero */
        int32_t lx = 63 + ox, ly = ground_y - 3;
        ui_halo(lx, ly, 15 + (lfo_r >> 1) + sflash, COL_AMBER, 7u);
        ui_rect(lx - 1, ly - 1, 3, 4, COL_AMBER);
        ui_pset(lx, ly, COL_TEXT);

        /* Kneeling legs, folded boots & rain-darkened slate tunic */
        ui_rect(hx - 9, hy - 3, 9, 4, pants);
        ui_rect(hx - 10, hy - 2, 3, 3, boot);
        ui_rect(hx - 6, hy - 13 + breath, 3, 7, leather);
        ui_rect(hx - 4, hy - 14 + breath, 8, 11, tunic);
        ui_rect(hx - 4, hy - 14 + breath, 1, 11, glow_rim);
        ui_rect(hx - 2, hy - 14 + breath, 5, 1, linen);
        ui_rect(hx - 4, hy - 6  + breath, 8, 2, leather);
        ui_pset(hx + 1, hy - 6  + breath, belt_bkl);
        /* Bowed praying head with gently fluttering wet hair */
        ui_draw_hero_head(hx + 2, hy - 17 + breath, 1u, hair_w, wear, glow_rim);
        /* Raised forearms & CLASPED PRAYING HANDS clearly silhouetted against the twilight sky! */
        ui_rect(hx + 3, hy - 12 + breath, 4, 2, tunic);
        ui_rect(hx + 6, hy - 13 + breath, 2, 2, linen);
        ui_rect(hx + 7, hy - 15 + breath, 2, 3, skin);
        ui_pset(hx + 8, hy - 15 + breath, COL_TEXT);

    } else {
        /* ==================== FINAL HOUR (GRAVEYARD): LYING ON THE GRAVE, GIVING UP ==================== */
        int32_t gy = ground_y - 4;
        int32_t faint_br = (culm < 40u && ui_pulse16(now_ms, 7u) > 11u) ? -1 : 0;

        /* Sword planted upright behind the grave headstone */
        ui_rect(112 + ox, ground_y - 20, 2, 21, steel);
        ui_rect(109 + ox, ground_y - 20, 8, 1, leather);
        ui_rect(112 + ox, ground_y - 23, 2, 3, leather);

        /* Guttering lantern on the earth that flares white-gold during Final Culmination */
        int32_t lx = 52 + ox, ly = ground_y + 1;
        uint32_t gut = ui_pulse16(now_ms, 3u);
        uint16_t lcol = (culm16 > 4u) ? ui_blend565(COL_AMBER, COL_TEXT, culm16)
                                      : ui_blend565(COL_PEACH, COL_ROSE, 5u);
        ui_halo(lx, ly, 8 + (int32_t)(gut >> 3) + (int32_t)culm16 + sflash, lcol, 5u + (culm16 >> 1));
        ui_rect(lx - 2, ly - 1, 4, 3, lcol);
        ui_pset(lx, ly, (culm16 > 2u || gut > 9u) ? COL_TEXT : COL_AMBER);

        /* UNMISTAKABLE SUPINE HERO IN TUNIC stretched horizontally along the grave mound! */
        ui_rect(57 + ox, gy,     5, 4, boot);                          /* boots resting on left */
        ui_rect(62 + ox, gy - 1, 10, 5, pants);                        /* outstretched trousers */
        ui_rect(62 + ox, gy - 2, 10, 1, tunic_dk);
        ui_rect(72 + ox, gy - 3 + faint_br, 13, 7, tunic);             /* weathered tunic torso */
        ui_rect(72 + ox, gy - 4 + faint_br, 13, 1, tunic_hi);          /* moonlit chest ridge */
        ui_rect(72 + ox, gy - 3 + faint_br, 2, 7, leather);            /* leather belt across waist */
        ui_pset(72 + ox, gy, belt_bkl);
        ui_rect(83 + ox, gy - 3 + faint_br, 2, 6, linen);              /* cream collar */
        ui_rect(76 + ox, gy + 2, 3, 4, tunic);                         /* limp arm draped over grave */
        ui_rect(76 + ox, gy + 5, 2, 2, skin);                          /* resting hand */
        /* Hero's neck, bare head & chestnut hair resting back on the grave moss */
        ui_rect(84 + ox, gy - 2 + faint_br, 3, 3, RGB565(156, 122, 102)); /* neck bridge */
        ui_circle_fill(89 + ox, gy - 2, 3, skin);
        ui_rect(87 + ox, gy,     5, 2, RGB565(58, 36, 24));            /* chestnut hair against moss */
        ui_rect(89 + ox, gy - 5, 4, 2, RGB565(58, 36, 24));
        ui_pset(90 + ox, gy - 5, RGB565(94, 62, 44));
        ui_pset(88 + ox, gy - 3, RGB565(20, 16, 28));                  /* closed eyes toward sky */
    }
}

/* ---- Soft Layered Noon Clouds Drifting Smoothly Across Sky During Noon Walking! ---- */
static void ui_draw_noon_clouds(uint32_t phase, uint32_t scroll, int32_t ox, uint32_t now_ms)
{
    uint16_t cl_col = (phase == 1u) ? RGB565(242, 244, 250) :
                      (phase == 4u) ? RGB565(206, 214, 212) : RGB565(198, 154, 158);
    uint32_t alpha  = (phase == 1u) ? 7u : 5u;
    uint32_t coff   = (scroll / 6u) + (now_ms / 180u);
    static const int16_t CX[4] = { 28, 92, 166, 232 };
    static const int16_t CY[4] = { 44, 72, 38,  64 };
    uint32_t i;
    for (i = 0; i < 4u; i++) {
        int32_t cx = ui_wrap_span(CX[i], coff, 280, 30) + ox;
        int32_t cy = CY[i];
        ui_blend_rect(cx - 12, cy,     24, 4, cl_col, alpha);
        ui_blend_rect(cx - 8,  cy - 3, 16, 3, cl_col, alpha);
        ui_blend_rect(cx - 4,  cy - 5,  9, 2, cl_col, alpha - 1u);
    }
}

/* ---- Dramatic Multi-Layer Diagonal Blood Rain (Day 3 & The Final Hour!) ---- */
static void ui_draw_blood_rain(uint32_t phase, uint8_t is_noon, int32_t ox, uint32_t now_ms)
{
    /* Active on Day 3 (Ph 6 Dawn3, Ph 7 Noon3, Ph 8 Dusk3) & Ph 9 Final Hour */
    if (phase < 6u) return;

    uint32_t drop_cnt = (phase == 6u) ? 20u : ((phase == 7u) ? 32u : ((phase == 8u) ? 44u : 56u));
    uint16_t col_tail = is_noon ? RGB565(132, 22, 36) : RGB565(112, 10, 24);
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

/* ---- Mode 1 (HOME): Living 10-Phase, 4-Biome Journey Canvas (Water-Free + Rolling Noon Parallax!) ---- */
static void ui_draw_world(const synth_t *sy, const gen_engine_t *g, const ui_state_t *us,
                          int32_t ox, uint32_t now_ms)
{
    const ui_theme_t *th = &UI_THEMES[us->theme % THEME_COUNT];
    uint32_t i, y;

    /* 10-Phase Escalating Cycle across 4 Biomes:
     *  0: DAWN 1 (Fields)  1: NOON 1 (Fields->Swamp)   2: DUSK 1 (Swamp)
     *  3: DAWN 2 (Swamp)   4: NOON 2 (Swamp->Volcano)  5: DUSK 2 (Volcano)
     *  6: DAWN 3 (Volcano) 7: NOON 3 (Volcano->Graves) 8: DUSK 3 (Graveyard Prayer)
     *  9: FINAL! (Graveyard — Laying on Grave) -> White-gold rebirth into Dawn 1! */
    uint32_t elapsed     = us->moon_time_ms % CYCLE_TOTAL_MS;
    uint32_t phase       = elapsed / CYCLE_PHASE_MS;
    if (phase >= CYCLE_PHASE_COUNT) phase = CYCLE_PHASE_COUNT - 1u;
    uint32_t in_phase_ms = elapsed % CYCLE_PHASE_MS;

    uint8_t is_noon = (phase == 1u || phase == 4u || phase == 7u) ? 1u : 0u;
    uint8_t biome   = (phase <= 1u) ? 0u : ((phase <= 4u) ? 1u : ((phase <= 7u) ? 2u : 3u));
    uint32_t moon_prog = (phase * 1000u) / (CYCLE_PHASE_COUNT - 1u);
    uint8_t  culm      = (phase == (CYCLE_PHASE_COUNT - 1u)) ? us->culmination : 0u;

    /* Smooth rolling world scroll distance during Noon walking phases (slows down as hero tires!) */
    uint32_t scroll = 0u;
    if (is_noon) {
        uint32_t div = (phase == 1u) ? 26u : ((phase == 4u) ? 40u : 62u);
        scroll = now_ms / div;
    }

    /* 1. Non-Oppressive Atmospheric Sky Gradient (Bright High Noon, Golden Dawns, Rich Dusks!) */
    static const uint16_t SKY_TOP[CYCLE_PHASE_COUNT] = {
        RGB565(46, 64, 118),   /* 0 Dawn 1: crisp nostalgic morning indigo */
        RGB565(68, 140, 212),  /* 1 Noon 1: bright open high-noon sunlit azure! */
        RGB565(36, 30, 72),    /* 2 Dusk 1: rich twilight plum-indigo */
        RGB565(38, 52, 78),    /* 3 Dawn 2: cool misty swamp morning */
        RGB565(94, 126, 150),  /* 4 Noon 2: clear wistful overcast sage midday! */
        RGB565(34, 22, 54),    /* 5 Dusk 2: dusky mountain twilight */
        RGB565(48, 30, 46),    /* 6 Dawn 3: ash-tinted rose dawn */
        RGB565(120, 98, 116),  /* 7 Noon 3: pale crimson-grey midday (hero crystal clear!) */
        RGB565(22, 12, 34),    /* 8 Dusk 3: solemn graveyard twilight */
        RGB565(12,  5, 16),    /* 9 Final Hour: deep midnight vigil */
    };
    static const uint16_t SKY_BOT[CYCLE_PHASE_COUNT] = {
        RGB565(214, 136, 98),  /* 0 Dawn 1: warm rose-gold sunrise */
        RGB565(224, 208, 168), /* 1 Noon 1: warm sunlit golden horizon */
        RGB565(142, 74, 78),   /* 2 Dusk 1: amber-copper sunset */
        RGB565(140, 114, 108), /* 3 Dawn 2: pale dusty peach mist */
        RGB565(186, 194, 184), /* 4 Noon 2: pale misty horizon */
        RGB565(152, 68, 50),   /* 5 Dusk 2: glowing volcanic ember dusk */
        RGB565(154, 70, 64),   /* 6 Dawn 3: burning copper-crimson dawn */
        RGB565(186, 134, 132), /* 7 Noon 3: pale weeping rose horizon */
        RGB565(108, 32, 48),   /* 8 Dusk 3: smoldering wine-rose horizon */
        RGB565(98,  24, 36),   /* 9 Final Hour: crimson-ember vigil horizon */
    };

    /* Smooth arrival transition in final 15% of Noon walking phases (hero arrives at next campsite/grave!) */
    uint32_t arrive_t = 0u; /* 0..16 */
    if (is_noon && phase < (CYCLE_PHASE_COUNT - 1u)) {
        const uint32_t arr_start = (CYCLE_PHASE_MS * 85u) / 100u;
        if (in_phase_ms >= arr_start) {
            arrive_t = ((in_phase_ms - arr_start) * 16u) / (CYCLE_PHASE_MS - arr_start);
            if (arrive_t > 16u) arrive_t = 16u;
        }
    }

    /* Subtle 20% theme tint keeps Visual Themes expressive without darkening Noon! */
    uint16_t sky_hi = is_noon ? SKY_TOP[phase] : ui_blend565(SKY_TOP[phase], th->sky_top, 3u);
    uint16_t sky_lo = is_noon ? SKY_BOT[phase] : ui_blend565(SKY_BOT[phase], th->sky_bot, 3u);
    if (arrive_t > 0u && phase + 1u < CYCLE_PHASE_COUNT) {
        sky_hi = ui_blend565(sky_hi, SKY_TOP[phase + 1u], arrive_t);
        sky_lo = ui_blend565(sky_lo, SKY_BOT[phase + 1u], arrive_t);
    }
    if (culm > 0u) {
        sky_lo = ui_blend565(sky_lo, COL_AMBER, (uint32_t)culm >> 4);
    }
    for (y = 25u; y < 146u; y++) {
        uint32_t t = ((y - 25u) * 16u) / 121u;
        ui_rect(0, (int32_t)y, 240, 1, ui_blend565(sky_hi, sky_lo, t));
    }

    /* 2. Twinkling Stars (Dawn/Dusk/Final Hour) OR Soft Drifting Midday Clouds (Noon 1/2/3!) */
    if (!is_noon) {
        uint32_t star_cnt = (phase == 0u || phase == 3u || phase == 6u) ? 7u : 14u;
        for (i = 0; i < star_cnt; i++) {
            uint32_t hs = gen_hash(g->seed, 500u + i);
            int32_t sx = (int32_t)(hs % 232u) + 4 + ox;
            int32_t sy_p = 28 + (int32_t)((hs >> 8) % 58u);
            ui_star(sx, sy_p, now_ms + i * 211u, (i & 3u) == 0u ? th->lantern : th->moon);
        }
    } else {
        ui_draw_noon_clouds(phase, scroll, ox, now_ms);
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
    ui_draw_ominous_moon(mx, my, mr, moon_prog, phase, is_noon, culm, th, now_ms,
                         (int32_t)sy->peak_l + (int32_t)sy->peak_r);

    /* Crisp Phase & Cardinal Biome badge in top-right sky (dark backed at Noon for instant readability!) */
    static const char *const PHASE_BADGE[CYCLE_PHASE_COUNT] = {
        "DAWN 1", "NOON 1", "DUSK 1", "DAWN 2", "NOON 2", "DUSK 2", "DAWN 3", "NOON 3", "DUSK 3", "FINAL!"
    };
    static const char *const BIOME_BADGE[4] = { "FLDS W", "SWMP N", "PEAK S", "GRAVES" };
    uint32_t dpulse = ui_pulse16(now_ms, 4u);
    uint16_t dcol = is_noon ? COL_TEXT :
                    ((phase == 0u || phase == 3u) ? COL_AMBER :
                    ((phase == 2u || phase == 5u) ? COL_PEACH :
                    ((phase == 6u || phase == 8u) ? COL_ROSE :
                                                    ui_blend565(COL_ROSE, COL_TEXT, dpulse >> 1))));
    if (is_noon) ui_blend_rect(194 + ox, 27, 42, 19, COL_BG, 9u);
    ui_text(197 + ox, 29, PHASE_BADGE[phase], dcol, 1);
    ui_text(197 + ox, 38, us->time_speed == 0u ? "HOLD  " : BIOME_BADGE[biome],
            us->time_speed == 0u ? COL_CYAN : (is_noon ? COL_AMBER : COL_DIM), 1);

    /* 4. 4 Distinct Biomes + Rolling Noon Parallax + Always-Visible Clock Tower (Water-Free!) */
    ui_draw_biome_landscape(biome, phase, is_noon, culm, scroll, g, th, ox, now_ms);

    /* 4b. Approaching Next Campsite / Gravestone gliding in smoothly before Dusk begins! */
    if (arrive_t > 0u) {
        int32_t ax = 248 - (int32_t)((arrive_t * 116u) / 16u) + ox;
        if (phase < 7u) {
            /* Next biome's waiting campfire glows warmly as the hero walks up to it */
            ui_draw_campfire(ax, 144, phase == 1u ? 2u : 1u, 0u, now_ms);
        } else {
            /* Carved stone gravestone & candle waiting at the graveyard edge at end of Noon 3 */
            ui_rect(ax - 7, 126, 14, 18, RGB565(96, 102, 114));
            ui_rect(ax - 5, 124, 10, 2, RGB565(120, 126, 138));
            ui_rect(ax - 1, 130, 2, 8, RGB565(56, 60, 70));
            ui_rect(ax - 3, 132, 6, 2, RGB565(56, 60, 70));
            ui_halo(ax - 11, 142, 8, COL_AMBER, 6u);
            ui_rect(ax - 12, 140, 2, 4, COL_AMBER);
        }
    }

    /* 5. Polished Animated Generic Hero in Tunic (Campfires, Noon Rolling Walk, Prayer & Giving Up!) */
    ui_draw_tunic_hero(144, phase, in_phase_ms, is_noon, culm, sy, th, us, ox, now_ms);

    /* 6. Biome-Specific Ambient Motes (Noon pollen, Swamp fireflies, Volcano ash) + Day 3/Final Blood Rain! */
    if (phase >= 6u) {
        ui_draw_blood_rain(phase, is_noon, ox, now_ms);
    } else {
        uint32_t bell_boost = (uint32_t)(sy->bell_flash >> 12);
        for (i = 0; i < 12u; i++) {
            uint32_t hp  = gen_hash(g->seed, 700u + i);
            uint32_t spd = 22u + (hp & 15u);
            uint32_t t   = (now_ms / spd + (hp & 255u)) % 116u;
            int32_t  py  = 148 - (int32_t)t;
            int32_t  drift_x = (int32_t)ui_pulse16(now_ms + i * 270u, 6u) - 8;
            int32_t  px  = ui_wrap_span((int32_t)((hp >> 8) % 240u) + drift_x, scroll >> 1, 240, 0) + ox;
            uint32_t a   = 6u + (ui_pulse16(now_ms + i * 180u, 4u) >> 1) + bell_boost;
            if (a > 15u) a = 15u;
            uint16_t pcol = (biome == 0u) ? ((i & 1u) ? COL_TEXT : COL_AMBER) :
                            (biome == 1u) ? RGB565(184, 242, 118) :
                                            ((i & 1u) ? COL_PEACH : COL_AMBER);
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

/* ---- Mode 3 (SEQ): 2-Page Tight Ambient Generation Control (Arctic-Inspired) ---- */
static void ui_draw_gen(const synth_t *sy, const gen_engine_t *g, const ui_state_t *us,
                        int32_t ox, uint32_t now_ms)
{
    const ui_theme_t *th = &UI_THEMES[us->theme % THEME_COUNT];
    uint32_t i;

    /* Seed & Realm Header Card */
    int32_t sf = ui_ease_out(now_ms, us->seed_flash_ms, 220u, 16);
    ui_box(6 + ox, 29, 228, 38, COL_PANEL, sf > 0 ? th->lantern : COL_BORDER);
    ui_text(12 + ox, 34, us->gen_page == 0u ? "GEN 1/2: FLOW & MEMORY" : "GEN 2/2: FREEZE & AIR ", COL_AMBER, 1);
    ui_seed6(174 + ox, 34, g->seed, sf > 0 ? COL_TEXT : th->lantern, 1);
    ui_text(12 + ox, 50, DARK_REALMS[g->realm % REALM_COUNT].name, th->accent, 1);
    ui_text(94 + ox, 50, "ARC:", COL_DIM, 1);
    ui_text(122 + ox, 50, DIRECTOR_PHASES[g->director_phase & 3u], COL_CYAN, 1);

    /* Live Ambient Organism Visualizer (y = 72..132) */
    ui_box(6 + ox, 72, 228, 60, COL_BG, COL_BORDER);
    if (us->gen_page == 0u) {
        /* 16-slot living motif contour bars + active phrase cursor */
        uint8_t sc_cnt = AMBIENT_SCALES[g->scale % SCALE_COUNT].count;
        uint8_t cur_s  = (uint8_t)(g->tick_count & 15u);
        for (i = 0; i < MAX_LOOP_STEPS; i++) {
            int32_t bx = 14 + ox + (int32_t)i * 13;
            int32_t bh = 8 + ((int32_t)(g->turing_deg[i] % sc_cnt) * 34) / (sc_cnt > 1u ? sc_cnt - 1u : 1);
            uint16_t bc = (i == cur_s && g->playing) ? COL_TEXT :
                          (g->motif_lock ? COL_AMBER : th->accent2);
            ui_rect(bx, 126 - bh, 9, bh, bc);
        }
        ui_text(14 + ox, 76, "MOTIF CONTOUR", COL_DIM, 1);
        ui_text(136 + ox, 76, g->motif_lock ? "LOCKED" : "DRIFTING", g->motif_lock ? COL_AMBER : COL_CYAN, 1);
    } else {
        /* Ambient Freeze & Voicing Spread Envelope Graphic */
        int32_t sp_w = 18 + ((int32_t)g->spread * 86) / 100;
        int32_t hl_h = 10 + ((int32_t)g->sustain_hold * 30) / 100;
        ui_halo(120 + ox, 102, 16 + ((int32_t)g->ghost * 20) / 100,
                sy->fx.freeze ? COL_CYAN : th->accent, 7u);
        ui_box(120 - sp_w + ox, 124 - hl_h, sp_w * 2, hl_h, COL_PANEL2, COL_CYAN);
        ui_text(14 + ox, 76, "SUSTAIN & HARMONIC FIELD", COL_DIM, 1);
        ui_text(170 + ox, 76, sy->fx.freeze ? "FROZEN" : "OPEN  ", sy->fx.freeze ? COL_CYAN : COL_GREEN, 1);
    }

    /* 4 White-Key Quick Toggle Pads (K1..K4 match keyboard LEDs 1-to-1!) */
    uint8_t k_on[4] = { g->motif_lock, g->scale_lock, sy->fx.freeze, 0u };
    static const char *const KLBL[4] = { "1:LOCK", "2:SNAP", "3:FRZ ", "4:SEED" };
    static const uint16_t KCOL[4]    = { COL_AMBER, COL_VIOLET, COL_CYAN, COL_PEACH };
    for (i = 0; i < 4u; i++) {
        int32_t px = 6 + ox + (int32_t)i * 58;
        ui_box(px, 138, 54, 34, k_on[i] ? KCOL[i] : COL_PANEL, k_on[i] ? COL_TEXT : KCOL[i]);
        ui_text(px + 6, 151, KLBL[i], k_on[i] ? COL_BG : KCOL[i], 1);
    }
    ui_text(6 + ox, 178, "SEQ/EDIT:PAGE  ALGO:SEED  KEYS1-4:TOG", COL_DIM, 1);

    if (us->gen_page == 0u) {
        static const char *const G1[4] = { "DENS  ", "MEMORY", "DRIFT ", "PACE  " };
        int32_t v1[4] = { g->density, g->deja_vu, g->drift, g->pace };
        int32_t m1[4] = { 100, 100, 100, 100 };
        uint16_t c1[4] = { COL_AMBER, COL_VIOLET, COL_CYAN, COL_GREEN };
        ui_draw_knob_bar(G1, v1, m1, c1, us, now_ms);
    } else {
        static const char *const G2[4] = { "HOLD  ", "SPREAD", "GHOST ", "EVOLVE" };
        int32_t v2[4] = { g->sustain_hold, g->spread, g->ghost, g->evolve };
        int32_t m2[4] = { 100, 100, 100, 100 };
        uint16_t c2[4] = { COL_CYAN, COL_MAGENTA, COL_AMBER, COL_ROSE };
        ui_draw_knob_bar(G2, v2, m2, c2, us, now_ms);
    }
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

/* ---- Mode 5 (FX): 3-Page Abyssal FX Rack + 4 Performance FX Pads ---- */
static void ui_draw_fx(const synth_t *sy, const ui_state_t *us, int32_t ox, uint32_t now_ms)
{
    const ui_theme_t *th = &UI_THEMES[us->theme % THEME_COUNT];
    uint32_t pulse = ui_pulse16(now_ms, 4u);
    uint32_t i;

    static const char *const FX_HDR[3] = {
        "FX 1/3: CATHEDRAL SHIMMER",
        "FX 2/3: TAPE ECHO & WARMTH",
        "FX 3/3: MASTER & SPACE    "
    };
    ui_box(6 + ox, 29, 228, 22, COL_PANEL, th->accent);
    ui_text(12 + ox, 36, FX_HDR[us->fx_page % 3u], COL_TEXT, 1);

    /* Animated Visualizer per FX page (y = 56..118) */
    ui_box(6 + ox, 56, 228, 62, COL_BG, COL_BORDER);
    if (us->fx_page == 0u) {
        int32_t cr = 10 + ((int32_t)sy->fx.verb_size * 16) / 127;
        uint8_t frz = (sy->fx.freeze || (sy->fx.perf_flags & PFX_FREEZE)) ? 1u : 0u;
        ui_halo(120 + ox, 87, cr + (int32_t)(pulse >> 2), frz ? COL_CYAN : th->accent, 8u);
        ui_halo(120 + ox, 87, cr >> 1, th->lantern, 6u);
        for (i = 0; i < 8u; i++) {
            int32_t sx = 28 + ox + (int32_t)i * 26;
            int32_t sy_p = 110 - (int32_t)((now_ms / 24u + i * 11u) % 44u);
            if (sy->fx.verb_shimmer > 8u) ui_pblend(sx, sy_p, COL_CYAN, 11u);
        }
        ui_text(14 + ox, 62, frz ? "CATHEDRAL FROZEN" : "SHIMMER HALL", frz ? COL_CYAN : COL_DIM, 1);
    } else if (us->fx_page == 1u) {
        int32_t r1x = 68 + ox, r2x = 172 + ox, ry = 87;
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
        ui_text(94 + ox, 104, "ANALOG TAPE", COL_DIM, 1);
    } else {
        /* Master stereo field + dust + ducking visualizer */
        int32_t sw = 12 + ((int32_t)sy->fx.stereo_width * 84) / 127;
        ui_rect(120 - sw + ox, 84, sw * 2, 6, th->accent2);
        ui_rect(120 + ox, 70, 1, 34, COL_BORDER);
        ui_text(14 + ox, 62, "STEREO FIELD & CLARITY", COL_DIM, 1);
        ui_text(14 + ox, 102, "TILT:", COL_DIM, 1);
        ui_text(46 + ox, 102, sy->fx.master_filt < 60u ? "DARK LP" : (sy->fx.master_filt > 68u ? "AIRY HP" : "NEUTRAL"), COL_AMBER, 1);
    }

    /* 4 Live Performance FX Pads (White Keys 1..4; White Key 5 = Latch Mode!) */
    static const char *const PLBL[4] = { "FREEZE", "SUBMRG", "SHIM+ ", "DROP  " };
    static const uint16_t PCOL[4]    = { COL_CYAN, COL_VIOLET, COL_AMBER, COL_ROSE };
    ui_text(8 + ox, 124, us->pfx_latch_mode ? "W-KEYS 1-4: LIVE FX (LATCH)" : "W-KEYS 1-4: LIVE FX (HOLD) ", COL_DIM, 1);
    for (i = 0; i < 4u; i++) {
        int32_t px = 6 + ox + (int32_t)i * 58;
        uint8_t on = ((sy->fx.perf_flags & (1u << i)) != 0u) || (i == 0u && sy->fx.freeze);
        ui_box(px, 136, 54, 34, on ? PCOL[i] : COL_PANEL, on ? COL_TEXT : PCOL[i]);
        ui_text(px + 6, 149, PLBL[i], on ? COL_BG : PCOL[i], 1);
    }
    ui_text(6 + ox, 179, "FX/EDIT:PAGE  W-KEY5:HOLD/LATCH", COL_DIM, 1);

    if (us->fx_page == 0u) {
        static const char *const F1[4] = { "V-SIZE", "SHIMMR", "DARKNS", "V-MIX " };
        int32_t v1[4] = { sy->fx.verb_size, sy->fx.verb_shimmer, sy->fx.verb_damp, sy->fx.verb_mix };
        int32_t m1[4] = { 127, 127, 127, 127 };
        uint16_t c1[4] = { COL_VIOLET, COL_CYAN, COL_ROSE, COL_AMBER };
        ui_draw_knob_bar(F1, v1, m1, c1, us, now_ms);
    } else if (us->fx_page == 1u) {
        static const char *const F2[4] = { "DLY TM", "DLY FB", "WOW   ", "WARMTH" };
        int32_t v2[4] = { sy->fx.dly_time, sy->fx.dly_fb, sy->fx.tape_wow, sy->fx.tape_drive };
        int32_t m2[4] = { 127, 127, 127, 127 };
        uint16_t c2[4] = { COL_CYAN, COL_MAGENTA, COL_AMBER, COL_PEACH };
        ui_draw_knob_bar(F2, v2, m2, c2, us, now_ms);
    } else {
        static const char *const F3[4] = { "M-TILT", "WIDTH ", "DUST  ", "DUCK  " };
        int32_t v3[4] = { sy->fx.master_filt, sy->fx.stereo_width, sy->fx.tape_dust, sy->fx.tail_duck };
        int32_t m3[4] = { 127, 127, 127, 127 };
        uint16_t c3[4] = { COL_GREEN, COL_CYAN, COL_AMBER, COL_VIOLET };
        ui_draw_knob_bar(F3, v3, m3, c3, us, now_ms);
    }
}

/* ---- Mode 6 (GLO): 3-Page Global Freq, Mix/Vibe & Settings (Boot Intro Toggle!) ---- */
static void ui_draw_custom(const synth_t *sy, const gen_engine_t *g, const ui_state_t *us,
                           int32_t ox, uint32_t now_ms)
{
    const ui_theme_t *th = &UI_THEMES[us->theme % THEME_COUNT];
    uint32_t i;

    static const char *const GHDR[3] = {
        "GLO 1/3: INSTRUMENT FREQ",
        "GLO 2/3: MIX, THEME & LEDS",
        "GLO 3/3: SYSTEM SETTINGS  "
    };
    ui_text(8 + ox, 29, GHDR[us->custom_page % 3u], us->custom_page == 2u ? COL_GREEN : COL_AMBER, 1);

    if (us->custom_page < 2u) {
        /* 4-Stem Animated Faders (Page 1: Global Instrument Freq; Page 2: Mix Level) */
        for (i = 0; i < LAY_COUNT; i++) {
            int32_t x = 10 + ox + (int32_t)i * 56;
            uint8_t sel = (g->active_layer == i);
            ui_box(x, 42, 50, 86, COL_PANEL, (us->custom_page == 0u || sel) ? LAYER_COLS[i] : COL_BORDER);
            ui_text(x + 12, 46, LAYER_NAMES[i], LAYER_COLS[i], 1);

            int32_t val = (us->custom_page == 0u) ? (int32_t)g->lay_freq[i] : (int32_t)sy->lay[i].level;
            int32_t vmax = (us->custom_page == 0u) ? 100 : 127;
            int32_t fh = (val * 48) / vmax;
            ui_rect(x + 16, 58, 18, 48, COL_BG);
            if (fh > 0) {
                uint16_t fc = (sy->lay[i].mute || g->lay_freq[i] == 0u) ? COL_DIM : LAYER_COLS[i];
                ui_rect(x + 16, 58 + 48 - fh, 18, fh, fc);
                ui_rect(x + 14, 58 + 48 - fh, 22, 3, sy->lay[i].mute ? COL_BORDER : COL_TEXT);
                if (!sy->lay[i].mute && sy->lay_meter[i] > 4u) {
                    int32_t ah = ((int32_t)sy->lay_meter[i] * fh) / 127;
                    if (ah > 2) ui_rect(x + 22, 58 + 48 - ah, 6, ah, ui_blend565(fc, COL_TEXT, 8u));
                }
            }
            uint8_t silent = (sy->lay[i].mute || g->lay_freq[i] == 0u) ? 1u : 0u;
            ui_rect(x + 6, 111, 38, 12, sy->lay[i].mute ? COL_ROSE : (silent ? COL_DIM : COL_GREEN));
            ui_text(x + 12, 114, sy->lay[i].mute ? "MUTE" : (silent ? " 0% " : " ON "), COL_BG, 1);
        }

        /* Customization Summary + Key Legend */
        ui_box(8 + ox, 134, 224, 40, COL_PANEL2, th->accent);
        ui_text(14 + ox, 140, "THEME:", COL_DIM, 1);
        ui_text(54 + ox, 140, th->name, th->lantern, 1);
        ui_text(122 + ox, 140, "LEDS:", COL_DIM, 1);
        ui_text(156 + ox, 140, LED_MODE_NAMES[us->led_mode % LED_COUNT], th->accent2, 1);
        ui_text(14 + ox, 156, "K1-4:MUTE  K5-8:SOLO  HOLD GLO:RST", COL_DIM, 1);
    } else {
        /* Page 3: SYSTEM SETTINGS (Boot Intro ON/OFF, Auto-Play, Scale Snap, Time Speed, Hardware Info) */
        ui_box(8 + ox, 44, 224, 84, COL_PANEL, COL_BORDER);
        ui_text(16 + ox, 52, "BOOT INTRO ANIM:", COL_TEXT, 1);
        ui_text(148 + ox, 52, us->intro_disabled ? "OFF (SKIP)" : "ON (PLAY) ",
                us->intro_disabled ? COL_ROSE : COL_GREEN, 1);
        ui_text(16 + ox, 70, "AUTO-PLAY BOOT :", COL_TEXT, 1);
        ui_text(148 + ox, 70, us->auto_play ? "ON        " : "OFF       ",
                us->auto_play ? COL_GREEN : COL_DIM, 1);
        ui_text(16 + ox, 88, "KEY SEED SNAP  :", COL_TEXT, 1);
        ui_text(148 + ox, 88, g->scale_lock ? "SCALE     " : "FREE      ",
                g->scale_lock ? COL_VIOLET : COL_CYAN, 1);
        ui_text(16 + ox, 106, "TIME PACING    :", COL_TEXT, 1);
        ui_text(148 + ox, 106, TIME_SPEED_NAMES[us->time_speed % TIME_SPEED_COUNT], COL_AMBER, 1);

        /* Hardware Diagnostics Strip */
        ui_box(8 + ox, 134, 224, 40, COL_PANEL2, th->accent2);
        const char *fl = (us->flash_jedec == FL_JEDEC_UC25HQ80) ? "UC25HQ80" :
                         (us->flash_jedec == FL_JEDEC_PUYA_P25Q80) ? "P25Q80  " : "RAM ONLY";
        ui_text(16 + ox, 141, "DUSK & DAWN v" DUSKDAWN_VER, COL_TEXT, 1);
        ui_text(146 + ox, 141, fl, us->flash_ok ? COL_GREEN : COL_ROSE, 1);
        ui_text(16 + ox, 157, "BATTERY:", COL_DIM, 1);
        ui_num(70 + ox, 157, us->batt_valid ? us->batt_pct : 100, COL_GREEN, 1);
        ui_text(94 + ox, 157, "%", COL_DIM, 1);
        ui_text(114 + ox, 157, "HOLD GLO: NEW DAY 1", COL_AMBER, 1);
    }

    ui_text(6 + ox, 180, "GLO/EDIT:PAGE  SAVE:COMMIT SETTINGS", COL_DIM, 1);

    if (us->custom_page == 0u) {
        static const char *const FLBL[4] = { "DRON F", "SHAD F", "BELL F", "ATMO F" };
        int32_t fval[4] = { g->lay_freq[0], g->lay_freq[1], g->lay_freq[2], g->lay_freq[3] };
        int32_t fmax[4] = { 100, 100, 100, 100 };
        uint16_t fcol[4] = { LAYER_COLS[0], LAYER_COLS[1], LAYER_COLS[2], LAYER_COLS[3] };
        ui_draw_knob_bar(FLBL, fval, fmax, fcol, us, now_ms);
    } else if (us->custom_page == 1u) {
        static const char *const CLBL[4] = { "LEVEL ", "THEME ", "LEDS  ", "ROOT  " };
        int32_t cval[4] = { sy->lay[g->active_layer].level, us->theme, us->led_mode, g->root };
        int32_t cmax[4] = { 127, THEME_COUNT - 1, LED_COUNT - 1, 11 };
        uint16_t ccol[4] = { LAYER_COLS[g->active_layer % LAY_COUNT], th->lantern, th->accent2, COL_MAGENTA };
        ui_draw_knob_bar(CLBL, cval, cmax, ccol, us, now_ms);
    } else {
        static const char *const SLBL[4] = { "INTRO ", "AUTO  ", "SNAP  ", "TIME  " };
        int32_t sval[4] = { us->intro_disabled ? 0 : 1, us->auto_play, g->scale_lock, us->time_speed };
        int32_t smax[4] = { 1, 1, 1, TIME_SPEED_COUNT - 1 };
        uint16_t scol[4] = { COL_GREEN, COL_AMBER, COL_VIOLET, COL_CYAN };
        ui_draw_knob_bar(SLBL, sval, smax, scol, us, now_ms);
    }
}

/* ---- Mode 7 (SAVE): Flash Commit + Auto-Archived Past-Dawn Worlds Browser ---- */
static void ui_draw_save(const synth_t *sy, const gen_engine_t *g, const ui_state_t *us,
                         int32_t ox, uint32_t now_ms)
{
    const ui_theme_t *th = &UI_THEMES[us->theme % THEME_COUNT];
    uint32_t i;
    (void)sy;

    /* Top Action Banner: Press SAVE again to commit current world & archive to flash */
    ui_box(6 + ox, 29, 228, 30, COL_PANEL2, COL_GREEN);
    ui_text(14 + ox, 34, "PRESS [SAVE] AGAIN TO WRITE FLASH", COL_GREEN, 1);
    ui_text(14 + ox, 46, "NOW:", COL_DIM, 1);
    ui_text(42 + ox, 46, DARK_REALMS[g->realm % REALM_COUNT].name, COL_TEXT, 1);
    ui_seed6(116 + ox, 46, g->seed, th->lantern, 1);

    /* Past-Dawn Auto-Archived Worlds (6 slots, newest at top) */
    ui_text(8 + ox, 63, "PAST DAWNS ARCHIVE (K1-6 / EDIT:LOAD)", COL_AMBER, 1);
    for (i = 0; i < SAVE_ARCHIVE_COUNT; i++) {
        int32_t ry = 74 + (int32_t)i * 18;
        uint8_t idx = store_archive_slot_idx((uint8_t)i);
        const save_archive_t *a = &g_archive[idx];
        uint8_t sel = (us->save_sel == i);
        ui_box(6 + ox, ry, 228, 16, sel ? COL_PANEL2 : COL_PANEL, sel ? th->lantern : COL_BORDER);
        ui_num(11 + ox, ry + 4, (int32_t)(i + 1u), sel ? th->lantern : COL_DIM, 1);
        if (a->valid) {
            ui_seed6(24 + ox, ry + 4, a->seed, sel ? COL_TEXT : COL_AMBER, 1);
            ui_text(74 + ox, ry + 4, DARK_REALMS[a->realm % REALM_COUNT].name, sel ? COL_TEXT : COL_DIM, 1);
            ui_text(150 + ox, ry + 4, NOTE_NAMES[a->root % 12u], COL_CYAN, 1);
            ui_text(166 + ox, ry + 4, AMBIENT_SCALES[a->scale % SCALE_COUNT].short_name, COL_DIM, 1);
        } else {
            ui_text(28 + ox, ry + 4, "--- EMPTY PAST DAWN ---", COL_DIM, 1);
        }
    }

    ui_text(6 + ox, 184, "SAVE:WRITE  EDIT/K1-6:LOAD  HOME:BACK", COL_DIM, 1);

    static const char *const SVL[4] = { "SLOT  ", "ARCHIV", "FLASH ", "HOME  " };
    int32_t svv[4] = { (int32_t)us->save_sel + 1, (int32_t)store_archive_count(), us->flash_ok ? 1 : 0, 0 };
    int32_t svm[4] = { SAVE_ARCHIVE_COUNT, SAVE_ARCHIVE_COUNT, 1, 1 };
    uint16_t svc[4] = { th->lantern, COL_CYAN, COL_GREEN, COL_DIM };
    ui_draw_knob_bar(SVL, svv, svm, svc, us, now_ms);
}

/* ---- Master Frame Renderer ---- */
static void ui_render_frame(const synth_t *sy, const gen_engine_t *g,
                            const ui_state_t *us, uint32_t now_ms)
{
    if (us->mode == MODE_SPLASH) {
        ui_draw_splash(us, now_ms);
        return;
    }
    if (us->mode == MODE_INTRO) {
        ui_draw_intro(us, now_ms);
        return;
    }

    int32_t ox = ui_ease_out(now_ms, us->mode_anim_ms, 150u, us->mode_anim_dir >= 0 ? 22 : -22);

    ui_clear(COL_BG);

    if (us->mode == MODE_WORLD)       ui_draw_world(sy, g, us, ox, now_ms);
    else if (us->mode == MODE_GEN)    ui_draw_gen(sy, g, us, ox, now_ms);
    else if (us->mode == MODE_SOUND)  ui_draw_sound(sy, g, us, ox, now_ms);
    else if (us->mode == MODE_FX)     ui_draw_fx(sy, us, ox, now_ms);
    else if (us->mode == MODE_SAVE)   ui_draw_save(sy, g, us, ox, now_ms);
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
