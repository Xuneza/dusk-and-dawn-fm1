/* SPDX-License-Identifier: MPL-2.0
 * NOCTURNE-1 Darkpop 4-Track Synthesizer & Stereo FX Engine
 *
 * Tracks:
 *   TRK_DRUM  (0) : 4-voice procedural Darkpop drum kit (Kick, Gated Snare, Hat, FM Perc)
 *   TRK_BASS  (1) : Mono Reese / Sub-Saw FM bass with portamento glide & 2-pole SVF
 *   TRK_CHORD (2) : 3-voice polyphonic Velvet Darkpop Pad/Pluck/Keys (wide stereo)
 *   TRK_LEAD  (3) : 2-voice expressive Noir FM Lead/Bell with vibrato LFO & SVF
 *
 * Master FX:
 *   - Tempo-synced Stereo Ping-Pong Dark Tape Delay (LP-filtered feedback in .pool SRAM)
 *   - Warm cubic soft-clipper & smooth MASTER knob gain ramp
 *
 * Zero dynamic allocation, zero double-precision math, CPU.md-safe 64-bit multiplies.
 */
#pragma once
#include <stdint.h>
#include "nocturne_config.h"
#include "dsp_math.h"

/* ---- Drum Lane Indices ---- */
enum {
    DRUM_KICK  = 0,
    DRUM_SNARE = 1,
    DRUM_HAT   = 2,
    DRUM_PERC  = 3,
    DRUM_LANES = 4
};

/* ---- Per-Track Parameters (user-editable via K1..K4 + Presets + Mixer) ---- */
typedef struct {
    uint8_t preset;     /* 0..3 curated darkpop preset */
    uint8_t cutoff;     /* 0..127 -> KNOB 1: Brightness / Filter Cutoff / Drum Tone */
    uint8_t fm_reso;    /* 0..127 -> KNOB 2: FM Depth / Resonance / Drum Punch */
    uint8_t decay;      /* 0..127 -> KNOB 3: Envelope Decay / Release */
    uint8_t delay_send; /* 0..127 -> KNOB 4: Stereo Dark Delay Send */
    uint8_t level;      /* 0..127 -> Mixer Volume */
    uint8_t mute;       /* 0 = active, 1 = muted */
} track_params_t;

typedef struct {
    const char *name;
    uint8_t cutoff;
    uint8_t fm_reso;
    uint8_t decay;
    uint8_t delay_send;
    uint8_t fm_ratio;   /* 1..6 harmonic ratio for modulator */
    uint8_t attack;     /* 0..127 attack slowness */
    uint8_t wave_mix;   /* 0..127 blend between pure FM and saw/sub */
} darkpop_preset_t;

/* 4 curated darkpop presets per track (16 total sounds, all procedural DSP) */
static const darkpop_preset_t TRACK_PRESETS[TRK_COUNT][4] = {
    /* TRK_DRUM: cutoff=tone, fm_reso=punch/drive, decay=tail, delay=send */
    {
        { "808 NOIR",   82, 76, 78, 22, 1,  0, 40 },
        { "GATE 84",    96, 88, 92, 34, 2,  0, 60 },
        { "CLUB SUB",   70, 95, 86, 18, 1,  0, 80 },
        { "MINIMAL",   104, 58, 48, 28, 3,  0, 25 },
    },
    /* TRK_BASS */
    {
        { "REESE SUB",  46, 52, 74, 14, 1,  6, 92 },
        { "DARK SAW",   64, 68, 56, 20, 2,  2, 110 },
        { "NIGHT 808",  38, 40, 88, 10, 1,  4, 48 },
        { "FM GROWL",   74, 92, 62, 24, 3,  3, 64 },
    },
    /* TRK_CHORD */
    {
        { "VELVET PAD", 58, 36, 98, 62, 2, 36, 54 },
        { "GLASS PLK",  88, 72, 54, 70, 3,  2, 22 },
        { "NEON KEYS",  72, 58, 76, 54, 2,  6, 44 },
        { "NOIR BRASS", 66, 44, 82, 48, 1, 20, 105 },
    },
    /* TRK_LEAD */
    {
        { "CRYSTAL BL", 96, 82, 68, 78, 4,  2, 16 },
        { "CYBER LEAD", 84, 64, 64, 64, 2,  4, 96 },
        { "GHOST VOX",  62, 46, 90, 82, 3, 28, 38 },
        { "DARK ARP",   92, 58, 44, 74, 2,  1, 84 },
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
    uint8_t  note;
    uint8_t  age;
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
    uint8_t  delay_div;     /* 0 = 1/8D (darkpop classic), 1 = 1/8, 2 = 1/4 */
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

static void synth_apply_preset(synth_t *s, uint32_t t, uint8_t p)
{
    if (t >= TRK_COUNT) return;
    p &= 3u;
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
    /* 1/4 note samples = FS * 60 / bpm */
    uint32_t qtr = (NOCT_SAMPLE_RATE * 60u) / bpm;
    uint32_t d;
    if (s->delay_div == 0u)      d = (qtr * 3u) >> 2;  /* dotted 1/8th: classic darkpop shimmer */
    else if (s->delay_div == 1u) d = qtr >> 1;         /* straight 1/8th */
    else                         d = qtr;              /* 1/4 note */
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
    s->trk[TRK_BASS].level  = 106;
    s->trk[TRK_CHORD].level = 88;
    s->trk[TRK_LEAD].level  = 92;
    for (i = 0; i < TRK_COUNT; i++)
        synth_apply_preset(s, i, 0);
    s->delay_fb      = 68;
    s->delay_div     = 0;
    s->tape_drive    = 46;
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

/* ---- Trigger API ---- */

static void synth_trig_drum(synth_t *s, uint8_t lane, uint8_t vel)
{
    if (lane >= DRUM_LANES || s->trk[TRK_DRUM].mute) return;
    drum_voice_t *v = &s->drum[lane];
    v->active = 1;
    v->ph     = 0;
    v->ph2    = 0;
    v->env    = (1 << 24) - 1;
    v->p_env  = (1 << 24) - 1;
    v->vel    = ((int32_t)vel * 258);
    v->svf.lp = 0;
    v->svf.bp = 0;
    if (lane == DRUM_KICK)       v->inc = dsp_midi_inc(30); /* ~46 Hz sub F#1 */
    else if (lane == DRUM_SNARE) v->inc = dsp_midi_inc(54); /* ~185 Hz body */
    else if (lane == DRUM_HAT)   v->inc = dsp_midi_inc(96); /* metallic high base */
    else                         v->inc = dsp_midi_inc(67); /* resonant dark perc */
}

static void synth_note_on(synth_t *s, uint8_t trk, uint8_t note, uint8_t vel)
{
    uint32_t i;
    if (trk >= TRK_COUNT || vel == 0u) return;
    if (trk == TRK_DRUM) {
        synth_trig_drum(s, note & 3u, vel);
        return;
    }
    if (trk == TRK_BASS) {
        bass_voice_t *b = &s->bass;
        int32_t bass_note = (int32_t)note;
        while (bass_note > 52) bass_note -= 12; /* keep Reese bass in juicy sub register C1..E3 */
        while (bass_note < 28) bass_note += 12;
        uint32_t inc = dsp_midi_inc(bass_note);
        if (!b->active || !b->gate) {
            b->cur_inc = inc;
            b->ph1 = 0;
            b->ph2 = 0x20000000u; /* warm phase offset for Reese width */
            b->sub_ph = 0;
        }
        b->tgt_inc = inc;
        b->note    = (uint8_t)bass_note;
        b->active  = 1;
        b->gate    = 1;
        b->env     = (1 << 24) - 1;
        b->fenv    = (1 << 24) - 1;
        b->vel     = (int32_t)vel * 258;
        return;
    }
    poly_voice_t *pool = (trk == TRK_CHORD) ? s->chord : s->lead;
    uint32_t nvoices   = (trk == TRK_CHORD) ? CHORD_VOICES : LEAD_VOICES;
    /* Reuse same note, or free voice, or quietest/oldest voice */
    uint32_t pick = 0;
    int32_t  min_env = 0x7FFFFFFF;
    for (i = 0; i < nvoices; i++) {
        if (pool[i].active && pool[i].note == note) { pick = i; break; }
        if (!pool[i].active) { pick = i; break; }
        if (pool[i].env < min_env) { min_env = pool[i].env; pick = i; }
    }
    poly_voice_t *v = &pool[pick];
    v->active = 1;
    v->gate   = 1;
    v->note   = note;
    v->inc    = dsp_midi_inc(note);
    v->vel    = (int32_t)vel * 258;
    v->fenv   = (1 << 24) - 1;
    /* Smooth attack starts from current env to prevent clicks on retrigger */
    const darkpop_preset_t *pr = &TRACK_PRESETS[trk][s->trk[trk].preset & 3u];
    if (pr->attack <= 8u) {
        v->env = (1 << 24) - 1;
        v->car_ph = 0;
        v->mod_ph = 0;
        v->det_ph = 0x40000000u;
    }
}

static void synth_note_off(synth_t *s, uint8_t trk, uint8_t note)
{
    uint32_t i;
    if (trk == TRK_BASS) {
        int32_t bass_note = (int32_t)note;
        while (bass_note > 52) bass_note -= 12;
        while (bass_note < 28) bass_note += 12;
        if (s->bass.note == (uint8_t)bass_note) s->bass.gate = 0;
        return;
    }
    if (trk == TRK_CHORD) {
        for (i = 0; i < CHORD_VOICES; i++)
            if (s->chord[i].note == note) s->chord[i].gate = 0;
    } else if (trk == TRK_LEAD) {
        for (i = 0; i < LEAD_VOICES; i++)
            if (s->lead[i].note == note) s->lead[i].gate = 0;
    }
}

/* ---- Core Real-Time Audio Block Renderer (called from ALNK0 ISR, 256 stereo frames) ---- */
static void synth_render(synth_t *s, int32_t *out_q23, uint32_t frames)
{
    uint32_t n, i;
    /* Precompute block-rate coefficients (zero divisions inside inner sample loop!) */
    const track_params_t *p_drum  = &s->trk[TRK_DRUM];
    const track_params_t *p_bass  = &s->trk[TRK_BASS];
    const track_params_t *p_chord = &s->trk[TRK_CHORD];
    const track_params_t *p_lead  = &s->trk[TRK_LEAD];

    const darkpop_preset_t *pr_bass  = &TRACK_PRESETS[TRK_BASS][p_bass->preset & 3u];
    const darkpop_preset_t *pr_chord = &TRACK_PRESETS[TRK_CHORD][p_chord->preset & 3u];
    const darkpop_preset_t *pr_lead  = &TRACK_PRESETS[TRK_LEAD][p_lead->preset & 3u];

    /* Decay factors (Q15: 32600..32764 per sample) */
    int32_t kick_dec  = 32720 + ((int32_t)p_drum->decay >> 2);
    int32_t snare_dec = 32640 + ((int32_t)p_drum->decay * 9 >> 4);
    int32_t hat_dec   = 32350 + ((int32_t)p_drum->decay * 3);
    int32_t perc_dec  = 32550 + ((int32_t)p_drum->decay);
    if (kick_dec  > 32762) kick_dec  = 32762;
    if (snare_dec > 32758) snare_dec = 32758;
    if (hat_dec   > 32745) hat_dec   = 32745;
    if (perc_dec  > 32750) perc_dec  = 32750;

    int32_t bass_rel  = 32690 + ((int32_t)p_bass->decay >> 1);
    int32_t chord_rel = 32710 + ((int32_t)p_chord->decay * 3 >> 3);
    int32_t lead_rel  = 32695 + ((int32_t)p_lead->decay >> 1);
    if (bass_rel  > 32763) bass_rel  = 32763;
    if (chord_rel > 32765) chord_rel = 32765;
    if (lead_rel  > 32763) lead_rel  = 32763;

    int32_t bass_q  = 30000 - ((int32_t)p_bass->fm_reso * 145);
    int32_t lead_q  = 30000 - ((int32_t)p_lead->fm_reso * 135);
    int32_t chord_q = 28000 - ((int32_t)p_chord->fm_reso * 90);
    if (bass_q  < 11000) bass_q  = 11000;
    if (lead_q  < 11500) lead_q  = 11500;
    if (chord_q < 14000) chord_q = 14000;

    int32_t dly_fb_q15 = (int32_t)s->delay_fb * 205; /* up to ~0.79 feedback */
    int32_t drive_q15  = 32768 + ((int32_t)s->tape_drive * 220);
    int32_t target_vol = (int32_t)s->master_vol * 258; /* Q15 */

    uint32_t dly_read_l = (s->dly_idx - s->delay_samples) & DELAY_MASK;
    uint32_t dly_read_r = (s->dly_idx - ((s->delay_samples * 3u) >> 2)) & DELAY_MASK; /* stereo offset! */

    uint16_t pk_l = 0, pk_r = 0;
    uint32_t voices_on = 0;

    for (n = 0; n < frames; n++) {
        int32_t mix_l = 0, mix_r = 0;
        int32_t send_l = 0, send_r = 0;

        /* Slow vibrato LFO (~5.2 Hz) */
        s->lfo_ph += 506000u;
        int32_t lfo = dsp_sin(s->lfo_ph);

        /* ==== 1. DARKPOP DRUMS ==== */
        if (!p_drum->mute) {
            int32_t d_sum = 0;
            /* Kick */
            if (s->drum[DRUM_KICK].active) {
                drum_voice_t *k = &s->drum[DRUM_KICK];
                uint32_t sweep = (uint32_t)(k->p_env >> 10) * 1450u;
                k->ph += k->inc + sweep;
                int32_t body = dsp_sin(k->ph);
                int32_t click = (k->p_env > (1 << 22)) ? (dsp_noise_q15() >> 2) : 0;
                int32_t sig = soft_clip_q15(((body + click) * (100 + p_drum->fm_reso)) >> 6);
                sig = mul_q15(sig, k->env >> 9);
                d_sum += mul_q15(sig, k->vel);
                k->env   = mul_q15(k->env, kick_dec);
                k->p_env = mul_q15(k->p_env, 31900);
                if (k->env < 512) k->active = 0;
            }
            /* Gated Darkpop Snare */
            if (s->drum[DRUM_SNARE].active) {
                drum_voice_t *sn = &s->drum[DRUM_SNARE];
                sn->ph += sn->inc + (uint32_t)(sn->p_env >> 11) * 400u;
                int32_t body = dsp_sin(sn->ph);
                int32_t nz   = dsp_svf_hp(&sn->svf, dsp_noise_q15(), DSP_SVF_F[42 + (p_drum->cutoff >> 2)], 22000);
                int32_t body_amt = mul_q15(body, sn->p_env >> 9);
                int32_t gate_env = (sn->env > (1 << 20)) ? (sn->env >> 9) : (sn->env >> 10);
                int32_t sig  = mul_q15((body_amt >> 1) + nz, gate_env);
                d_sum += mul_q15(sig, sn->vel);
                sn->env   = mul_q15(sn->env, snare_dec);
                sn->p_env = mul_q15(sn->p_env, 32300);
                if (sn->env < 512) sn->active = 0;
            }
            /* Metallic Crisp Hat */
            if (s->drum[DRUM_HAT].active) {
                drum_voice_t *h = &s->drum[DRUM_HAT];
                h->ph  += h->inc;
                h->ph2 += (h->inc >> 1) * 3u + 1700000u;
                int32_t metal = (((h->ph ^ h->ph2) & 0x80000000u) ? 16384 : -16384);
                int32_t nz = (dsp_noise_q15() + metal) >> 1;
                int32_t hp = dsp_svf_hp(&h->svf, nz, DSP_SVF_F[92 + (p_drum->cutoff >> 3)], 20000);
                int32_t sig = mul_q15(hp, h->env >> 10);
                d_sum += mul_q15(sig, h->vel);
                h->env = mul_q15(h->env, hat_dec);
                if (h->env < 512) h->active = 0;
            }
            /* Dark FM Perc / Rim */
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

        /* ==== 2. DARKPOP REESE / SUB-SAW BASS ==== */
        if (s->bass.active && !p_bass->mute) {
            bass_voice_t *b = &s->bass;
            /* Smooth portamento glide */
            if (b->cur_inc < b->tgt_inc)
                b->cur_inc += ((b->tgt_inc - b->cur_inc) >> 9) + 1u;
            else if (b->cur_inc > b->tgt_inc)
                b->cur_inc -= ((b->cur_inc - b->tgt_inc) >> 9) + 1u;

            uint32_t det = (b->cur_inc >> 7) + 18000u; /* lush Reese beat frequency */
            b->ph1    += b->cur_inc;
            b->ph2    += b->cur_inc + det;
            b->sub_ph += b->cur_inc >> 1; /* -1 octave sub foundation */

            int32_t s1  = dsp_saw(b->ph1);
            int32_t s2  = dsp_saw(b->ph2);
            int32_t sub = dsp_sin(b->sub_ph);
            int32_t raw = ((s1 + s2) * (int32_t)pr_bass->wave_mix >> 8) + ((sub * 3) >> 2);
            raw = soft_clip_q15(raw);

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
            if (b->gate) {
                /* Hold strong darkpop sustain */
                int32_t sus = (1 << 23) + (1 << 22);
                if (b->env > sus) b->env = mul_q15(b->env, 32750);
            } else {
                b->env = mul_q15(b->env, bass_rel);
                if (b->env < 512) b->active = 0;
            }
        }

        /* ==== 3. VELVET DARKPOP CHORDS (3 Voices, Wide Stereo) ==== */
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
                int32_t pad_sig = dsp_tri(v->det_ph);
                int32_t raw = (fm_sig + (((pad_sig - fm_sig) * (int32_t)pr_chord->wave_mix) >> 7)) >> 1;

                int32_t cut_idx = (int32_t)p_chord->cutoff + (v->fenv >> 19);
                if (cut_idx > 124) cut_idx = 124;
                int32_t filt = dsp_svf_lp(&v->svf, raw, DSP_SVF_F[cut_idx], chord_q);
                int32_t sig  = mul_q15(filt, v->env >> 9);
                sig = mul_q15(sig, v->vel);

                /* Stereo spread: Voice 0 left-ish, Voice 1 center, Voice 2 right-ish */
                if (i == 0u)      { ch_l += sig; ch_r += (sig * 3) >> 2; }
                else if (i == 1u) { ch_l += sig; ch_r += sig; }
                else              { ch_l += (sig * 3) >> 2; ch_r += sig; }

                v->fenv = mul_q15(v->fenv, 32710);
                if (v->gate) {
                    int32_t atk = (pr_chord->attack <= 4u) ? (1 << 21) : ((1 << 20) / (int32_t)pr_chord->attack);
                    if (v->env < (1 << 24) - atk) v->env += atk;
                    else v->env = (1 << 24) - 1;
                } else {
                    v->env = mul_q15(v->env, chord_rel);
                    if (v->env < 512) v->active = 0;
                }
            }
            ch_l = (ch_l * (int32_t)p_chord->level) >> 8;
            ch_r = (ch_r * (int32_t)p_chord->level) >> 8;
            mix_l += ch_l;
            mix_r += ch_r;
            send_l += (ch_l * (int32_t)p_chord->delay_send) >> 7;
            send_r += (ch_r * (int32_t)p_chord->delay_send) >> 7;
        }

        /* ==== 4. NOIR SYNTH LEAD / BELL / ARP (2 Voices + Vibrato) ==== */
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

                v->fenv = mul_q15(v->fenv, 32680);
                if (v->gate) {
                    int32_t atk = (pr_lead->attack <= 4u) ? (1 << 22) : ((1 << 20) / (int32_t)pr_lead->attack);
                    if (v->env < (1 << 24) - atk) v->env += atk;
                    else v->env = (1 << 24) - 1;
                } else {
                    v->env = mul_q15(v->env, lead_rel);
                    if (v->env < 512) v->active = 0;
                }
            }
            ld_sum = (ld_sum * (int32_t)p_lead->level) >> 8;
            mix_l += ld_sum;
            mix_r += ld_sum;
            send_l += (ld_sum * (int32_t)p_lead->delay_send) >> 7;
            send_r += (ld_sum * (int32_t)p_lead->delay_send) >> 8; /* ping-pong bias */
        }

        /* ==== 5. STEREO PING-PONG DARK TAPE DELAY ==== */
        int32_t dl = synth_dly_l[dly_read_l];
        int32_t dr = synth_dly_r[dly_read_r];
        /* 1-pole dark LP filter inside feedback loop (~2.4 kHz mellow rolloff) */
        s->dly_lp_l += (dl - s->dly_lp_l) >> 2;
        s->dly_lp_r += (dr - s->dly_lp_r) >> 2;
        /* Cross-coupled ping-pong writeback */
        int32_t wl = clamp_q15(send_l + mul_q15(s->dly_lp_r, dly_fb_q15));
        int32_t wr = clamp_q15(send_r + mul_q15(s->dly_lp_l, dly_fb_q15));
        synth_dly_l[s->dly_idx] = (int16_t)wl;
        synth_dly_r[s->dly_idx] = (int16_t)wr;
        s->dly_idx = (s->dly_idx + 1u) & DELAY_MASK;
        dly_read_l = (dly_read_l + 1u) & DELAY_MASK;
        dly_read_r = (dly_read_r + 1u) & DELAY_MASK;

        mix_l += (s->dly_lp_l * 3) >> 2;
        mix_r += (s->dly_lp_r * 3) >> 2;

        /* ==== 6. MASTER TAPE GLUE + SMOOTH MASTER VOLUME + Q23 OUTPUT ==== */
        s->master_smooth += (target_vol - s->master_smooth) >> 6;
        mix_l = soft_clip_q15(mul_q15(mix_l >> 1, drive_q15));
        mix_r = soft_clip_q15(mul_q15(mix_r >> 1, drive_q15));
        mix_l = mul_q15(mix_l, s->master_smooth);
        mix_r = mul_q15(mix_r, s->master_smooth);

        /* UI meters & mini waveform scope (decimated every 4 samples -> 64 pts per 256-frame block) */
        if ((n & 3u) == 0u) s->scope[n >> 2] = (int16_t)((mix_l + mix_r) >> 1);
        uint16_t al = (uint16_t)(mix_l < 0 ? -mix_l : mix_l);
        uint16_t ar = (uint16_t)(mix_r < 0 ? -mix_r : mix_r);
        if (al > pk_l) pk_l = al;
        if (ar > pk_r) pk_r = ar;

        /* FM-1 hardware output contract (docs/BOARD_IO.md):
         * Signed Q23 in bits 23:0 (-8388608..8388607). Multiply Q15 by 128 (-6 dB headroom
         * under full scale so the FM-1 headphone amp never distorts!). */
        out_q23[n * 2u]      = mix_l * 128;
        out_q23[n * 2u + 1u] = mix_r * 128;
    }

    /* Voice count telemetry */
    for (i = 0; i < DRUM_LANES; i++)   if (s->drum[i].active)  voices_on++;
    if (s->bass.active) voices_on++;
    for (i = 0; i < CHORD_VOICES; i++) if (s->chord[i].active) voices_on++;
    for (i = 0; i < LEAD_VOICES; i++)  if (s->lead[i].active)  voices_on++;
    s->active_voices = voices_on;
    s->peak_l = pk_l;
    s->peak_r = pk_r;
}
