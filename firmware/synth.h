/* SPDX-License-Identifier: MPL-2.0
 * Dusk & Dawn v2.0.0 — 4-Layer Dark Ambient & Cathedral Shimmer DSP Engine
 *
 * 100% procedural real-time fixed-point DSP @ 44,117.647 Hz (zero samples, zero float):
 *   Layer 0 (DRONE): 6 abyssal sub/reese/organ/bowed/choir/horn drone engines w/ slow glide & LFO
 *   Layer 1 (SHADE): 3-voice stereo-spread haunting pad / ghost choir / crypt organ / cello / brass
 *   Layer 2 (BELLS): 3-voice modal/FM ruin bells, glass harp, music box, crypt pluck, gong, warm tines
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

/* Voice ownership prevents stuck notes between generative engine, live keys, and USB-MIDI */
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
    { "ABYSS SUB ", "REESE FOG ", "CATHEDRAL ", "BOWED IRON", "VOID CHOIR", "HOLLOW HRN" },
    { "GHOST VOX ", "DUSK PAD  ", "CRYPT ORG ", "GLASS FOG ", "CELLO MIST", "ASH BRASS " },
    { "RUIN BELL ", "GLASS HARP", "MUSIC BOX ", "CRYPT PLK ", "IRON GONG ", "WARM TINES" },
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
    uint8_t        moon_wow;             /* subtle escalating nostalgic tape wow (0..38) */
    uint8_t        culmination_shimmer;  /* 0..127 golden shimmer bloom during Final Moment */

    drone_voice_t  drone;
    poly_voice_t   shade[3];
    poly_voice_t   bells[3];
    atmos_state_t  atmos;
    uint8_t        shade_rr;
    uint8_t        bells_rr;

    /* Slow LFOs for breathing ambience */
    uint32_t       lfo_ph[LAY_COUNT];
    uint32_t       wow_ph;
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

    s->master_vol    = 108;
    s->master_smooth = 27000;

    /* Default haunting "Lost Path" layer defaults (silky sub + clear haunting pads & bells) */
    s->lay[LAY_DRONE] = (layer_params_t){ 0, 44, 34, 96, 114, 38, 52, 20, 82,  76,  0, 0 };
    s->lay[LAY_SHADE] = (layer_params_t){ 0, 58, 42, 98, 114, 48, 46, 26, 110, 108, 0, 0 };
    s->lay[LAY_BELLS] = (layer_params_t){ 0, 76, 38,  8, 100, 36, 30, 38, 118, 112, 0, 0 };
    s->lay[LAY_ATMOS] = (layer_params_t){ 0, 50, 38, 60,  80, 40, 66, 18,  86,  54, 0, 0 };

    s->fx.verb_size    = 110;
    s->fx.verb_shimmer = 48;
    s->fx.verb_damp    = 74;
    s->fx.verb_mix     = 92;
    s->fx.dly_time     = 84;
    s->fx.dly_fb       = 68;
    s->fx.tape_wow     = 32;
    s->fx.tape_drive   = 20;
    s->fx.master_filt  = 64;
    s->fx.freeze       = 0;
    s->fx.perf_flags   = 0;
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

    /* Apply slow Director Evolve & Live Performance FX modulation */
    uint8_t pfx = s->fx.perf_flags;
    uint8_t freeze_on = (s->fx.freeze || (pfx & PFX_FREEZE)) ? 1u : 0u;
    int32_t pitch_drop_shift = (pfx & PFX_DROP) ? 1 : 0; /* tape half-speed sag! */

    /* Precompute Drone block constants (silky resonance so low notes stay smooth on small speakers!) */
    int32_t d_cut_idx = clamp_i32((int32_t)pd->cutoff + (int32_t)s->evolve_dark +
                                  mul_q15(lfo_val[LAY_DRONE], (int32_t)pd->lfo_depth * 48) / 256, 8, 112);
    int32_t d_f    = DSP_SVF_F[d_cut_idx];
    int32_t d_qd   = clamp_i32(30400 - (int32_t)pd->timbre * 72, 19800, 31000);
    int32_t d_atk  = synth_atk_step(pd->attack);
    int32_t d_rel  = synth_rel_mul(pd->decay);
    int32_t d_det  = (int32_t)pd->detune * 72 + 96;
    int32_t d_lvl  = pd->mute ? 0 : ((int32_t)pd->level * 175);
    int32_t d_snd  = (int32_t)pd->fx_send * 240;

    /* Precompute Shade block constants (clear lush mid/high presence floating above drone!) */
    int32_t s_cut_idx = clamp_i32((int32_t)ps->cutoff + (int32_t)s->evolve_dark +
                                  mul_q15(lfo_val[LAY_SHADE], (int32_t)ps->lfo_depth * 56) / 256, 10, 120);
    int32_t s_f    = DSP_SVF_F[s_cut_idx];
    int32_t s_qd   = clamp_i32(30000 - (int32_t)ps->timbre * 75, 18500, 31000);
    int32_t s_atk  = synth_atk_step(ps->attack);
    int32_t s_rel  = synth_rel_mul(ps->decay);
    int32_t s_lvl  = ps->mute ? 0 : ((int32_t)ps->level * 265);
    int32_t s_snd  = (int32_t)ps->fx_send * 256;
    int32_t s_vib  = mul_q15(lfo_val[LAY_SHADE], (int32_t)ps->lfo_depth * 36);

    /* Precompute Bells block constants (crystalline chimes & relics cut cleanly through mist!) */
    int32_t b_cut_idx = clamp_i32((int32_t)pb->cutoff + (int32_t)(s->evolve_dark >> 1), 16, 124);
    int32_t b_f    = DSP_SVF_F[b_cut_idx];
    int32_t b_atk  = synth_atk_step(pb->attack);
    int32_t b_rel  = synth_rel_mul(pb->decay);
    int32_t b_lvl  = pb->mute ? 0 : ((int32_t)pb->level * 285);
    int32_t b_snd  = (int32_t)pb->fx_send * 256;

    /* Precompute Atmos block constants */
    int32_t a_lvl  = pa->mute ? 0 : ((int32_t)pa->level * 200);
    int32_t a_snd  = (int32_t)pa->fx_send * 240;
    int32_t a_cut_l = clamp_i32((int32_t)pa->cutoff + (lfo_val[LAY_ATMOS] >> 10), 10, 112);
    int32_t a_cut_r = clamp_i32((int32_t)pa->cutoff - (lfo_val[LAY_ATMOS] >> 10) + 6, 10, 115);
    int32_t a_f_l  = DSP_SVF_F[a_cut_l];
    int32_t a_f_r  = DSP_SVF_F[a_cut_r];
    int32_t a_qd   = clamp_i32(24000 - (int32_t)pa->timbre * 105, 8500, 27000);

    /* Precompute Delay & 4-Line Cathedral Shimmer Reverb constants */
    int32_t eff_wow = clamp_i32((int32_t)s->fx.tape_wow + (int32_t)s->moon_wow, 0, 127);
    s->wow_ph += (12000u + (uint32_t)eff_wow * 260u) * frames;
    /* Q4 fractional sample wow offset (+/- 0..95 samples smoothly interpolated in Stage 1) */
    int32_t wow_off = mul_q15(dsp_sin(s->wow_ph), eff_wow * 12);
    uint32_t dly_len_l = 4200u + (uint32_t)s->fx.dly_time * 92u;
    if (dly_len_l > DLY_BUF_LEN - 256u) dly_len_l = DLY_BUF_LEN - 256u;
    int32_t  dly_fb_q15 = freeze_on ? 31900 : ((int32_t)s->fx.dly_fb * 235);

    int32_t verb_fb_q15;
    if (freeze_on) {
        verb_fb_q15 = 32480; /* lush infinite cathedral hold */
    } else {
        int32_t vsz = clamp_i32((int32_t)s->fx.verb_size + (int32_t)s->evolve_space, 12, 125);
        verb_fb_q15 = 16500 + vsz * 120; /* up to ~31500 (~96% long cavern decay!) */
    }
    int32_t verb_damp_q15 = 10000 + (int32_t)s->fx.verb_damp * 165; /* LP feedback darkening */
    int32_t shim_amt_q15  = (pfx & PFX_SHIMMER) ? 13000 :
                            clamp_i32((int32_t)s->fx.verb_shimmer * 96 + (int32_t)s->culmination_shimmer * 56, 0, 14500);
    int32_t verb_mix_q15  = clamp_i32(((int32_t)s->fx.verb_mix + (int32_t)s->evolve_space) * 240, 0, 31000);

    /* Master tilt filter & gentle warm tape glue (never crushes pads/bells under bass!) */
    uint8_t mf = (pfx & PFX_DEEPLP) ? 20u : s->fx.master_filt;
    int32_t m_is_lp = (mf < 60u) ? 1 : 0;
    int32_t m_is_hp = (mf > 68u) ? 1 : 0;
    int32_t m_f = m_is_lp ? DSP_SVF_F[14u + mf * 2u] : (m_is_hp ? DSP_SVF_F[(mf - 68u) * 2u] : 28000);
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

        /* ==================== LAYER 0: DRONE ==================== */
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
                /* Glacial dark pitch glide */
                int32_t diff = (int32_t)(dv->tgt_inc - dv->cur_inc);
                dv->cur_inc += (uint32_t)(diff >> 11);
                uint32_t inc = dv->cur_inc >> pitch_drop_shift;
                dv->ph1    += inc;
                dv->ph2    += inc + (uint32_t)((inc >> 11) * (uint32_t)(d_det >> 6));
                dv->sub_ph += inc >> 1;
                dv->mod_ph += inc + (inc >> 1); /* 1.5x fifth harmonic */

                int32_t raw = 0;
                uint8_t eng = pd->engine % ENGINES_PER_LAYER;
                if (eng == 0u) {
                    /* ABYSS SUB: velvety smooth sine foundation + subtle fifth tension */
                    raw = (dsp_sin(dv->ph1) >> 1) + (dsp_sin(dv->sub_ph) >> 2) +
                          mul_q15(dsp_sin(dv->mod_ph), (int32_t)pd->timbre * 72);
                    raw = dsp_svf_lp(&dv->svf1, raw, d_f, d_qd);
                } else if (eng == 1u) {
                    /* REESE FOG: warm blended triangle/saw dark fog (silky, zero harsh buzz) */
                    int32_t d1 = (dsp_tri(dv->ph1) + (dsp_saw(dv->ph1) >> 1)) >> 2;
                    int32_t d2 = (dsp_tri(dv->ph2) + (dsp_saw(dv->ph2) >> 1)) >> 2;
                    raw = d1 + d2 + (dsp_sin(dv->sub_ph) >> 2);
                    raw = dsp_svf_lp(&dv->svf1, raw, d_f, d_qd);
                } else if (eng == 2u) {
                    /* CATHEDRAL: gothic pipe organ additive harmonics */
                    raw = (dsp_sin(dv->ph1) >> 2) + (dsp_sin(dv->sub_ph) >> 3) +
                          (dsp_sin(dv->mod_ph) >> 3) + (dsp_tri(dv->ph1 << 1) >> 3);
                    raw = dsp_svf_lp(&dv->svf1, raw, d_f, 26500);
                } else if (eng == 3u) {
                    /* BOWED IRON: smooth eerie 2-op metallic shimmer without low-end rasp */
                    int32_t fm = mul_q15(dsp_sin(dv->mod_ph), (int32_t)pd->timbre * 88);
                    raw = (dsp_sin(dv->ph1 + ((uint32_t)fm << 14)) >> 1) + (dsp_sin(dv->sub_ph) >> 3);
                    raw = dsp_svf_lp(&dv->svf1, raw, d_f, d_qd);
                } else if (eng == 4u) {
                    /* VOID CHOIR: silky dual-formant dark vowel drone ("OO" <-> "AH") */
                    int32_t src = (dsp_tri(dv->ph1) >> 1) + (dsp_saw(dv->ph2) >> 3);
                    int32_t f1_i = clamp_i32(30 + ((int32_t)pd->timbre >> 2) + (lfo_val[LAY_DRONE] >> 12), 20, 68);
                    int32_t f2_i = clamp_i32(48 + ((int32_t)pd->timbre >> 2), 36, 88);
                    int32_t v1 = dsp_svf_bp(&dv->svf1, src, DSP_SVF_F[f1_i], 13500);
                    int32_t v2 = dsp_svf_bp(&dv->svf2, src, DSP_SVF_F[f2_i], 14500);
                    raw = clamp_q15(((v1 + (v2 >> 1)) >> 1) + (dsp_sin(dv->ph1) >> 2));
                } else {
                    /* HOLLOW HORN: warm mellow foreboding brass swell (zero hard clipping) */
                    int32_t blend = (dsp_tri(dv->ph1) >> 1) + (dsp_saw(dv->ph2) >> 3) + (dsp_sin(dv->sub_ph) >> 3);
                    raw = dsp_svf_lp(&dv->svf1, blend, d_f, d_qd);
                }

                int32_t out = mul_q15(mul_q15(raw, dv->env), d_lvl) >> 2;
                int32_t abs_o = out < 0 ? -out : out;
                if (abs_o > m_d) m_d = abs_o;
                dry_l  += out;
                dry_r  += out;
                int32_t sd = mul_q15(out, d_snd);
                send_l += sd;
                send_r += sd;
            }
        }

        /* ==================== LAYER 1: SHADE (3-Voice Pad/Choir) ==================== */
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
                v->ph1    += inc;
                v->ph2    += inc + (uint32_t)((inc >> 11) * ((uint32_t)ps->detune + 8u) >> 3);
                v->mod_ph += inc << 1;

                int32_t sig = 0;
                uint8_t eng = ps->engine % ENGINES_PER_LAYER;
                if (eng == 0u) {
                    /* GHOST VOX: veiled mournful breathy vowel choir */
                    int32_t fm = mul_q15(dsp_sin(v->mod_ph), (int32_t)ps->timbre * 76);
                    sig = (dsp_sin(v->ph1 + ((uint32_t)fm << 14)) >> 1) +
                          (dsp_tri(v->ph2) >> 2) + (dsp_sin(v->ph1 >> 1) >> 2);
                    sig = dsp_svf_lp(&v->svf, sig, s_f, s_qd);
                } else if (eng == 1u) {
                    /* DUSK PAD: melancholic tape-veiled dark strings & sub shadow (never bright/joyful!) */
                    int32_t body_l = (dsp_tri(v->ph1) >> 1) + (dsp_saw(v->ph1) >> 3);
                    int32_t body_r = (dsp_tri(v->ph2) >> 1) + (dsp_saw(v->ph2) >> 3);
                    int32_t sub_sh = dsp_sin(v->ph1 >> 1) >> 2;
                    sig = ((body_l + body_r) >> 1) + sub_sh;
                    sig = dsp_svf_lp(&v->svf, sig, (s_f * 3) >> 2, 27500);
                } else if (eng == 2u) {
                    /* CRYPT ORG: hollow dark cathedral organ */
                    sig = (dsp_sin(v->ph1) >> 1) + (dsp_sin(v->ph1 * 3u) >> 4) + (dsp_tri(v->ph2 >> 1) >> 2);
                    sig = dsp_svf_lp(&v->svf, sig, (s_f * 3) >> 2, 26000);
                } else if (eng == 3u) {
                    /* GLASS FOG: icy FM shimmer haze */
                    int32_t fm = mul_q15(dsp_sin(v->mod_ph), (int32_t)ps->timbre * 150);
                    sig = (dsp_sin(v->ph1 + ((uint32_t)fm << 15)) >> 1) + (dsp_sin(v->ph2 >> 1) >> 2);
                    sig = dsp_svf_lp(&v->svf, sig, s_f, s_qd);
                } else if (eng == 4u) {
                    /* CELLO MIST: expressive dark weeping strings */
                    sig = (dsp_tri(v->ph1) >> 1) + (dsp_saw(v->ph1) >> 2) + (dsp_tri(v->ph2 >> 1) >> 2);
                    sig = dsp_svf_lp(&v->svf, sig, (s_f * 3) >> 2, s_qd);
                } else {
                    /* ASH BRASS: foreboding dark swell (smooth, never harsh) */
                    int32_t fsw = clamp_i32(((s_f * 3) >> 2) + (v->fenv >> 5), 220, 18000);
                    sig = (dsp_tri(v->ph1) >> 1) + (dsp_saw(v->ph2) >> 3) + (dsp_sin(v->ph1 >> 1) >> 2);
                    sig = dsp_svf_lp(&v->svf, sig, fsw, s_qd);
                }

                int32_t out = mul_q15(mul_q15(sig, v->env), s_lvl) >> 2;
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

        /* ==================== LAYER 2: BELLS (3-Voice Relics/Chimes) ==================== */
        if (b_lvl > 0) {
            uint32_t i;
            for (i = 0; i < 3u; i++) {
                poly_voice_t *v = &s->bells[i];
                if (v->gate) {
                    /* Percussive chimes naturally decay even if held, unless attack is slow */
                    if (pb->attack >= 36u) {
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

                v->fenv = mul_q15(v->fenv, 32728);
                uint32_t inc = v->inc >> pitch_drop_shift;
                v->ph1 += inc;
                uint8_t eng = pb->engine % ENGINES_PER_LAYER;
                int32_t sig = 0;
                if (eng == 0u) {
                    /* RUIN BELL: eerie crystalline 2.75x cathedral bell (smooth FM) */
                    v->mod_ph += (inc << 1) + (inc >> 1) + (inc >> 2);
                    int32_t fm = mul_q15(dsp_sin(v->mod_ph), mul_q15(v->fenv, (int32_t)pb->timbre * 145));
                    sig = dsp_sin(v->ph1 + ((uint32_t)fm << 14));
                } else if (eng == 1u) {
                    /* GLASS HARP: crystalline sine + delicate 3x harmonic */
                    v->mod_ph += inc * 3u;
                    sig = (dsp_sin(v->ph1) >> 1) + mul_q15(dsp_sin(v->mod_ph), (v->fenv >> 2));
                } else if (eng == 2u) {
                    /* MUSIC BOX: antique detuned lost-childhood chime */
                    v->ph2    += inc + (inc >> 8);
                    v->mod_ph += inc << 2;
                    int32_t fm = mul_q15(dsp_sin(v->mod_ph), mul_q15(v->fenv, 10000));
                    sig = (dsp_sin(v->ph1 + ((uint32_t)fm << 14)) >> 1) + (dsp_sin(v->ph2) >> 2);
                } else if (eng == 3u) {
                    /* CRYPT PLK: dark resonant plucked string */
                    sig = (dsp_saw(v->ph1) >> 1) + (dsp_tri(v->ph1) >> 1);
                    int32_t pf = clamp_i32((b_f >> 2) + mul_q15(v->fenv, b_f), 260, 24000);
                    sig = dsp_svf_lp(&v->svf, sig, pf, 21000);
                } else if (eng == 4u) {
                    /* IRON GONG: haunting smooth metallic bowl (1.41x beating partials) */
                    v->mod_ph += inc + (inc >> 2) + (inc >> 3) + (inc >> 5);
                    int32_t fm = mul_q15(dsp_sin(v->mod_ph), mul_q15(v->fenv, (int32_t)pb->timbre * 130 + 5000));
                    sig = dsp_sin(v->ph1 + ((uint32_t)fm << 14));
                    sig = dsp_svf_lp(&v->svf, sig, b_f, 22000);
                } else {
                    /* WARM TINES: melancholic dusty electric tines */
                    v->mod_ph += inc << 1;
                    int32_t fm = mul_q15(dsp_sin(v->mod_ph), mul_q15(v->fenv, (int32_t)pb->timbre * 115));
                    sig = dsp_sin(v->ph1 + ((uint32_t)fm << 14));
                }

                int32_t out = mul_q15(mul_q15(sig, v->env), b_lvl) >> 2;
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

        /* ==================== LAYER 3: ATMOS (Procedural Environment) ==================== */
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
                /* COLD WIND: howling stereo swept bandpass gusts */
                al = dsp_svf_bp(&at->svf_l, pink, a_f_l, a_qd);
                ar = dsp_svf_bp(&at->svf_r, pink, a_f_r, a_qd);
            } else if (eng == 1u) {
                /* BLACK RAIN: mist bed + stochastic stereo raindrop clicks */
                uint32_t r = dsp_rand32();
                uint32_t thresh = 1400000u + (uint32_t)pa->detune * 45000u;
                if (r < thresh) {
                    if (r & 1u) at->drop_env_l = 16000;
                    else        at->drop_env_r = 16000;
                }
                at->drop_env_l = mul_q15(at->drop_env_l, 31900);
                at->drop_env_r = mul_q15(at->drop_env_r, 31900);
                int32_t bed = dsp_svf_lp(&at->svf_l, wn >> 2, a_f_l, 26000);
                al = clamp_q15(bed + mul_q15(wn, at->drop_env_l));
                ar = clamp_q15(bed + mul_q15(wn, at->drop_env_r));
            } else if (eng == 2u) {
                /* DEEP RUMBLE: smooth distant cavern wind/thunder (no harsh resonant speaker rattle!) */
                int32_t rum = dsp_svf_lp(&at->svf_l, pink >> 1, DSP_SVF_F[clamp_i32((int32_t)pa->cutoff >> 1, 8, 44)], 24000);
                int32_t swl = 16384 + (lfo_val[LAY_ATMOS] >> 1);
                al = mul_q15(rum, swl);
                ar = mul_q15(rum, 32767 - (swl >> 1));
            } else if (eng == 3u) {
                /* DYING FIRE: low warm hearth + crisp stereo ember crackles */
                uint32_t r = dsp_rand32();
                if (r < (900000u + (uint32_t)pa->detune * 35000u)) {
                    if (r & 1u) at->drop_env_l = 24000;
                    else        at->drop_env_r = 24000;
                }
                at->drop_env_l = mul_q15(at->drop_env_l, 30600);
                at->drop_env_r = mul_q15(at->drop_env_r, 30600);
                int32_t glow = dsp_svf_lp(&at->svf_l, pink >> 2, 720, 24000);
                al = clamp_q15(glow + mul_q15(wn, at->drop_env_l));
                ar = clamp_q15(glow + mul_q15(wn, at->drop_env_r));
            } else if (eng == 4u) {
                /* TAPE HISS: nostalgic degraded cassette bed + dust ticks */
                int32_t hiss = dsp_svf_hp(&at->svf_l, wn >> 3, 2400, 24000);
                int32_t pop = (dsp_rand32() < 350000u) ? (wn >> 1) : 0;
                al = clamp_q15(hiss + pop);
                ar = clamp_q15(hiss - (pop >> 1));
            } else {
                /* VOID PULSE: distant abyssal sonar / dark heartbeat */
                at->sonar_ph += dsp_midi_inc(50) >> 1;
                if (at->sonar_env > 2) at->sonar_env = mul_q15(at->sonar_env, 32748);
                else if (dsp_rand32() < 28000u) at->sonar_env = 22000;
                int32_t p = mul_q15(dsp_sin(at->sonar_ph), at->sonar_env);
                al = clamp_q15((p >> 1) + (pink >> 4));
                ar = clamp_q15((p >> 1) - (pink >> 4));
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

        /* ==================== STAGE 3: MASTER MIX, SUB-SONIC PROTECTION & TAPE GLUE ==================== */
        int32_t mix_l = dry_l + ((tap_l * 5) >> 4) + mul_q15(verb_l, verb_mix_q15);
        int32_t mix_r = dry_r + ((tap_r * 5) >> 4) + mul_q15(verb_r, verb_mix_q15);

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
