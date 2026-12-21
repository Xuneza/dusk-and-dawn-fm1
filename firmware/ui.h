/* SPDX-License-Identifier: MPL-2.0
 * Dusk & Dawn — 240x240 IPS Display Renderer (RGB565)
 *
 * Includes:
 *   - Animated Dusk & Dawn sunrise-to-twilight boot splash
 *   - Boot Beginner vs Advanced user selector (using exact FM-1 printed buttons)
 *   - JAM view with live patch-role + music-theory keyboard map, scope & 40-patch browser
 *   - 16-Step Sequencer matrix (16 white keys = steps 1..16)
 *   - Basic 3-step Sequencer & Darkpop Tutorial + Beginner/Advanced toggle
 *   - Mixer / Dark Delay / Tape Drive view
 *   - OTA Update overlay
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
    char     last_chord[10];
    char     last_note[8];
    char     toast[30];
    uint32_t toast_until;
    uint16_t toast_col;
} ui_state_t;

static ui_state_t g_ui;

static void ui_toast(const char *msg, uint16_t col, uint32_t now_ms, uint32_t dur_ms)
{
    uint32_t i = 0;
    while (msg[i] && i + 1u < sizeof(g_ui.toast)) { g_ui.toast[i] = msg[i]; i++; }
    g_ui.toast[i] = '\0';
    g_ui.toast_col = col;
    g_ui.toast_until = now_ms + dur_ms;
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

    /* Animated Dawn Sun rising over the horizon (cy: 152 -> 108) */
    int32_t sun_y = 152 - (int32_t)((prog * 44u) / 1400u);
    ui_circle_fill(120, sun_y, 38, COL_PEACH);
    ui_circle_fill(120, sun_y, 28, COL_AMBER);
    /* Retro synthwave horizon stripes slicing across lower sun */
    ui_rect(76, 118, 88, 3, COL_PANEL);
    ui_rect(76, 125, 88, 4, COL_PANEL);
    ui_rect(76, 132, 88, 4, COL_BG);

    /* Dusk lower horizon grid (y = 136..239) */
    ui_rect(0, 136, 240, 104, COL_BG);
    ui_rect(0, 136, 240, 2, COL_MAGENTA);
    uint32_t i;
    for (i = 0; i < 6u; i++) {
        int32_t gy = 148 + (int32_t)(i * i * 3u);
        if (gy < 238) ui_rect(0, gy, 240, 1, COL_BORDER);
    }
    for (i = 0; i < 9u; i++) {
        int32_t gx = 12 + (int32_t)i * 27;
        ui_rect(gx, 138, 1, 102, COL_PANEL2);
    }

    /* Title card & progress bar */
    ui_text(30, 24, "DUSK & DAWN", COL_TEXT, 3);
    ui_text(66, 56, "DARKPOP GROOVEBOX", COL_AMBER, 1);
    ui_text(86, 174, "BY XUNEZA", COL_CYAN, 1);

    /* Loading progress bar */
    int32_t bw = (int32_t)((prog * 180u) / 1400u);
    ui_box(30, 196, 180, 10, COL_PANEL, COL_BORDER);
    if (bw > 0) ui_rect(31, 197, bw, 8, COL_MAGENTA);

    const char *fl = (us->flash_jedec == FL_JEDEC_UC25HQ80) ? "FLASH: UC25HQ80 OK" :
                     (us->flash_jedec == FL_JEDEC_PUYA_P25Q80) ? "FLASH: P25Q80 OK" : "FLASH: RAM MODE";
    ui_text(64, 218, fl, us->flash_ok ? COL_GREEN : COL_AMBER, 1);
}

/* ---- Mode 1: Boot Experience Picker (Beginner vs Advanced) ---- */
static void ui_draw_welcome(const ui_state_t *us)
{
    ui_clear(COL_BG);
    ui_rect(0, 0, 240, 34, COL_PANEL);
    ui_rect(0, 34, 240, 2, COL_MAGENTA);
    ui_text(44, 10, "DUSK & DAWN", COL_TEXT, 2);

    ui_text(34, 44, "CHOOSE YOUR PLAY STYLE:", COL_AMBER, 1);

    /* BEGINNER Card */
    uint8_t beg = (us->welcome_choice == EXP_BEGINNER);
    ui_box(12, 62, 216, 66, beg ? COL_PANEL2 : COL_PANEL, beg ? COL_AMBER : COL_BORDER);
    if (beg) ui_rect(12, 62, 6, 66, COL_AMBER);
    ui_text(26, 70, "BEGINNER", beg ? COL_AMBER : COL_TEXT, 2);
    ui_text(26, 92, "THEORY LEDS MATCH EACH PATCH", COL_TEXT, 1);
    ui_text(26, 105, "FREE PLAY (NO LOCKED KEYS!)", COL_CYAN, 1);

    /* ADVANCED Card */
    uint8_t adv = (us->welcome_choice == EXP_ADVANCED);
    ui_box(12, 136, 216, 66, adv ? COL_PANEL2 : COL_PANEL, adv ? COL_CYAN : COL_BORDER);
    if (adv) ui_rect(12, 136, 6, 66, COL_CYAN);
    ui_text(26, 144, "ADVANCED", adv ? COL_CYAN : COL_TEXT, 2);
    ui_text(26, 166, "CLEAN PRO GROOVEBOX VIEW", COL_TEXT, 1);
    ui_text(26, 179, "SCALE LEDS SHOW ON SWAP", COL_VIOLET, 1);

    /* Exact printed FM-1 physical controls */
    ui_rect(0, 208, 240, 32, COL_PANEL);
    ui_rect(0, 208, 240, 1, COL_BORDER);
    ui_text(14, 213, "OCT-/OCT+ OR SELECT: PICK", COL_DIM, 1);
    ui_text(24, 226, "PRESS SEL OR PLAY: START", COL_GREEN, 1);
}

/* ---- Top Status Header (shared across JAM / SEQ / TUTOR / MIX) ---- */
static void ui_draw_header(const synth_t *sy, const sequencer_t *sq, const ui_state_t *us)
{
    static const char *const MODE_LABELS[MODE_COUNT] = { "BOOT", "MODE", "JAM", "SEQ", "TUTOR", "MIX" };
    static const uint16_t MODE_COLS[MODE_COUNT]      = { COL_AMBER, COL_AMBER, COL_MAGENTA, COL_CYAN, COL_AMBER, COL_VIOLET };

    ui_rect(0, 0, 240, 26, COL_PANEL);
    ui_rect(0, 26, 240, 1, COL_BORDER);

    /* Mode pill */
    ui_rect(4, 4, 42, 18, MODE_COLS[us->mode % MODE_COUNT]);
    ui_text(8, 9, MODE_LABELS[us->mode % MODE_COUNT], COL_BG, 1);

    /* Active track pill */
    uint8_t trk = sq->active_trk % TRK_COUNT;
    ui_box(50, 4, 36, 18, COL_PANEL2, TRACK_COLS[trk]);
    ui_text(55, 9, TRACK_NAMES[trk], TRACK_COLS[trk], 1);

    /* BPM */
    ui_num(91, 9, sq->pat[sq->cur_pat].bpm, COL_TEXT, 1);

    /* Scale badge */
    ui_text(114, 9, DARK_SCALES[sq->pat[sq->cur_pat].scale % SCALE_COUNT].short_name, COL_CYAN, 1);

    /* Beginner / Advanced pill */
    ui_box(138, 5, 25, 16, COL_BG, us->experience == EXP_BEGINNER ? COL_AMBER : COL_VIOLET);
    ui_text(142, 9, us->experience == EXP_BEGINNER ? "BEG" : "ADV",
            us->experience == EXP_BEGINNER ? COL_AMBER : COL_VIOLET, 1);

    /* Play / Rec indicator */
    if (sq->recording) {
        ui_rect(167, 5, 25, 16, COL_ROSE);
        ui_text(171, 9, "REC", COL_TEXT, 1);
    } else if (sq->playing) {
        ui_rect(167, 5, 25, 16, COL_GREEN);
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

/* Bottom 4-Knob HUD (KNOB 1..4) */
static void ui_draw_knobs(const synth_t *sy, uint8_t trk, uint8_t highlight_knob)
{
    static const char *const KNOB_LBL[4] = { "CUTOFF", "FM/RES", "DECAY ", "DELAY " };
    static const char *const DRUM_LBL[4] = { "TONE  ", "PUNCH ", "DECAY ", "DELAY " };
    const char *const *lbls = (trk == TRK_DRUM) ? DRUM_LBL : KNOB_LBL;
    const track_params_t *tp = &sy->trk[trk % TRK_COUNT];
    uint8_t vals[4] = { tp->cutoff, tp->fm_reso, tp->decay, tp->delay_send };
    uint32_t i;

    ui_rect(0, 193, 240, 1, COL_BORDER);
    ui_rect(0, 194, 240, 46, COL_PANEL);

    for (i = 0; i < 4u; i++) {
        int32_t x = 4 + (int32_t)i * 59;
        uint16_t acc = (highlight_knob == (uint8_t)(i + 1u)) ? COL_AMBER : TRACK_COLS[trk % TRK_COUNT];
        uint16_t brd = (highlight_knob == (uint8_t)(i + 1u)) ? COL_AMBER : COL_BORDER;
        ui_box(x, 198, 55, 38, COL_BG, brd);
        ui_text(x + 4, 202, lbls[i], (highlight_knob == (uint8_t)(i + 1u)) ? COL_AMBER : COL_DIM, 1);
        int32_t bw = ((int32_t)vals[i] * 47) / 127;
        ui_rect(x + 4, 213, 47, 8, COL_PANEL2);
        if (bw > 0) ui_rect(x + 4, 213, bw, 8, acc);
        ui_num(x + 4, 224, vals[i], COL_TEXT, 1);
    }
}

/* Visual 27-Key Keyboard mirroring Patch-Role + Music-Theory LEDs! */
static void ui_draw_keyboard(int32_t y, uint8_t scale, uint8_t cat, uint8_t is_beg,
                             uint32_t held_mask, uint32_t target_mask)
{
    int32_t kw = 14, x0 = 8;
    uint32_t i;

    /* 16 White Keys */
    for (i = 0; i < 16u; i++) {
        uint8_t k    = WHITE_KEY_IDX[i];
        uint8_t midi = (uint8_t)(KEY_MIDI_BASE + k);
        uint8_t lv   = theory_key_led_level(scale, cat, midi, is_beg);
        uint16_t col = (lv == 0u) ? COL_KEY_DIM : (lv >= 2u ? COL_AMBER : COL_KEY_W);
        if (target_mask & (1u << k)) col = COL_PEACH;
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
        if (target_mask & (1u << k)) col = COL_PEACH;
        if (held_mask   & (1u << k)) col = COL_CYAN;
        int32_t bx = x0 + (int32_t)BK_POS[i] * kw + kw - 5;
        ui_box(bx, y, 9, 20, col, COL_BG);
    }
}

/* ---- Mode 2: JAM Screen ---- */
static void ui_draw_jam(const synth_t *sy, const sequencer_t *sq, const ui_state_t *us)
{
    uint8_t trk = sq->active_trk % TRK_COUNT;
    const pattern_t *pt = &sq->pat[sq->cur_pat];
    const darkpop_preset_t *pr = synth_cur_preset(sy, trk);

    /* Top Patch + Category + Assist banner */
    ui_box(6, 31, 228, 38, COL_PANEL, COL_BORDER);
    /* Category pill ([SUB], [BAS], [PAD], [SYN], [PLK], [LED], [DRM]) */
    ui_rect(10, 35, 24, 13, TRACK_COLS[trk]);
    ui_text(13, 38, CAT_TAGS[pr->cat % 7u], COL_BG, 1);
    ui_text(38, 38, pr->name, COL_TEXT, 1);

    /* Patch index (e.g. 5/10) */
    ui_num(104, 38, (int32_t)(sy->trk[trk].preset + 1u), COL_DIM, 1);
    ui_text(116, 38, "/10", COL_DIM, 1);

    /* Assist pills on right */
    ui_box(144, 35, 42, 13, sq->scale_lock ? COL_VIOLET : COL_BG, COL_BORDER);
    ui_text(147, 38, sq->scale_lock ? "LCK:ON" : "FREE  ", COL_TEXT, 1);

    ui_box(190, 35, 40, 13, (sq->arp_mode || sq->chord_assist) ? COL_CYAN : COL_BG, COL_BORDER);
    if (trk == TRK_CHORD && sq->chord_assist)
        ui_text(194, 38, "1F-CH", COL_BG, 1);
    else
        ui_text(194, 38, ARP_NAMES[sq->arp_mode % ARP_COUNT], sq->arp_mode ? COL_BG : COL_DIM, 1);

    /* Second line: Beginner patch theory hint OR live note/chord + pattern name */
    if (us->experience == EXP_BEGINNER && !us->last_note[0]) {
        ui_text(10, 54, CAT_HINTS[pr->cat % 7u], COL_AMBER, 1);
    } else {
        ui_text(10, 54, pt->name, COL_MAGENTA, 1);
        ui_text(88, 54, "NOTE:", COL_DIM, 1);
        ui_text(120, 54, us->last_note[0] ? us->last_note : "--", COL_CYAN, 1);
        ui_text(158, 54, us->last_chord[0] ? us->last_chord : DARK_SCALES[pt->scale].name, COL_AMBER, 1);
    }

    /* Live Oscilloscope + Stereo VU Meters */
    ui_box(6, 74, 228, 54, COL_BG, COL_BORDER);
    ui_rect(8, 101, 224, 1, COL_PANEL2);
    uint32_t i;
    int32_t prev_y = 101;
    for (i = 0; i < SCOPE_LEN; i++) {
        int32_t s = sy->scope[i];
        int32_t py = 101 - ((s * 21) >> 15);
        if (py < 78) py = 78;
        if (py > 124) py = 124;
        int32_t px = 12 + (int32_t)i * 3;
        int32_t y0 = prev_y < py ? prev_y : py;
        int32_t y1 = prev_y > py ? prev_y : py;
        ui_rect(px, y0, 2, y1 - y0 + 2, TRACK_COLS[trk]);
        prev_y = py;
    }
    int32_t ml = ((int32_t)sy->peak_l * 44) >> 15;
    int32_t mr = ((int32_t)sy->peak_r * 44) >> 15;
    if (ml > 44) ml = 44;
    if (mr > 44) mr = 44;
    ui_rect(210, 79, 8, 44, COL_PANEL2);
    ui_rect(221, 79, 8, 44, COL_PANEL2);
    if (ml > 0) ui_rect(210, 79 + 44 - ml, 8, ml, ml > 36 ? COL_ROSE : COL_MAGENTA);
    if (mr > 0) ui_rect(221, 79 + 44 - mr, 8, mr, mr > 36 ? COL_ROSE : COL_CYAN);

    /* 16-Step Mini Playhead Strip */
    for (i = 0; i < 16u; i++) {
        int32_t sx = 8 + (int32_t)i * 14;
        uint16_t c = (sq->playing && sq->step == i) ? COL_CYAN : ((i & 3u) == 0u ? COL_BORDER : COL_PANEL2);
        ui_rect(sx, 133, 12, 6, c);
    }

    /* Patch-Aware Music-Theory Keyboard */
    ui_draw_keyboard(144, pt->scale, pr->cat, us->experience == EXP_BEGINNER,
                     sq->held_keys, us->guide_chord_mask);

    /* Exact printed FM-1 controls hint */
    ui_text(6, 182, "EDIT:SCALE SEL:TRK PRESETS:SND", COL_DIM, 1);

    ui_draw_knobs(sy, trk, 0);
}

/* ---- Mode 3: 16-Step Sequencer Screen ---- */
static void ui_draw_seq(const synth_t *sy, const sequencer_t *sq, const ui_state_t *us)
{
    const pattern_t *pt = &sq->pat[sq->cur_pat];
    uint8_t atrk = sq->active_trk % TRK_COUNT;
    uint32_t t, s;

    ui_box(6, 31, 228, 22, COL_PANEL, COL_BORDER);
    ui_text(10, 38, "PAT:", COL_DIM, 1);
    ui_text(34, 38, pt->name, COL_MAGENTA, 1);
    if (atrk == TRK_DRUM) {
        for (t = 0; t < DRUM_LANES; t++) {
            int32_t lx = 104 + (int32_t)t * 32;
            uint8_t sel = (us->drum_lane == t);
            ui_rect(lx, 34, 30, 16, sel ? COL_ROSE : COL_BG);
            ui_text(lx + 3, 39, DRUM_LANE_NAMES[t], sel ? COL_TEXT : COL_DIM, 1);
        }
    } else {
        ui_text(110, 38, "PRESETS:PATTERN", COL_CYAN, 1);
    }

    for (t = 0; t < TRK_COUNT; t++) {
        int32_t ry = 58 + (int32_t)t * 29;
        uint8_t is_sel = (t == atrk);
        ui_box(4, ry, 232, 26, is_sel ? COL_PANEL2 : COL_PANEL, is_sel ? TRACK_COLS[t] : COL_BORDER);
        ui_text(8, ry + 9, TRACK_NAMES[t], sy->trk[t].mute ? COL_DIM : TRACK_COLS[t], 1);

        for (s = 0; s < SEQ_STEPS; s++) {
            int32_t cx = 36 + (int32_t)s * 12 + (int32_t)(s >> 2) * 2;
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
            if (is_cur) cell_col = active ? COL_TEXT : COL_CYAN;
            ui_rect(cx, ry + 4, 10, 18, cell_col);
        }
    }

    ui_text(6, 179, "WHITE KEYS:STEP EDIT:LANE REC:CLR", COL_DIM, 1);
    ui_draw_knobs(sy, atrk, 0);
}

/* ---- Mode 4: Basic 3-Step Sequencer Tutorial & Global Mode Toggle ---- */
static void ui_draw_tutor(const synth_t *sy, const sequencer_t *sq, const tutor_t *tu,
                          const ui_state_t *us, uint32_t now_ms)
{
    const tutor_lesson_info_t *info = &TUTOR_INFO[tu->lesson % TUTOR_LESSONS];
    const darkpop_preset_t *pr = synth_cur_preset(sy, sq->active_trk);

    ui_box(6, 31, 228, 34, COL_PANEL, COL_AMBER);
    ui_text(12, 36, info->title, COL_AMBER, 1);
    ui_text(12, 50, info->subtitle, COL_TEXT, 1);

    uint32_t i;
    uint8_t st = tu->stars[tu->lesson];
    for (i = 0; i < 3u; i++) {
        ui_char(192 + (int32_t)i * 12, 36, '*', (i < st) ? COL_AMBER : COL_BORDER, 2);
    }

    uint8_t goal = info->goal_steps ? info->goal_steps : 1u;
    int32_t pw = ((int32_t)(tu->stage > goal ? goal : tu->stage) * 224) / (int32_t)goal;
    ui_box(6, 69, 228, 11, COL_BG, COL_BORDER);
    if (pw > 0) ui_rect(8, 71, pw, 7, tu->completed ? COL_GREEN : COL_MAGENTA);

    ui_box(6, 85, 228, 54, COL_PANEL2, tu->completed ? COL_GREEN : COL_MAGENTA);
    ui_text(12, 91, tu->prompt, COL_TEXT, 1);
    ui_text(12, 106, info->tip, COL_CYAN, 1);

    if (tu->feedback[0] && (int32_t)(tu->feedback_until - now_ms) > 0) {
        ui_rect(12, 119, 216, 15, COL_BG);
        ui_text(18, 123, tu->feedback, tu->feedback_col, 1);
    } else {
        ui_text(12, 123, "MODE:", COL_DIM, 1);
        ui_text(46, 123, us->experience == EXP_BEGINNER ? "BEGINNER" : "ADVANCED", COL_AMBER, 1);
        ui_text(114, 123, "(EDIT TO SWAP)", COL_DIM, 1);
    }

    ui_draw_keyboard(144, sq->pat[sq->cur_pat].scale, pr->cat, 1, sq->held_keys, tu->target_key_mask);
    /* Exact printed FM-1 buttons ONLY — zero "ENC" confusion! */
    ui_text(6, 182, "SEL:NEXT EDIT:BEG/ADV HOME:JAM", COL_DIM, 1);

    ui_draw_knobs(sy, sq->active_trk, tu->target_knob);
}

/* ---- Mode 5: Mixer & Darkpop FX Screen ---- */
static void ui_draw_mix(const synth_t *sy, const sequencer_t *sq)
{
    uint32_t t;
    ui_text(8, 32, "MIXER (1ST 4 WHITE KEYS = MUTE)", COL_DIM, 1);

    for (t = 0; t < TRK_COUNT; t++) {
        int32_t x = 10 + (int32_t)t * 56;
        uint8_t sel = (t == sq->active_trk);
        ui_box(x, 46, 50, 102, COL_PANEL, sel ? TRACK_COLS[t] : COL_BORDER);
        ui_text(x + 12, 51, TRACK_NAMES[t], TRACK_COLS[t], 1);

        int32_t fh = ((int32_t)sy->trk[t].level * 60) / 127;
        ui_rect(x + 16, 65, 18, 60, COL_BG);
        if (fh > 0) ui_rect(x + 16, 65 + 60 - fh, 18, fh, sy->trk[t].mute ? COL_DIM : TRACK_COLS[t]);

        ui_rect(x + 6, 130, 38, 13, sy->trk[t].mute ? COL_ROSE : COL_GREEN);
        ui_text(x + 12, 133, sy->trk[t].mute ? "MUTE" : " ON ", COL_BG, 1);
    }

    ui_box(10, 154, 220, 34, COL_PANEL2, COL_MAGENTA);
    ui_text(16, 160, "DARK DELAY FB:", COL_DIM, 1);
    ui_num(104, 160, sy->delay_fb, COL_CYAN, 1);
    ui_text(140, 160, sy->delay_div == 0 ? "1/8D" : (sy->delay_div == 1 ? "1/8 " : "1/4 "), COL_AMBER, 1);

    ui_text(16, 174, "TAPE DRIVE:", COL_DIM, 1);
    ui_num(88, 174, sy->tape_drive, COL_MAGENTA, 1);
    ui_text(132, 174, "SWING:", COL_DIM, 1);
    ui_num(172, 174, sq->swing, COL_TEXT, 1);
    ui_char(190, 174, '%', COL_DIM, 1);

    static const char *const MIX_LBL[4] = { "LEVEL ", "DLY FB", "DRIVE ", "SWING " };
    uint8_t mvals[4] = { sy->trk[sq->active_trk].level, sy->delay_fb, sy->tape_drive, sq->swing };
    uint8_t mmax[4]  = { 127, 115, 127, 35 };
    ui_rect(0, 193, 240, 1, COL_BORDER);
    ui_rect(0, 194, 240, 46, COL_PANEL);
    for (t = 0; t < 4u; t++) {
        int32_t kx = 4 + (int32_t)t * 59;
        ui_box(kx, 198, 55, 38, COL_BG, COL_BORDER);
        ui_text(kx + 4, 202, MIX_LBL[t], COL_DIM, 1);
        int32_t bw = ((int32_t)mvals[t] * 47) / (int32_t)mmax[t];
        ui_rect(kx + 4, 213, 47, 8, COL_PANEL2);
        if (bw > 0) ui_rect(kx + 4, 213, bw, 8, t == 0 ? TRACK_COLS[sq->active_trk] : COL_MAGENTA);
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
        ui_draw_welcome(us);
        return;
    }

    ui_clear(COL_BG);
    ui_draw_header(sy, sq, us);

    if (us->mode == MODE_JAM)        ui_draw_jam(sy, sq, us);
    else if (us->mode == MODE_SEQ)   ui_draw_seq(sy, sq, us);
    else if (us->mode == MODE_TUTOR) ui_draw_tutor(sy, sq, tu, us, now_ms);
    else                             ui_draw_mix(sy, sq);

    if (us->toast[0] && (int32_t)(us->toast_until - now_ms) > 0) {
        ui_box(16, 102, 208, 28, COL_BG, us->toast_col);
        ui_text(24, 112, us->toast, us->toast_col, 1);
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
