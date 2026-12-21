/* SPDX-License-Identifier: MPL-2.0
 * NOCTURNE-1 16-Step 4-Track Darkpop Sequencer, Scale/Chord Engine & Arpeggiator
 */
#pragma once
#include <stdint.h>
#include "nocturne_config.h"
#include "synth.h"

#define SEQ_STEPS        16u
#define PATTERN_COUNT    4u
#define SCALE_COUNT      5u

/* ---- Darkpop Music Theory: Scales & Chords ---- */
typedef struct {
    const char *name;
    const char *short_name;
    uint8_t root_pc;      /* 0=C, 1=C#, ..., 11=B */
    uint16_t mask;        /* bit (pc) = 1 if pitch class is in scale */
    uint8_t intervals[7]; /* 7 scale degrees in semitones above root */
} dark_scale_t;

static const dark_scale_t DARK_SCALES[SCALE_COUNT] = {
    /* 0: C Natural Minor (Aeolian): C D Eb F G Ab Bb — iconic darkpop */
    { "C MINOR",  "Cm ",  0, 0x05ADu, { 0, 2, 3, 5, 7, 8, 10 } },
    /* 1: A Natural Minor: A B C D E F G — all white keys, super beginner-friendly */
    { "A MINOR",  "Am ",  9, 0x0AB5u, { 0, 2, 3, 5, 7, 8, 10 } },
    /* 2: D Dorian: D E F G A B C — club darkpop & moody synthwave */
    { "D DORIAN", "Dm ",  2, 0x0AB5u, { 0, 2, 3, 5, 7, 9, 10 } },
    /* 3: F Harmonic Minor: F G Ab Bb C Db E — gothic / dramatic darkpop */
    { "F HARMIN", "FmH",  5, 0x07B3u, { 0, 2, 3, 5, 7, 8, 11 } },
    /* 4: E Phrygian: E F G A B C D — eerie nocturnal darkpop */
    { "E PHRYG ", "EmP",  4, 0x0AB5u, { 0, 1, 3, 5, 7, 8, 10 } },
};

static const char *const NOTE_NAMES[12] = {
    "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"
};

static inline int scale_contains(uint8_t sc, uint8_t midi)
{
    if (sc >= SCALE_COUNT) sc = 0;
    return (DARK_SCALES[sc].mask >> (midi % 12u)) & 1u;
}

static inline int scale_is_root(uint8_t sc, uint8_t midi)
{
    if (sc >= SCALE_COUNT) sc = 0;
    return (midi % 12u) == DARK_SCALES[sc].root_pc;
}

/* Snap any MIDI note to the nearest note in the selected darkpop scale */
static uint8_t scale_snap(uint8_t sc, uint8_t midi)
{
    if (scale_contains(sc, midi)) return midi;
    if (midi > 0u && scale_contains(sc, (uint8_t)(midi - 1u))) return (uint8_t)(midi - 1u);
    if (midi < 127u && scale_contains(sc, (uint8_t)(midi + 1u))) return (uint8_t)(midi + 1u);
    return midi;
}

/* Build a diatonic 3-note triad on `root_midi` inside `sc` and write its chord label */
static void scale_build_triad(uint8_t sc, uint8_t root_midi, uint8_t out_notes[3], char out_label[8])
{
    if (sc >= SCALE_COUNT) sc = 0;
    const dark_scale_t *ds = &DARK_SCALES[sc];
    uint8_t r = scale_snap(sc, root_midi);
    uint8_t pc = (uint8_t)((r + 12u - ds->root_pc) % 12u);
    uint32_t deg = 0, i;
    for (i = 0; i < 7u; i++) {
        if (ds->intervals[i] == pc) { deg = i; break; }
    }
    uint8_t deg3 = (uint8_t)((deg + 2u) % 7u);
    uint8_t deg5 = (uint8_t)((deg + 4u) % 7u);
    int32_t i3 = (int32_t)ds->intervals[deg3] - (int32_t)ds->intervals[deg];
    int32_t i5 = (int32_t)ds->intervals[deg5] - (int32_t)ds->intervals[deg];
    if (i3 <= 0) i3 += 12;
    if (i5 <= 0) i5 += 12;

    out_notes[0] = r;
    out_notes[1] = (uint8_t)(r + i3);
    out_notes[2] = (uint8_t)(r + i5);

    if (out_label) {
        const char *nn = NOTE_NAMES[r % 12u];
        uint32_t k = 0;
        while (nn[k] && k < 3u) { out_label[k] = nn[k]; k++; }
        if (i3 == 3 && i5 == 6)      { out_label[k++] = 'd'; out_label[k++] = 'i'; out_label[k++] = 'm'; }
        else if (i3 == 3)            { out_label[k++] = 'm'; }
        else if (i3 == 4 && i5 == 8) { out_label[k++] = '+'; }
        out_label[k] = '\0';
    }
}

static void format_note_name(uint8_t midi, char buf[6])
{
    const char *nn = NOTE_NAMES[midi % 12u];
    int32_t oct = (int32_t)(midi / 12u) - 1;
    uint32_t k = 0;
    while (nn[k]) { buf[k] = nn[k]; k++; }
    if (oct < 0) { buf[k++] = '-'; oct = -oct; }
    buf[k++] = (char)('0' + (oct % 10));
    buf[k] = '\0';
}

/* ---- 16-Step Pattern Struct (compact, flash-friendly!) ---- */
typedef struct {
    char    name[12];
    uint8_t bpm;
    uint8_t scale;
    uint8_t drum[DRUM_LANES][SEQ_STEPS]; /* 0=off, 88=hit, 127=accent */
    uint8_t bass_note[SEQ_STEPS];        /* 0=rest, MIDI 28..60 */
    uint8_t bass_vel[SEQ_STEPS];
    uint8_t chord_note[SEQ_STEPS];       /* 0=rest, MIDI root -> plays triad */
    uint8_t chord_vel[SEQ_STEPS];
    uint8_t lead_note[SEQ_STEPS];        /* 0=rest, MIDI 48..84 */
    uint8_t lead_vel[SEQ_STEPS];
} pattern_t;

/* ---- Arpeggiator Modes ---- */
enum {
    ARP_OFF  = 0,
    ARP_UP   = 1,
    ARP_DOWN = 2,
    ARP_DARK = 3, /* Octaving darkpop pulse (root, root+12, next, next+12) */
    ARP_COUNT = 4
};
static const char *const ARP_NAMES[ARP_COUNT] = { "OFF ", "UP  ", "DOWN", "DARK" };

/* ---- Sequencer Runtime State ---- */
typedef struct {
    pattern_t pat[PATTERN_COUNT];
    uint8_t   cur_pat;
    uint8_t   playing;
    uint8_t   recording;
    uint8_t   step;             /* 0..15 current playhead step */
    uint8_t   swing;            /* 0..35 % darkpop swing on odd 16ths */
    uint8_t   arp_mode;         /* ARP_* */
    uint8_t   arp_step;
    uint8_t   chord_assist;     /* 1 = one-finger darkpop triad chords in JAM mode */
    uint8_t   scale_lock;       /* 1 = snap keys to darkpop scale */

    uint32_t  sample_acc;       /* sample-accurate 16th-note clock accumulator */
    uint32_t  step_samples;     /* samples per 16th note */
    uint32_t  total_steps;      /* monotonic step counter for Coach timing */

    /* Active sequenced notes (released cleanly on next step or stop) */
    uint8_t   playing_bass;
    uint8_t   playing_chord[3];
    uint8_t   playing_lead;
    uint8_t   playing_arp;

    /* Live held keyboard bitmask (from main loop, read by arp/sequencer) */
    volatile uint32_t held_keys;
    volatile int8_t   octave_shift; /* -2..+2 */
    volatile uint8_t  active_trk;
    volatile uint8_t  step_edge;    /* incremented on every step advance for UI/Coach */
} sequencer_t;

static sequencer_t g_seq;

static void seq_update_tempo(sequencer_t *sq, synth_t *sy)
{
    uint32_t bpm = sq->pat[sq->cur_pat].bpm;
    if (bpm < 60u) bpm = 60u;
    if (bpm > 180u) bpm = 180u;
    /* 16th note = (FS * 60) / (bpm * 4) = (FS * 15) / bpm */
    sq->step_samples = (NOCT_SAMPLE_RATE * 15u) / bpm;
    synth_set_bpm(sy, bpm);
}

/* ---- 4 Curated Darkpop Factory Grooves ---- */
static void seq_load_factory_patterns(sequencer_t *sq)
{
    uint32_t p, i, l;
    for (p = 0; p < PATTERN_COUNT; p++) {
        pattern_t *pt = &sq->pat[p];
        for (i = 0; i < sizeof(*pt); i++) ((uint8_t *)pt)[i] = 0;
    }

    /* Pattern 0: MIDNIGHT (112 BPM, C Minor) — pulsing darkpop anthemic groove (Cm - Ab - Eb - Bb) */
    {
        pattern_t *pt = &sq->pat[0];
        const char *nm = "MIDNIGHT";
        for (i = 0; nm[i]; i++) pt->name[i] = nm[i];
        pt->bpm = 112; pt->scale = 0; /* C Minor */
        static const uint8_t k[16]  = {127,0,0,0, 0,0,0,0, 118,0,104,0, 0,0,90,0};
        static const uint8_t sn[16] = {0,0,0,0, 127,0,0,0, 0,0,0,0, 127,0,0,65};
        static const uint8_t hh[16] = {96,0,76,0, 96,0,76,82, 96,0,76,0, 96,0,84,66};
        static const uint8_t pc[16] = {0,0,0,78, 0,0,0,0, 0,0,0,84, 0,0,70,0};
        static const uint8_t bs[16] = {36,0,36,0, 36,0,39,0, 44,0,44,0, 46,0,43,0};
        static const uint8_t ch[16] = {60,0,0,0,  0,0,56,0,  0,0,63,0,  0,0,58,0};
        static const uint8_t ld[16] = {72,0,0,75, 0,0,79,0,  75,0,0,74, 0,0,70,0};
        for (i = 0; i < 16u; i++) {
            pt->drum[DRUM_KICK][i]  = k[i];
            pt->drum[DRUM_SNARE][i] = sn[i];
            pt->drum[DRUM_HAT][i]   = hh[i];
            pt->drum[DRUM_PERC][i]  = pc[i];
            pt->bass_note[i]  = bs[i]; pt->bass_vel[i]  = bs[i] ? 112 : 0;
            pt->chord_note[i] = ch[i]; pt->chord_vel[i] = ch[i] ? 96  : 0;
            pt->lead_note[i]  = ld[i]; pt->lead_vel[i]  = ld[i] ? 92  : 0;
        }
    }

    /* Pattern 1: NEON RAIN (100 BPM, A Minor) — moody Billie/Weeknd nocturnal bounce */
    {
        pattern_t *pt = &sq->pat[1];
        const char *nm = "NEON RAIN";
        for (i = 0; nm[i]; i++) pt->name[i] = nm[i];
        pt->bpm = 100; pt->scale = 1; /* A Minor */
        static const uint8_t k[16]  = {127,0,0,98, 0,0,0,0, 0,0,120,0, 0,0,0,80};
        static const uint8_t sn[16] = {0,0,0,0, 127,0,0,0, 0,0,0,0, 127,0,0,0};
        static const uint8_t hh[16] = {88,60,84,0, 88,60,96,60, 88,60,84,0, 88,60,96,70};
        static const uint8_t pc[16] = {0,0,0,0, 0,0,90,0, 0,0,0,0, 0,80,0,0};
        static const uint8_t bs[16] = {33,0,0,33, 0,0,40,0, 41,0,0,41, 0,0,38,0};
        static const uint8_t ch[16] = {57,0,0,0,  0,0,0,0,  53,0,0,0,  55,0,0,0};
        static const uint8_t ld[16] = {0,0,69,0,  72,0,76,0, 0,0,74,0,  71,0,69,0};
        for (i = 0; i < 16u; i++) {
            pt->drum[DRUM_KICK][i]  = k[i];
            pt->drum[DRUM_SNARE][i] = sn[i];
            pt->drum[DRUM_HAT][i]   = hh[i];
            pt->drum[DRUM_PERC][i]  = pc[i];
            pt->bass_note[i]  = bs[i]; pt->bass_vel[i]  = bs[i] ? 115 : 0;
            pt->chord_note[i] = ch[i]; pt->chord_vel[i] = ch[i] ? 90  : 0;
            pt->lead_note[i]  = ld[i]; pt->lead_vel[i]  = ld[i] ? 88  : 0;
        }
    }

    /* Pattern 2: VELVET (122 BPM, D Dorian) — driving dark electro-pop four-on-the-floor */
    {
        pattern_t *pt = &sq->pat[2];
        const char *nm = "VELVET";
        for (i = 0; nm[i]; i++) pt->name[i] = nm[i];
        pt->bpm = 122; pt->scale = 2; /* D Dorian */
        static const uint8_t k[16]  = {127,0,0,0, 122,0,0,0, 127,0,0,0, 122,0,0,88};
        static const uint8_t sn[16] = {0,0,0,0, 120,0,0,0, 0,0,0,0, 120,0,0,0};
        static const uint8_t hh[16] = {0,0,104,0, 0,0,104,0, 0,0,104,0, 0,0,104,76};
        static const uint8_t pc[16] = {0,72,0,0, 0,0,0,86, 0,72,0,0, 0,0,0,0};
        static const uint8_t bs[16] = {38,0,38,50, 38,0,38,0, 36,0,36,48, 43,0,41,0};
        static const uint8_t ch[16] = {62,0,0,0,  0,0,60,0,  0,0,55,0,  0,0,57,0};
        static const uint8_t ld[16] = {74,77,0,81, 0,77,74,0, 72,76,0,79, 0,76,74,0};
        for (i = 0; i < 16u; i++) {
            pt->drum[DRUM_KICK][i]  = k[i];
            pt->drum[DRUM_SNARE][i] = sn[i];
            pt->drum[DRUM_HAT][i]   = hh[i];
            pt->drum[DRUM_PERC][i]  = pc[i];
            pt->bass_note[i]  = bs[i]; pt->bass_vel[i]  = bs[i] ? 114 : 0;
            pt->chord_note[i] = ch[i]; pt->chord_vel[i] = ch[i] ? 94  : 0;
            pt->lead_note[i]  = ld[i]; pt->lead_vel[i]  = ld[i] ? 90  : 0;
        }
    }

    /* Pattern 3: SHADOW (92 BPM, F Harmonic Minor) — haunting slow darkpop drama */
    {
        pattern_t *pt = &sq->pat[3];
        const char *nm = "SHADOW";
        for (i = 0; nm[i]; i++) pt->name[i] = nm[i];
        pt->bpm = 92; pt->scale = 3; /* F Harmonic Minor */
        static const uint8_t k[16]  = {127,0,0,0, 0,0,102,0, 0,0,0,92, 0,0,0,0};
        static const uint8_t sn[16] = {0,0,0,0, 0,0,0,0, 127,0,0,0, 0,0,0,0};
        static const uint8_t hh[16] = {84,0,68,0, 84,0,68,0, 84,0,76,90, 84,0,68,0};
        static const uint8_t pc[16] = {0,0,0,0, 92,0,0,0, 0,0,0,0, 0,0,92,0};
        static const uint8_t bs[16] = {29,0,0,0,  0,0,29,0,  37,0,0,0,  36,0,0,0};
        static const uint8_t ch[16] = {53,0,0,0,  0,0,0,0,   61,0,0,0,  60,0,0,0};
        static const uint8_t ld[16] = {65,0,68,0, 72,0,73,0, 72,0,68,0, 64,0,0,0};
        for (i = 0; i < 16u; i++) {
            pt->drum[DRUM_KICK][i]  = k[i];
            pt->drum[DRUM_SNARE][i] = sn[i];
            pt->drum[DRUM_HAT][i]   = hh[i];
            pt->drum[DRUM_PERC][i]  = pc[i];
            pt->bass_note[i]  = bs[i]; pt->bass_vel[i]  = bs[i] ? 118 : 0;
            pt->chord_note[i] = ch[i]; pt->chord_vel[i] = ch[i] ? 98  : 0;
            pt->lead_note[i]  = ld[i]; pt->lead_vel[i]  = ld[i] ? 94  : 0;
        }
    }
    (void)l;
}

static void seq_init(sequencer_t *sq, synth_t *sy)
{
    uint32_t i;
    for (i = 0; i < sizeof(*sq); i++) ((uint8_t *)sq)[i] = 0;
    seq_load_factory_patterns(sq);
    sq->cur_pat      = 0;
    sq->playing      = 0;
    sq->scale_lock   = 1; /* beginner-friendly: darkpop scale lock ON by default */
    sq->chord_assist = 0;
    sq->swing        = 12;
    sq->active_trk   = TRK_LEAD;
    seq_update_tempo(sq, sy);
}

static void seq_stop_voices(sequencer_t *sq, synth_t *sy)
{
    uint32_t i;
    if (sq->playing_bass) { synth_note_off(sy, TRK_BASS, sq->playing_bass); sq->playing_bass = 0; }
    for (i = 0; i < 3u; i++) {
        if (sq->playing_chord[i]) { synth_note_off(sy, TRK_CHORD, sq->playing_chord[i]); sq->playing_chord[i] = 0; }
    }
    if (sq->playing_lead) { synth_note_off(sy, TRK_LEAD, sq->playing_lead); sq->playing_lead = 0; }
    if (sq->playing_arp)  { synth_note_off(sy, TRK_LEAD, sq->playing_arp);  sq->playing_arp = 0; }
}

static void seq_trigger_step(sequencer_t *sq, synth_t *sy, uint8_t st)
{
    const pattern_t *pt = &sq->pat[sq->cur_pat];
    uint32_t l, i;

    /* 1. Drums */
    for (l = 0; l < DRUM_LANES; l++) {
        if (pt->drum[l][st]) synth_trig_drum(sy, (uint8_t)l, pt->drum[l][st]);
    }
    /* 2. Bass */
    if (pt->bass_note[st]) {
        if (sq->playing_bass) synth_note_off(sy, TRK_BASS, sq->playing_bass);
        synth_note_on(sy, TRK_BASS, pt->bass_note[st], pt->bass_vel[st]);
        sq->playing_bass = pt->bass_note[st];
    } else if (sq->playing_bass && (st & 1u)) {
        synth_note_off(sy, TRK_BASS, sq->playing_bass);
        sq->playing_bass = 0;
    }
    /* 3. Chords (expands root into lush diatonic darkpop triad!) */
    if (pt->chord_note[st]) {
        uint8_t tri[3];
        for (i = 0; i < 3u; i++)
            if (sq->playing_chord[i]) synth_note_off(sy, TRK_CHORD, sq->playing_chord[i]);
        scale_build_triad(pt->scale, pt->chord_note[st], tri, 0);
        for (i = 0; i < 3u; i++) {
            synth_note_on(sy, TRK_CHORD, tri[i], pt->chord_vel[st]);
            sq->playing_chord[i] = tri[i];
        }
    }
    /* 4. Lead (if arpeggiator isn't currently taking over with held keys) */
    uint32_t held = sq->held_keys;
    if (sq->arp_mode != ARP_OFF && held) {
        uint8_t notes[8], n = 0;
        for (i = 0; i < KEY_COUNT && n < 8u; i++) {
            if (held & (1u << i)) {
                int32_t m = KEY_MIDI_BASE + (int32_t)i + (int32_t)sq->octave_shift * 12;
                if (m < 24) m = 24;
                if (m > 108) m = 108;
                uint8_t mn = sq->scale_lock ? scale_snap(pt->scale, (uint8_t)m) : (uint8_t)m;
                notes[n++] = mn;
            }
        }
        if (n > 0u) {
            uint8_t idx = (uint8_t)(sq->arp_step % n);
            uint8_t out_n = notes[idx];
            if (sq->arp_mode == ARP_DOWN) {
                out_n = notes[(n - 1u) - idx];
            } else if (sq->arp_mode == ARP_DARK) {
                uint8_t base_i = (uint8_t)((sq->arp_step >> 1) % n);
                out_n = (uint8_t)(notes[base_i] + ((sq->arp_step & 1u) ? 12u : 0u));
            }
            if (sq->playing_arp) synth_note_off(sy, TRK_LEAD, sq->playing_arp);
            synth_note_on(sy, TRK_LEAD, out_n, 108);
            sq->playing_arp = out_n;
            sq->arp_step++;
        }
    } else {
        if (sq->playing_arp) { synth_note_off(sy, TRK_LEAD, sq->playing_arp); sq->playing_arp = 0; }
        if (pt->lead_note[st]) {
            if (sq->playing_lead) synth_note_off(sy, TRK_LEAD, sq->playing_lead);
            synth_note_on(sy, TRK_LEAD, pt->lead_note[st], pt->lead_vel[st]);
            sq->playing_lead = pt->lead_note[st];
        } else if (sq->playing_lead) {
            synth_note_off(sy, TRK_LEAD, sq->playing_lead);
            sq->playing_lead = 0;
        }
    }
}

/* Called once per audio block (256 frames) from ALNK0 ISR */
static void seq_tick_audio(sequencer_t *sq, synth_t *sy, uint32_t frames)
{
    if (!sq->playing) return;
    sq->sample_acc += frames;
    /* Apply subtle darkpop swing on odd 16th steps */
    uint32_t target = sq->step_samples;
    if (sq->swing) {
        int32_t delta = (int32_t)((sq->step_samples * (uint32_t)sq->swing) / 100u);
        target = (sq->step & 1u) ? (uint32_t)((int32_t)target - delta) : (uint32_t)((int32_t)target + delta);
    }
    if (sq->sample_acc >= target) {
        sq->sample_acc -= target;
        seq_trigger_step(sq, sy, sq->step);
        sq->step = (uint8_t)((sq->step + 1u) & 15u);
        sq->total_steps++;
        sq->step_edge++;
    }
}
