/* SPDX-License-Identifier: MPL-2.0
 * NOCTURNE-1 Interactive Hardware Coach (6 Guided Hands-On Lessons)
 *
 * Uses the FM-1's 41 physical key/button LEDs + 240x240 IPS display to teach:
 *   1. BEAT GRID  - 16-step darkpop Kick & Snare programming on the 16 white keys
 *   2. DARK SCALE - Playing the C Natural Minor scale (why b3 & b6 sound darkpop)
 *   3. POP CHORDS - Playing the iconic Cm -> Ab -> Eb -> Bb progression (with lit chord shapes)
 *   4. SUB GROOVE - Locking a Reese sub bassline to a live drum beat
 *   5. SYNTH LAB  - Hands-on FM, Cutoff, Decay & Dark Delay sound sculpting with Knobs 1..4
 *   6. NOIR ECHO  - Call-and-response darkpop melody ear-training & solo game!
 */
#pragma once
#include <stdint.h>
#include "nocturne_config.h"
#include "sequencer.h"

#define COACH_LESSONS 6u

typedef struct {
    const char *title;
    const char *subtitle;
    const char *tip;
    uint8_t     goal_steps;
} coach_lesson_info_t;

static const coach_lesson_info_t COACH_INFO[COACH_LESSONS] = {
    { "1:BEAT GRID",  "BUILD A DARKPOP BEAT",  "WHITE KEYS = 16 STEPS",   5 },
    { "2:DARK SCALE", "C MINOR SCALE WALK",    "b3(Eb) & b6(Ab)=MOOD",    8 },
    { "3:POP CHORDS", "i-VI-III-VII CHORDS",   "HOLD LIT CHORD KEYS",     4 },
    { "4:SUB GROOVE", "PLAY REESE BASSLINE",   "LOCK ROOT TO THE BEAT",   8 },
    { "5:SYNTH LAB",  "SCULPT DARKPOP TONE",   "TURN KNOBS 1 TO 4!",      4 },
    { "6:NOIR ECHO",  "CALL & RESPONSE SOLO",  "LISTEN THEN ECHO BACK",   8 },
};

typedef struct {
    uint8_t  lesson;          /* 0..5 */
    uint8_t  stage;           /* progress within current lesson */
    uint8_t  stars[COACH_LESSONS]; /* 0..3 earned stars (saved in Flash!) */
    uint16_t score;
    uint8_t  streak;
    uint8_t  demo_phase;      /* for Lesson 6 call-and-response: 1 = FM-1 playing motif */
    uint8_t  demo_idx;
    uint32_t demo_next_ms;
    uint32_t feedback_until;
    char     prompt[32];
    char     feedback[24];
    uint16_t feedback_col;    /* RGB565 feedback accent */
    uint32_t target_key_mask; /* physical keys 0..26 that should glow brightly! */
    uint8_t  target_knob;     /* 0 = none, 1..4 = KNOB1..KNOB4 highlighted */
    uint8_t  completed;
} coach_t;

static coach_t g_coach;

/* Helper: convert MIDI note (53..79) -> physical FM-1 key index 0..26, or -1 */
static int32_t midi_to_key(uint8_t midi)
{
    if (midi < KEY_MIDI_BASE || midi >= KEY_MIDI_BASE + (uint8_t)KEY_COUNT) return -1;
    return (int32_t)(midi - KEY_MIDI_BASE);
}

static void coach_set_str(char *dst, const char *src, uint32_t max_len)
{
    uint32_t i = 0;
    while (src[i] && i + 1u < max_len) { dst[i] = src[i]; i++; }
    dst[i] = '\0';
}

/* Lesson 1 targets: 3 Kicks (steps 0, 8, 10) then 2 Snares (steps 4, 12) */
static const uint8_t L1_STEP[5] = { 0, 8, 10, 4, 12 };
static const uint8_t L1_LANE[5] = { DRUM_KICK, DRUM_KICK, DRUM_KICK, DRUM_SNARE, DRUM_SNARE };

/* Lesson 2 targets: C4 Natural Minor ascending (C4, D4, Eb4, F4, G4, Ab4, Bb4, C5) */
static const uint8_t L2_NOTES[8] = { 60, 62, 63, 65, 67, 68, 70, 72 };
static const char *const L2_DEGREES[8] = {
    "PLAY C4 (ROOT 1)", "PLAY D4 (2ND)", "PLAY Eb4 (DARK b3)", "PLAY F4 (4TH)",
    "PLAY G4 (5TH)",    "PLAY Ab4 (DARK b6)", "PLAY Bb4 (b7)", "PLAY C5 (OCTAVE!)"
};

/* Lesson 3 targets: Darkpop i - VI - III - VII in C minor (Cm, Ab, Eb, Bb) */
static const uint8_t L3_CHORDS[4][3] = {
    { 60, 63, 67 }, /* Cm  (C4, Eb4, G4) */
    { 56, 60, 63 }, /* Ab  (Ab3, C4, Eb4) */
    { 63, 67, 70 }, /* Eb  (Eb4, G4, Bb4) */
    { 58, 62, 65 }, /* Bb  (Bb3, D4, F4) */
};
static const char *const L3_NAMES[4] = {
    "PLAY Cm (C+Eb+G)", "PLAY Ab (Ab+C+Eb)", "PLAY Eb (Eb+G+Bb)", "PLAY Bb (Bb+D+F)"
};

/* Lesson 4 targets: Bassline root walk synced to groove (C4, C4, Ab3, Ab3, Eb4, Eb4, Bb3, C4) */
static const uint8_t L4_NOTES[8] = { 60, 60, 56, 56, 63, 63, 58, 60 };
static const char *const L4_HINTS[8] = {
    "HIT C ROOT (BEAT 1)", "PULSE C AGAIN!", "DROP TO Ab!", "HOLD THAT Ab SUB!",
    "LIFT TO Eb!", "PULSE Eb SUB!", "RESOLVE ON Bb!", "LAND BACK ON C!"
};

/* Lesson 6: 2 call-and-response 4-note darkpop hooks (8 total notes) */
static const uint8_t L6_MOTIF[8] = { 60, 63, 67, 68,  67, 65, 63, 60 };

static void coach_refresh_prompt(coach_t *c, sequencer_t *sq, synth_t *sy)
{
    c->target_key_mask = 0;
    c->target_knob = 0;

    if (c->completed) {
        coach_set_str(c->prompt, "LESSON COMPLETE! ENC->NEXT", sizeof(c->prompt));
        return;
    }

    switch (c->lesson) {
    case 0: { /* BEAT GRID */
        uint8_t st = L1_STEP[c->stage];
        uint8_t k  = WHITE_KEY_IDX[st];
        c->target_key_mask = 1u << k;
        if (L1_LANE[c->stage] == DRUM_KICK)
            coach_set_str(c->prompt, "TAP LIT KEY: ADD KICK", sizeof(c->prompt));
        else
            coach_set_str(c->prompt, "TAP LIT KEY: ADD SNARE", sizeof(c->prompt));
        break;
    }
    case 1: { /* DARK SCALE */
        int32_t k = midi_to_key(L2_NOTES[c->stage]);
        if (k >= 0) c->target_key_mask = 1u << (uint32_t)k;
        coach_set_str(c->prompt, L2_DEGREES[c->stage], sizeof(c->prompt));
        break;
    }
    case 2: { /* POP CHORDS */
        uint32_t i;
        if (sq->chord_assist) {
            int32_t k = midi_to_key(L3_CHORDS[c->stage][0]);
            if (k >= 0) c->target_key_mask = 1u << (uint32_t)k;
        } else {
            for (i = 0; i < 3u; i++) {
                int32_t k = midi_to_key(L3_CHORDS[c->stage][i]);
                if (k >= 0) c->target_key_mask |= 1u << (uint32_t)k;
            }
        }
        coach_set_str(c->prompt, L3_NAMES[c->stage], sizeof(c->prompt));
        break;
    }
    case 3: { /* SUB GROOVE */
        int32_t k = midi_to_key(L4_NOTES[c->stage]);
        if (k >= 0) c->target_key_mask = 1u << (uint32_t)k;
        coach_set_str(c->prompt, L4_HINTS[c->stage], sizeof(c->prompt));
        break;
    }
    case 4: { /* SYNTH LAB */
        c->target_knob = (uint8_t)(c->stage + 1u);
        if (c->stage == 0u)      coach_set_str(c->prompt, "TURN K1 CUTOFF > 95", sizeof(c->prompt));
        else if (c->stage == 1u) coach_set_str(c->prompt, "TURN K2 FM/RES > 85", sizeof(c->prompt));
        else if (c->stage == 2u) coach_set_str(c->prompt, "TURN K3 DECAY  > 95", sizeof(c->prompt));
        else                     coach_set_str(c->prompt, "TURN K4 DELAY  > 85", sizeof(c->prompt));
        break;
    }
    case 5: { /* NOIR ECHO */
        if (c->demo_phase) {
            coach_set_str(c->prompt, "LISTEN TO THE HOOK...", sizeof(c->prompt));
            if (c->demo_idx > 0u) {
                uint8_t base = (c->stage >= 4u) ? 4u : 0u;
                int32_t k = midi_to_key(L6_MOTIF[base + c->demo_idx - 1u]);
                if (k >= 0) c->target_key_mask = 1u << (uint32_t)k;
            }
        } else {
            int32_t k = midi_to_key(L6_MOTIF[c->stage]);
            if (k >= 0) c->target_key_mask = 1u << (uint32_t)k;
            coach_set_str(c->prompt, "YOUR TURN! ECHO THE HOOK", sizeof(c->prompt));
        }
        break;
    }
    }
    (void)sy;
}

static void coach_start_lesson(coach_t *c, uint8_t lesson, sequencer_t *sq, synth_t *sy, uint32_t now_ms)
{
    uint32_t i;
    c->lesson         = lesson % COACH_LESSONS;
    c->stage          = 0;
    c->completed      = 0;
    c->streak         = 0;
    c->demo_phase     = 0;
    c->demo_idx       = 0;
    c->feedback[0]    = '\0';
    c->feedback_until = 0;

    /* Configure musical backing environment suited to each lesson! */
    sq->cur_pat = 0; /* C Minor darkpop foundation */
    sq->octave_shift = 0;
    seq_update_tempo(sq, sy);

    if (c->lesson == 0u) {
        /* Clear kicks & snares so the user builds the beat themselves, keep crisp hat! */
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
        /* Scale walk: quiet drums, clean lead sound */
        seq_load_factory_patterns(sq);
        sy->trk[TRK_DRUM].mute  = 1;
        sy->trk[TRK_BASS].mute  = 1;
        sy->trk[TRK_CHORD].mute = 1;
        sy->trk[TRK_LEAD].mute  = 0;
        sq->active_trk = TRK_LEAD;
        sq->playing = 0;
        seq_stop_voices(sq, sy);
    } else if (c->lesson == 2u) {
        /* Chords over drums */
        seq_load_factory_patterns(sq);
        sy->trk[TRK_DRUM].mute  = 0;
        sy->trk[TRK_BASS].mute  = 1;
        sy->trk[TRK_CHORD].mute = 0;
        sy->trk[TRK_LEAD].mute  = 1;
        sq->active_trk = TRK_CHORD;
        sq->playing = 1;
    } else if (c->lesson == 3u) {
        /* Sub bass groove over drums + velvet chords */
        seq_load_factory_patterns(sq);
        sy->trk[TRK_DRUM].mute  = 0;
        sy->trk[TRK_BASS].mute  = 0;
        sy->trk[TRK_CHORD].mute = 0;
        sy->trk[TRK_LEAD].mute  = 1;
        sq->active_trk = TRK_BASS;
        /* Silence sequenced bass so user plays it live */
        for (i = 0; i < 16u; i++) sq->pat[0].bass_note[i] = 0;
        sq->playing = 1;
    } else if (c->lesson == 4u) {
        /* Synth Lab: play full loop with dark low cutoff so user sweeps it wide open! */
        seq_load_factory_patterns(sq);
        for (i = 0; i < TRK_COUNT; i++) sy->trk[i].mute = 0;
        sq->active_trk = TRK_LEAD;
        sy->trk[TRK_LEAD].cutoff     = 32;
        sy->trk[TRK_LEAD].fm_reso    = 28;
        sy->trk[TRK_LEAD].decay      = 35;
        sy->trk[TRK_LEAD].delay_send = 20;
        sq->playing = 1;
    } else {
        /* Noir Echo: call-and-response over drums + bass! */
        seq_load_factory_patterns(sq);
        sy->trk[TRK_DRUM].mute  = 0;
        sy->trk[TRK_BASS].mute  = 0;
        sy->trk[TRK_CHORD].mute = 0;
        sy->trk[TRK_LEAD].mute  = 0;
        for (i = 0; i < 16u; i++) sq->pat[0].lead_note[i] = 0;
        sq->active_trk = TRK_LEAD;
        sq->playing = 1;
        c->demo_phase   = 1;
        c->demo_idx     = 0;
        c->demo_next_ms = now_ms + 450u;
    }
    coach_refresh_prompt(c, sq, sy);
}

static void coach_award_step(coach_t *c, sequencer_t *sq, synth_t *sy, uint32_t now_ms, const char *msg)
{
    c->stage++;
    c->streak++;
    c->score += (uint16_t)(100u + (uint16_t)c->streak * 25u);
    coach_set_str(c->feedback, msg, sizeof(c->feedback));
    c->feedback_col   = 0x07E0u; /* bright neon green */
    c->feedback_until = now_ms + 1100u;

    if (c->lesson == 5u && c->stage == 4u) {
        /* Start second 4-note call-and-response phrase */
        c->demo_phase   = 1;
        c->demo_idx     = 0;
        c->demo_next_ms = now_ms + 700u;
    }

    if (c->stage >= COACH_INFO[c->lesson].goal_steps) {
        c->completed = 1;
        uint8_t earned = (c->streak >= COACH_INFO[c->lesson].goal_steps) ? 3u :
                         (c->streak >= 2u ? 2u : 1u);
        if (earned > c->stars[c->lesson]) c->stars[c->lesson] = earned;
        coach_set_str(c->feedback, "*** MASTERED! ***", sizeof(c->feedback));
        c->feedback_col   = 0xF81Fu; /* neon darkpop magenta */
        c->feedback_until = now_ms + 3000u;
    }
    coach_refresh_prompt(c, sq, sy);
}

/* Handle physical key press while in MODE_COACH */
static void coach_on_key(coach_t *c, uint8_t key_idx, uint32_t held_mask, sequencer_t *sq, synth_t *sy, uint32_t now_ms)
{
    if (c->completed) return;
    uint8_t midi = (uint8_t)(KEY_MIDI_BASE + key_idx);

    if (c->lesson == 0u) {
        uint8_t want_st   = L1_STEP[c->stage];
        uint8_t want_lane = L1_LANE[c->stage];
        int8_t  got_st    = KEY_TO_STEP[key_idx];
        if (got_st == (int8_t)want_st) {
            sq->pat[0].drum[want_lane][want_st] = 127;
            synth_trig_drum(sy, want_lane, 127);
            coach_award_step(c, sq, sy, now_ms, want_lane == DRUM_KICK ? "PUNCHY KICK!" : "CRISP SNARE!");
        } else {
            c->streak = 0;
            coach_set_str(c->feedback, "TAP THE LIT KEY!", sizeof(c->feedback));
            c->feedback_col   = 0xFD20u;
            c->feedback_until = now_ms + 900u;
        }
    } else if (c->lesson == 1u) {
        if (midi == L2_NOTES[c->stage]) {
            coach_award_step(c, sq, sy, now_ms, "CLEAN NOTE!");
        } else {
            c->streak = 0;
            coach_set_str(c->feedback, "FOLLOW LIT LED", sizeof(c->feedback));
            c->feedback_col   = 0xFD20u;
            c->feedback_until = now_ms + 800u;
        }
    } else if (c->lesson == 2u) {
        if (sq->chord_assist) {
            if (midi == L3_CHORDS[c->stage][0])
                coach_award_step(c, sq, sy, now_ms, "LUSH CHORD!");
        } else {
            /* Check if all 3 chord tones are held OR if the target mask is satisfied */
            if ((held_mask & c->target_key_mask) == c->target_key_mask && c->target_key_mask != 0u) {
                coach_award_step(c, sq, sy, now_ms, "PERFECT TRIAD!");
            }
        }
    } else if (c->lesson == 3u) {
        if (midi == L4_NOTES[c->stage]) {
            /* Check rhythmic lock: downbeat steps 0,4,8,12 or offbeats get PERFECT */
            uint8_t st = sq->step & 3u;
            coach_award_step(c, sq, sy, now_ms, (st == 0u || st == 3u) ? "PERFECT LOCK!" : "GOOD GROOVE!");
        } else {
            c->streak = 0;
            coach_set_str(c->feedback, "HIT LIT BASS ROOT", sizeof(c->feedback));
            c->feedback_col   = 0xFD20u;
            c->feedback_until = now_ms + 800u;
        }
    } else if (c->lesson == 5u && !c->demo_phase) {
        if (midi == L6_MOTIF[c->stage]) {
            coach_award_step(c, sq, sy, now_ms, "ECHO LOCKED!");
        } else {
            c->streak = 0;
            coach_set_str(c->feedback, "LISTEN & RETRY", sizeof(c->feedback));
            c->feedback_col   = 0xFD20u;
            c->feedback_until = now_ms + 900u;
        }
    }
}

/* Periodic tick in main loop (handles Lesson 5 knob targets + Lesson 6 call playback) */
static void coach_tick(coach_t *c, sequencer_t *sq, synth_t *sy, uint32_t now_ms)
{
    if (c->completed) return;

    if (c->lesson == 4u) {
        const track_params_t *tp = &sy->trk[sq->active_trk];
        if (c->stage == 0u && tp->cutoff >= 95u)
            coach_award_step(c, sq, sy, now_ms, "FILTER OPEN!");
        else if (c->stage == 1u && tp->fm_reso >= 85u)
            coach_award_step(c, sq, sy, now_ms, "FM SHIMMER!");
        else if (c->stage == 2u && tp->decay >= 95u)
            coach_award_step(c, sq, sy, now_ms, "LUSH TAIL!");
        else if (c->stage == 3u && tp->delay_send >= 85u)
            coach_award_step(c, sq, sy, now_ms, "DARKPOP SPACE!");
    } else if (c->lesson == 5u && c->demo_phase) {
        if ((int32_t)(now_ms - c->demo_next_ms) >= 0) {
            uint8_t base = (c->stage >= 4u) ? 4u : 0u;
            if (c->demo_idx < 4u) {
                uint8_t mn = L6_MOTIF[base + c->demo_idx];
                synth_note_on(sy, TRK_LEAD, mn, 112);
                c->demo_idx++;
                c->demo_next_ms = now_ms + 420u;
                coach_refresh_prompt(c, sq, sy);
            } else {
                synth_all_notes_off(sy);
                c->demo_phase = 0;
                coach_refresh_prompt(c, sq, sy);
            }
        }
    }
}

static void coach_init(coach_t *c)
{
    uint32_t i;
    for (i = 0; i < sizeof(*c); i++) ((uint8_t *)c)[i] = 0;
}
