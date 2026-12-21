/* SPDX-License-Identifier: MPL-2.0
 * Dusk & Dawn — 4-Track Darkpop Synthesizer & Stereo FX Engine (40 Curated Patches)
 *
 * Tracks (10 patches each = 40 distinct procedural DSP presets):
 *   TRK_DRUM  (0) : 10 Darkpop Drum Kits (distinct Kicks, Gated/Clap/Vinyl Snares, Trap/Shimmer Hi-Hats, Perc)
 *   TRK_BASS  (1) : 4 Sub Basses [SUB] + 6 Darkpop Synth Basses [BAS] (Mono w/ glide & 2-pole SVF)
 *   TRK_CHORD (2) : 4 Lush Pads [PAD] + 3 Synths [SYN] + 3 Plucks [PLK] (3-voice stereo poly)
 *   TRK_LEAD  (3) : 4 Leads [LED] + 3 Synths [SYN] + 3 Plucks [PLK] (2-voice poly + vibrato LFO)
 *
 * Anti-Stuck-Note Design:
 *   - Every voice tracks its owner (VOICE_LIVE vs VOICE_SEQ) so sequencer playback and live
 *     keyboard presses never clobber each other's note-off events.
 *   - synth_release_all_live() guarantees zero stuck keys whenever all physical keys are up.
 *   - Pluck/percussive patches (sustain == 0) naturally decay to silence even while held.
 *   - Zero dynamic allocation, zero double-precision math, CPU.md-safe 64-bit multiplies.
 */
#pragma once
#include <stdint.h>
#include "nocturne_config.h"
#include "dsp_math.h"

#define PRESETS_PER_TRACK 10u

/* ---- Drum Lane Indices ---- */
enum {
    DRUM_KICK  = 0,
    DRUM_SNARE = 1,
    DRUM_HAT   = 2,
    DRUM_PERC  = 3,
    DRUM_LANES = 4
};

/* Voice ownership flags to prevent sequencer/keyboard note-off collisions */
enum {
    VOICE_OWNER_SEQ  = 0,
    VOICE_OWNER_LIVE = 1,
    VOICE_OWNER_MIDI = 2
};

/* ---- Per-Track Parameters (editable via KNOB 1..4 + PRESETS + MIX) ---- */
typedef struct {
    uint8_t preset;     /* 0..9 curated darkpop preset */
    uint8_t cutoff;     /* 0..127 -> KNOB 1: Brightness / Filter Cutoff / Hat & Kit Tone */
    uint8_t fm_reso;    /* 0..127 -> KNOB 2: FM Depth / Resonance / Snare Snap & Punch */
    uint8_t decay;      /* 0..127 -> KNOB 3: Envelope Decay / Release / Tail */
    uint8_t delay_send; /* 0..127 -> KNOB 4: Stereo Dark Delay Send */
    uint8_t level;      /* 0..127 -> Mixer Volume */
    uint8_t mute;       /* 0 = active, 1 = muted */
} track_params_t;

typedef struct {
    const char *name;       /* <= 10 chars */
    uint8_t cat;            /* CAT_DRUM / SUB / BASS / PAD / SYNTH / PLUCK / LEAD */
    uint8_t cutoff;
    uint8_t fm_reso;
    uint8_t decay;
    uint8_t delay_send;
    uint8_t fm_ratio;       /* 1..6 harmonic ratio (or drum style selector on TRK_DRUM) */
    uint8_t attack;         /* 0..127 attack slowness (or snare style on TRK_DRUM) */
    uint8_t wave_mix;       /* 0..127 blend between FM/sub and saw/tri (or hat style on TRK_DRUM) */
    uint8_t sustain;        /* 0 = percussive pluck/decay, 1 = sustained while key held */
} darkpop_preset_t;

static const char *const CAT_TAGS[7] = {
    "DRM", "SUB", "BAS", "PAD", "SYN", "PLK", "LED"
};

static const char *const CAT_HINTS[7] = {
    "F-B:KICK C-E:SNR F-B:HAT", /* CAT_DRUM  */
    "LIT: ROOT & 5TH SUB KEYS", /* CAT_SUB   */
    "LIT: DARKPOP BASS ROOTS",  /* CAT_BASS  */
    "LIT: TRIAD CHORD TONES",   /* CAT_PAD   */
    "LIT: CHORD & SCALE KEYS",  /* CAT_SYNTH */
    "LIT: MELODIC HOOK TONES",  /* CAT_PLUCK */
    "LIT: HOOK & TENSION KEYS"  /* CAT_LEAD  */
};

/* 40 Curated Dusk & Dawn Darkpop Patches (10 per track) */
static const darkpop_preset_t TRACK_PRESETS[TRK_COUNT][PRESETS_PER_TRACK] = {
    /* ==== TRK_DRUM: 10 Darkpop Drum Kits (varied Kicks, Snares & Hi-Hats!) ====
     * fm_ratio = kick style (1=808, 2=punch, 3=electro, 4=sub-boom)
     * attack   = snare style (0=tight, 1=gated-80s, 2=clap-snap, 3=vinyl-dust, 4=metallic)
     * wave_mix = hat style (0..30=micro-tight, 31..65=trap-crisp, 66..95=sizzle-open, 96..127=shaker-airy) */
    {
        { "808 NOIR",   CAT_DRUM,  82,  76,  78, 20, 1, 0,  45, 0 },
        { "GATED 84",   CAT_DRUM,  94,  88,  96, 36, 2, 1,  78, 0 },
        { "TRAP HAT",   CAT_DRUM, 108,  84,  68, 18, 1, 2,  52, 0 },
        { "VINYL SNAR", CAT_DRUM,  66,  64,  74, 24, 2, 3, 108, 0 },
        { "CYBER CRSH", CAT_DRUM, 102, 104,  80, 30, 3, 4,  84, 0 },
        { "SUB THUMP",  CAT_DRUM,  60,  96, 104, 14, 4, 0,  28, 0 },
        { "NOIR CLAP",  CAT_DRUM,  90,  80,  72, 32, 2, 2,  58, 0 },
        { "GOTH TOMS",  CAT_DRUM,  72,  90,  90, 42, 4, 4,  74, 0 },
        { "DAWN POP",   CAT_DRUM, 104,  72,  66, 26, 2, 1, 100, 0 },
        { "MINIMAL",    CAT_DRUM,  98,  56,  44, 16, 2, 0,  18, 0 },
    },
    /* ==== TRK_BASS: 4 Dedicated SUBs + 6 Darkpop Synth BASSes ==== */
    {
        { "808 DEEP",   CAT_SUB,   34,  32,  96,  6, 1,  2,  14, 1 },
        { "VELVET SUB", CAT_SUB,   28,  20,  92,  8, 1,  8,   8, 1 },
        { "DUSK SUB",   CAT_SUB,   42,  46,  86, 12, 2,  4,  28, 1 },
        { "HEARTBEAT",  CAT_SUB,   38,  58,  62,  8, 1,  1,  22, 0 },
        { "REESE SUB",  CAT_BASS,  48,  54,  78, 14, 1,  6,  94, 1 },
        { "DARK SAW",   CAT_BASS,  66,  70,  60, 18, 2,  2, 114, 1 },
        { "FM GROWL",   CAT_BASS,  76,  96,  64, 22, 3,  3,  66, 1 },
        { "ACID PLK",   CAT_BASS,  56, 102,  46, 26, 1,  1, 118, 0 },
        { "MOOG PLS",   CAT_BASS,  52,  64,  72, 14, 2,  4,  88, 1 },
        { "NOIR DONK",  CAT_BASS,  72,  88,  48, 20, 4,  1,  36, 0 },
    },
    /* ==== TRK_CHORD: 4 Lush PADs + 3 Darkpop SYNTHs + 3 PLUCKs ==== */
    {
        { "VELVET PAD", CAT_PAD,   56,  34, 106, 66, 2, 42,  58, 1 },
        { "DUSK FOG",   CAT_PAD,   42,  26, 114, 78, 1, 56,  72, 1 },
        { "DAWN STR",   CAT_PAD,   78,  44, 102, 62, 2, 34,  96, 1 },
        { "CHOIR FX",   CAT_PAD,   64,  62, 108, 76, 3, 46,  42, 1 },
        { "NEON KEYS",  CAT_SYNTH, 74,  58,  74, 52, 2,  5,  44, 1 },
        { "NOIR BRASS", CAT_SYNTH, 68,  46,  84, 48, 1, 22, 108, 1 },
        { "POLY SAW",   CAT_SYNTH, 84,  52,  68, 56, 1,  4, 118, 1 },
        { "GLASS PLK",  CAT_PLUCK, 92,  76,  52, 72, 3,  1,  18, 0 },
        { "KALIMBA",    CAT_PLUCK, 76,  86,  46, 60, 4,  1,  12, 0 },
        { "RAIN DROP",  CAT_PLUCK, 98,  64,  40, 86, 5,  1,  24, 0 },
    },
    /* ==== TRK_LEAD: 4 Expressive LEADs + 3 SYNTHs + 3 PLUCKs ==== */
    {
        { "NOIR SAW",   CAT_LEAD,  84,  64,  68, 62, 2,  4, 104, 1 },
        { "CYBER FM",   CAT_LEAD,  96,  88,  64, 70, 3,  2,  34, 1 },
        { "GHOST VOX",  CAT_LEAD,  62,  48,  94, 84, 3, 28,  40, 1 },
        { "DAWN SINE",  CAT_LEAD,  72,  26,  82, 68, 1,  8,  10, 1 },
        { "RETRO SQ",   CAT_SYNTH, 78,  70,  62, 54, 2,  3,  76, 1 },
        { "HYPER ARP",  CAT_SYNTH, 94,  60,  42, 72, 2,  1,  92, 0 },
        { "ACID LEAD",  CAT_SYNTH, 68, 108,  56, 58, 1,  2, 116, 1 },
        { "CRYSTAL BL", CAT_PLUCK, 98,  84,  64, 80, 4,  1,  14, 0 },
        { "DARK HARP",  CAT_PLUCK, 82,  74,  58, 74, 3,  1,  32, 0 },
        { "NEON PLK",   CAT_PLUCK, 90,  66,  44, 66, 2,  1,  68, 0 },
    }
};

static const char *const TRACK_NAMES[TRK_COUNT] = { "DRUM", "BASS", "CHRD", "LEAD" };
static const char *const DRUM_LANE_NAMES[DRUM_LANES] = { "KICK", "SNAR", "HAT ", "PERC" };

/* ---- Voice State Structs ---- */
typedef struct {
    uint8_t  active;
    uint32_t ph;
    uint32_t ph2;
    uint32_t inc;
    int32_t  env;       /* Q24: 0..(1<<24) */
    int32_t  p_env;     /* pitch / mod envelope Q24 */
    int32_t  vel;       /* Q15 */
    dsp_svf_t svf;
} drum_voice_t;

typedef struct {
    uint8_t  active;
    uint8_t  gate;
    uint8_t  owner;     /* VOICE_OWNER_* */
    uint8_t  note;
    uint32_t ph1;
    uint32_t ph2;
    uint32_t sub_ph;
    uint32_t cur_inc;
    uint32_t tgt_inc;
    int32_t  env;       /* Q24 */
    int32_t  fenv;      /* Q24 */
    int32_t  vel;       /* Q15 */
    dsp_svf_t svf;
} bass_voice_t;

typedef struct {
    uint8_t  active;
    uint8_t  gate;
    uint8_t  owner;     /* VOICE_OWNER_* */
    uint8_t  note;
    uint32_t car_ph;
    uint32_t mod_ph;
    uint32_t det_ph;
    uint32_t inc;
    int32_t  env;       /* Q24 */
    int32_t  fenv;      /* Q24 */
    int32_t  vel;       /* Q15 */
    dsp_svf_t svf;
} poly_voice_t;

#define CHORD_VOICES 3u
#define LEAD_VOICES  2u

/* Stereo Ping-Pong Delay Buffer: 16384 frames * 2 ch * 2 bytes = 64 KB in .pool SRAM */
#define DELAY_MASK   16383u
#define DELAY_LEN    16384u
static int16_t synth_dly_l[DELAY_LEN] NOCT_POOL;
static int16_t synth_dly_r[DELAY_LEN] NOCT_POOL;

/* Live scope ring for the 240x240 UI waveform display (64 samples) */
#define SCOPE_LEN 64u

typedef struct {
    track_params_t trk[TRK_COUNT];
    uint8_t  delay_fb;      /* 0..127 stereo dark delay feedback */
    uint8_t  delay_div;     /* 0 = 1/8D, 1 = 1/8, 2 = 1/4 */
    uint8_t  tape_drive;    /* 0..127 master analog saturation */
    uint8_t  master_vol;    /* 0..127 (driven by MASTER pot) */
    int32_t  master_smooth; /* Q15 smoothed gain */
    uint32_t delay_samples; /* synced to BPM */
    uint32_t dly_idx;
    int32_t  dly_lp_l;
    int32_t  dly_lp_r;
    uint32_t lfo_ph;        /* global slow vibrato / shimmer LFO */

    drum_voice_t drum[DRUM_LANES];
    bass_voice_t bass;
    poly_voice_t chord[CHORD_VOICES];
    poly_voice_t lead[LEAD_VOICES];

    /* UI metering (written by audio ISR, read by main loop) */
    volatile int16_t  scope[SCOPE_LEN];
    volatile uint16_t peak_l;
    volatile uint16_t peak_r;
    volatile uint32_t active_voices;
} synth_t;

static synth_t g_synth;

static inline const darkpop_preset_t *synth_cur_preset(const synth_t *s, uint32_t t)
{
    uint8_t p = s->trk[t % TRK_COUNT].preset % PRESETS_PER_TRACK;
    return &TRACK_PRESETS[t % TRK_COUNT][p];
}

static void synth_apply_preset(synth_t *s, uint32_t t, uint8_t p)
{
    if (t >= TRK_COUNT) return;
    p = (uint8_t)(p % PRESETS_PER_TRACK);
    const darkpop_preset_t *pr = &TRACK_PRESETS[t][p];
    s->trk[t].preset     = p;
    s->trk[t].cutoff     = pr->cutoff;
    s->trk[t].fm_reso    = pr->fm_reso;
    s->trk[t].decay      = pr->decay;
    s->trk[t].delay_send = pr->delay_send;
}

static void synth_set_bpm(synth_t *s, uint32_t bpm)
{
    if (bpm < 60u) bpm = 60u;
    if (bpm > 180u) bpm = 180u;
    uint32_t qtr = (NOCT_SAMPLE_RATE * 60u) / bpm;
    uint32_t d;
    if (s->delay_div == 0u)      d = (qtr * 3u) >> 2;
    else if (s->delay_div == 1u) d = qtr >> 1;
    else                         d = qtr;
    if (d < 1024u) d = 1024u;
    if (d > DELAY_LEN - 64u) d = DELAY_LEN - 64u;
    s->delay_samples = d;
}

static void synth_init(synth_t *s)
{
    uint32_t i;
    for (i = 0; i < sizeof(*s); i++) ((uint8_t *)s)[i] = 0;
    for (i = 0; i < DELAY_LEN; i++) {
        synth_dly_l[i] = 0;
        synth_dly_r[i] = 0;
    }
    s->trk[TRK_DRUM].level  = 112;
    s->trk[TRK_BASS].level  = 108;
    s->trk[TRK_CHORD].level = 88;
    s->trk[TRK_LEAD].level  = 92;
    synth_apply_preset(s, TRK_DRUM,  0); /* 808 NOIR */
    synth_apply_preset(s, TRK_BASS,  4); /* REESE SUB */
    synth_apply_preset(s, TRK_CHORD, 0); /* VELVET PAD */
    synth_apply_preset(s, TRK_LEAD,  0); /* NOIR SAW */
    s->delay_fb      = 66;
    s->delay_div     = 0;
    s->tape_drive    = 44;
    s->master_vol    = 100;
    s->master_smooth = 25600;
    synth_set_bpm(s, 112u);
}

static void synth_all_notes_off(synth_t *s)
{
    uint32_t i;
    s->bass.gate = 0;
    for (i = 0; i < CHORD_VOICES; i++) s->chord[i].gate = 0;
    for (i = 0; i < LEAD_VOICES; i++)  s->lead[i].gate = 0;
}

/* Release ONLY voices owned by `owner` (prevents stuck live notes without cutting sequenced groove!) */
static void synth_release_owner(synth_t *s, uint8_t owner)
{
    uint32_t i;
    if (s->bass.owner == owner) s->bass.gate = 0;
    for (i = 0; i < CHORD_VOICES; i++)
        if (s->chord[i].owner == owner) s->chord[i].gate = 0;
    for (i = 0; i < LEAD_VOICES; i++)
        if (s->lead[i].owner == owner) s->lead[i].gate = 0;
}

static inline uint8_t synth_bass_clamp_note(uint8_t note)
{
    int32_t bn = (int32_t)note;
    while (bn > 52) bn -= 12;
    while (bn < 28) bn += 12;
    return (uint8_t)bn;
}

/* ---- Trigger API ---- */

static void synth_trig_drum(synth_t *s, uint8_t lane, uint8_t vel)
{
    if (lane >= DRUM_LANES || s->trk[TRK_DRUM].mute) return;
    const darkpop_preset_t *pr = synth_cur_preset(s, TRK_DRUM);
    drum_voice_t *v = &s->drum[lane];
    v->active = 1;
    v->ph     = 0;
    v->ph2    = 0;
    v->env    = (1 << 24) - 1;
    v->p_env  = (1 << 24) - 1;
    v->vel    = (int32_t)vel * 258;
    v->svf.lp = 0;
    v->svf.bp = 0;
    if (lane == DRUM_KICK) {
        /* Kit kick tuning: 808 deep vs punchy pop vs electro vs sub-boom */
        uint8_t kn = (pr->fm_ratio == 4u) ? 28u : (pr->fm_ratio == 1u ? 30u : (pr->fm_ratio == 3u ? 34u : 32u));
        v->inc = dsp_midi_inc(kn);
    } else if (lane == DRUM_SNARE) {
        uint8_t sn = (pr->attack == 3u) ? 50u : (pr->attack == 4u ? 60u : 55u);
        v->inc = dsp_midi_inc(sn);
    } else if (lane == DRUM_HAT) {
        uint8_t hn = (pr->wave_mix < 35u) ? 102u : (pr->wave_mix < 70u ? 96u : 90u);
        v->inc = dsp_midi_inc(hn);
    } else {
        v->inc = dsp_midi_inc(67u + (pr->fm_ratio & 3u) * 2u);
    }
}

static void synth_note_on_ex(synth_t *s, uint8_t trk, uint8_t note, uint8_t vel, uint8_t owner)
{
    uint32_t i;
    if (trk >= TRK_COUNT || vel == 0u) return;
    if (trk == TRK_DRUM) {
        synth_trig_drum(s, note & 3u, vel);
        return;
    }
    if (trk == TRK_BASS) {
        bass_voice_t *b = &s->bass;
        uint8_t bn = synth_bass_clamp_note(note);
        uint32_t inc = dsp_midi_inc(bn);
        if (!b->active || !b->gate) {
            b->cur_inc = inc;
            b->ph1 = 0;
            b->ph2 = 0x20000000u;
            b->sub_ph = 0;
        }
        b->tgt_inc = inc;
        b->note    = bn;
        b->owner   = owner;
        b->active  = 1;
        b->gate    = 1;
        b->env     = (1 << 24) - 1;
        b->fenv    = (1 << 24) - 1;
        b->vel     = (int32_t)vel * 258;
        return;
    }
    poly_voice_t *pool = (trk == TRK_CHORD) ? s->chord : s->lead;
    uint32_t nvoices   = (trk == TRK_CHORD) ? CHORD_VOICES : LEAD_VOICES;
    const darkpop_preset_t *pr = synth_cur_preset(s, trk);

    uint32_t pick = 0;
    int32_t  min_env = 0x7FFFFFFF;
    for (i = 0; i < nvoices; i++) {
        if (pool[i].active && pool[i].note == note && pool[i].owner == owner) { pick = i; break; }
        if (!pool[i].active) { pick = i; break; }
        if (pool[i].env < min_env) { min_env = pool[i].env; pick = i; }
    }
    poly_voice_t *v = &pool[pick];
    v->active = 1;
    v->gate   = 1;
    v->owner  = owner;
    v->note   = note;
    v->inc    = dsp_midi_inc(note);
    v->vel    = (int32_t)vel * 258;
    v->fenv   = (1 << 24) - 1;
    if (pr->attack <= 8u) {
        v->env    = (1 << 24) - 1;
        v->car_ph = 0;
        v->mod_ph = 0;
        v->det_ph = 0x40000000u;
    }
}

static void synth_note_off_ex(synth_t *s, uint8_t trk, uint8_t note, uint8_t owner)
{
    uint32_t i;
    if (trk == TRK_BASS) {
        uint8_t bn = synth_bass_clamp_note(note);
        if (s->bass.note == bn && s->bass.owner == owner) s->bass.gate = 0;
        return;
    }
    if (trk == TRK_CHORD) {
        for (i = 0; i < CHORD_VOICES; i++)
            if (s->chord[i].note == note && s->chord[i].owner == owner) s->chord[i].gate = 0;
    } else if (trk == TRK_LEAD) {
        for (i = 0; i < LEAD_VOICES; i++)
            if (s->lead[i].note == note && s->lead[i].owner == owner) s->lead[i].gate = 0;
    }
}

/* Convenience wrappers defaulting to live owner */
static void synth_note_on(synth_t *s, uint8_t trk, uint8_t note, uint8_t vel)
{
    synth_note_on_ex(s, trk, note, vel, VOICE_OWNER_LIVE);
}
static void synth_note_off(synth_t *s, uint8_t trk, uint8_t note)
{
    synth_note_off_ex(s, trk, note, VOICE_OWNER_LIVE);
}

/* ---- Core Real-Time Audio Block Renderer (called from ALNK0 ISR, 256 stereo frames) ---- */
static void synth_render(synth_t *s, int32_t *out_q23, uint32_t frames)
{
    uint32_t n, i;
    const track_params_t *p_drum  = &s->trk[TRK_DRUM];
    const track_params_t *p_bass  = &s->trk[TRK_BASS];
    const track_params_t *p_chord = &s->trk[TRK_CHORD];
    const track_params_t *p_lead  = &s->trk[TRK_LEAD];

    const darkpop_preset_t *pr_drum  = synth_cur_preset(s, TRK_DRUM);
    const darkpop_preset_t *pr_bass  = synth_cur_preset(s, TRK_BASS);
    const darkpop_preset_t *pr_chord = synth_cur_preset(s, TRK_CHORD);
    const darkpop_preset_t *pr_lead  = synth_cur_preset(s, TRK_LEAD);

    /* Drum kit character tuned by kit style + K3 Decay */
    int32_t kick_dec  = (pr_drum->fm_ratio == 4u ? 32740 : 32718) + ((int32_t)p_drum->decay >> 2);
    int32_t snare_dec = (pr_drum->attack == 1u ? 32695 : 32625) + ((int32_t)p_drum->decay * 9 >> 4);
    int32_t hat_dec   = (pr_drum->wave_mix > 65u ? 32540 : 32320) + ((int32_t)p_drum->decay * 2);
    int32_t perc_dec  = 32550 + ((int32_t)p_drum->decay);
    if (kick_dec  > 32763) kick_dec  = 32763;
    if (snare_dec > 32758) snare_dec = 32758;
    if (hat_dec   > 32748) hat_dec   = 32748;
    if (perc_dec  > 32750) perc_dec  = 32750;

    int32_t bass_rel  = 32675 + ((int32_t)p_bass->decay * 5 >> 3);
    int32_t chord_rel = 32690 + ((int32_t)p_chord->decay * 9 >> 4);
    int32_t lead_rel  = 32680 + ((int32_t)p_lead->decay * 9 >> 4);
    if (bass_rel  > 32763) bass_rel  = 32763;
    if (chord_rel > 32764) chord_rel = 32764;
    if (lead_rel  > 32762) lead_rel  = 32762;

    int32_t bass_q  = 30000 - ((int32_t)p_bass->fm_reso * 150);
    int32_t lead_q  = 30000 - ((int32_t)p_lead->fm_reso * 140);
    int32_t chord_q = 28000 - ((int32_t)p_chord->fm_reso * 95);
    if (bass_q  < 10500) bass_q  = 10500;
    if (lead_q  < 11000) lead_q  = 11000;
    if (chord_q < 13500) chord_q = 13500;

    int32_t dly_fb_q15 = (int32_t)s->delay_fb * 205;
    int32_t drive_q15  = 32768 + ((int32_t)s->tape_drive * 220);
    int32_t target_vol = (int32_t)s->master_vol * 258;

    uint32_t dly_read_l = (s->dly_idx - s->delay_samples) & DELAY_MASK;
    uint32_t dly_read_r = (s->dly_idx - ((s->delay_samples * 3u) >> 2)) & DELAY_MASK;

    uint16_t pk_l = 0, pk_r = 0;
    uint32_t voices_on = 0;

    for (n = 0; n < frames; n++) {
        int32_t mix_l = 0, mix_r = 0;
        int32_t send_l = 0, send_r = 0;

        s->lfo_ph += 506000u;
        int32_t lfo = dsp_sin(s->lfo_ph);

        /* ==== 1. DARKPOP DRUMS (10 distinct kits!) ==== */
        if (!p_drum->mute) {
            int32_t d_sum = 0;
            if (s->drum[DRUM_KICK].active) {
                drum_voice_t *k = &s->drum[DRUM_KICK];
                uint32_t sw_mul = (pr_drum->fm_ratio == 3u) ? 2100u : (pr_drum->fm_ratio == 4u ? 1150u : 1500u);
                k->ph += k->inc + (uint32_t)(k->p_env >> 10) * sw_mul;
                int32_t body = dsp_sin(k->ph);
                int32_t click = (k->p_env > (1 << 22)) ? (dsp_noise_q15() >> 2) : 0;
                int32_t sig = soft_clip_q15(((body + click) * (96 + p_drum->fm_reso)) >> 6);
                sig = mul_q15(sig, k->env >> 9);
                d_sum += mul_q15(sig, k->vel);
                k->env   = mul_q15(k->env, kick_dec);
                k->p_env = mul_q15(k->p_env, 31900);
                if (k->env < 512) k->active = 0;
            }
            if (s->drum[DRUM_SNARE].active) {
                drum_voice_t *sn = &s->drum[DRUM_SNARE];
                sn->ph += sn->inc + (uint32_t)(sn->p_env >> 11) * 420u;
                int32_t body = dsp_sin(sn->ph);
                /* Snare style variation: tight / gated-80s / clap-burst / vinyl-lo / metallic-FM */
                int32_t cut_i = (pr_drum->attack == 3u) ? (28 + (p_drum->cutoff >> 2)) : (44 + (p_drum->cutoff >> 2));
                if (cut_i > 120) cut_i = 120;
                int32_t nz = dsp_svf_hp(&sn->svf, dsp_noise_q15(), DSP_SVF_F[cut_i], 22000);
                int32_t env_s = sn->env >> 9;
                if (pr_drum->attack == 1u && sn->env > (1 << 21)) {
                    /* Gated 80s snare: holds bright plateau then drops sharply */
                    env_s = 30000;
                } else if (pr_drum->attack == 2u && sn->p_env > (1 << 21)) {
                    /* Layered darkpop handclap multi-burst envelope */
                    if ((sn->p_env >> 19) & 1u) nz = (nz * 3) >> 1;
                } else if (pr_drum->attack == 4u) {
                    /* Metallic FM snare overtone */
                    sn->ph2 += sn->inc * 3u + 900000u;
                    body = (body + dsp_sin(sn->ph2)) >> 1;
                }
                int32_t body_amt = mul_q15(body, sn->p_env >> 9);
                int32_t sig = mul_q15((body_amt >> 1) + nz, env_s);
                d_sum += mul_q15(sig, sn->vel);
                sn->env   = mul_q15(sn->env, snare_dec);
                sn->p_env = mul_q15(sn->p_env, 32300);
                if (sn->env < 512) sn->active = 0;
            }
            if (s->drum[DRUM_HAT].active) {
                drum_voice_t *h = &s->drum[DRUM_HAT];
                h->ph  += h->inc;
                h->ph2 += (h->inc >> 1) * 3u + 1700000u;
                int32_t metal = (((h->ph ^ h->ph2) & 0x80000000u) ? 16384 : -16384);
                int32_t nz = (pr_drum->wave_mix > 95u) ? dsp_noise_q15() : ((dsp_noise_q15() + metal) >> 1);
                int32_t hcut = 86 + (p_drum->cutoff >> 2);
                if (hcut > 125) hcut = 125;
                int32_t hp = dsp_svf_hp(&h->svf, nz, DSP_SVF_F[hcut], 20000);
                int32_t sig = mul_q15(hp, h->env >> 10);
                d_sum += mul_q15(sig, h->vel);
                h->env = mul_q15(h->env, hat_dec);
                if (h->env < 512) h->active = 0;
            }
            if (s->drum[DRUM_PERC].active) {
                drum_voice_t *pc = &s->drum[DRUM_PERC];
                pc->ph2 += pc->inc * 3u;
                int32_t mod = mul_q15(dsp_sin(pc->ph2), pc->p_env >> 9);
                pc->ph  += pc->inc + (uint32_t)(mod * 9000);
                int32_t sig = mul_q15(dsp_sin(pc->ph), pc->env >> 9);
                d_sum += mul_q15(sig, pc->vel);
                pc->env   = mul_q15(pc->env, perc_dec);
                pc->p_env = mul_q15(pc->p_env, 32200);
                if (pc->env < 512) pc->active = 0;
            }
            d_sum = (d_sum * (int32_t)p_drum->level) >> 7;
            mix_l += d_sum;
            mix_r += d_sum;
            int32_t ds = (d_sum * (int32_t)p_drum->delay_send) >> 8;
            send_l += ds;
            send_r += ds;
        }

        /* ==== 2. DARKPOP SUB & SYNTH BASS ==== */
        if (s->bass.active && !p_bass->mute) {
            bass_voice_t *b = &s->bass;
            if (b->cur_inc < b->tgt_inc)
                b->cur_inc += ((b->tgt_inc - b->cur_inc) >> 9) + 1u;
            else if (b->cur_inc > b->tgt_inc)
                b->cur_inc -= ((b->cur_inc - b->tgt_inc) >> 9) + 1u;

            uint32_t det = (pr_bass->cat == CAT_SUB) ? 2000u : ((b->cur_inc >> 7) + 18000u);
            b->ph1    += b->cur_inc;
            b->ph2    += b->cur_inc * (uint32_t)(pr_bass->fm_ratio > 1u ? pr_bass->fm_ratio : 1u) + det;
            b->sub_ph += b->cur_inc >> 1;

            int32_t raw;
            if (pr_bass->cat == CAT_SUB) {
                /* Dedicated pure SUB architecture: deep fundamental + soft warm harmonic */
                int32_t sub = dsp_sin(b->ph1);
                int32_t tri = dsp_tri(b->sub_ph);
                raw = soft_clip_q15(((sub * 3) >> 2) + ((tri * (int32_t)pr_bass->wave_mix) >> 7));
            } else if (pr_bass->fm_ratio >= 3u) {
                /* Aggressive FM Growl / Donk bass */
                int32_t fm_idx = ((int32_t)p_bass->fm_reso * (b->fenv >> 15)) >> 5;
                int32_t mod = mul_q15(dsp_sin(b->ph2), fm_idx);
                raw = soft_clip_q15(dsp_sin(b->ph1 + ((uint32_t)mod << 15)) + (dsp_sin(b->sub_ph) >> 1));
            } else {
                /* Detuned Reese / Dark Saw + -1 oct Sub */
                int32_t s1  = dsp_saw(b->ph1);
                int32_t s2  = dsp_saw(b->ph2);
                int32_t sub = dsp_sin(b->sub_ph);
                raw = soft_clip_q15((((s1 + s2) * (int32_t)pr_bass->wave_mix) >> 8) + ((sub * 3) >> 2));
            }

            int32_t cut_idx = (int32_t)p_bass->cutoff + (b->fenv >> 19);
            if (cut_idx > 122) cut_idx = 122;
            int32_t filt = dsp_svf_lp(&b->svf, raw, DSP_SVF_F[cut_idx], bass_q);
            int32_t sig  = mul_q15(filt, b->env >> 9);
            sig = mul_q15(sig, b->vel);
            sig = (sig * (int32_t)p_bass->level) >> 7;

            mix_l += sig;
            mix_r += sig;
            int32_t bs = (sig * (int32_t)p_bass->delay_send) >> 8;
            send_l += bs;
            send_r += bs;

            b->fenv = mul_q15(b->fenv, 32660);
            if (b->gate && pr_bass->sustain) {
                int32_t sus = (1 << 23) + (1 << 22);
                if (b->env > sus) b->env = mul_q15(b->env, 32750);
            } else {
                b->env = mul_q15(b->env, bass_rel);
                if (b->env < 512) { b->active = 0; b->gate = 0; }
            }
        }

        /* ==== 3. VELVET PADS, SYNTHS & PLUCKS (3 Voices, Wide Stereo) ==== */
        if (!p_chord->mute) {
            int32_t ch_l = 0, ch_r = 0;
            for (i = 0; i < CHORD_VOICES; i++) {
                poly_voice_t *v = &s->chord[i];
                if (!v->active) continue;
                v->mod_ph += v->inc * (uint32_t)pr_chord->fm_ratio;
                v->det_ph += v->inc + (v->inc >> 8) + 9000u;
                int32_t fm_idx = ((int32_t)p_chord->fm_reso * (v->fenv >> 15)) >> 6;
                int32_t mod = mul_q15(dsp_sin(v->mod_ph), fm_idx);
                v->car_ph += v->inc;
                int32_t fm_sig  = dsp_sin(v->car_ph + ((uint32_t)mod << 15));
                int32_t pad_sig = (pr_chord->cat == CAT_SYNTH && pr_chord->wave_mix > 90u)
                                  ? dsp_saw(v->det_ph) : dsp_tri(v->det_ph);
                int32_t raw = (fm_sig + (((pad_sig - fm_sig) * (int32_t)pr_chord->wave_mix) >> 7)) >> 1;

                int32_t cut_idx = (int32_t)p_chord->cutoff + (v->fenv >> 19);
                if (cut_idx > 124) cut_idx = 124;
                int32_t filt = dsp_svf_lp(&v->svf, raw, DSP_SVF_F[cut_idx], chord_q);
                int32_t sig  = mul_q15(filt, v->env >> 9);
                sig = mul_q15(sig, v->vel);

                if (i == 0u)      { ch_l += sig; ch_r += (sig * 3) >> 2; }
                else if (i == 1u) { ch_l += sig; ch_r += sig; }
                else              { ch_l += (sig * 3) >> 2; ch_r += sig; }

                v->fenv = mul_q15(v->fenv, pr_chord->sustain ? 32710 : 32620);
                if (v->gate && pr_chord->sustain) {
                    int32_t atk = (pr_chord->attack <= 4u) ? (1 << 21) : ((1 << 20) / (int32_t)pr_chord->attack);
                    if (v->env < (1 << 24) - atk) v->env += atk;
                    else v->env = (1 << 24) - 1;
                } else {
                    v->env = mul_q15(v->env, chord_rel);
                    if (v->env < 512) { v->active = 0; v->gate = 0; }
                }
            }
            ch_l = (ch_l * (int32_t)p_chord->level) >> 8;
            ch_r = (ch_r * (int32_t)p_chord->level) >> 8;
            mix_l += ch_l;
            mix_r += ch_r;
            send_l += (ch_l * (int32_t)p_chord->delay_send) >> 7;
            send_r += (ch_r * (int32_t)p_chord->delay_send) >> 7;
        }

        /* ==== 4. NOIR LEADS, SYNTHS & PLUCKS (2 Voices + Vibrato) ==== */
        if (!p_lead->mute) {
            int32_t ld_sum = 0;
            for (i = 0; i < LEAD_VOICES; i++) {
                poly_voice_t *v = &s->lead[i];
                if (!v->active) continue;
                int32_t vib = (lfo * (int32_t)(v->inc >> 11)) >> 13;
                uint32_t inc_v = (uint32_t)((int32_t)v->inc + vib);
                v->mod_ph += inc_v * (uint32_t)pr_lead->fm_ratio;
                v->car_ph += inc_v;
                int32_t fm_idx = ((int32_t)p_lead->fm_reso * (v->fenv >> 15)) >> 5;
                int32_t mod = mul_q15(dsp_sin(v->mod_ph), fm_idx);
                int32_t fm_sig  = dsp_sin(v->car_ph + ((uint32_t)mod << 15));
                int32_t saw_sig = dsp_saw(v->car_ph);
                int32_t raw = fm_sig + (((saw_sig - fm_sig) * (int32_t)pr_lead->wave_mix) >> 7);

                int32_t cut_idx = (int32_t)p_lead->cutoff + (v->fenv >> 19);
                if (cut_idx > 125) cut_idx = 125;
                int32_t filt = dsp_svf_lp(&v->svf, raw, DSP_SVF_F[cut_idx], lead_q);
                int32_t sig  = mul_q15(filt, v->env >> 9);
                ld_sum += mul_q15(sig, v->vel);

                v->fenv = mul_q15(v->fenv, pr_lead->sustain ? 32680 : 32600);
                if (v->gate && pr_lead->sustain) {
                    int32_t atk = (pr_lead->attack <= 4u) ? (1 << 22) : ((1 << 20) / (int32_t)pr_lead->attack);
                    if (v->env < (1 << 24) - atk) v->env += atk;
                    else v->env = (1 << 24) - 1;
                } else {
                    v->env = mul_q15(v->env, lead_rel);
                    if (v->env < 512) { v->active = 0; v->gate = 0; }
                }
            }
            ld_sum = (ld_sum * (int32_t)p_lead->level) >> 8;
            mix_l += ld_sum;
            mix_r += ld_sum;
            send_l += (ld_sum * (int32_t)p_lead->delay_send) >> 7;
            send_r += (ld_sum * (int32_t)p_lead->delay_send) >> 8;
        }

        /* ==== 5. STEREO PING-PONG DARK TAPE DELAY ==== */
        int32_t dl = synth_dly_l[dly_read_l];
        int32_t dr = synth_dly_r[dly_read_r];
        s->dly_lp_l += (dl - s->dly_lp_l) >> 2;
        s->dly_lp_r += (dr - s->dly_lp_r) >> 2;
        int32_t wl = clamp_q15(send_l + mul_q15(s->dly_lp_r, dly_fb_q15));
        int32_t wr = clamp_q15(send_r + mul_q15(s->dly_lp_l, dly_fb_q15));
        synth_dly_l[s->dly_idx] = (int16_t)wl;
        synth_dly_r[s->dly_idx] = (int16_t)wr;
        s->dly_idx = (s->dly_idx + 1u) & DELAY_MASK;
        dly_read_l = (dly_read_l + 1u) & DELAY_MASK;
        dly_read_r = (dly_read_r + 1u) & DELAY_MASK;

        mix_l += (s->dly_lp_l * 3) >> 2;
        mix_r += (s->dly_lp_r * 3) >> 2;

        /* ==== 6. MASTER TAPE GLUE + SMOOTH VOLUME + Q23 OUTPUT ==== */
        s->master_smooth += (target_vol - s->master_smooth) >> 6;
        mix_l = soft_clip_q15(mul_q15(mix_l >> 1, drive_q15));
        mix_r = soft_clip_q15(mul_q15(mix_r >> 1, drive_q15));
        mix_l = mul_q15(mix_l, s->master_smooth);
        mix_r = mul_q15(mix_r, s->master_smooth);

        if ((n & 3u) == 0u) s->scope[n >> 2] = (int16_t)((mix_l + mix_r) >> 1);
        uint16_t al = (uint16_t)(mix_l < 0 ? -mix_l : mix_l);
        uint16_t ar = (uint16_t)(mix_r < 0 ? -mix_r : mix_r);
        if (al > pk_l) pk_l = al;
        if (ar > pk_r) pk_r = ar;

        out_q23[n * 2u]      = mix_l * 128;
        out_q23[n * 2u + 1u] = mix_r * 128;
    }

    for (i = 0; i < DRUM_LANES; i++)   if (s->drum[i].active)  voices_on++;
    if (s->bass.active) voices_on++;
    for (i = 0; i < CHORD_VOICES; i++) if (s->chord[i].active) voices_on++;
    for (i = 0; i < LEAD_VOICES; i++)  if (s->lead[i].active)  voices_on++;
    s->active_voices = voices_on;
    s->peak_l = pk_l;
    s->peak_r = pk_r;
}
