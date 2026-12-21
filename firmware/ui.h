/* SPDX-License-Identifier: MPL-2.0
 * Dusk & Dawn — 240x240 IPS Display Renderer (RGB565) with Lightweight Menu Animations
 *
 * All animations use pure 32-bit integer arithmetic (zero float, zero heap, zero 64-bit mul)
 * inside the existing 30 FPS framebuffer blit so audio DSP performance is 100% untouched.
 *
 * Includes:
 *   - Animated Dusk & Dawn sunrise-to-twilight boot splash with twinkling stars & scrolling grid
 *   - Boot Beginner vs Advanced selector with gliding highlight rail & pulsing cursor
 *   - Smooth quadratic ease-out screen transitions, glowing header accent & beat pulse
 *   - JAM view with peak-hold stereo VU meters, playhead trail, patch/scale flash & knob feedback
 *   - 16-Step Sequencer with gliding track rail, playhead halo & step-toggle pop flash
 *   - 3-Step Sequencer Tutorial with smooth progress glide, pulsing targets & completion sparkles
 *   - Mixer view with live channel activity shimmer & ping-pong tape delay echo visualizer
 *   - Slide-up floating toasts with remaining-time drain bar
 */
#pragma once
#include <stdint.h>
#include "nocturne_config.h"
#include "ui_font.h"
#include "synth.h"
#include "sequencer.h"
#include "coach.h"

#define UI_W 240u
#define UI_H 240u

#define RGB565(r, g, b) ((uint16_t)((((uint32_t)(r) & 0xF8u) << 8) | (((uint32_t)(g) & 0xFCu) << 3) | ((uint32_t)(b) >> 3)))

/* ---- Dusk & Dawn Color Palette (Twilight Violet + Dawn Amber/Rose) ---- */
enum {
    COL_BG       = RGB565(10,   7,  20),  /* Deep dusk obsidian */
    COL_PANEL    = RGB565(22,  16,  42),  /* Velvet twilight card */
    COL_PANEL2   = RGB565(34,  24,  62),  /* Elevated plum card */
    COL_BORDER   = RGB565(66,  46, 114),  /* Soft ultraviolet hairline */
    COL_TEXT     = RGB565(244, 240, 255), /* Crisp moonlight white */
    COL_DIM      = RGB565(138, 124, 174), /* Muted lavender */
    COL_MAGENTA  = RGB565(217,  70, 239), /* Dusk neon magenta (#D946EF) */
    COL_VIOLET   = RGB565(168,  85, 247), /* Twilight violet */
    COL_CYAN     = RGB565(34,  211, 238), /* Horizon cyan */
    COL_ROSE     = RGB565(244,  63,  94), /* Dawn crimson rose */
    COL_AMBER    = RGB565(251, 191,  36), /* Dawn sunlight gold */
    COL_PEACH    = RGB565(251, 146,  60), /* Sunrise warm orange */
    COL_GREEN    = RGB565(52,  211, 153), /* Mint emerald confirm */
    COL_KEY_W    = RGB565(218, 212, 236), /* Scale white key */
    COL_KEY_B    = RGB565(28,   20,  50), /* Black key */
    COL_KEY_DIM  = RGB565(54,   42,  84), /* Out-of-scale muted key */
};

static const uint16_t TRACK_COLS[TRK_COUNT] = {
    COL_ROSE,    /* TRK_DRUM  */
    COL_AMBER,   /* TRK_BASS  */
    COL_VIOLET,  /* TRK_CHORD */
    COL_CYAN     /* TRK_LEAD  */
};

/* Full 240x240 RGB565 framebuffer in .pool SRAM (115,200 bytes) */
static uint16_t ui_fb[UI_W * UI_H] NOCT_POOL;

/* ---- Lightweight Integer Animation Helpers (0 float, 0 64-bit mul) ---- */

/* Fast RGB565 blend: t in 0..16 (0 = color a, 16 = color b) */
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

/* Zero-division 0..16 triangle breathing wave (shift=5 -> 1024 ms, shift=4 -> 512 ms) */
static uint32_t ui_pulse16(uint32_t now_ms, uint32_t shift)
{
    uint32_t mask = (1u << (shift + 5u)) - 1u;
    uint32_t half = 1u << (shift + 4u);
    uint32_t ph   = now_ms & mask;
    if (ph >= half) ph = (mask + 1u) - ph;
    return ph >> shift;
}

/* Snappy quadratic ease-out offset: max_px at dt=0 -> 0 at dt>=dur_ms (dur_ms <= 250) */
static int32_t ui_ease_out(uint32_t now_ms, uint32_t start_ms, uint32_t dur_ms, int32_t max_px)
{
    if (start_ms == 0u || dur_ms == 0u) return 0;
    int32_t diff = (int32_t)(now_ms - start_ms);
    if (diff < 0 || (uint32_t)diff >= dur_ms) return 0;
    uint32_t rem = dur_ms - (uint32_t)diff;
    int32_t num  = (int32_t)(rem * rem) * max_px;
    return num / (int32_t)(dur_ms * dur_ms);
}

/* Smooth integer step toward target (moves ~halfway per frame at 30 FPS) */
static int32_t ui_lerp_step(int32_t cur, int32_t tgt)
{
    int32_t d = tgt - cur;
    if (d == 0) return tgt;
    if (d > -2 && d < 2) return tgt;
    return cur + (d / 2);
}

/* ---- Core 2D Drawing Primitives ---- */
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
    int32_t dy, dx;
    int32_t r2 = r * r;
    for (dy = -r; dy <= r; dy++) {
        for (dx = -r; dx <= r; dx++) {
            if (dx * dx + dy * dy <= r2)
                ui_pset(cx + dx, cy + dy, col);
        }
    }
}

/* Lightweight twinkling 4-point star sparkle (5 pixels max) */
static void ui_star(int32_t x, int32_t y, uint32_t phase, uint16_t col)
{
    uint32_t b = ui_pulse16(phase, 4u); /* 0..16 */
    uint16_t core = ui_blend565(COL_BG, col, b);
    ui_pset(x, y, core);
    if (b >= 11u) {
        uint16_t arm = ui_blend565(COL_BG, col, b >> 1);
        ui_pset(x - 1, y, arm);
        ui_pset(x + 1, y, arm);
        ui_pset(x, y - 1, arm);
        ui_pset(x, y + 1, arm);
    }
}

static void ui_char(int32_t x, int32_t y, char ch, uint16_t col, uint32_t scale)
{
    const uint8_t *g;
    if (ch == 'b') {
        g = GLYPH_FLAT_B;
    } else if (ch == 'm') {
        g = GLYPH_MINOR_M;
    } else {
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

/* ---- Shared UI State ---- */
typedef struct {
    uint8_t  mode;
    uint8_t  experience;        /* EXP_BEGINNER or EXP_ADVANCED */
    uint8_t  welcome_choice;    /* 0 = Beginner highlighted, 1 = Advanced highlighted */
    uint8_t  drum_lane;
    uint8_t  flash_ok;
    uint32_t flash_jedec;
    uint8_t  usb_connected;
    uint32_t splash_start_ms;
    uint32_t scale_flash_until; /* illuminates scale notes cleanly when swapping scales */
    uint32_t guide_chord_mask;  /* companion triad keys lit when holding a chord root in Beginner */
    /* Lightweight menu animation triggers */
    uint32_t mode_anim_ms;      /* timestamp of last screen switch */
    int8_t   mode_anim_dir;     /* +1 slide from right, -1 slide from left */
    uint32_t patch_anim_ms;     /* timestamp of last patch/pattern change */
    uint32_t knob_anim_ms[4];   /* timestamp of last KNOB 1..4 turn */
    uint32_t step_flash_ms;     /* timestamp of last SEQ step toggle */
    uint8_t  step_flash_idx;    /* step 0..15 flashed */
    char     last_chord[10];
    char     last_note[8];
    char     toast[30];
    uint32_t toast_start_ms;
    uint32_t toast_until;
    uint16_t toast_col;
} ui_state_t;

/* Smoothly interpolated frame-to-frame animation state (lives in .bss, ~24 bytes) */
typedef struct {
    uint8_t init;
    int32_t welcome_bar_y;
    int32_t seq_bar_y;
    int32_t tutor_prog_px;
    int32_t vu_hold_l;
    int32_t vu_hold_r;
} ui_anim_t;

static ui_state_t g_ui;
static ui_anim_t  g_ui_anim;

static void ui_anim_reset(void)
{
    g_ui_anim.init          = 1;
    g_ui_anim.welcome_bar_y = 62;
    g_ui_anim.seq_bar_y     = 58;
    g_ui_anim.tutor_prog_px = 0;
    g_ui_anim.vu_hold_l     = 0;
    g_ui_anim.vu_hold_r     = 0;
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
    g_ui.toast[i] = '\0';
    g_ui.toast_col      = col;
    g_ui.toast_start_ms = now_ms ? now_ms : 1u;
    g_ui.toast_until    = now_ms + dur_ms;
}

/* ---- Mode 0: Animated Dusk & Dawn Startup Splash ---- */
static void ui_draw_splash(const ui_state_t *us, uint32_t now_ms)
{
    uint32_t elapsed = now_ms - us->splash_start_ms;
    uint32_t prog = elapsed > 1400u ? 1400u : elapsed; /* 0..1400 ms */
    uint32_t y;

    /* Twilight-to-Dawn sky gradient (y = 0..136) */
    for (y = 0; y < 136u; y++) {
        uint32_t r = 14u + (y * 92u) / 136u;
        uint32_t g = 8u  + (y * 28u) / 136u;
        uint32_t b = 36u + ((136u - y) * 52u) / 136u;
        ui_rect(0, (int32_t)y, 240, 1, RGB565(r, g, b));
    }

    /* Subtle twinkling dusk stars in upper twilight sky */
    static const uint8_t STAR_XY[8][2] = {
        {18, 16}, {56, 76}, {192, 68}, {222, 18},
        {34, 96}, {206, 98}, {14, 54}, {224, 52}
    };
    uint32_t i;
    for (i = 0; i < 8u; i++) {
        ui_star(STAR_XY[i][0], STAR_XY[i][1], now_ms + i * 197u, (i & 1u) ? COL_CYAN : COL_TEXT);
    }

    /* Animated Dawn Sun rising over the horizon (cy: 152 -> 108) with breathing aura */
    int32_t sun_y = 152 - (int32_t)((prog * 44u) / 1400u);
    int32_t aura_r = 41 + (int32_t)(ui_pulse16(now_ms, 4u) >> 2);
    ui_circle_fill(120, sun_y, aura_r, ui_blend565(COL_PANEL2, COL_ROSE, 6u));
    ui_circle_fill(120, sun_y, 38, COL_PEACH);
    ui_circle_fill(120, sun_y, 28, COL_AMBER);
    /* Retro synthwave horizon stripes slicing across lower sun */
    ui_rect(76, 118, 88, 3, COL_PANEL);
    ui_rect(76, 125, 88, 4, COL_PANEL);
    ui_rect(76, 132, 88, 4, COL_BG);

    /* Dusk lower horizon grid (y = 136..239) with smooth forward scrolling motion */
    ui_rect(0, 136, 240, 104, COL_BG);
    ui_rect(0, 136, 240, 2, ui_blend565(COL_MAGENTA, COL_AMBER, ui_pulse16(now_ms, 5u) >> 1));
    uint32_t scroll = (elapsed / 28u) & 15u;
    for (i = 0; i < 6u; i++) {
        int32_t gy = 140 + (int32_t)((i * 16u + scroll) * (i * 16u + scroll) / 96u);
        if (gy > 138 && gy < 238) ui_rect(0, gy, 240, 1, COL_BORDER);
    }
    for (i = 0; i < 9u; i++) {
        int32_t gx = 12 + (int32_t)i * 27;
        ui_rect(gx, 138, 1, 102, COL_PANEL2);
    }

    /* Title gently glides down into place during first 350 ms */
    int32_t title_dy = ui_ease_out(elapsed, 1u, 350u, -14);
    ui_text(30, 24 + title_dy, "DUSK & DAWN", COL_TEXT, 3);
    ui_text(66, 56 + title_dy, "DARKPOP GROOVEBOX", COL_AMBER, 1);
    ui_text(86, 174, "BY XUNEZA", COL_CYAN, 1);

    /* Loading progress bar with glowing tip */
    int32_t bw = (int32_t)((prog * 180u) / 1400u);
    ui_box(30, 196, 180, 10, COL_PANEL, COL_BORDER);
    if (bw > 0) {
        ui_rect(31, 197, bw, 8, COL_MAGENTA);
        if (bw > 4) ui_rect(31 + bw - 4, 197, 4, 8, COL_AMBER);
    }

    const char *fl = (us->flash_jedec == FL_JEDEC_UC25HQ80) ? "FLASH: UC25HQ80 OK" :
                     (us->flash_jedec == FL_JEDEC_PUYA_P25Q80) ? "FLASH: P25Q80 OK" : "FLASH: RAM MODE";
    ui_text(64, 218, fl, us->flash_ok ? COL_GREEN : COL_AMBER, 1);
}

/* ---- Mode 1: Boot Experience Picker (Beginner vs Advanced) ---- */
static void ui_draw_welcome(const ui_state_t *us, uint32_t now_ms)
{
    uint32_t pulse = ui_pulse16(now_ms, 5u); /* 0..16 smooth 1s breath */
    int32_t slide_y = ui_ease_out(now_ms, us->mode_anim_ms, 180u, 14);

    ui_clear(COL_BG);

    /* Subtle dusk twinkling stars in corners */
    ui_star(12, 46, now_ms + 80u,  COL_AMBER);
    ui_star(226, 48, now_ms + 320u, COL_CYAN);

    /* Header bar with gently sweeping dusk-to-dawn accent pip */
    ui_rect(0, 0, 240, 34, COL_PANEL);
    ui_rect(0, 34, 240, 2, COL_MAGENTA);
    int32_t shimmer_x = (int32_t)((now_ms >> 3) % 240u);
    ui_rect(shimmer_x, 34, 34, 2, COL_AMBER);
    ui_text(44, 10, "DUSK & DAWN", COL_TEXT, 2);

    ui_text(34, 44, "CHOOSE YOUR PLAY STYLE:", COL_AMBER, 1);

    /* Smoothly interpolate the active left accent rail between Beginner (62) & Advanced (136) */
    uint8_t beg = (us->welcome_choice == EXP_BEGINNER);
    uint8_t adv = (us->welcome_choice == EXP_ADVANCED);
    int32_t tgt_bar_y = beg ? 62 : 136;
    if (!g_ui_anim.init) ui_anim_reset();
    g_ui_anim.welcome_bar_y = ui_lerp_step(g_ui_anim.welcome_bar_y, tgt_bar_y);

    /* BEGINNER Card */
    uint16_t beg_brd = beg ? ui_blend565(COL_AMBER, COL_TEXT, pulse >> 2) : COL_BORDER;
    ui_box(12, 62 + slide_y, 216, 66, beg ? COL_PANEL2 : COL_PANEL, beg_brd);
    ui_text(28, 70 + slide_y, "BEGINNER", beg ? COL_AMBER : COL_TEXT, 2);
    ui_text(28, 92 + slide_y, "THEORY LEDS MATCH EACH PATCH", COL_TEXT, 1);
    ui_text(28, 105 + slide_y, "FREE PLAY (NO LOCKED KEYS!)", COL_CYAN, 1);

    /* ADVANCED Card */
    uint16_t adv_brd = adv ? ui_blend565(COL_CYAN, COL_TEXT, pulse >> 2) : COL_BORDER;
    ui_box(12, 136 + slide_y, 216, 66, adv ? COL_PANEL2 : COL_PANEL, adv_brd);
    ui_text(28, 144 + slide_y, "ADVANCED", adv ? COL_CYAN : COL_TEXT, 2);
    ui_text(28, 166 + slide_y, "CLEAN PRO GROOVEBOX VIEW", COL_TEXT, 1);
    ui_text(28, 179 + slide_y, "SCALE LEDS SHOW ON SWAP", COL_VIOLET, 1);

    /* Gliding selection accent bar + gently bobbing chevron */
    uint16_t rail_col = beg ? COL_AMBER : COL_CYAN;
    ui_rect(12, g_ui_anim.welcome_bar_y + slide_y, 6, 66, rail_col);
    int32_t chev_dx = (int32_t)(pulse >> 3); /* 0..2 px gentle horizontal bob */
    ui_char(206 + chev_dx, g_ui_anim.welcome_bar_y + 10 + slide_y, '>', rail_col, 2);

    /* Exact printed FM-1 physical controls */
    ui_rect(0, 208, 240, 32, COL_PANEL);
    ui_rect(0, 208, 240, 1, COL_BORDER);
    ui_text(14, 213, "OCT-/OCT+ OR SELECT: PICK", COL_DIM, 1);
    ui_text(24, 226, "PRESS SEL OR PLAY: START", ui_blend565(COL_GREEN, COL_TEXT, pulse >> 2), 1);
}

/* ---- Top Status Header (shared across JAM / SEQ / TUTOR / MIX) ---- */
static void ui_draw_header(const synth_t *sy, const sequencer_t *sq, const ui_state_t *us, uint32_t now_ms)
{
    static const char *const MODE_LABELS[MODE_COUNT] = { "BOOT", "MODE", "JAM", "SEQ", "TUTOR", "MIX" };
    static const uint16_t MODE_COLS[MODE_COUNT]      = { COL_AMBER, COL_AMBER, COL_MAGENTA, COL_CYAN, COL_AMBER, COL_VIOLET };
    uint32_t pulse = ui_pulse16(now_ms, 4u); /* ~512 ms subtle shimmer */

    ui_rect(0, 0, 240, 26, COL_PANEL);

    /* Animated subtle dusk-to-dawn hairline glow + transition sweep */
    uint8_t beat_hit = (sq->playing && (sq->step & 3u) == 0u) ? 1u : 0u;
    uint16_t line_col = beat_hit ? ui_blend565(COL_BORDER, TRACK_COLS[sq->active_trk % TRK_COUNT], 10u) : COL_BORDER;
    ui_rect(0, 26, 240, 1, line_col);
    int32_t tr_rem = ui_ease_out(now_ms, us->mode_anim_ms, 180u, 240);
    if (tr_rem > 0) {
        int32_t sweep_x = (us->mode_anim_dir >= 0) ? (240 - tr_rem) : tr_rem - 40;
        ui_rect(sweep_x, 25, 42, 2, MODE_COLS[us->mode % MODE_COUNT]);
    } else if (sq->playing) {
        /* Subtle 24 px dawn runner gliding smoothly along the divider */
        int32_t rx = (int32_t)((now_ms >> 3) % 240u);
        ui_rect(rx, 26, 20, 1, ui_blend565(COL_BORDER, COL_MAGENTA, 9u));
    }

    /* Mode pill (brief bright glow when mode switches) */
    uint16_t mcol = MODE_COLS[us->mode % MODE_COUNT];
    if (tr_rem > 40) mcol = ui_blend565(mcol, COL_TEXT, 6u);
    ui_rect(4, 4, 42, 18, mcol);
    ui_text(8, 9, MODE_LABELS[us->mode % MODE_COUNT], COL_BG, 1);

    /* Active track pill */
    uint8_t trk = sq->active_trk % TRK_COUNT;
    ui_box(50, 4, 36, 18, COL_PANEL2, TRACK_COLS[trk]);
    ui_text(55, 9, TRACK_NAMES[trk], TRACK_COLS[trk], 1);

    /* BPM */
    ui_num(91, 9, sq->pat[sq->cur_pat].bpm, beat_hit ? COL_AMBER : COL_TEXT, 1);

    /* Scale badge (glows on scale swap!) */
    uint8_t sc_flash = ((int32_t)(us->scale_flash_until - now_ms) > 0) ? 1u : 0u;
    ui_text(114, 9, DARK_SCALES[sq->pat[sq->cur_pat].scale % SCALE_COUNT].short_name,
            sc_flash ? ui_blend565(COL_CYAN, COL_AMBER, pulse) : COL_CYAN, 1);

    /* Beginner / Advanced pill */
    ui_box(138, 5, 25, 16, COL_BG, us->experience == EXP_BEGINNER ? COL_AMBER : COL_VIOLET);
    ui_text(142, 9, us->experience == EXP_BEGINNER ? "BEG" : "ADV",
            us->experience == EXP_BEGINNER ? COL_AMBER : COL_VIOLET, 1);

    /* Play / Rec indicator (REC pulses softly; PLY pulses on beat) */
    if (sq->recording) {
        ui_rect(167, 5, 25, 16, ui_blend565(COL_ROSE, COL_PANEL2, pulse >> 2));
        ui_text(171, 9, "REC", COL_TEXT, 1);
    } else if (sq->playing) {
        ui_rect(167, 5, 25, 16, beat_hit ? ui_blend565(COL_GREEN, COL_TEXT, 5u) : COL_GREEN);
        ui_text(171, 9, "PLY", COL_BG, 1);
    } else {
        ui_box(167, 5, 25, 16, COL_BG, COL_BORDER);
        ui_text(171, 9, "STP", COL_DIM, 1);
    }

    /* Flash chip + USB badge */
    const char *fl_tag = (us->flash_jedec == FL_JEDEC_UC25HQ80) ? "UC25" :
                         (us->flash_jedec == FL_JEDEC_PUYA_P25Q80) ? "P25Q" : "RAM!";
    ui_text(196, 9, fl_tag, us->flash_ok ? COL_GREEN : COL_ROSE, 1);
    ui_rect(228, 9, 8, 8, us->usb_connected ? COL_CYAN : COL_BORDER);
    (void)sy;
}

/* Bottom 4-Knob HUD (KNOB 1..4) with tactile turn-flash feedback! */
static void ui_draw_knobs(const synth_t *sy, const ui_state_t *us, uint8_t trk,
                          uint8_t highlight_knob, uint32_t now_ms)
{
    static const char *const KNOB_LBL[4] = { "CUTOFF", "FM/RES", "DECAY ", "DELAY " };
    static const char *const DRUM_LBL[4] = { "TONE  ", "PUNCH ", "DECAY ", "DELAY " };
    const char *const *lbls = (trk == TRK_DRUM) ? DRUM_LBL : KNOB_LBL;
    const track_params_t *tp = &sy->trk[trk % TRK_COUNT];
    uint8_t vals[4] = { tp->cutoff, tp->fm_reso, tp->decay, tp->delay_send };
    uint32_t pulse = ui_pulse16(now_ms, 4u);
    uint32_t i;

    ui_rect(0, 193, 240, 1, COL_BORDER);
    ui_rect(0, 194, 240, 46, COL_PANEL);

    for (i = 0; i < 4u; i++) {
        int32_t x = 4 + (int32_t)i * 59;
        uint8_t is_tgt = (highlight_knob == (uint8_t)(i + 1u)) ? 1u : 0u;
        int32_t k_glow = ui_ease_out(now_ms, us->knob_anim_ms[i], 240u, 16); /* 16->0 flash on turn */

        uint16_t base_acc = is_tgt ? COL_AMBER : TRACK_COLS[trk % TRK_COUNT];
        uint16_t acc = (k_glow > 0) ? ui_blend565(base_acc, COL_TEXT, (uint32_t)k_glow >> 1) : base_acc;
        uint16_t brd = COL_BORDER;
        if (is_tgt) brd = ui_blend565(COL_AMBER, COL_TEXT, pulse >> 2);
        else if (k_glow > 0) brd = ui_blend565(COL_BORDER, base_acc, (uint32_t)k_glow);

        ui_box(x, 198, 55, 38, (k_glow > 6) ? COL_PANEL2 : COL_BG, brd);
        ui_text(x + 4, 202, lbls[i], (is_tgt || k_glow > 4) ? acc : COL_DIM, 1);
        int32_t bw = ((int32_t)vals[i] * 47) / 127;
        ui_rect(x + 4, 213, 47, 8, COL_PANEL2);
        if (bw > 0) {
            ui_rect(x + 4, 213, bw, 8, acc);
            if (bw >= 3) ui_rect(x + 4 + bw - 2, 213, 2, 8, COL_TEXT); /* crisp level cap */
        }
        ui_num(x + 4, 224, vals[i], COL_TEXT, 1);
    }
}

/* Visual 27-Key Keyboard mirroring Patch-Role + Music-Theory LEDs! */
static void ui_draw_keyboard(int32_t ox, int32_t y, uint8_t scale, uint8_t cat, uint8_t is_beg,
                             uint32_t held_mask, uint32_t target_mask, uint8_t scale_flash,
                             uint32_t now_ms)
{
    int32_t kw = 14, x0 = 8 + ox;
    uint32_t pulse = ui_pulse16(now_ms, 4u);
    uint32_t i;

    /* 16 White Keys */
    for (i = 0; i < 16u; i++) {
        uint8_t k    = WHITE_KEY_IDX[i];
        uint8_t midi = (uint8_t)(KEY_MIDI_BASE + k);
        uint8_t lv   = theory_key_led_level(scale, cat, midi, is_beg);
        uint16_t col = (lv == 0u) ? COL_KEY_DIM : (lv >= 2u ? COL_AMBER : COL_KEY_W);
        if (scale_flash && scale_contains(scale, midi)) {
            col = scale_is_root(scale, midi)
                  ? ui_blend565(COL_AMBER, COL_TEXT, pulse >> 1)
                  : ui_blend565(COL_CYAN, COL_KEY_W, pulse >> 2);
        }
        if (target_mask & (1u << k)) col = ui_blend565(COL_PEACH, COL_TEXT, pulse >> 2);
        if (held_mask   & (1u << k)) col = COL_MAGENTA;
        ui_box(x0 + (int32_t)i * kw, y, kw - 1, 34, col, COL_BG);
    }

    /* 11 Black Keys */
    static const uint8_t BK_KEY[11] = { 1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25 };
    static const uint8_t BK_POS[11] = { 0, 1, 2, 4,  5,  7,  8,  9, 11, 12, 14 };
    for (i = 0; i < 11u; i++) {
        uint8_t k    = BK_KEY[i];
        uint8_t midi = (uint8_t)(KEY_MIDI_BASE + k);
        uint8_t lv   = theory_key_led_level(scale, cat, midi, is_beg);
        uint16_t col = (lv == 0u) ? COL_KEY_B : (lv >= 2u ? COL_AMBER : COL_VIOLET);
        if (scale_flash && scale_contains(scale, midi)) {
            col = scale_is_root(scale, midi)
                  ? ui_blend565(COL_AMBER, COL_TEXT, pulse >> 1)
                  : ui_blend565(COL_CYAN, COL_VIOLET, pulse >> 2);
        }
        if (target_mask & (1u << k)) col = ui_blend565(COL_PEACH, COL_TEXT, pulse >> 2);
        if (held_mask   & (1u << k)) col = COL_CYAN;
        int32_t bx = x0 + (int32_t)BK_POS[i] * kw + kw - 5;
        ui_box(bx, y, 9, 20, col, COL_BG);
    }
}

/* ---- Mode 2: JAM Screen ---- */
static void ui_draw_jam(const synth_t *sy, const sequencer_t *sq, const ui_state_t *us,
                        int32_t ox, uint32_t now_ms)
{
    uint8_t trk = sq->active_trk % TRK_COUNT;
    const pattern_t *pt = &sq->pat[sq->cur_pat];
    const darkpop_preset_t *pr = synth_cur_preset(sy, trk);

    /* Top Patch + Category + Assist banner (flashes smoothly on patch swap!) */
    int32_t p_glow = ui_ease_out(now_ms, us->patch_anim_ms, 220u, 16);
    uint16_t card_brd = (p_glow > 0) ? ui_blend565(COL_BORDER, TRACK_COLS[trk], (uint32_t)p_glow) : COL_BORDER;
    ui_box(6 + ox, 31, 228, 38, COL_PANEL, card_brd);
    if (p_glow > 2) {
        /* Subtle glowing accent sweep across top edge of patch card */
        int32_t sw = 226 - (p_glow * 12);
        if (sw < 0) sw = 0;
        ui_rect(7 + ox + sw, 31, 28, 2, TRACK_COLS[trk]);
    }

    /* Category pill ([SUB], [BAS], [PAD], [SYN], [PLK], [LED], [DRM]) */
    ui_rect(10 + ox, 35, 24, 13, TRACK_COLS[trk]);
    ui_text(13 + ox, 38, CAT_TAGS[pr->cat % 7u], COL_BG, 1);
    ui_text(38 + ox, 38, pr->name, COL_TEXT, 1);

    /* Patch index (e.g. 5/10) */
    ui_num(104 + ox, 38, (int32_t)(sy->trk[trk].preset + 1u), COL_DIM, 1);
    ui_text(116 + ox, 38, "/10", COL_DIM, 1);

    /* Assist pills on right */
    ui_box(144 + ox, 35, 42, 13, sq->scale_lock ? COL_VIOLET : COL_BG, COL_BORDER);
    ui_text(147 + ox, 38, sq->scale_lock ? "LCK:ON" : "FREE  ", COL_TEXT, 1);

    ui_box(190 + ox, 35, 40, 13, (sq->arp_mode || sq->chord_assist) ? COL_CYAN : COL_BG, COL_BORDER);
    if (trk == TRK_CHORD && sq->chord_assist)
        ui_text(194 + ox, 38, "1F-CH", COL_BG, 1);
    else
        ui_text(194 + ox, 38, ARP_NAMES[sq->arp_mode % ARP_COUNT], sq->arp_mode ? COL_BG : COL_DIM, 1);

    /* Second line: Beginner patch theory hint OR live note/chord + pattern name */
    if (us->experience == EXP_BEGINNER && !us->last_note[0]) {
        ui_text(10 + ox, 54, CAT_HINTS[pr->cat % 7u], COL_AMBER, 1);
    } else {
        ui_text(10 + ox, 54, pt->name, COL_MAGENTA, 1);
        ui_text(88 + ox, 54, "NOTE:", COL_DIM, 1);
        ui_text(120 + ox, 54, us->last_note[0] ? us->last_note : "--", COL_CYAN, 1);
        ui_text(158 + ox, 54, us->last_chord[0] ? us->last_chord : DARK_SCALES[pt->scale].name, COL_AMBER, 1);
    }

    /* Live Oscilloscope + Smooth Peak-Hold Stereo VU Meters */
    ui_box(6 + ox, 74, 228, 54, COL_BG, COL_BORDER);
    ui_rect(8 + ox, 101, 224, 1, COL_PANEL2);
    uint32_t i;
    int32_t prev_y = 101;
    for (i = 0; i < SCOPE_LEN; i++) {
        int32_t s = sy->scope[i];
        int32_t py = 101 - ((s * 21) >> 15);
        if (py < 78) py = 78;
        if (py > 124) py = 124;
        int32_t px = 12 + ox + (int32_t)i * 3;
        int32_t y0 = prev_y < py ? prev_y : py;
        int32_t y1 = prev_y > py ? prev_y : py;
        ui_rect(px, y0, 2, y1 - y0 + 2, TRACK_COLS[trk]);
        prev_y = py;
    }
    int32_t ml = ((int32_t)sy->peak_l * 44) >> 15;
    int32_t mr = ((int32_t)sy->peak_r * 44) >> 15;
    if (ml > 44) ml = 44;
    if (mr > 44) mr = 44;
    if (!g_ui_anim.init) ui_anim_reset();
    if (ml >= g_ui_anim.vu_hold_l) g_ui_anim.vu_hold_l = ml;
    else if (g_ui_anim.vu_hold_l > 0) g_ui_anim.vu_hold_l--;
    if (mr >= g_ui_anim.vu_hold_r) g_ui_anim.vu_hold_r = mr;
    else if (g_ui_anim.vu_hold_r > 0) g_ui_anim.vu_hold_r--;

    ui_rect(210 + ox, 79, 8, 44, COL_PANEL2);
    ui_rect(221 + ox, 79, 8, 44, COL_PANEL2);
    if (ml > 0) ui_rect(210 + ox, 79 + 44 - ml, 8, ml, ml > 36 ? COL_ROSE : COL_MAGENTA);
    if (mr > 0) ui_rect(221 + ox, 79 + 44 - mr, 8, mr, mr > 36 ? COL_ROSE : COL_CYAN);
    /* Crisp studio peak-hold caps */
    if (g_ui_anim.vu_hold_l > 2) ui_rect(210 + ox, 79 + 44 - g_ui_anim.vu_hold_l, 8, 2, COL_AMBER);
    if (g_ui_anim.vu_hold_r > 2) ui_rect(221 + ox, 79 + 44 - g_ui_anim.vu_hold_r, 8, 2, COL_TEXT);

    /* 16-Step Mini Playhead Strip with fading twilight trail */
    uint8_t prev_step = (uint8_t)((sq->step + 15u) & 15u);
    for (i = 0; i < 16u; i++) {
        int32_t sx = 8 + ox + (int32_t)i * 14;
        uint16_t c = ((i & 3u) == 0u) ? COL_BORDER : COL_PANEL2;
        if (sq->playing && sq->step == i)      c = COL_CYAN;
        else if (sq->playing && prev_step == i) c = ui_blend565(COL_PANEL2, COL_VIOLET, 10u);
        ui_rect(sx, 133, 12, 6, c);
    }

    /* Patch-Aware Music-Theory Keyboard (flashes on scale swap!) */
    uint8_t sc_flash = ((int32_t)(us->scale_flash_until - now_ms) > 0) ? 1u : 0u;
    ui_draw_keyboard(ox, 144, pt->scale, pr->cat, us->experience == EXP_BEGINNER,
                     sq->held_keys, us->guide_chord_mask, sc_flash, now_ms);

    /* Exact printed FM-1 controls hint */
    ui_text(6 + ox, 182, "EDIT:SCALE SEL:TRK PRESETS:SND", COL_DIM, 1);

    ui_draw_knobs(sy, us, trk, 0, now_ms);
}

/* ---- Mode 3: 16-Step Sequencer Screen ---- */
static void ui_draw_seq(const synth_t *sy, const sequencer_t *sq, const ui_state_t *us,
                        int32_t ox, uint32_t now_ms)
{
    const pattern_t *pt = &sq->pat[sq->cur_pat];
    uint8_t atrk = sq->active_trk % TRK_COUNT;
    uint32_t t, s;

    if (!g_ui_anim.init) ui_anim_reset();
    g_ui_anim.seq_bar_y = ui_lerp_step(g_ui_anim.seq_bar_y, 58 + (int32_t)atrk * 29);

    int32_t p_glow = ui_ease_out(now_ms, us->patch_anim_ms, 220u, 16);
    ui_box(6 + ox, 31, 228, 22, COL_PANEL,
           p_glow > 0 ? ui_blend565(COL_BORDER, COL_MAGENTA, (uint32_t)p_glow) : COL_BORDER);
    ui_text(10 + ox, 38, "PAT:", COL_DIM, 1);
    ui_text(34 + ox, 38, pt->name, COL_MAGENTA, 1);
    if (atrk == TRK_DRUM) {
        for (t = 0; t < DRUM_LANES; t++) {
            int32_t lx = 104 + ox + (int32_t)t * 32;
            uint8_t sel = (us->drum_lane == t);
            ui_rect(lx, 34, 30, 16, sel ? COL_ROSE : COL_BG);
            ui_text(lx + 3, 39, DRUM_LANE_NAMES[t], sel ? COL_TEXT : COL_DIM, 1);
        }
    } else {
        ui_text(110 + ox, 38, "PRESETS:PATTERN", COL_CYAN, 1);
    }

    int32_t st_pop = ui_ease_out(now_ms, us->step_flash_ms, 160u, 16);
    uint8_t prev_step = (uint8_t)((sq->step + 15u) & 15u);

    for (t = 0; t < TRK_COUNT; t++) {
        int32_t ry = 58 + (int32_t)t * 29;
        uint8_t is_sel = (t == atrk);
        ui_box(4 + ox, ry, 232, 26, is_sel ? COL_PANEL2 : COL_PANEL, is_sel ? TRACK_COLS[t] : COL_BORDER);
        ui_text(10 + ox, ry + 9, TRACK_NAMES[t], sy->trk[t].mute ? COL_DIM : TRACK_COLS[t], 1);

        for (s = 0; s < SEQ_STEPS; s++) {
            int32_t cx = 36 + ox + (int32_t)s * 12 + (int32_t)(s >> 2) * 2;
            uint8_t active = 0;
            if (t == TRK_DRUM) {
                if (is_sel) active = pt->drum[us->drum_lane % DRUM_LANES][s] > 0u;
                else active = (pt->drum[0][s] | pt->drum[1][s] | pt->drum[2][s] | pt->drum[3][s]) > 0u;
            } else if (t == TRK_BASS) {
                active = pt->bass_note[s] > 0u;
            } else if (t == TRK_CHORD) {
                active = pt->chord_note[s] > 0u;
            } else {
                active = pt->lead_note[s] > 0u;
            }
            uint8_t is_cur = (sq->playing && sq->step == s);
            uint16_t cell_col = active ? TRACK_COLS[t] : ((s & 3u) == 0u ? COL_BORDER : COL_BG);
            if (!is_cur && !active && sq->playing && prev_step == s) {
                cell_col = ui_blend565(cell_col, COL_CYAN, 3u); /* soft trailing column shimmer */
            }
            if (is_cur) cell_col = active ? COL_TEXT : COL_CYAN;
            if (is_sel && st_pop > 0 && us->step_flash_idx == s) {
                cell_col = ui_blend565(cell_col, COL_TEXT, (uint32_t)st_pop);
            }
            ui_rect(cx, ry + 4, 10, 18, cell_col);
        }
    }

    /* Gliding active-track selection rail on the left edge */
    ui_rect(4 + ox, g_ui_anim.seq_bar_y, 3, 26, TRACK_COLS[atrk]);

    /* Playhead top indicator pip above the active column */
    if (sq->playing) {
        int32_t px = 36 + ox + (int32_t)sq->step * 12 + (int32_t)(sq->step >> 2) * 2;
        ui_rect(px, 55, 10, 2, COL_CYAN);
    }

    ui_text(6 + ox, 179, "WHITE KEYS:STEP EDIT:LANE REC:CLR", COL_DIM, 1);
    ui_draw_knobs(sy, us, atrk, 0, now_ms);
}

/* ---- Mode 4: Basic 3-Step Sequencer Tutorial & Global Mode Toggle ---- */
static void ui_draw_tutor(const synth_t *sy, const sequencer_t *sq, const tutor_t *tu,
                          const ui_state_t *us, int32_t ox, uint32_t now_ms)
{
    const tutor_lesson_info_t *info = &TUTOR_INFO[tu->lesson % TUTOR_LESSONS];
    const darkpop_preset_t *pr = synth_cur_preset(sy, sq->active_trk);
    uint32_t pulse = ui_pulse16(now_ms, 4u);

    ui_box(6 + ox, 31, 228, 34, COL_PANEL, tu->completed ? COL_GREEN : COL_AMBER);
    ui_text(12 + ox, 36, info->title, COL_AMBER, 1);
    ui_text(12 + ox, 50, info->subtitle, COL_TEXT, 1);

    uint32_t i;
    uint8_t st = tu->stars[tu->lesson];
    for (i = 0; i < 3u; i++) {
        uint16_t scol = (i < st) ? (tu->completed ? ui_blend565(COL_AMBER, COL_TEXT, pulse >> 2) : COL_AMBER) : COL_BORDER;
        ui_char(192 + ox + (int32_t)i * 12, 36, '*', scol, 2);
    }

    /* Smoothly gliding progress bar */
    uint8_t goal = info->goal_steps ? info->goal_steps : 1u;
    int32_t tgt_pw = ((int32_t)(tu->stage > goal ? goal : tu->stage) * 224) / (int32_t)goal;
    if (!g_ui_anim.init) ui_anim_reset();
    g_ui_anim.tutor_prog_px = ui_lerp_step(g_ui_anim.tutor_prog_px, tgt_pw);

    ui_box(6 + ox, 69, 228, 11, COL_BG, COL_BORDER);
    if (g_ui_anim.tutor_prog_px > 0) {
        ui_rect(8 + ox, 71, g_ui_anim.tutor_prog_px, 7, tu->completed ? COL_GREEN : COL_MAGENTA);
        if (g_ui_anim.tutor_prog_px > 4)
            ui_rect(8 + ox + g_ui_anim.tutor_prog_px - 3, 71, 3, 7, COL_AMBER);
    }

    uint16_t card_brd = tu->completed
                        ? ui_blend565(COL_GREEN, COL_TEXT, pulse >> 2)
                        : ui_blend565(COL_MAGENTA, COL_VIOLET, pulse >> 1);
    ui_box(6 + ox, 85, 228, 54, COL_PANEL2, card_brd);
    ui_text(12 + ox, 91, tu->prompt, COL_TEXT, 1);
    ui_text(12 + ox, 106, info->tip, COL_CYAN, 1);

    /* Celebratory twinkling corner sparkles on lesson completion */
    if (tu->completed) {
        ui_star(224 + ox, 92,  now_ms,        COL_AMBER);
        ui_star(216 + ox, 104, now_ms + 180u, COL_GREEN);
    }

    if (tu->feedback[0] && (int32_t)(tu->feedback_until - now_ms) > 0) {
        ui_rect(12 + ox, 119, 216, 15, COL_BG);
        ui_text(18 + ox, 123, tu->feedback, tu->feedback_col, 1);
    } else {
        ui_text(12 + ox, 123, "MODE:", COL_DIM, 1);
        ui_text(46 + ox, 123, us->experience == EXP_BEGINNER ? "BEGINNER" : "ADVANCED", COL_AMBER, 1);
        ui_text(114 + ox, 123, "(EDIT TO SWAP)", COL_DIM, 1);
    }

    ui_draw_keyboard(ox, 144, sq->pat[sq->cur_pat].scale, pr->cat, 1,
                     sq->held_keys, tu->target_key_mask, 0, now_ms);
    /* Exact printed FM-1 buttons ONLY — zero "ENC" confusion! */
    ui_text(6 + ox, 182, "SEL:NEXT EDIT:BEG/ADV HOME:JAM", COL_DIM, 1);

    ui_draw_knobs(sy, us, sq->active_trk, tu->target_knob, now_ms);
}

/* ---- Mode 5: Mixer & Darkpop FX Screen ---- */
static void ui_draw_mix(const synth_t *sy, const sequencer_t *sq, const ui_state_t *us,
                        int32_t ox, uint32_t now_ms)
{
    uint32_t t;
    uint32_t pulse = ui_pulse16(now_ms, 4u);
    int32_t audio_act = ((int32_t)(sy->peak_l + sy->peak_r) * 14) >> 16; /* 0..14 subtle live bounce */
    if (audio_act > 12) audio_act = 12;

    ui_text(8 + ox, 32, "MIXER (1ST 4 WHITE KEYS = MUTE)", COL_DIM, 1);

    for (t = 0; t < TRK_COUNT; t++) {
        int32_t x = 10 + ox + (int32_t)t * 56;
        uint8_t sel = (t == sq->active_trk);
        uint16_t brd = sel ? ui_blend565(TRACK_COLS[t], COL_TEXT, pulse >> 3) : COL_BORDER;
        ui_box(x, 46, 50, 102, COL_PANEL, brd);
        ui_text(x + 12, 51, TRACK_NAMES[t], TRACK_COLS[t], 1);

        int32_t fh = ((int32_t)sy->trk[t].level * 60) / 127;
        ui_rect(x + 16, 65, 18, 60, COL_BG);
        if (fh > 0) {
            uint16_t fcol = sy->trk[t].mute ? COL_DIM : TRACK_COLS[t];
            ui_rect(x + 16, 65 + 60 - fh, 18, fh, fcol);
            /* Crisp tactile fader cap + live groove shimmer when active */
            int32_t cap_y = 65 + 60 - fh;
            ui_rect(x + 14, cap_y, 22, 3, sy->trk[t].mute ? COL_BORDER : COL_TEXT);
            if (!sy->trk[t].mute && sq->playing && audio_act > 2) {
                int32_t ah = (fh * audio_act) >> 4;
                if (ah > fh) ah = fh;
                if (ah > 2) ui_rect(x + 22, 65 + 60 - ah, 6, ah, ui_blend565(fcol, COL_TEXT, 7u));
            }
        }

        ui_rect(x + 6, 130, 38, 13, sy->trk[t].mute ? COL_ROSE : COL_GREEN);
        ui_text(x + 12, 133, sy->trk[t].mute ? "MUTE" : " ON ", COL_BG, 1);
    }

    /* Dark Delay & Tape Drive card with subtle animated ping-pong echo dots */
    ui_box(10 + ox, 154, 220, 34, COL_PANEL2, COL_MAGENTA);
    ui_text(16 + ox, 160, "DARK DELAY FB:", COL_DIM, 1);
    ui_num(104 + ox, 160, sy->delay_fb, COL_CYAN, 1);
    ui_text(140 + ox, 160, sy->delay_div == 0 ? "1/8D" : (sy->delay_div == 1 ? "1/8 " : "1/4 "), COL_AMBER, 1);

    /* 3 bouncing ping-pong echo pips on the right side of the Delay card */
    uint32_t ping = (now_ms >> 7) & 3u;
    for (t = 0; t < 3u; t++) {
        uint8_t lit = (sy->delay_fb > 10u && ping == t) ? 1u : 0u;
        uint16_t dcol = lit ? ((t & 1u) ? COL_CYAN : COL_MAGENTA) : COL_BORDER;
        ui_rect(180 + ox + (int32_t)t * 14, 161, 8, 5, dcol);
    }

    ui_text(16 + ox, 174, "TAPE DRIVE:", COL_DIM, 1);
    ui_num(88 + ox, 174, sy->tape_drive, COL_MAGENTA, 1);
    ui_text(132 + ox, 174, "SWING:", COL_DIM, 1);
    ui_num(172 + ox, 174, sq->swing, COL_TEXT, 1);
    ui_char(190 + ox, 174, '%', COL_DIM, 1);

    static const char *const MIX_LBL[4] = { "LEVEL ", "DLY FB", "DRIVE ", "SWING " };
    uint8_t mvals[4] = { sy->trk[sq->active_trk].level, sy->delay_fb, sy->tape_drive, sq->swing };
    uint8_t mmax[4]  = { 127, 115, 127, 35 };
    ui_rect(0, 193, 240, 1, COL_BORDER);
    ui_rect(0, 194, 240, 46, COL_PANEL);
    for (t = 0; t < 4u; t++) {
        int32_t kx = 4 + (int32_t)t * 59;
        int32_t k_glow = ui_ease_out(now_ms, us->knob_anim_ms[t], 240u, 16);
        uint16_t acc = (t == 0u) ? TRACK_COLS[sq->active_trk] : COL_MAGENTA;
        uint16_t brd = (k_glow > 0) ? ui_blend565(COL_BORDER, acc, (uint32_t)k_glow) : COL_BORDER;
        ui_box(kx, 198, 55, 38, (k_glow > 6) ? COL_PANEL2 : COL_BG, brd);
        ui_text(kx + 4, 202, MIX_LBL[t], (k_glow > 4) ? acc : COL_DIM, 1);
        int32_t bw = ((int32_t)mvals[t] * 47) / (int32_t)mmax[t];
        ui_rect(kx + 4, 213, 47, 8, COL_PANEL2);
        if (bw > 0) {
            ui_rect(kx + 4, 213, bw, 8, acc);
            if (bw >= 3) ui_rect(kx + 4 + bw - 2, 213, 2, 8, COL_TEXT);
        }
        ui_num(kx + 4, 224, mvals[t], COL_TEXT, 1);
    }
}

/* ---- Master Frame Renderer ---- */
static void ui_render_frame(const synth_t *sy, const sequencer_t *sq, const tutor_t *tu,
                            const ui_state_t *us, uint32_t now_ms)
{
    if (us->mode == MODE_SPLASH) {
        ui_draw_splash(us, now_ms);
        return;
    }
    if (us->mode == MODE_WELCOME) {
        ui_draw_welcome(us, now_ms);
        return;
    }

    /* Smooth 150 ms ease-out horizontal slide-in when switching menus (0 px once settled) */
    int32_t ox = ui_ease_out(now_ms, us->mode_anim_ms, 150u, us->mode_anim_dir >= 0 ? 22 : -22);

    ui_clear(COL_BG);
    ui_draw_header(sy, sq, us, now_ms);

    if (us->mode == MODE_JAM)        ui_draw_jam(sy, sq, us, ox, now_ms);
    else if (us->mode == MODE_SEQ)   ui_draw_seq(sy, sq, us, ox, now_ms);
    else if (us->mode == MODE_TUTOR) ui_draw_tutor(sy, sq, tu, us, ox, now_ms);
    else                             ui_draw_mix(sy, sq, us, ox, now_ms);

    /* Animated slide-up toast notification with remaining-time drain bar */
    if (us->toast[0] && (int32_t)(us->toast_until - now_ms) > 0) {
        int32_t ty = 102 + ui_ease_out(now_ms, us->toast_start_ms, 110u, 12);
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
