/* SPDX-License-Identifier: MPL-2.0
 * NOCTURNE-1 240x240 Darkpop IPS Display Renderer (RGB565) & 41-LED Hardware Engine
 *
 * Uses a full 240x240 RGB565 framebuffer in .pool SRAM (115,200 bytes) for
 * zero-flicker, tear-free graphics blitted via fm1_lcd_blit().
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

/* RGB888 -> Native RGB565 helper (red = 0xF800, green = 0x07E0, blue = 0x001F) */
#define RGB565(r, g, b) ((uint16_t)((((uint32_t)(r) & 0xF8u) << 8) | (((uint32_t)(g) & 0xFCu) << 3) | ((uint32_t)(b) >> 3)))

/* ---- Noir Darkpop Color Palette ---- */
enum {
    COL_BG       = RGB565(10,   7,  20),  /* Deep obsidian midnight */
    COL_PANEL    = RGB565(22,  16,  42),  /* Velvet indigo card */
    COL_PANEL2   = RGB565(34,  24,  62),  /* Elevated plum card */
    COL_BORDER   = RGB565(62,  44, 108),  /* Soft ultraviolet hairline */
    COL_TEXT     = RGB565(242, 238, 255), /* Crisp moonlight white */
    COL_DIM      = RGB565(132, 118, 168), /* Muted lavender */
    COL_MAGENTA  = RGB565(217,  70, 239), /* Primary darkpop neon magenta (#D946EF) */
    COL_VIOLET   = RGB565(168,  85, 247), /* Velvet chord violet */
    COL_CYAN     = RGB565(34,  211, 238), /* Cyber cyan playhead / lead */
    COL_ROSE     = RGB565(244,  63,  94), /* Crimson drum / REC accent */
    COL_AMBER    = RGB565(251, 191,  36), /* Gold stars / bass warmth */
    COL_GREEN    = RGB565(52,  211, 153), /* Mint emerald confirm */
    COL_KEY_W    = RGB565(215, 210, 232), /* White piano key */
    COL_KEY_B    = RGB565(28,   20,  50), /* Black piano key */
    COL_KEY_DIM  = RGB565(56,   44,  88), /* Out-of-scale muted key */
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

/* ---- Shared UI Widgets ---- */
typedef struct {
    uint8_t  mode;
    uint8_t  drum_lane;
    uint8_t  flash_ok;
    uint32_t flash_jedec;
    uint8_t  usb_connected;
    char     last_chord[10];
    char     last_note[8];
    char     toast[28];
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

static void ui_draw_header(const synth_t *sy, const sequencer_t *sq, const ui_state_t *us)
{
    static const char *const MODE_LABELS[MODE_COUNT] = { "JAM", "SEQ", "COACH", "MIX" };
    static const uint16_t MODE_COLS[MODE_COUNT]      = { COL_MAGENTA, COL_CYAN, COL_AMBER, COL_VIOLET };

    ui_rect(0, 0, 240, 26, COL_PANEL);
    ui_rect(0, 26, 240, 1, COL_BORDER);

    /* Mode pill */
    ui_rect(4, 4, 44, 18, MODE_COLS[us->mode % MODE_COUNT]);
    ui_text(8, 9, MODE_LABELS[us->mode % MODE_COUNT], COL_BG, 1);

    /* Active track pill */
    uint8_t trk = sq->active_trk % TRK_COUNT;
    ui_box(52, 4, 38, 18, COL_PANEL2, TRACK_COLS[trk]);
    ui_text(58, 9, TRACK_NAMES[trk], TRACK_COLS[trk], 1);

    /* BPM */
    ui_num(96, 9, sq->pat[sq->cur_pat].bpm, COL_TEXT, 1);
    ui_text(116, 9, "BPM", COL_DIM, 1);

    /* Scale badge */
    ui_text(140, 9, DARK_SCALES[sq->pat[sq->cur_pat].scale % SCALE_COUNT].short_name, COL_CYAN, 1);

    /* Play / Rec indicator */
    if (sq->recording) {
        ui_rect(166, 5, 26, 16, COL_ROSE);
        ui_text(170, 9, "REC", COL_TEXT, 1);
    } else if (sq->playing) {
        ui_rect(166, 5, 26, 16, COL_GREEN);
        ui_text(170, 9, "PLY", COL_BG, 1);
    } else {
        ui_box(166, 5, 26, 16, COL_BG, COL_BORDER);
        ui_text(170, 9, "STP", COL_DIM, 1);
    }

    /* Flash chip + USB badge (shows P25 or UC25 so user knows new-chip detection worked!) */
    const char *fl_tag = (us->flash_jedec == FL_JEDEC_UC25HQ80) ? "UC25" :
                         (us->flash_jedec == FL_JEDEC_PUYA_P25Q80) ? "P25Q" : "RAM!";
    ui_text(196, 9, fl_tag, us->flash_ok ? COL_GREEN : COL_ROSE, 1);
    ui_rect(228, 9, 8, 8, us->usb_connected ? COL_CYAN : COL_BORDER);
}

/* Bottom 4-Knob Darkpop HUD (y = 194..238) */
static void ui_draw_knobs(const synth_t *sy, uint8_t trk, uint8_t highlight_knob)
{
    static const char *const KNOB_LBL[4] = { "CUTOFF", "FM/RES", "DECAY ", "DELAY " };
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
        ui_text(x + 4, 202, KNOB_LBL[i], (highlight_knob == (uint8_t)(i + 1u)) ? COL_AMBER : COL_DIM, 1);
        /* Bar meter */
        int32_t bw = ((int32_t)vals[i] * 47) / 127;
        ui_rect(x + 4, 213, 47, 8, COL_PANEL2);
        if (bw > 0) ui_rect(x + 4, 213, bw, 8, acc);
        /* Numeric value */
        ui_num(x + 4, 224, vals[i], COL_TEXT, 1);
    }
}

/* Visual 27-Key FM-1 Mini-Keyboard (16 white + 11 black keys, highlights scale, pressed & Coach targets!) */
static void ui_draw_keyboard(int32_t y, uint8_t scale, uint32_t held_mask, uint32_t target_mask)
{
    int32_t kw = 14; /* 16 * 14 = 224 px wide, centered at x = 8 */
    int32_t x0 = 8;
    uint32_t i;

    /* Draw 16 white keys first */
    for (i = 0; i < 16u; i++) {
        uint8_t k    = WHITE_KEY_IDX[i];
        uint8_t midi = (uint8_t)(KEY_MIDI_BASE + k);
        uint16_t col = scale_contains(scale, midi) ? COL_KEY_W : COL_KEY_DIM;
        if (scale_is_root(scale, midi)) col = COL_VIOLET;
        if (target_mask & (1u << k))    col = COL_AMBER;
        if (held_mask   & (1u << k))    col = COL_MAGENTA;
        ui_box(x0 + (int32_t)i * kw, y, kw - 1, 36, col, COL_BG);
    }

    /* Draw 11 black keys overlaid on top */
    static const uint8_t BK_KEY[11] = { 1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25 };
    static const uint8_t BK_POS[11] = { 0, 1, 2, 4,  5,  7,  8,  9, 11, 12, 14 }; /* white key index to the left */
    for (i = 0; i < 11u; i++) {
        uint8_t k    = BK_KEY[i];
        uint8_t midi = (uint8_t)(KEY_MIDI_BASE + k);
        uint16_t col = scale_contains(scale, midi) ? COL_PANEL2 : COL_KEY_B;
        if (scale_is_root(scale, midi)) col = COL_VIOLET;
        if (target_mask & (1u << k))    col = COL_AMBER;
        if (held_mask   & (1u << k))    col = COL_CYAN;
        int32_t bx = x0 + (int32_t)BK_POS[i] * kw + kw - 5;
        ui_box(bx, y, 9, 22, col, COL_BG);
    }
}

/* ---- Mode 0: JAM Screen ---- */
static void ui_draw_jam(const synth_t *sy, const sequencer_t *sq, const ui_state_t *us)
{
    uint8_t trk = sq->active_trk % TRK_COUNT;
    const pattern_t *pt = &sq->pat[sq->cur_pat];
    const darkpop_preset_t *pr = &TRACK_PRESETS[trk][sy->trk[trk].preset & 3u];

    /* Top info banner: Pattern + Preset + Assist pills */
    ui_box(6, 32, 228, 36, COL_PANEL, COL_BORDER);
    ui_text(12, 37, pt->name, COL_MAGENTA, 1);
    ui_text(12, 51, pr->name, TRACK_COLS[trk], 1);

    /* Assist badges (Scale Lock, Chord Assist, Arp) */
    ui_box(102, 36, 40, 13, sq->scale_lock ? COL_VIOLET : COL_BG, COL_BORDER);
    ui_text(106, 39, sq->scale_lock ? "SCL:ON" : "SCL:--", COL_TEXT, 1);

    ui_box(146, 36, 40, 13, sq->chord_assist ? COL_MAGENTA : COL_BG, COL_BORDER);
    ui_text(150, 39, sq->chord_assist ? "CHD:1F" : "CHD:--", COL_TEXT, 1);

    ui_box(190, 36, 40, 13, sq->arp_mode ? COL_CYAN : COL_BG, COL_BORDER);
    ui_text(194, 39, ARP_NAMES[sq->arp_mode % ARP_COUNT], sq->arp_mode ? COL_BG : COL_DIM, 1);

    /* Live note/chord readout on right of second line */
    ui_text(104, 53, "NOTE:", COL_DIM, 1);
    ui_text(136, 53, us->last_note[0] ? us->last_note : "--", COL_CYAN, 1);
    ui_text(174, 53, us->last_chord[0] ? us->last_chord : DARK_SCALES[pt->scale].name, COL_AMBER, 1);

    /* Live Darkpop Waveform Scope + Stereo Level Bars */
    ui_box(6, 74, 228, 56, COL_BG, COL_BORDER);
    /* Center hairline */
    ui_rect(8, 102, 224, 1, COL_PANEL2);
    /* Plot 64 decimated scope points across x = 12..200 */
    uint32_t i;
    int32_t prev_y = 102;
    for (i = 0; i < SCOPE_LEN; i++) {
        int32_t s = sy->scope[i];
        int32_t py = 102 - ((s * 22) >> 15);
        if (py < 78) py = 78;
        if (py > 126) py = 126;
        int32_t px = 12 + (int32_t)i * 3;
        int32_t y0 = prev_y < py ? prev_y : py;
        int32_t y1 = prev_y > py ? prev_y : py;
        ui_rect(px, y0, 2, y1 - y0 + 2, TRACK_COLS[trk]);
        prev_y = py;
    }
    /* Stereo VU meter bars on right of scope */
    int32_t ml = ((int32_t)sy->peak_l * 46) >> 15;
    int32_t mr = ((int32_t)sy->peak_r * 46) >> 15;
    if (ml > 46) ml = 46;
    if (mr > 46) mr = 46;
    ui_rect(210, 79, 8, 46, COL_PANEL2);
    ui_rect(221, 79, 8, 46, COL_PANEL2);
    if (ml > 0) ui_rect(210, 79 + 46 - ml, 8, ml, ml > 38 ? COL_ROSE : COL_MAGENTA);
    if (mr > 0) ui_rect(221, 79 + 46 - mr, 8, mr, mr > 38 ? COL_ROSE : COL_CYAN);

    /* 16-Step Mini Playhead Strip */
    for (i = 0; i < 16u; i++) {
        int32_t sx = 8 + (int32_t)i * 14;
        uint16_t c = (sq->playing && sq->step == i) ? COL_CYAN : ((i & 3u) == 0u ? COL_BORDER : COL_PANEL2);
        ui_rect(sx, 134, 12, 6, c);
    }

    /* Interactive 27-Key Keyboard with live scale + root highlighting */
    ui_draw_keyboard(146, pt->scale, sq->held_keys, 0);
    ui_text(8, 184, "GLO:COACH  SEQ:GRID  ARP:CHORD", COL_DIM, 1);

    ui_draw_knobs(sy, trk, 0);
}

/* ---- Mode 1: 16-Step Sequencer Screen ---- */
static void ui_draw_seq(const synth_t *sy, const sequencer_t *sq, const ui_state_t *us)
{
    const pattern_t *pt = &sq->pat[sq->cur_pat];
    uint8_t atrk = sq->active_trk % TRK_COUNT;
    uint32_t t, s;

    /* Pattern title & Drum lane selector bar */
    ui_box(6, 31, 228, 22, COL_PANEL, COL_BORDER);
    ui_text(10, 38, "PAT:", COL_DIM, 1);
    ui_text(36, 38, pt->name, COL_MAGENTA, 1);
    if (atrk == TRK_DRUM) {
        for (t = 0; t < DRUM_LANES; t++) {
            int32_t lx = 104 + (int32_t)t * 32;
            uint8_t sel = (us->drum_lane == t);
            ui_rect(lx, 34, 30, 16, sel ? COL_ROSE : COL_BG);
            ui_text(lx + 3, 39, DRUM_LANE_NAMES[t], sel ? COL_TEXT : COL_DIM, 1);
        }
    } else {
        ui_text(112, 38, "WHITE KEYS=STEPS", COL_CYAN, 1);
    }

    /* 4-Track x 16-Step Matrix Grid (y = 58 .. 176) */
    for (t = 0; t < TRK_COUNT; t++) {
        int32_t ry = 58 + (int32_t)t * 29;
        uint8_t is_sel = (t == atrk);
        ui_box(4, ry, 232, 26, is_sel ? COL_PANEL2 : COL_PANEL, is_sel ? TRACK_COLS[t] : COL_BORDER);
        ui_text(8, ry + 9, TRACK_NAMES[t], sy->trk[t].mute ? COL_DIM : TRACK_COLS[t], 1);

        for (s = 0; s < SEQ_STEPS; s++) {
            int32_t cx = 36 + (int32_t)s * 12 + (int32_t)(s >> 2) * 2;
            uint8_t active = 0;
            if (t == TRK_DRUM) {
                /* Show active drum lane if selected, else show any drum hit */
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

    ui_text(8, 178, "16 WHITE KEYS: TOGGLE  EDIT:LANE", COL_DIM, 1);
    ui_draw_knobs(sy, atrk, 0);
}

/* ---- Mode 2: Interactive 6-Lesson Coach Screen ---- */
static void ui_draw_coach(const synth_t *sy, const sequencer_t *sq, const coach_t *co, uint32_t now_ms)
{
    const coach_lesson_info_t *info = &COACH_INFO[co->lesson % COACH_LESSONS];

    /* Lesson title & star rating */
    ui_box(6, 31, 228, 34, COL_PANEL, COL_AMBER);
    ui_text(12, 36, info->title, COL_AMBER, 1);
    ui_text(12, 50, info->subtitle, COL_TEXT, 1);

    /* Earned stars on top-right */
    uint32_t i;
    uint8_t st = co->stars[co->lesson];
    for (i = 0; i < 3u; i++) {
        ui_char(192 + (int32_t)i * 12, 36, '*', (i < st) ? COL_AMBER : COL_BORDER, 2);
    }

    /* Progress Bar */
    uint8_t goal = info->goal_steps ? info->goal_steps : 1u;
    int32_t pw = ((int32_t)(co->stage > goal ? goal : co->stage) * 224) / (int32_t)goal;
    ui_box(6, 69, 228, 12, COL_BG, COL_BORDER);
    if (pw > 0) ui_rect(8, 71, pw, 8, co->completed ? COL_GREEN : COL_MAGENTA);

    /* Action Prompt & Music Theory Tip Card */
    ui_box(6, 86, 228, 54, COL_PANEL2, co->completed ? COL_GREEN : COL_MAGENTA);
    ui_text(12, 92, co->prompt, COL_TEXT, 1);
    ui_text(12, 107, info->tip, COL_CYAN, 1);

    /* Live Feedback Banner or Score/Streak */
    if (co->feedback[0] && (int32_t)(co->feedback_until - now_ms) > 0) {
        ui_rect(12, 120, 216, 15, COL_BG);
        ui_text(18, 124, co->feedback, co->feedback_col, 1);
    } else {
        ui_text(12, 124, "SCORE:", COL_DIM, 1);
        ui_num(50, 124, co->score, COL_AMBER, 1);
        ui_text(112, 124, "STREAK:", COL_DIM, 1);
        ui_num(156, 124, co->streak, COL_GREEN, 1);
    }

    /* Guided Keyboard showing bright AMBER target keys! */
    ui_draw_keyboard(145, sq->pat[sq->cur_pat].scale, sq->held_keys, co->target_key_mask);
    ui_text(8, 184, "SELECT KNOB: LESSON  HOME:JAM", COL_DIM, 1);

    ui_draw_knobs(sy, sq->active_trk, co->target_knob);
}

/* ---- Mode 3: Mixer & Darkpop FX Screen ---- */
static void ui_draw_mix(const synth_t *sy, const sequencer_t *sq)
{
    uint32_t t;
    ui_text(10, 32, "TRACK MIXER (KEYS 1-4 MUTE)", COL_DIM, 1);

    for (t = 0; t < TRK_COUNT; t++) {
        int32_t x = 10 + (int32_t)t * 56;
        uint8_t sel = (t == sq->active_trk);
        ui_box(x, 46, 50, 102, COL_PANEL, sel ? TRACK_COLS[t] : COL_BORDER);
        ui_text(x + 12, 51, TRACK_NAMES[t], TRACK_COLS[t], 1);

        /* Vertical level fader */
        int32_t fh = ((int32_t)sy->trk[t].level * 60) / 127;
        ui_rect(x + 16, 65, 18, 60, COL_BG);
        if (fh > 0) ui_rect(x + 16, 65 + 60 - fh, 18, fh, sy->trk[t].mute ? COL_DIM : TRACK_COLS[t]);

        /* Mute pill */
        ui_rect(x + 6, 130, 38, 13, sy->trk[t].mute ? COL_ROSE : COL_GREEN);
        ui_text(x + 12, 133, sy->trk[t].mute ? "MUTE" : " ON ", COL_BG, 1);
    }

    /* Master FX Card */
    ui_box(10, 154, 220, 34, COL_PANEL2, COL_MAGENTA);
    ui_text(16, 160, "DARK DELAY FB:", COL_DIM, 1);
    ui_num(104, 160, sy->delay_fb, COL_CYAN, 1);
    ui_text(140, 160, sy->delay_div == 0 ? "1/8D" : (sy->delay_div == 1 ? "1/8 " : "1/4 "), COL_AMBER, 1);

    ui_text(16, 174, "TAPE DRIVE:", COL_DIM, 1);
    ui_num(88, 174, sy->tape_drive, COL_MAGENTA, 1);
    ui_text(132, 174, "SWING:", COL_DIM, 1);
    ui_num(172, 174, sq->swing, COL_TEXT, 1);
    ui_char(190, 174, '%', COL_DIM, 1);

    /* MIX-specific bottom 4-knob HUD matching ENC_KNOB1..4 in MODE_MIX */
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
static void ui_render_frame(const synth_t *sy, const sequencer_t *sq, const coach_t *co,
                            const ui_state_t *us, uint32_t now_ms)
{
    ui_clear(COL_BG);
    ui_draw_header(sy, sq, us);

    if (us->mode == MODE_JAM)        ui_draw_jam(sy, sq, us);
    else if (us->mode == MODE_SEQ)   ui_draw_seq(sy, sq, us);
    else if (us->mode == MODE_COACH) ui_draw_coach(sy, sq, co, now_ms);
    else                             ui_draw_mix(sy, sq);

    /* Optional floating status toast (Save confirm, Preset change, Rescue hint) */
    if (us->toast[0] && (int32_t)(us->toast_until - now_ms) > 0) {
        ui_box(24, 102, 192, 28, COL_BG, us->toast_col);
        ui_text(34, 112, us->toast, us->toast_col, 1);
    }
}

/* ---- OTA Update Overlay Screen ---- */
static void ui_render_ota(uint32_t step, int32_t code)
{
    ui_clear(COL_BG);
    ui_box(16, 60, 208, 120, COL_PANEL, COL_MAGENTA);
    ui_text(44, 76, "NOCTURNE-1 OTA", COL_MAGENTA, 2);
    ui_text(42, 108, "DO NOT UNPLUG USB", COL_AMBER, 1);
    int32_t bw = (step < 9u) ? (int32_t)((step > 6u ? 6u : step) * 30u) : 180;
    ui_box(30, 130, 180, 18, COL_BG, COL_BORDER);
    ui_rect(31, 131, bw, 16, (step >= 9u && code != 1) ? COL_ROSE : COL_CYAN);
}
