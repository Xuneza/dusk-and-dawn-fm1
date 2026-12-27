/* SPDX-License-Identifier: MPL-2.0
 * Dusk & Dawn v1.0.0 — 4-Layer Bittersweet Elegy & Cathedral Shimmer DSP Engine
 *
 * 100% procedural real-time fixed-point DSP @ 44,117.647 Hz (zero samples, zero float):
 *   Layer 0 (DRONE): 6 mourning bass/organ/bowed/choir/pedal/brass engines w/ pitch sigh & glide
 *   Layer 1 (SHADE): 3-voice bittersweet hymn/strings/choir/reed/glass/breath pads w/ tape flutter
 *   Layer 2 (BELLS): 3-voice lullaby box/clay flute/felt piano/bowed glass/cath toll/weep lute leads
 *   Layer 3 (ATMOS): 6 physical-model world textures (cold wind, black rain, rumble, dying fire, tape, sonar)
 *   Master FX Rack : Stereo Modulated Tape Echo (64 KB) + 4-Line Hadamard Shimmer Cathedral Reverb
 *                    with Infinite Freeze (64 KB) + Master Tilt Filter + Tape Drive
 *
 * All 64-bit multiplies stay isolated inside dsp_math.h noinline helpers (CPU.md safe).
 */
#pragma once
#include <stdint.h>
#include "nocturne_config.h"
#include "dsp_math.h"

#define SCOPE_LEN     64u
#define DLY_BUF_LEN   16384u
#define DLY_BUF_MASK  (DLY_BUF_LEN - 1u)
#define VERB_LINE_LEN 8192u
#define VERB_MASK     (VERB_LINE_LEN - 1u)

/* Voice ownership prevents stuck notes between generative engine and test/aux triggers */
enum {
    VOICE_OWNER_NONE = 0,
    VOICE_OWNER_GEN  = 1,
    VOICE_OWNER_LIVE = 2,
    VOICE_OWNER_MIDI = 3
};

static const char *const LAYER_NAMES[LAY_COUNT] = {
    "DRON", "SHAD", "BELL", "ATMO"
};

static const char *const ENGINE_NAMES[LAY_COUNT][ENGINES_PER_LAYER] = {
    { "MOURN SUB ", "WORN ORGAN", "GRIEF BOW ", "HOLLOW CHR", "TOLL PEDAL", "FADE BRASS" },
    { "HEAL HYMN ", "WEEP STRNG", "ASH CHOIR ", "REED LAMNT", "GLASS VEIL", "LAST BREAT" },
    { "LULL BOX  ", "CLAY FLUTE", "FELT PIANO", "BOWED GLAS", "CATH TOLL ", "WEEP LUTE " },
    { "COLD WIND ", "BLACK RAIN", "DEEP RMBL ", "DYING FIRE", "TAPE HISS ", "VOID PULSE" }
};

/* ---- Large Stereo Delay & 4-Line Cathedral Shimmer Reverb Buffers in .pool SRAM (128 KB) ---- */
static int16_t synth_dly_l[DLY_BUF_LEN] NOCT_POOL;
static int16_t synth_dly_r[DLY_BUF_LEN] NOCT_POOL;
static int16_t synth_verb[4][VERB_LINE_LEN] NOCT_POOL;

/* ---- Per-Layer Fully Customizable Parameters ---- */
typedef struct {
    uint8_t engine;     /* 0..5 DSP engine */
    uint8_t cutoff;     /* 0..127 filter darkness/brightness */
    uint8_t timbre;     /* 0..127 FM index / resonance / harmonic / wind howl */
    uint8_t attack;     /* 0..127 envelope attack / swell */
    uint8_t decay;      /* 0..127 envelope decay / release */
    uint8_t detune;     /* 0..127 stereo detune / inharmonicity / density */
    uint8_t lfo_depth;  /* 0..127 breathing modulation depth */
    uint8_t lfo_rate;   /* 0..127 glacial LFO speed */
    uint8_t fx_send;    /* 0..127 send to Cathedral Verb + Tape Echo */
    uint8_t level;      /* 0..127 layer mix level */
    int8_t  octave;     /* -2..+2 per-layer octave offset */
    uint8_t mute;       /* 0 or 1 */
} layer_params_t;

/* ---- Master FX Rack Parameters ---- */
typedef struct {
    uint8_t verb_size;    /* 0..127 cathedral decay feedback */
    uint8_t verb_shimmer; /* 0..127 octave-up ghostly shimmer */
    uint8_t verb_damp;    /* 0..127 darkness damping (higher = darker) */
    uint8_t verb_mix;     /* 0..127 wet reverb amount */
    uint8_t dly_time;     /* 0..127 tape echo time */
    uint8_t dly_fb;       /* 0..127 tape echo feedback */
    uint8_t tape_wow;     /* 0..127 tape pitch wow/flutter */
    uint8_t tape_drive;   /* 0..127 warm analog saturation */
    uint8_t master_filt;  /* 0..127 (<64 dark LP, 64 open, >64 cold HP) */
    uint8_t stereo_width; /* 0..127 (0=mono, 64=natural, 127=wide cathedral) */
    uint8_t tape_dust;    /* 0..127 subtle analog tape dust & warm air */
    uint8_t tail_duck;    /* 0..127 wet tail clarity ducking under dry notes */
    uint8_t freeze;       /* 0 or 1: latched cathedral freeze */
    uint8_t perf_flags;   /* PFX_* live performance FX bitmask */
} fx_params_t;

/* ---- Voice State Structs ---- */
typedef struct {
    uint32_t ph1, ph2, sub_ph, mod_ph;
    uint32_t cur_inc, tgt_inc;
    int32_t  env;         /* 0..32767 */
    uint8_t  gate;
    uint8_t  note;
    uint8_t  vel;
    uint8_t  owner;
    dsp_svf_t svf1, svf2;
} drone_voice_t;

typedef struct {
    uint32_t ph1, ph2, mod_ph;
    uint32_t inc;
    int32_t  env;         /* 0..32767 */
    int32_t  fenv;        /* 0..32767 */
    uint8_t  gate;
    uint8_t  note;
    uint8_t  vel;
    uint8_t  owner;
    dsp_svf_t svf;
} poly_voice_t;

typedef struct {
    int32_t   pink_b0, pink_b1, pink_b2;
    dsp_svf_t svf_l, svf_r;
    int32_t   drop_env_l, drop_env_r;
    uint32_t  sonar_ph;
    int32_t   sonar_env;
    uint32_t  lfo_ph1, lfo_ph2;
} atmos_state_t;

/* ---- Master Synth Instance ---- */
typedef struct {
    layer_params_t lay[LAY_COUNT];
    fx_params_t    fx;
    uint8_t        master_vol;   /* 0..127 */
    int32_t        master_smooth;

    /* Live global macro offsets driven by 7-Phase Cycle & Director Evolve (-48..+48) */
    int8_t         evolve_dark;          /* modulates darkness slowly */
    int8_t         evolve_space;         /* modulates reverb/shimmer slowly */
    int8_t         evolve_dly_fb;        /* modulates tape echo feedback swells (-20..+28) */
    uint8_t        moon_wow;             /* subtle escalating nostalgic tape wow (0..44) */
    uint8_t        culmination_shimmer;  /* 0..127 golden shimmer bloom during Final Moment */
    uint8_t        grief_level;          /* 0..127 escalating pitch sag, breath fragility & dying pulse */
    uint8_t        atmos_activity;       /* 0..100 scaled by GLO ATMO frequency knob (100 = full) */
    uint8_t        atmos_intensity;      /* 0..127 storm/weather intensity across 7 phases & Director arc */
    uint8_t        atmos_root;           /* 0..11 tunes VOID PULSE & wind resonance to active key */
    uint8_t        evolve_gain[LAY_COUNT]; /* 32..127 dynamic arrangement spotlight swells (100 = unity) */
    uint8_t        gen_sustain_hold;     /* 0..100 ambient tail stretch from MODE_GEN */
    uint8_t        gen_ghost;            /* 0..100 ethereal shimmer/overtone swell from MODE_GEN */

    /* Deterministic Seed DNA timbral offsets (gives every seed a genuinely distinct voice!) */
    int8_t         seed_cut_off[LAY_COUNT];
    int8_t         seed_timb_off[LAY_COUNT];
    int8_t         seed_det_off[LAY_COUNT];

    drone_voice_t  drone;
    poly_voice_t   shade[3];
    poly_voice_t   bells[3];
    atmos_state_t  atmos;
    uint8_t        shade_rr;
    uint8_t        bells_rr;

    /* Slow LFOs for breathing ambience & non-repeating organic weather squalls */
    uint32_t       lfo_ph[LAY_COUNT];
    uint32_t       wow_ph;
    uint32_t       trem_ph;      /* fragile slow dying-pulse / bellows flutter LFO */
    uint32_t       weather_ph1;  /* ~18 s organic squall & mist swell LFO */
    uint32_t       weather_ph2;  /* ~11 s stereo sweep & gust resonance LFO */
    uint32_t       shim_ph;      /* double-speed shimmer read offset */

    /* Delay & 4-line Modulated Cathedral Shimmer Reverb states */
    uint32_t       dly_wr;
    uint32_t       dly_len_smooth;       /* smooth zipper-free delay time glide */
    int32_t        dly_lp_l, dly_lp_r;
    int32_t        dly_hp_l, dly_hp_r;   /* removes muddy bass buildup in echo repeats */
    uint32_t       verb_wr;
    uint32_t       verb_mod_ph;          /* quadrature chorus LFO for silky non-metallic hall */
    int32_t        verb_lp[4];
    int32_t        shim_lp;              /* velvet LP filter for ghostly non-harsh shimmer */
    int32_t        duck_env;             /* smooth dry envelope follower for wet tail ducking */
    dsp_svf_t      master_svf_l, master_svf_r;
    int32_t        dc_l, dc_r;           /* gentle ~35 Hz sub-sonic blocker (protects tiny FM-1 speaker!) */

    /* Visual & Animation Telemetry (read by ui.h @ 30 FPS) */
    int16_t        scope[SCOPE_LEN];
    int16_t        peak_l, peak_r;
    uint8_t        lay_meter[LAY_COUNT]; /* 0..127 live visual glow per layer */
    int16_t        drone_lfo_q15;        /* -32767..32767 drives Hero lantern breathing */
    uint16_t       bell_flash;           /* spikes when a chime rings -> flares embers! */
} synth_t;

static synth_t g_synth;

static void synth_clear_buffers(void)
{
    uint32_t i, l;
    for (i = 0; i < DLY_BUF_LEN; i++) {
        synth_dly_l[i] = 0;
        synth_dly_r[i] = 0;
    }
    for (l = 0; l < 4u; l++) {
        for (i = 0; i < VERB_LINE_LEN; i++) synth_verb[l][i] = 0;
    }
}

static void synth_init(synth_t *s)
{
    uint32_t i;
    for (i = 0; i < sizeof(*s); i++) ((uint8_t *)s)[i] = 0;
    synth_clear_buffers();

    s->master_vol      = 108;
    s->master_smooth   = 27000;
    s->atmos_activity  = 100u;
    s->atmos_intensity = 56u;
    s->atmos_root      = 2u;
    for (i = 0; i < LAY_COUNT; i++) s->evolve_gain[i] = 100u;

    /* Default bittersweet lullaby layer defaults */
    s->lay[LAY_DRONE] = (layer_params_t){ 0, 42, 34, 96, 114, 38, 52, 20, 82,  76,  0, 0 };
    s->lay[LAY_SHADE] = (layer_params_t){ 0, 56, 42, 98, 114, 48, 46, 26, 110, 108, 0, 0 };
    s->lay[LAY_BELLS] = (layer_params_t){ 0, 74, 38,  8, 102, 36, 30, 38, 118, 112, 0, 0 };
    s->lay[LAY_ATMOS] = (layer_params_t){ 0, 50, 38, 60,  80, 40, 66, 18,  86,  54, 0, 0 };

    s->fx.verb_size    = 112;
    s->fx.verb_shimmer = 46;
    s->fx.verb_damp    = 76;
    s->fx.verb_mix     = 94;
    s->fx.dly_time     = 84;
    s->fx.dly_fb       = 68;
    s->fx.tape_wow     = 34;
    s->fx.tape_drive   = 18;
    s->fx.master_filt  = 64;
    s->fx.stereo_width = 88;
    s->fx.tape_dust    = 22;
    s->fx.tail_duck    = 28;
    s->fx.freeze       = 0;
    s->fx.perf_flags   = 0;
    s->gen_sustain_hold = 48u;
    s->gen_ghost        = 38u;
    s->dly_len_smooth  = 4200u + (uint32_t)s->fx.dly_time * 92u;

    s->drone.cur_inc   = dsp_midi_inc(45); /* A2 warm foundation */
    s->drone.tgt_inc   = s->drone.cur_inc;
    s->drone.note      = 45;
}

/* ---- Note Triggering & Ownership-Safe Releases ---- */

static void synth_note_on_ex(synth_t *s, uint8_t layer, uint8_t midi_note, uint8_t vel, uint8_t owner)
{
    if (layer >= LAY_COUNT) return;
    int32_t shifted = (int32_t)midi_note + (int32_t)s->lay[layer].octave * 12;
    if (shifted < 24) shifted = 24;
    if (shifted > 108) shifted = 108;

    if (layer == LAY_DRONE) {
        /* Keep abyssal drone in clean musical bass register (MIDI 38..56 = D2..G#3, ~73..207 Hz)
         * so its -1 oct sub stays rich & velvety (~36..103 Hz) without infrasonic speaker buzz! */
        while (shifted < 38) shifted += 12;
        while (shifted > 56) shifted -= 12;
        uint32_t inc = dsp_midi_inc(shifted);
        if (s->drone.cur_inc == 0u) s->drone.cur_inc = inc;
        s->drone.tgt_inc = inc;
        s->drone.note    = midi_note;
        s->drone.vel     = vel;
        s->drone.gate    = 1;
        s->drone.owner   = owner;
    } else if (layer == LAY_SHADE) {
        uint32_t slot = s->shade_rr % 3u;
        uint32_t i;
        for (i = 0; i < 3u; i++) {
            if (!s->shade[i].gate && s->shade[i].env < 300) { slot = i; break; }
        }
        s->shade_rr = (uint8_t)((slot + 1u) % 3u);
        poly_voice_t *v = &s->shade[slot];
        v->inc   = dsp_midi_inc(shifted);
        v->note  = midi_note;
        v->vel   = vel;
        v->gate  = 1;
        v->owner = owner;
        v->fenv  = 32767;
    } else if (layer == LAY_BELLS) {
        uint32_t slot = s->bells_rr % 3u;
        uint32_t i;
        for (i = 0; i < 3u; i++) {
            if (!s->bells[i].gate && s->bells[i].env < 300) { slot = i; break; }
        }
        s->bells_rr = (uint8_t)((slot + 1u) % 3u);
        poly_voice_t *v = &s->bells[slot];
        v->inc   = dsp_midi_inc(shifted);
        v->ph1   = 0;
        v->ph2   = 0;
        v->mod_ph = 0;
        v->note  = midi_note;
        v->vel   = vel;
        v->gate  = 1;
        v->owner = owner;
        v->env   = (s->lay[LAY_BELLS].attack < 24u) ? 28000 : 1200;
        v->fenv  = 32767;
        s->bell_flash = 32767;
    } else {
        /* LAY_ATMOS: playing keys triggers a subtle distant sonar/gust impulse */
        s->atmos.sonar_ph  = 0;
        s->atmos.sonar_env = 26000;
        s->atmos.drop_env_l = 22000;
        s->atmos.drop_env_r = 18000;
    }
}

static void synth_note_on(synth_t *s, uint8_t layer, uint8_t midi_note, uint8_t vel)
{
    synth_note_on_ex(s, layer, midi_note, vel, VOICE_OWNER_LIVE);
}

static void synth_note_off_ex(synth_t *s, uint8_t layer, uint8_t midi_note, uint8_t owner)
{
    uint32_t i;
    if (layer == LAY_DRONE) {
        if (s->drone.gate && s->drone.note == midi_note &&
            (owner == 0u || s->drone.owner == owner)) {
            s->drone.gate = 0;
        }
    } else if (layer == LAY_SHADE) {
        for (i = 0; i < 3u; i++) {
            if (s->shade[i].gate && s->shade[i].note == midi_note &&
                (owner == 0u || s->shade[i].owner == owner)) {
                s->shade[i].gate = 0;
            }
        }
    } else if (layer == LAY_BELLS) {
        for (i = 0; i < 3u; i++) {
            if (s->bells[i].gate && s->bells[i].note == midi_note &&
                (owner == 0u || s->bells[i].owner == owner)) {
                s->bells[i].gate = 0;
            }
        }
    }
}

static void synth_release_owner(synth_t *s, uint8_t owner)
{
    uint32_t i;
    if (s->drone.owner == owner) s->drone.gate = 0;
    for (i = 0; i < 3u; i++) {
        if (s->shade[i].owner == owner) s->shade[i].gate = 0;
        if (s->bells[i].owner == owner) s->bells[i].gate = 0;
    }
}

static void synth_all_notes_off(synth_t *s)
{
    uint32_t i;
    s->drone.gate = 0;
    for (i = 0; i < 3u; i++) {
        s->shade[i].gate = 0;
        s->bells[i].gate = 0;
    }
}

/* ---- Helpers for Block-Rate Envelope & LFO Increments ---- */
static inline int32_t synth_atk_step(uint8_t atk)
{
    /* 0 -> fast 4ms, 127 -> glacial ~3.5s swell (per-sample increment out of 32767) */
    if (atk < 8u) return 240;
    int32_t inv = 132 - (int32_t)atk;
    int32_t st = (inv * inv) >> 7;
    return st < 1 ? 1 : st;
}

static inline int32_t synth_rel_mul(uint8_t dec)
{
    /* Q15 per-sample decay factor (higher dec = longer tail, up to ~5s) */
    int32_t r = 32765 - (((127 - (int32_t)dec) * (127 - (int32_t)dec)) >> 9);
    if (r < 32400) r = 32400;
    if (r > 32766) r = 32766;
    return r;
}

static inline uint32_t synth_lfo_inc(uint8_t rate)
{
    /* 0..127 -> ~0.04 Hz .. 3.4 Hz @ 44118 Hz */
    uint32_t r = (uint32_t)rate + 2u;
    return 3600u + r * r * 20u;
}

/* ---- Main Audio Render Block (256 Stereo Q23 Frames @ 44,117.647 Hz) ---- */
static void synth_render(synth_t *s, int32_t *out_q23, uint32_t frames)
{
    const layer_params_t *pd = &s->lay[LAY_DRONE];
    const layer_params_t *ps = &s->lay[LAY_SHADE];
    const layer_params_t *pb = &s->lay[LAY_BELLS];
    const layer_params_t *pa = &s->lay[LAY_ATMOS];

    /* Block-rate LFO updates (advance by frames) */
    uint32_t l;
    int32_t lfo_val[LAY_COUNT];
    for (l = 0; l < LAY_COUNT; l++) {
        s->lfo_ph[l] += synth_lfo_inc(s->lay[l].lfo_rate) * frames;
        lfo_val[l] = dsp_sin(s->lfo_ph[l]); /* -32767..32767 */
    }
    s->drone_lfo_q15 = (int16_t)lfo_val[LAY_DRONE];
    if (s->bell_flash > 1800u) s->bell_flash -= 1800u;
    else s->bell_flash = 0u;

    /* Fragile slow dying-pulse / bellows flutter LFO (deepens across Day 1 -> Final Hour!) */
    int32_t grief = (int32_t)s->grief_level; /* 0..127 */
    s->trem_ph += (68000u + (uint32_t)grief * 320u) * frames;
    int32_t trem_sin = dsp_sin(s->trem_ph); /* -32767..32767 */
    /* Gentle breathing sag (1.0 down to ~0.82 at max grief) */
    int32_t grief_trem_q15 = 32767 - mul_q15((32767 - trem_sin) >> 1, grief * 46);
    /* Fragile micro-pitch warble that widens as days progress */
    int32_t grief_warble = mul_q15(trem_sin, 180 + grief * 12);

    /* Apply slow Director Evolve & Live Performance FX modulation */
    uint8_t pfx = s->fx.perf_flags;
    uint8_t freeze_on = (s->fx.freeze || (pfx & PFX_FREEZE)) ? 1u : 0u;
    int32_t pitch_drop_shift = (pfx & PFX_DROP) ? 1 : 0; /* tape half-speed sag! */

    /* Effective per-layer timbre & detune with Seed DNA offsets — mapped into musical sweet spots! */
    int32_t d_timb = clamp_i32((int32_t)pd->timbre + (int32_t)s->seed_timb_off[LAY_DRONE], 8, 108);
    int32_t s_timb = clamp_i32((int32_t)ps->timbre + (int32_t)s->seed_timb_off[LAY_SHADE], 8, 108);
    int32_t b_timb = clamp_i32((int32_t)pb->timbre + (int32_t)s->seed_timb_off[LAY_BELLS], 8, 108);
    /* Detune spans lush vintage chorus -> warm tape drift (never harsh out-of-tune cacophony!) */
    int32_t d_det_e = clamp_i32((((int32_t)pd->detune * 3) >> 2) + (int32_t)s->seed_det_off[LAY_DRONE] + (grief >> 3), 4, 86);
    int32_t s_det_e = clamp_i32((((int32_t)ps->detune * 3) >> 2) + (int32_t)s->seed_det_off[LAY_SHADE] + (grief >> 3), 6, 86);
    int32_t b_det_e = clamp_i32((((int32_t)pb->detune * 3) >> 2) + (int32_t)s->seed_det_off[LAY_BELLS] + (grief >> 3), 4, 82);

    /* Precompute Drone block constants (sweet-spot filter floor/ceiling prevents mud or rasp!) */
    int32_t d_cut_idx = clamp_i32(22 + (((int32_t)pd->cutoff * 74) >> 7) + (int32_t)s->seed_cut_off[LAY_DRONE] +
                                  (int32_t)s->evolve_dark +
                                  mul_q15(lfo_val[LAY_DRONE], (int32_t)pd->lfo_depth * 42) / 256, 18, 96);
    int32_t d_f    = DSP_SVF_F[d_cut_idx];
    int32_t d_qd   = clamp_i32(30400 - d_timb * 62, 21000, 31000);
    int32_t d_atk  = synth_atk_step(pd->attack);
    int32_t d_rel  = synth_rel_mul(pd->decay);
    int32_t d_det  = d_det_e * 64 + 88;
    int32_t d_eg   = (int32_t)(s->evolve_gain[LAY_DRONE] ? s->evolve_gain[LAY_DRONE] : 100u);
    int32_t d_lvl  = pd->mute ? 0 : (((int32_t)pd->level * 175 * d_eg) / 100);
    int32_t d_snd  = (int32_t)pd->fx_send * 225;

    /* Precompute Shade block constants (smooth chord crossfade prevents two chords muddying together!) */
    int32_t s_cut_idx = clamp_i32(26 + (((int32_t)ps->cutoff * 78) >> 7) + (int32_t)s->seed_cut_off[LAY_SHADE] +
                                  (int32_t)s->evolve_dark +
                                  mul_q15(lfo_val[LAY_SHADE], (int32_t)ps->lfo_depth * 48) / 256, 22, 106);
    int32_t s_f    = DSP_SVF_F[s_cut_idx];
    int32_t s_qd   = clamp_i32(30000 - s_timb * 64, 20000, 31000);
    int32_t s_atk  = synth_atk_step(ps->attack);
    /* Cap SHADE release decay smoothly; gen_sustain_hold gently stretches ambient tails */
    int32_t hold_off = ((int32_t)s->gen_sustain_hold - 48) >> 2; /* -12..+13 */
    uint8_t s_dec_eff = (uint8_t)clamp_i32((int32_t)ps->decay + hold_off, 24, 118);
    int32_t s_rel  = synth_rel_mul(s_dec_eff);
    int32_t s_eg   = (int32_t)(s->evolve_gain[LAY_SHADE] ? s->evolve_gain[LAY_SHADE] : 100u);
    int32_t s_lvl  = ps->mute ? 0 : (((int32_t)ps->level * 265 * s_eg) / 100);
    int32_t s_snd  = (int32_t)ps->fx_send * 240;
    int32_t s_vib  = mul_q15(lfo_val[LAY_SHADE], (int32_t)ps->lfo_depth * 32) + (grief_warble >> 2);

    /* Precompute Layer 2 (Lullaby & Elegy Leads) block constants (warm, zero harshness!) */
    int32_t b_cut_idx = clamp_i32(28 + (((int32_t)pb->cutoff * 74) >> 7) + (int32_t)s->seed_cut_off[LAY_BELLS] +
                                  (int32_t)(s->evolve_dark >> 1), 24, 106);
    int32_t b_f    = DSP_SVF_F[b_cut_idx];
    int32_t b_atk  = synth_atk_step(pb->attack);
    uint8_t b_dec_eff = (uint8_t)clamp_i32((int32_t)pb->decay + hold_off, 20, 124);
    int32_t b_rel  = synth_rel_mul(b_dec_eff);
    int32_t b_eg   = (int32_t)(s->evolve_gain[LAY_BELLS] ? s->evolve_gain[LAY_BELLS] : 100u);
    int32_t b_lvl  = pb->mute ? 0 : (((int32_t)pb->level * 285 * b_eg) / 100);
    int32_t b_snd  = (int32_t)pb->fx_send * 245;
    int32_t b_vib  = mul_q15(lfo_val[LAY_BELLS], (int32_t)pb->lfo_depth * 24) + (grief_warble >> 2);

    /* Precompute Living Evolving ATMOS constants (dual non-repeating weather squall LFOs + 10-Phase intensity!) */
    s->weather_ph1 += 5350u * frames; /* ~18.2 s squall/recede cycle */
    s->weather_ph2 += 8850u * frames; /* ~11.0 s stereo wind/gust cycle */
    int32_t w1 = dsp_sin(s->weather_ph1); /* -32767..32767 */
    int32_t w2 = dsp_sin(s->weather_ph2); /* -32767..32767 */
    /* Organic storm/squall wave 0..127 combining slow weather LFOs with 10-Phase atmos_intensity */
    int32_t weather_wave = clamp_i32((int32_t)s->atmos_intensity + (w1 >> 10) + (w2 >> 11), 8, 127);
    int32_t a_act  = (int32_t)(s->atmos_activity > 100u ? 100u : s->atmos_activity);
    int32_t a_eg   = (int32_t)(s->evolve_gain[LAY_ATMOS] ? s->evolve_gain[LAY_ATMOS] : 100u);
    /* Ambience breathes softly from ~44% airy whisper in calm daylight up to ~120% rain/wind swell! */
    int32_t a_swell = 44 + ((weather_wave * 76) >> 7);
    int32_t a_lvl   = 0;
    if (!pa->mute && a_act > 0) {
        int32_t base_a = ((int32_t)pa->level * 150 * a_act) / 100;
        int32_t mod_a  = (a_swell * a_eg) / 100;
        a_lvl = (base_a * mod_a) / 100;
        if (a_lvl > 24000) a_lvl = 24000;
    }
    int32_t a_snd  = clamp_i32((int32_t)pa->fx_send * 200 + (weather_wave * 32), 0, 29000);
    /* Wide sweeping stereo filter motion across the horizon (gentle breeze travels L <-> R) */
    int32_t a_sweep = (w2 >> 10) + (lfo_val[LAY_ATMOS] >> 11); /* -48..+48 stereo push */
    int32_t a_base_c = (int32_t)pa->cutoff + ((weather_wave - 50) >> 2) + ((int32_t)s->evolve_dark >> 3);
    int32_t a_cut_l = clamp_i32(a_base_c + (a_sweep >> 1), 16, 114);
    int32_t a_cut_r = clamp_i32(a_base_c - (a_sweep >> 1) + 5, 16, 118);
    int32_t a_f_l  = DSP_SVF_F[a_cut_l];
    int32_t a_f_r  = DSP_SVF_F[a_cut_r];
    /* Soft airy wind resonance (never harsh or oppressive!) */
    int32_t a_qd   = clamp_i32(25800 - (int32_t)pa->timbre * 75 - weather_wave * 44, 11500, 28000);
    uint32_t sonar_inc = dsp_midi_inc(48 + (int32_t)(s->atmos_root % 12u)) >> 1;

    /* Precompute Delay & 4-Line Cathedral Shimmer Reverb constants (luminous & breathable!) */
    int32_t eff_wow = clamp_i32((int32_t)s->fx.tape_wow + (int32_t)s->moon_wow, 0, 96);
    s->wow_ph += (12000u + (uint32_t)eff_wow * 220u) * frames;
    /* Q4 fractional sample wow offset (+/- 0..76 samples smoothly interpolated in Stage 1) */
    int32_t wow_off = mul_q15(dsp_sin(s->wow_ph), eff_wow * 9);
    uint32_t dly_len_l = 4200u + (uint32_t)s->fx.dly_time * 92u;
    if (dly_len_l > DLY_BUF_LEN - 256u) dly_len_l = DLY_BUF_LEN - 256u;
    int32_t  eff_dly_fb = clamp_i32((int32_t)s->fx.dly_fb + (int32_t)s->evolve_dly_fb, 12, 102);
    int32_t  dly_fb_q15 = freeze_on ? 31900 : (eff_dly_fb * 218);

    int32_t verb_fb_q15;
    if (freeze_on) {
        verb_fb_q15 = 32480; /* lush infinite cathedral hold */
    } else {
        int32_t vsz = clamp_i32((int32_t)s->fx.verb_size + (int32_t)s->evolve_space, 12, 118);
        verb_fb_q15 = 16000 + vsz * 116; /* silky ethereal tail capped at ~29700 -> zero mud! */
    }
    int32_t eff_vdamp = clamp_i32((int32_t)s->fx.verb_damp - ((int32_t)s->evolve_dark >> 1) + 6, 54, 118);
    int32_t verb_damp_q15 = 12200 + eff_vdamp * 150; /* velvety warm shimmer damping */
    int32_t ghost_shim = ((int32_t)s->gen_ghost - 38) * 52;
    int32_t shim_amt_q15  = (pfx & PFX_SHIMMER) ? 12000 :
                            clamp_i32((int32_t)s->fx.verb_shimmer * 82 + (int32_t)s->culmination_shimmer * 52 + ghost_shim, 0, 13200);
    int32_t verb_mix_q15  = clamp_i32(((int32_t)s->fx.verb_mix + (int32_t)s->evolve_space) * 224, 0, 29500);

    /* Master tilt filter, stereo width, tape dust & wet tail ducking */
    uint8_t mf = (pfx & PFX_DEEPLP) ? 20u : s->fx.master_filt;
    int32_t m_is_lp = (mf < 60u) ? 1 : 0;
    int32_t m_is_hp = (mf > 68u) ? 1 : 0;
    int32_t m_f = m_is_lp ? DSP_SVF_F[14u + mf * 2u] : (m_is_hp ? DSP_SVF_F[(mf - 68u) * 2u] : 28000);
    int32_t width_q15 = 1024 + (int32_t)s->fx.stereo_width * 384; /* 0..127 -> 0.03x..1.52x side */
    int32_t dust_amt  = (int32_t)s->fx.tape_dust;
    int32_t duck_amt  = (int32_t)s->fx.tail_duck * 180;
    int32_t drv_gain = 26500 + (int32_t)s->fx.tape_drive * 96;
    int32_t master_tgt = (int32_t)s->master_vol * 256;

    /* Mutually prime cathedral tank lengths (< VERB_LINE_LEN = 8192) */
    static const uint32_t VLEN[4] = { 2903u, 4111u, 5479u, 7213u };

    int32_t pk_l = 0, pk_r = 0;
    int32_t m_d = 0, m_s = 0, m_b = 0, m_a = 0;
    uint32_t n;

    for (n = 0; n < frames; n++) {
        int32_t dry_l = 0, dry_r = 0;
        int32_t send_l = 0, send_r = 0;

        /* ==================== LAYER 0: DRONE (Mourning Foundations) ==================== */
        {
            drone_voice_t *dv = &s->drone;
            if (dv->gate) {
                dv->env += d_atk;
                if (dv->env > 32767) dv->env = 32767;
            } else if (dv->env > 0) {
                dv->env = mul_q15(dv->env, d_rel);
                if (dv->env < 4) dv->env = 0;
            }

            if (dv->env > 0 && d_lvl > 0) {
                /* Glacial mourning pitch glide + subtle sighing sag on release */
                int32_t diff = (int32_t)(dv->tgt_inc - dv->cur_inc);
                dv->cur_inc += (uint32_t)(diff >> 11);
                uint32_t inc = dv->cur_inc >> pitch_drop_shift;
                if (!dv->gate && grief > 10) {
                    uint32_t sag = ((inc >> 11) * (uint32_t)((32767 - dv->env) >> 11) * (uint32_t)(grief >> 4)) >> 5;
                    if (inc > sag + 100u) inc -= sag;
                }
                dv->ph1    += inc;
                dv->ph2    += inc + (uint32_t)((inc >> 11) * (uint32_t)(d_det >> 6));
                dv->sub_ph += inc >> 1;
                dv->mod_ph += inc + (inc >> 1); /* 1.5x aching fifth */

                int32_t raw = 0;
                uint8_t eng = pd->engine % ENGINES_PER_LAYER;
                if (eng == 0u) {
                    /* MOURN SUB: velvety mourning sine + warm sub octave + aching fifth breath */
                    raw = (dsp_sin(dv->ph1) >> 1) + (dsp_sin(dv->sub_ph) >> 2) +
                          mul_q15(dsp_sin(dv->mod_ph), d_timb * 76);
                    raw = dsp_svf_lp(&dv->svf1, raw, d_f, d_qd);
                } else if (eng == 1u) {
                    /* WORN ORGAN: aged chapel reed organ with uneven bellows flutter & hollow 3rd */
                    int32_t pipes = (dsp_sin(dv->ph1) >> 2) + (dsp_tri(dv->ph2) >> 2) +
                                    (dsp_sin(dv->sub_ph) >> 3) + (dsp_sin(dv->ph1 * 3u) >> 4);
                    raw = dsp_svf_lp(&dv->svf1, mul_q15(pipes, grief_trem_q15), d_f, 26500);
                } else if (eng == 2u) {
                    /* GRIEF BOW: bowed contrabass/cello drone with delicate rosin air friction */
                    int32_t bow = (dsp_tri(dv->ph1) >> 1) + (dsp_saw(dv->ph2) >> 3) + (dsp_sin(dv->sub_ph) >> 2);
                    int32_t rosin = dsp_noise_q15() >> 5;
                    raw = dsp_svf_lp(&dv->svf1, clamp_q15(bow + rosin), d_f, d_qd);
                } else if (eng == 3u) {
                    /* HOLLOW CHR: dual-formant mourning cathedral choir ("OO" <-> "AH") */
                    int32_t src = (dsp_tri(dv->ph1) >> 1) + (dsp_saw(dv->ph2) >> 3);
                    int32_t f1_i = clamp_i32(28 + (d_timb >> 2) + (lfo_val[LAY_DRONE] >> 12), 18, 66);
                    int32_t f2_i = clamp_i32(46 + (d_timb >> 2), 34, 86);
                    int32_t v1 = dsp_svf_bp(&dv->svf1, src, DSP_SVF_F[f1_i], 13500);
                    int32_t v2 = dsp_svf_bp(&dv->svf2, src, DSP_SVF_F[f2_i], 14500);
                    raw = clamp_q15(((v1 + (v2 >> 1)) >> 1) + (dsp_sin(dv->ph1) >> 2));
                } else if (eng == 4u) {
                    /* TOLL PEDAL: deep distant bronze tower bell hum (beating fundamental + 0.5x + 1.5x) */
                    int32_t fm = mul_q15(dsp_sin(dv->mod_ph), d_timb * 78);
                    raw = (dsp_sin(dv->ph1 + ((uint32_t)fm << 13)) >> 1) +
                          (dsp_sin(dv->sub_ph) >> 2) + (dsp_sin(dv->ph2) >> 3);
                    raw = dsp_svf_lp(&dv->svf1, raw, d_f, d_qd);
                } else {
                    /* FADE BRASS: muted distant funeral horn swell (smooth warm low brass) */
                    int32_t horn = (dsp_tri(dv->ph1) >> 1) + (dsp_saw(dv->ph2) >> 3) + (dsp_sin(dv->sub_ph) >> 3);
                    raw = dsp_svf_lp(&dv->svf1, horn, d_f, d_qd);
                }

                int32_t out = mul_q15(mul_q15(mul_q15(raw, dv->env), grief_trem_q15), d_lvl) >> 2;
                int32_t abs_o = out < 0 ? -out : out;
                if (abs_o > m_d) m_d = abs_o;
                dry_l  += out;
                dry_r  += out;
                int32_t sd = mul_q15(out, d_snd);
                send_l += sd;
                send_r += sd;
            }
        }

        /* ==================== LAYER 1: SHADE (3-Voice Bittersweet Harmony) ==================== */
        if (s_lvl > 0) {
            uint32_t i;
            for (i = 0; i < 3u; i++) {
                poly_voice_t *v = &s->shade[i];
                if (v->gate) {
                    v->env += s_atk;
                    if (v->env > 32767) v->env = 32767;
                } else if (v->env > 0) {
                    v->env = mul_q15(v->env, s_rel);
                    if (v->env < 4) v->env = 0;
                }
                if (v->env == 0) continue;

                v->fenv = mul_q15(v->fenv, 32756);
                uint32_t inc = (v->inc >> pitch_drop_shift) + ((uint32_t)s_vib << 4);
                /* Tender downward sigh on release as grief deepens */
                if (!v->gate) {
                    uint32_t sag = ((inc >> 11) * (uint32_t)((32767 - v->env) >> 11) * (uint32_t)(3u + (uint32_t)(grief >> 4))) >> 6;
                    if (inc > sag + 100u) inc -= sag;
                }
                v->ph1    += inc;
                v->ph2    += inc + (uint32_t)((inc >> 11) * ((uint32_t)s_det_e + 10u + i * 4u) >> 3);
                v->mod_ph += inc << 1;

                int32_t sig = 0;
                uint8_t eng = ps->engine % ENGINES_PER_LAYER;
                if (eng == 0u) {
                    /* HEAL HYMN: hopeful warm harmonium glow floating over an aching dark sub shadow */
                    int32_t warm = (dsp_sin(v->ph1) >> 1) + (dsp_tri(v->ph2) >> 2);
                    int32_t reed = mul_q15(dsp_sin(v->ph1 * 3u), 4200 + s_timb * 40);
                    int32_t shad = dsp_sin(v->ph1 >> 1) >> 2;
                    sig = clamp_q15(warm + reed + shad);
                    sig = dsp_svf_lp(&v->svf, sig, (s_f * 7) >> 3, 27500);
                } else if (eng == 1u) {
                    /* WEEP STRNG: expressive chamber cello/viola ensemble with delicate rosin air */
                    int32_t st1 = (dsp_tri(v->ph1) >> 1) + (dsp_saw(v->ph1) >> 3);
                    int32_t st2 = (dsp_tri(v->ph2) >> 1) + (dsp_saw(v->ph2) >> 3);
                    int32_t air = dsp_noise_q15() >> 6;
                    sig = clamp_q15(((st1 + st2) >> 1) + (dsp_tri(v->ph2 >> 1) >> 2) + air);
                    sig = dsp_svf_lp(&v->svf, sig, (s_f * 3) >> 2, s_qd);
                } else if (eng == 2u) {
                    /* ASH CHOIR: fragile breathy ghost choir with soft formant warmth */
                    int32_t fm = mul_q15(dsp_sin(v->mod_ph), s_timb * 72);
                    int32_t breath = dsp_noise_q15() >> 5;
                    sig = clamp_q15((dsp_sin(v->ph1 + ((uint32_t)fm << 14)) >> 1) +
                                    (dsp_tri(v->ph2) >> 2) + (dsp_sin(v->ph1 >> 1) >> 2) + breath);
                    sig = dsp_svf_lp(&v->svf, sig, s_f, s_qd);
                } else if (eng == 3u) {
                    /* REED LAMNT: antique worn pump-organ / harmonium reeds with nostalgic beating */
                    int32_t r1 = (dsp_tri(v->ph1) >> 1) + (dsp_sin(v->ph1 * 3u) >> 3);
                    int32_t r2 = (dsp_tri(v->ph2) >> 2) + (dsp_sin(v->ph2 >> 1) >> 2);
                    sig = clamp_q15(r1 + r2);
                    sig = dsp_svf_lp(&v->svf, sig, (s_f * 3) >> 2, 25500);
                } else if (eng == 4u) {
                    /* GLASS VEIL: translucent fragile FM glass mist over hollow sub foundation */
                    int32_t fm = mul_q15(dsp_sin(v->mod_ph), s_timb * 135);
                    sig = (dsp_sin(v->ph1 + ((uint32_t)fm << 15)) >> 1) + (dsp_sin(v->ph2 >> 1) >> 2);
                    sig = dsp_svf_lp(&v->svf, sig, s_f, s_qd);
                } else {
                    /* LAST BREAT: hushed hollow wooden flute-pad choir with airy sigh */
                    int32_t air = mul_q15(dsp_noise_q15() >> 4, 8000 + (v->fenv >> 2));
                    sig = clamp_q15((dsp_sin(v->ph1) >> 1) + (dsp_sin(v->ph2) >> 2) +
                                    (dsp_sin(v->ph1 >> 1) >> 3) + air);
                    sig = dsp_svf_lp(&v->svf, sig, (s_f * 7) >> 3, 27000);
                }

                int32_t out = mul_q15(mul_q15(mul_q15(sig, v->env), grief_trem_q15), s_lvl) >> 2;
                int32_t abs_o = out < 0 ? -out : out;
                if (abs_o > m_s) m_s = abs_o;
                int32_t ol = (i == 0u) ? out : ((i == 1u) ? ((out * 3) >> 2) : (out >> 1));
                int32_t or_ = (i == 2u) ? out : ((i == 1u) ? ((out * 3) >> 2) : (out >> 1));
                dry_l  += ol;
                dry_r  += or_;
                send_l += mul_q15(ol, s_snd);
                send_r += mul_q15(or_, s_snd);
            }
        }

        /* ==================== LAYER 2: MELODIC LEADS (6 Organic Acoustic & Modal Voices) ==================== */
        if (b_lvl > 0) {
            uint32_t i;
            uint8_t eng = pb->engine % ENGINES_PER_LAYER;
            for (i = 0; i < 3u; i++) {
                poly_voice_t *v = &s->bells[i];
                if (v->gate) {
                    /* CLAY FLUTE (1) & BOWED GLAS (3) swell & sing expressively while gated;
                     * acoustic plucked/struck voices (LULL BOX, FELT PIANO, CATH TOLL, WEEP LUTE) decay naturally! */
                    if (eng == 1u || eng == 3u || pb->attack >= 36u) {
                        v->env += b_atk;
                        if (v->env > 32767) v->env = 32767;
                    } else {
                        v->env = mul_q15(v->env, b_rel);
                        if (v->env < 4) { v->env = 0; v->gate = 0; }
                    }
                } else if (v->env > 0) {
                    v->env = mul_q15(v->env, b_rel);
                    if (v->env < 4) v->env = 0;
                }
                if (v->env == 0) continue;

                v->fenv = mul_q15(v->fenv, 32712);
                uint32_t inc = (v->inc >> pitch_drop_shift) + ((uint32_t)b_vib << 3);
                /* Subtle vintage spring/breath downward sigh as note fades */
                {
                    uint32_t sag_d = (uint32_t)(1u + (uint32_t)(b_det_e >> 5) + (uint32_t)(grief >> 5));
                    uint32_t sag = ((inc >> 11) * (uint32_t)((32767 - v->env) >> 11) * sag_d) >> 6;
                    if (inc > sag + 100u) inc -= sag;
                }
                v->ph1 += inc;
                /* Short attack transient impulse (softened on higher notes to eliminate sharpness!) */
                int32_t hi_ex = (v->note > 64u) ? (int32_t)(v->note - 64u) : 0;
                int32_t b_f_v = clamp_i32(b_f - hi_ex * 160, 1100, 16500);
                int32_t atk_tr = (v->fenv > 20000) ? ((v->fenv - 20000) << 1) : 0;
                if (hi_ex > 6) atk_tr = (atk_tr * clamp_i32(28 - hi_ex, 8, 28)) >> 5;
                int32_t sig = 0;
                if (eng == 0u) {
                    /* LULL BOX: acoustic plucked-comb antique music box (warm softened tines + wooden box) */
                    v->ph2    += inc + (inc >> 9) + ((inc >> 12) * (uint32_t)(b_det_e >> 3));
                    v->mod_ph += (inc << 1) + (inc >> 1) + (inc >> 2); /* 2.75x steel comb overtone (vanishes quickly!) */
                    int32_t click = mul_q15(dsp_noise_q15() >> 4, atk_tr);
                    int32_t tine  = (dsp_sin(v->ph1) >> 1) + (dsp_sin(v->ph2) >> 2) +
                                    mul_q15(dsp_sin(v->mod_ph), mul_q15(v->fenv, v->fenv) >> 3);
                    sig = dsp_svf_lp(&v->svf, clamp_q15(tine + click), clamp_i32(b_f_v + 900, 900, 14500), 25500);
                } else if (eng == 1u) {
                    /* CLAY FLUTE: warm breathy ceramic vessel flute (gentle scoop-in + airy breath + hollow warmth!) */
                    v->mod_ph += inc << 1;
                    int32_t breath = mul_q15(dsp_noise_q15() >> 4, (v->fenv >> 2) + 3200);
                    int32_t body   = (dsp_sin(v->ph1) >> 1) + (dsp_tri(v->ph1) >> 3) + (dsp_sin(v->mod_ph) >> 4);
                    sig = dsp_svf_lp(&v->svf, clamp_q15(body + breath), clamp_i32(b_f_v + 600, 800, 14000), 26500);
                } else if (eng == 2u) {
                    /* FELT PIANO: intimate muted felt-hammer piano (soft hammer thud + warm wooden harmonics) */
                    v->ph2    += inc + (inc >> 10);
                    v->mod_ph += inc * 3u;
                    int32_t thump = mul_q15(dsp_noise_q15() >> 4, atk_tr);
                    int32_t wood  = (dsp_sin(v->ph1) >> 1) + (dsp_tri(v->ph2) >> 2) +
                                    mul_q15(dsp_sin(v->ph1 << 1), (v->fenv >> 2) + 2800) +
                                    mul_q15(dsp_sin(v->mod_ph), (v->fenv >> 4));
                    int32_t pf = clamp_i32((b_f_v >> 2) + mul_q15(v->fenv, (b_f_v * 3) >> 2), 450, 13000);
                    sig = dsp_svf_lp(&v->svf, clamp_q15(wood + thump), pf, 26500);
                } else if (eng == 3u) {
                    /* BOWED GLAS: ethereal water-rimmed glass armonica (pure singing crystal + trembling halo) */
                    v->ph2    += inc + (inc >> 10);
                    v->mod_ph += inc + (inc >> 1); /* warm singing fifth partial */
                    int32_t rim = (dsp_sin(v->ph1) >> 1) + (dsp_sin(v->ph2) >> 2) +
                                  mul_q15(dsp_sin(v->mod_ph), 2600 + b_timb * 32);
                    sig = dsp_svf_lp(&v->svf, clamp_q15(rim), clamp_i32(b_f_v + 1200, 1400, 15500), 27000);
                } else if (eng == 4u) {
                    /* CATH TOLL: authentic multi-partial modal tower chime (0.5x hum + 1x + 1.2x minor 3rd + 1.5x fifth!) */
                    v->ph2    += inc >> 1;                         /* deep sub-octave hum */
                    v->mod_ph += inc + (inc >> 2) - (inc >> 4);    /* 1.1875x exact minor-third bell partial (zero div!) */
                    int32_t mallet = mul_q15(dsp_noise_q15() >> 4, atk_tr);
                    int32_t modal  = (dsp_sin(v->ph1) >> 2) + (dsp_sin(v->ph1) >> 3) +
                                     (dsp_sin(v->ph2) >> 2) +
                                     mul_q15(dsp_sin(v->mod_ph), (v->fenv >> 2) + 4600) +
                                     mul_q15(dsp_sin(v->ph1 + v->ph2), (v->fenv >> 3) + 2400); /* 1.5x fifth */
                    sig = dsp_svf_lp(&v->svf, clamp_q15(modal + mallet), clamp_i32(b_f_v + 400, 900, 14500), 26000);
                } else {
                    /* WEEP LUTE: fragile plucked antique nylon lute / harp (warm woody pluck + tender sigh) */
                    v->ph2    += inc + (inc >> 10);
                    v->mod_ph += inc << 1;
                    int32_t pluck = mul_q15(dsp_noise_q15() >> 3, atk_tr);
                    int32_t body  = (dsp_tri(v->ph1) >> 1) + (dsp_sin(v->ph2) >> 2) +
                                    mul_q15(dsp_sin(v->mod_ph), v->fenv >> 2);
                    int32_t pf = clamp_i32((b_f_v >> 2) + mul_q15(v->fenv, b_f_v), 380, 14000);
                    sig = dsp_svf_lp(&v->svf, clamp_q15(body + pluck), pf, 24500);
                }
                /* Subtle high-register level taming above Bb4 so high notes sit tenderly without harshness */
                int32_t hi_atten = (hi_ex > 10) ? clamp_i32(32767 - (hi_ex - 10) * 420, 24000, 32767) : 32767;
                int32_t out = mul_q15(mul_q15(mul_q15(sig, v->env), b_lvl), hi_atten) >> 2;
                int32_t abs_o = out < 0 ? -out : out;
                if (abs_o > m_b) m_b = abs_o;
                int32_t ol = (i == 0u) ? out : ((i == 1u) ? (out >> 1) : ((out * 3) >> 2));
                int32_t or_ = (i == 1u) ? out : ((i == 0u) ? (out >> 1) : ((out * 3) >> 2));
                dry_l  += ol;
                dry_r  += or_;
                send_l += mul_q15(ol, b_snd);
                send_r += mul_q15(or_, b_snd);
            }
        }

        /* ==================== LAYER 3: ATMOS (Living Evolving Environment) ==================== */
        if (a_lvl > 0) {
            atmos_state_t *at = &s->atmos;
            int32_t wn = dsp_noise_q15();
            /* Simple Paul Kellet-style 3-pole pink noise approximation (fast, zero float) */
            at->pink_b0 = ((at->pink_b0 * 31) + wn) >> 5;
            at->pink_b1 = ((at->pink_b1 * 15) + wn) >> 4;
            at->pink_b2 = ((at->pink_b2 * 3)  + wn) >> 2;
            int32_t pink = clamp_q15(at->pink_b0 + at->pink_b1 + (at->pink_b2 >> 1));

            int32_t al = 0, ar = 0;
            uint8_t eng = pa->engine % ENGINES_PER_LAYER;
            if (eng == 0u) {
                /* COLD WIND: howling stereo swept bandpass gusts that whistle mournfully as storms rise */
                int32_t wl = dsp_svf_bp(&at->svf_l, pink, a_f_l, a_qd);
                int32_t wr = dsp_svf_bp(&at->svf_r, pink, a_f_r, a_qd);
                /* Subtle low gust rumble swell beneath the whistling wind */
                int32_t gust = mul_q15(at->pink_b0, 4000 + weather_wave * 110);
                al = clamp_q15(wl + gust);
                ar = clamp_q15(wr + (gust >> 1));
            } else if (eng == 1u) {
                /* BLACK RAIN: evolves smoothly between quiet drizzle valleys and dense stereo rain squalls */
                uint32_t r = dsp_rand32();
                uint32_t thresh = 700000u + (uint32_t)pa->detune * 38000u + (uint32_t)weather_wave * 42000u;
                if (r < thresh) {
                    int32_t dpk = 11000 + weather_wave * 95;
                    if (r & 1u) at->drop_env_l = dpk;
                    else        at->drop_env_r = dpk;
                }
                at->drop_env_l = mul_q15(at->drop_env_l, 31900);
                at->drop_env_r = mul_q15(at->drop_env_r, 31900);
                int32_t bed_l = dsp_svf_lp(&at->svf_l, wn >> 2, a_f_l, 25000);
                int32_t bed_r = dsp_svf_lp(&at->svf_r, wn >> 2, a_f_r, 25000);
                al = clamp_q15(bed_l + mul_q15(wn, at->drop_env_l));
                ar = clamp_q15(bed_r + mul_q15(wn, at->drop_env_r));
            } else if (eng == 2u) {
                /* DEEP RUMBLE: cavern wind & rolling distant thunder swells that grow across the days */
                int32_t rcut = clamp_i32(((int32_t)pa->cutoff >> 1) + (weather_wave >> 3), 8, 52);
                int32_t rum = dsp_svf_lp(&at->svf_l, pink >> 1, DSP_SVF_F[rcut], 22500);
                if (at->drop_env_l > 4) at->drop_env_l = mul_q15(at->drop_env_l, 32720);
                else if (dsp_rand32() < (uint32_t)(10000u + (uint32_t)weather_wave * 450u)) at->drop_env_l = 24000;
                int32_t thun = mul_q15(rum, 14000 + (at->drop_env_l >> 1));
                int32_t swl = 16384 + (w2 >> 1);
                al = clamp_q15(mul_q15(thun, swl));
                ar = clamp_q15(mul_q15(thun, 32767 - (swl >> 1)));
            } else if (eng == 3u) {
                /* DYING FIRE: pulsing hearth glow & ember crackles that flare and sputter as days darken */
                uint32_t r = dsp_rand32();
                uint32_t flare = (uint32_t)(600000u + (uint32_t)pa->detune * 30000u + (uint32_t)weather_wave * 24000u);
                if (r < flare) {
                    int32_t cpk = 16000 + (weather_wave << 6);
                    if (r & 1u) at->drop_env_l = cpk;
                    else        at->drop_env_r = cpk;
                }
                at->drop_env_l = mul_q15(at->drop_env_l, 30600);
                at->drop_env_r = mul_q15(at->drop_env_r, 30600);
                int32_t gcut = clamp_i32(480 + weather_wave * 6, 360, 1400);
                int32_t glow = dsp_svf_lp(&at->svf_l, pink >> 2, gcut, 23500);
                al = clamp_q15(glow + mul_q15(wn, at->drop_env_l));
                ar = clamp_q15(glow + mul_q15(wn, at->drop_env_r));
            } else if (eng == 4u) {
                /* TAPE HISS: nostalgic cassette bed whose flutter, warmth & dust pops age with grief */
                int32_t hcut = clamp_i32(1600 + ((127 - grief) * 14) + (w2 >> 6), 900, 3800);
                int32_t hiss = dsp_svf_hp(&at->svf_l, wn >> 3, hcut, 24000);
                uint32_t pop_th = 220000u + (uint32_t)grief * 4200u + (uint32_t)weather_wave * 2200u;
                int32_t pop = (dsp_rand32() < pop_th) ? (wn >> 1) : 0;
                /* Subtle cassette flutter dip */
                int32_t flt = 28000 + (w1 >> 3);
                al = clamp_q15(mul_q15(hiss, flt) + pop);
                ar = clamp_q15(mul_q15(hiss, flt) - (pop >> 1));
            } else {
                /* VOID PULSE: root-tuned abyssal sonar & distant clock-tower heartbeat that deepens with grief */
                at->sonar_ph += sonar_inc;
                if (at->sonar_env > 2) at->sonar_env = mul_q15(at->sonar_env, 32748);
                else if (dsp_rand32() < (uint32_t)(18000u + (uint32_t)weather_wave * 620u)) at->sonar_env = 24000;
                int32_t p = mul_q15(dsp_sin(at->sonar_ph), at->sonar_env);
                int32_t mist = dsp_svf_bp(&at->svf_l, pink >> 2, a_f_l, a_qd);
                al = clamp_q15((p >> 1) + (mist >> 1));
                ar = clamp_q15((p >> 1) - (mist >> 1));
            }

            al = mul_q15(al, a_lvl) >> 2;
            ar = mul_q15(ar, a_lvl) >> 2;
            int32_t abs_a = (al < 0 ? -al : al) + (ar < 0 ? -ar : ar);
            if (abs_a > m_a) m_a = abs_a;
            dry_l  += al;
            dry_r  += ar;
            send_l += mul_q15(al, a_snd);
            send_r += mul_q15(ar, a_snd);
        }

        /* ==================== STAGE 1: SMOOTH INTERPOLATED STEREO TAPE ECHO ==================== */
        /* Smooth delay time glide eliminates zipper clicks when sweeping DLY TM */
        int32_t ddiff = (int32_t)dly_len_l - (int32_t)s->dly_len_smooth;
        s->dly_len_smooth += (uint32_t)(ddiff >> 9);
        uint32_t cur_dl = s->dly_len_smooth;
        if (cur_dl < 1200u) cur_dl = 1200u;
        if (cur_dl > DLY_BUF_LEN - 256u) cur_dl = DLY_BUF_LEN - 256u;
        uint32_t cur_dr = (cur_dl * 3u) >> 2;

        /* Linearly interpolated tape wow read (silky analog drift, zero grit!) */
        int32_t w_int  = wow_off >> 4;
        int32_t w_frac = wow_off & 15;
        uint32_t dl0 = (s->dly_wr - cur_dl + (uint32_t)w_int) & DLY_BUF_MASK;
        uint32_t dl1 = (dl0 + 1u) & DLY_BUF_MASK;
        int32_t tap_l = synth_dly_l[dl0] + (((synth_dly_l[dl1] - synth_dly_l[dl0]) * w_frac) >> 4);

        uint32_t dr0 = (s->dly_wr - cur_dr - (uint32_t)w_int) & DLY_BUF_MASK;
        uint32_t dr1 = (dr0 + 1u) & DLY_BUF_MASK;
        int32_t tap_r = synth_dly_r[dr0] + (((synth_dly_r[dr1] - synth_dly_r[dr0]) * (15 - w_frac)) >> 4);

        /* Warm analog tape LP + gentle bass mud-cleaner HP in feedback loop */
        s->dly_lp_l += (tap_l - s->dly_lp_l) >> 2;
        s->dly_lp_r += (tap_r - s->dly_lp_r) >> 2;
        s->dly_hp_l += (s->dly_lp_l - s->dly_hp_l) >> 7;
        s->dly_hp_r += (s->dly_lp_r - s->dly_hp_r) >> 7;
        int32_t fb_l = s->dly_lp_l - s->dly_hp_l;
        int32_t fb_r = s->dly_lp_r - s->dly_hp_r;

        int32_t dly_in_l = freeze_on ? 0 : (send_l >> 1);
        int32_t dly_in_r = freeze_on ? 0 : (send_r >> 1);
        synth_dly_l[s->dly_wr] = (int16_t)clamp_q15(dly_in_l + mul_q15(fb_r, dly_fb_q15));
        synth_dly_r[s->dly_wr] = (int16_t)clamp_q15(dly_in_r + mul_q15(fb_l, dly_fb_q15));
        s->dly_wr = (s->dly_wr + 1u) & DLY_BUF_MASK;

        /* ==================== STAGE 2: MODULATED 4-LINE HADAMARD SHIMMER CATHEDRAL ==================== */
        /* Slow quadrature chorus modulation (+/-10 samples) dissolves metallic comb ringing into silk! */
        s->verb_mod_ph += 38000u; /* ~0.39 Hz lush hall drift */
        int32_t vm_s = dsp_sin(s->verb_mod_ph) >> 8;             /* -128..+127 (Q4 fractional samples) */
        int32_t vm_c = dsp_sin(s->verb_mod_ph + 0x40000000u) >> 8;
        int32_t vt[4];
        uint32_t j;
        for (j = 0; j < 4u; j++) {
            int32_t mod_q4 = (j == 1u) ? vm_s : ((j == 3u) ? vm_c : ((j == 2u) ? -(vm_s >> 1) : 0));
            int32_t m_int  = mod_q4 >> 4;
            int32_t m_frac = mod_q4 & 15;
            uint32_t r0 = (s->verb_wr - VLEN[j] + (uint32_t)m_int) & VERB_MASK;
            uint32_t r1 = (r0 + 1u) & VERB_MASK;
            int32_t raw_t = synth_verb[j][r0] + (((synth_verb[j][r1] - synth_verb[j][r0]) * m_frac) >> 4);
            /* Darkness damping inside each cathedral line */
            s->verb_lp[j] = s->verb_lp[j] + mul_q15(raw_t - s->verb_lp[j], 32767 - verb_damp_q15);
            vt[j] = s->verb_lp[j];
        }

        /* Smooth triangle-crossfaded octave-up Velvet Shimmer (zero glitching or harsh aliasing!) */
        s->shim_ph = (s->shim_ph + 2u) & VERB_MASK;
        uint32_t sp_b = (s->shim_ph + (VERB_LINE_LEN >> 1)) & VERB_MASK;
        /* Triangle crossfade weight w_a in 0..32767 across 4096-sample grain window */
        uint32_t win_p = s->shim_ph & 4095u;
        int32_t  w_a   = (int32_t)((win_p < 2048u ? win_p : (4095u - win_p)) << 4);
        int32_t  w_b   = 32767 - w_a;
        int32_t  sh_raw = mul_q15(synth_verb[0][s->shim_ph], w_a) + mul_q15(synth_verb[2][sp_b], w_b);
        s->shim_lp += (sh_raw - s->shim_lp) >> 2; /* warm angelic glass velvet LP */
        int32_t shimmer = mul_q15(s->shim_lp, shim_amt_q15);

        /* Householder / Hadamard orthogonal 4x4 diffusion matrix: out[j] = 0.5*sum - vt[j] */
        int32_t vsum = (vt[0] + vt[1] + vt[2] + vt[3]) >> 1;
        int32_t vin_l = freeze_on ? 0 : ((send_l + (tap_l >> 1)) >> 1);
        int32_t vin_r = freeze_on ? 0 : ((send_r + (tap_r >> 1)) >> 1);
        for (j = 0; j < 4u; j++) {
            int32_t fb = mul_q15(vsum - vt[j], verb_fb_q15);
            int32_t inj = (j & 1u) ? vin_r : vin_l;
            if (j == 0u || j == 3u) inj += shimmer;
            synth_verb[j][s->verb_wr] = (int16_t)clamp_q15(fb + inj);
        }
        s->verb_wr = (s->verb_wr + 1u) & VERB_MASK;

        /* Enveloping stereo hall projection */
        int32_t verb_l = (vt[0] + vt[2] - (vt[1] >> 3)) >> 1;
        int32_t verb_r = (vt[1] + vt[3] - (vt[0] >> 3)) >> 1;

        /* ==================== STAGE 3: MASTER MIX, DUCKING, WIDTH, DUST & TAPE GLUE ==================== */
        /* Wet tail clarity ducking: softly tucks reverb/echo when dry notes strike */
        int32_t dry_abs = (dry_l < 0 ? -dry_l : dry_l) + (dry_r < 0 ? -dry_r : dry_r);
        if (dry_abs > s->duck_env) s->duck_env += (dry_abs - s->duck_env) >> 6;
        else                       s->duck_env += (dry_abs - s->duck_env) >> 10;
        int32_t duck_gain = clamp_i32(32767 - mul_q15(s->duck_env, duck_amt), 14000, 32767);

        int32_t wet_l = ((tap_l * 5) >> 4) + mul_q15(verb_l, verb_mix_q15);
        int32_t wet_r = ((tap_r * 5) >> 4) + mul_q15(verb_r, verb_mix_q15);
        int32_t mix_l = dry_l + mul_q15(wet_l, duck_gain);
        int32_t mix_r = dry_r + mul_q15(wet_r, duck_gain);

        /* Subtle organic analog tape dust / warm air texture */
        if (dust_amt > 2) {
            int32_t dn = dsp_noise_q15();
            int32_t crack = ((dn & 4095) == 0) ? (dn >> 4) : (dn >> 9);
            int32_t dl = mul_q15(crack, dust_amt * 26);
            mix_l += dl;
            mix_r -= (dl >> 1);
        }

        /* M/S Stereo Width (0=mono, 64=natural, 127=wide cathedral) */
        {
            int32_t mid  = (mix_l + mix_r) >> 1;
            int32_t side = mul_q15((mix_l - mix_r) >> 1, width_q15);
            mix_l = mid + side;
            mix_r = mid - side;
        }

        /* Gentle ~35 Hz 1-pole sub-sonic blocker removes DC & speaker-rattling infrasonics cleanly */
        s->dc_l += (mix_l - s->dc_l) >> 8;
        s->dc_r += (mix_r - s->dc_r) >> 8;
        mix_l -= s->dc_l;
        mix_r -= s->dc_r;

        if (m_is_lp) {
            mix_l = dsp_svf_lp(&s->master_svf_l, clamp_q15(mix_l), m_f, 24000);
            mix_r = dsp_svf_lp(&s->master_svf_r, clamp_q15(mix_r), m_f, 24000);
        } else if (m_is_hp) {
            mix_l = dsp_svf_hp(&s->master_svf_l, clamp_q15(mix_l), m_f, 24000);
            mix_r = dsp_svf_hp(&s->master_svf_r, clamp_q15(mix_r), m_f, 24000);
        }

        mix_l = soft_clip_q15(mul_q15(clamp_q15(mix_l), drv_gain));
        mix_r = soft_clip_q15(mul_q15(clamp_q15(mix_r), drv_gain));

        s->master_smooth += (master_tgt - s->master_smooth) >> 8;
        mix_l = mul_q15(mix_l, s->master_smooth);
        mix_r = mul_q15(mix_r, s->master_smooth);

        if ((n & 3u) == 0u && (n >> 2) < SCOPE_LEN) {
            s->scope[n >> 2] = (int16_t)((mix_l + mix_r) >> 1);
        }
        int32_t al_abs = mix_l < 0 ? -mix_l : mix_l;
        int32_t ar_abs = mix_r < 0 ? -mix_r : mix_r;
        if (al_abs > pk_l) pk_l = al_abs;
        if (ar_abs > pk_r) pk_r = ar_abs;

        /* Signed Q23 output with ~6 dB headroom (avoid << 7 on negative int32_t for UBSan!) */
        out_q23[n * 2u]      = mix_l * 128;
        out_q23[n * 2u + 1u] = mix_r * 128;
    }

    s->peak_l = (int16_t)pk_l;
    s->peak_r = (int16_t)pk_r;
    s->lay_meter[LAY_DRONE] = (uint8_t)clamp_i32(m_d >> 7, 0, 127);
    s->lay_meter[LAY_SHADE] = (uint8_t)clamp_i32(m_s >> 7, 0, 127);
    s->lay_meter[LAY_BELLS] = (uint8_t)clamp_i32(m_b >> 7, 0, 127);
    s->lay_meter[LAY_ATMOS] = (uint8_t)clamp_i32(m_a >> 7, 0, 127);
}
