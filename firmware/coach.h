/* SPDX-License-Identifier: MPL-2.0
 * Dusk & Dawn — Basic 3-Step Sequencer & Darkpop Quick Tutorial
 *
 * Keeps a clear, fun, hands-on sequencer & music-theory walkthrough accessible via GLO,
 * without forcing rigid single-path play. Every prompt uses ONLY real printed M-VAVE FM-1
 * hardware labels (SELECT knob, SEL button, HOME, SEQ, EDIT, KNOB 1..4).
 */
#pragma once
#include <stdint.h>
#include "nocturne_config.h"
#include "sequencer.h"

#define TUTOR_LESSONS 3u

typedef struct {
    const char *title;
    const char *subtitle;
    const char *tip;
    uint8_t     goal_steps;
} tutor_lesson_info_t;

static const tutor_lesson_info_t TUTOR_INFO[TUTOR_LESSONS] = {
    { "1:16-STEP BEAT", "PROGRAM A DARKPOP GROOVE", "16 WHITE KEYS = STEPS 1-16", 5 },
    { "2:BASS & SCALE", "PLAY ROOT & 5TH SUB KEYS", "BREATHING KEYS = ANCHORS",   4 },
    { "3:SCULPT TONE",  "SHAPE FILTER & DARK DLY",  "TURN KNOB 1 AND KNOB 4",     2 },
};

typedef struct {
    uint8_t  lesson;                  /* 0..2 */
    uint8_t  stage;
    uint8_t  stars[TUTOR_LESSONS];    /* 0..3 stars (saved in Flash) */
    uint16_t score;
    uint8_t  streak;
    uint32_t feedback_until;
    char     prompt[34];
    char     feedback[26];
    uint16_t feedback_col;
    uint32_t target_key_mask;         /* physical keys 0..26 to highlight */
    uint8_t  target_knob;             /* 0 = none, 1..4 = KNOB 1..4 */
    uint8_t  completed;
} tutor_t;

static tutor_t g_tutor;

static void tutor_set_str(char *dst, const char *src, uint32_t max_len)
{
    uint32_t i = 0;
    while (src[i] && i + 1u < max_len) { dst[i] = src[i]; i++; }
    dst[i] = '\0';
}

/* Lesson 1 targets: 3 Kicks (steps 0, 8, 10) + 2 Snares (steps 4, 12) */
static const uint8_t T1_STEP[5] = { 0, 8, 10, 4, 12 };
static const uint8_t T1_LANE[5] = { DRUM_KICK, DRUM_KICK, DRUM_KICK, DRUM_SNARE, DRUM_SNARE };

static void tutor_refresh_prompt(tutor_t *c, const sequencer_t *sq)
{
    c->target_key_mask = 0;
    c->target_knob = 0;

    if (c->completed) {
        /* Real FM-1 hardware controls ONLY: SEL button, SELECT knob, or HOME button! */
        tutor_set_str(c->prompt, "DONE! PRESS SEL OR HOME", sizeof(c->prompt));
        return;
    }

    if (c->lesson == 0u) {
        uint8_t st = T1_STEP[c->stage];
        uint8_t k  = WHITE_KEY_IDX[st];
        c->target_key_mask = 1u << k;
        if (T1_LANE[c->stage] == DRUM_KICK)
            tutor_set_str(c->prompt, "TAP LIT WHITE KEY: KICK", sizeof(c->prompt));
        else
            tutor_set_str(c->prompt, "TAP LIT WHITE KEY: SNARE", sizeof(c->prompt));
    } else if (c->lesson == 1u) {
        /* Light ALL Bass anchor keys in current scale — player can pick ANY lit bass root! */
        uint8_t sc = sq->pat[sq->cur_pat].scale;
        uint32_t i;
        for (i = 0; i < KEY_COUNT; i++) {
            uint8_t lv = theory_key_led_level(sc, CAT_BASS, (uint8_t)(KEY_MIDI_BASE + i), 1);
            if (lv == 3u) c->target_key_mask |= 1u << i;
        }
        tutor_set_str(c->prompt, "PLAY ANY LIT BASS KEY (4X)", sizeof(c->prompt));
    } else {
        if (c->stage == 0u) {
            c->target_knob = 1;
            tutor_set_str(c->prompt, "TURN KNOB 1 (CUTOFF > 95)", sizeof(c->prompt));
        } else {
            c->target_knob = 4;
            tutor_set_str(c->prompt, "TURN KNOB 4 (DELAY > 80)", sizeof(c->prompt));
        }
    }
}

static void tutor_start_lesson(tutor_t *c, uint8_t lesson, sequencer_t *sq, synth_t *sy, uint32_t now_ms)
{
    uint32_t i;
    c->lesson         = lesson % TUTOR_LESSONS;
    c->stage          = 0;
    c->completed      = 0;
    c->streak         = 0;
    c->feedback[0]    = '\0';
    c->feedback_until = 0;

    sq->cur_pat = 0;
    sq->octave_shift = 0;
    seq_update_tempo(sq, sy);

    if (c->lesson == 0u) {
        for (i = 0; i < 16u; i++) {
            sq->pat[0].drum[DRUM_KICK][i]  = 0;
            sq->pat[0].drum[DRUM_SNARE][i] = 0;
        }
        sy->trk[TRK_DRUM].mute  = 0;
        sy->trk[TRK_BASS].mute  = 1;
        sy->trk[TRK_CHORD].mute = 1;
        sy->trk[TRK_LEAD].mute  = 1;
        sq->active_trk = TRK_DRUM;
        sq->playing = 1;
    } else if (c->lesson == 1u) {
        seq_load_factory_patterns(sq);
        sy->trk[TRK_DRUM].mute  = 0;
        sy->trk[TRK_BASS].mute  = 0;
        sy->trk[TRK_CHORD].mute = 0;
        sy->trk[TRK_LEAD].mute  = 1;
        for (i = 0; i < 16u; i++) sq->pat[0].bass_note[i] = 0;
        sq->active_trk = TRK_BASS;
        sq->playing = 1;
    } else {
        seq_load_factory_patterns(sq);
        for (i = 0; i < TRK_COUNT; i++) sy->trk[i].mute = 0;
        sq->active_trk = TRK_LEAD;
        sy->trk[TRK_LEAD].cutoff     = 34;
        sy->trk[TRK_LEAD].delay_send = 20;
        sq->playing = 1;
    }
    (void)now_ms;
    tutor_refresh_prompt(c, sq);
}

static void tutor_award(tutor_t *c, const sequencer_t *sq, uint32_t now_ms, const char *msg)
{
    c->stage++;
    c->streak++;
    c->score += (uint16_t)(100u + (uint16_t)c->streak * 25u);
    tutor_set_str(c->feedback, msg, sizeof(c->feedback));
    c->feedback_col   = 0x07E0u;
    c->feedback_until = now_ms + 1100u;

    if (c->stage >= TUTOR_INFO[c->lesson].goal_steps) {
        c->completed = 1;
        if (c->stars[c->lesson] < 3u) c->stars[c->lesson] = 3u;
        tutor_set_str(c->feedback, "*** STEP COMPLETE! ***", sizeof(c->feedback));
        c->feedback_col   = 0xF81Fu;
        c->feedback_until = now_ms + 2500u;
    }
    tutor_refresh_prompt(c, sq);
}

static void tutor_on_key(tutor_t *c, uint8_t key_idx, sequencer_t *sq, synth_t *sy, uint32_t now_ms)
{
    if (c->completed) return;

    if (c->lesson == 0u) {
        uint8_t want_st   = T1_STEP[c->stage];
        uint8_t want_lane = T1_LANE[c->stage];
        int8_t  got_st    = KEY_TO_STEP[key_idx];
        if (got_st == (int8_t)want_st) {
            sq->pat[0].drum[want_lane][want_st] = 127;
            synth_trig_drum(sy, want_lane, 127);
            tutor_award(c, sq, now_ms, want_lane == DRUM_KICK ? "KICK LOCKED!" : "SNARE LOCKED!");
        } else {
            c->streak = 0;
            tutor_set_str(c->feedback, "TRY THE LIT WHITE KEY", sizeof(c->feedback));
            c->feedback_col   = 0xFD20u;
            c->feedback_until = now_ms + 900u;
        }
    } else if (c->lesson == 1u) {
        /* Any in-scale key advances the groove — never locks the player into one note! */
        uint8_t midi = (uint8_t)(KEY_MIDI_BASE + key_idx);
        if (scale_contains(sq->pat[sq->cur_pat].scale, midi)) {
            tutor_award(c, sq, now_ms, "NICE SUB GROOVE!");
        } else {
            tutor_set_str(c->feedback, "OUTSIDE SCALE (TRY LIT)", sizeof(c->feedback));
            c->feedback_col   = 0xFD20u;
            c->feedback_until = now_ms + 800u;
        }
    }
}

static void tutor_tick(tutor_t *c, const sequencer_t *sq, const synth_t *sy, uint32_t now_ms)
{
    if (c->completed || c->lesson != 2u) return;
    const track_params_t *tp = &sy->trk[sq->active_trk];
    if (c->stage == 0u && tp->cutoff >= 95u)
        tutor_award(c, sq, now_ms, "BRIGHT DARKPOP FILTER!");
    else if (c->stage == 1u && tp->delay_send >= 80u)
        tutor_award(c, sq, now_ms, "SHIMMER DELAY ON!");
}

static void tutor_init(tutor_t *c)
{
    uint32_t i;
    for (i = 0; i < sizeof(*c); i++) ((uint8_t *)c)[i] = 0;
}
