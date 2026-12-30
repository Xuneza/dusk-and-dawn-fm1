/* SPDX-License-Identifier: MPL-2.0
 * Dusk & Dawn desktop sound engine.
 *
 * Grown from the HD engine that recorded the Wallpaper Engine and Nexus soundtracks (nexus_export/synth_hd.h).
 * The firmware's own generator (firmware/gen_engine.h) still writes the music: same seeds, same notes.
 * This file is only the sound: floating point, 2x oversampled, 48 voices, 24 modelled voices, no samples.
 * Differences from the HD engine: it mixes itself live, has no globals and never allocates while playing.
 * The FM-1 firmware does not include this file.
 */
#pragma once
#include <math.h>
#include <string.h>
#include <stdint.h>
#include <stddef.h>

#define HD_BASE   44118.0f
#define HD_OS     2
#define HD_SR     (HD_BASE * HD_OS)
#define HD_CTRL   64
#define HD_VOICES 48
#define HD_NP     16
#define HD_NSAW   7
#define HD_KS     4096
#define HD_TAU    6.283185307f

/* Every random draw comes from the owning engine, so copies never disturb each other */
static inline uint32_t hd_rand(uint32_t *q) { uint32_t x = *q; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return *q = x; }
static inline float hd_uni_(uint32_t *q)   { return (float)(hd_rand(q) >> 8) * (1.0f / 16777216.0f); }
static inline float hd_noise_(uint32_t *q) { return hd_uni_(q) * 2.0f - 1.0f; }
#define hd_uni()   hd_uni_(&E->seed)
#define hd_noise() hd_noise_(&E->seed)
static inline float hd_clamp(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline float hd_mix(float a, float b, float q) { return a + (b - a) * q; }
static inline float hd_sat(float x) { x = hd_clamp(x, -3.0f, 3.0f); return x * (27.0f + x * x) / (27.0f + 9.0f * x * x); }

/* ---- State variable filter (stable at any cutoff) ---- */
typedef struct { float a, b; } hd_svf;
typedef struct { float g, k, a1, a2, a3; } hd_co;
static inline hd_co hd_coef(float hz, float k, float sr)
{
    hd_co c; c.g = tanf(3.14159265f * hd_clamp(hz, 15.0f, sr * 0.45f) / sr); c.k = k;
    c.a1 = 1.0f / (1.0f + c.g * (c.g + k)); c.a2 = c.g * c.a1; c.a3 = c.g * c.a2; return c;
}
static inline void hd_svf_run(hd_svf *s, const hd_co *c, float x, float *lp, float *bp)
{
    float v3 = x - s->b, v1 = c->a1 * s->a + c->a2 * v3, v2 = s->b + c->a2 * s->a + c->a3 * v3;
    s->a = 2.0f * v1 - s->a; s->b = 2.0f * v2 - s->b; *lp = v2; *bp = v1;
}
static inline float hd_lp(hd_svf *s, const hd_co *c, float x) { float l, b; hd_svf_run(s, c, x, &l, &b); return l; }
static inline float hd_bp(hd_svf *s, const hd_co *c, float x) { float l, b; hd_svf_run(s, c, x, &l, &b); return b * c->k; }
static inline float hd_hp(hd_svf *s, const hd_co *c, float x) { float l, b; hd_svf_run(s, c, x, &l, &b); return x - c->k * b - l; }

/* Alias-free saw / pulse edges */
static inline float hd_blep(float t, float dt)
{
    if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}

/* ---- 24 engine patches ---- */
typedef struct {
    int   np; float ratio[HD_NP], amp[HD_NP], dec[HD_NP];  /* dec: seconds to fall 8.7 dB at C4, 0 = sustained */
    float beat;                       /* cents between the left and right copy of each partial */
    int   saws; float saw, spread;    /* ensemble size, level, width in cents */
    float breath, breath_f;           /* air noise, centred on breath_f x the note */
    float hit, hit_dec, hit_f;        /* hammer / pick / mallet noise */
    float fmul, fenv, fdec, fk;       /* low-pass: cutoff scale, envelope amount and time, damping */
    int   vowel, pluck;
    float vib, rel;                   /* singing vibrato in cents, release time scale */
} hd_patch;

static const hd_patch HD_PATCH[4][6] = {
  { /* DRONE */
    { 6, {0.5f,1,1.5f,2,3,4}, {.38f,1,.24f,.42f,.24f,.13f}, {0}, 5, 0,0,0, 0,0, 0,0,0, 3.4f,0,1,1.3f, 0,0, 0,1.6f },
    { 9, {0.5f,1,2,3,4,5,6,8,10}, {.35f,1,.55f,.34f,.22f,.10f,.10f,.06f,.03f}, {0}, 5, 0,0,0, .012f,4, 0,0,0, 3.4f,0,1,1.4f, 0,0, 0,1.3f },
    { 2, {0.5f,1}, {.40f,.55f}, {0}, 3, 5,.36f,9, .035f,5, 0,0,0, 3.4f,0,1,1.1f, 0,0, 3,1.6f },
    { 2, {0.5f,1}, {.30f,.50f}, {0}, 4, 6,.55f,14, .05f,6, 0,0,0, 2.2f,0,1,1.2f, 1,0, 4,1.6f },
    { 9, {0.5f,1,1.19f,1.5f,2,2.52f,3.01f,4.1f,5.4f}, {.60f,1,.22f,.26f,.22f,.10f,.08f,.05f,.03f}, {0,0,5,6,4,2.4f,1.6f,1,.6f}, 3, 0,0,0, 0,0, .05f,.05f,500, 3.2f,.5f,1.5f,1.4f, 0,0, 0,2.0f },
    { 2, {0.5f,1}, {.26f,.45f}, {0}, 3, 4,.46f,8, .012f,3, 0,0,0, 3.0f,.8f,1.8f,1.0f, 0,0, 3,1.5f } },
  { /* SHADE */
    { 8, {0.5f,1,2,3,4,5,6,8}, {.30f,1,.40f,.36f,.14f,.10f,.07f,.04f}, {0}, 7, 0,0,0, .02f,4, 0,0,0, 2.0f,0,1,1.4f, 0,0, 3,1.5f },
    { 1, {1}, {.25f}, {0}, 5, 7,.50f,15, .05f,6, 0,0,0, 1.7f,.35f,1.2f,1.2f, 0,0, 6,1.6f },
    { 1, {1}, {.28f}, {0}, 6, 7,.62f,17, .13f,7, 0,0,0, 2.4f,0,1,1.2f, 1,0, 7,1.7f },
    { 9, {0.5f,1,2,3,4,5,7,9,11}, {.24f,1,.30f,.46f,.16f,.24f,.12f,.07f,.04f}, {0}, 9, 0,0,0, .02f,5, 0,0,0, 1.8f,0,1,1.3f, 0,0, 2,1.4f },
    { 8, {0.5f,1,2,2.76f,4.07f,5.4f,6.8f,9.1f}, {.26f,1,.30f,.20f,.12f,.09f,.05f,.03f}, {0,0,0,5,4,3,2,1.5f}, 6, 0,0,0, .01f,8, 0,0,0, 2.6f,0,1,1.4f, 0,0, 3,1.9f },
    { 4, {0.5f,1,2,3}, {.18f,1,.16f,.08f}, {0}, 7, 4,.16f,13, .24f,3, 0,0,0, 2.0f,0,1,1.4f, 0,0, 6,1.8f } },
  { /* BELLS */
    { 9, {1,2.003f,3.01f,4.02f,5.42f,6.27f,8.9f,11.3f,.5f}, {1,.34f,.12f,.16f,.14f,.09f,.06f,.035f,.10f}, {1.5f,1.1f,.8f,.6f,.35f,.28f,.16f,.1f,.6f}, 3, 0,0,0, 0,0, .10f,.006f,2600, 4.5f,.6f,.3f,1.4f, 0,0, 0,3.0f },
    { 6, {1,2,3,4,5,6}, {1,.26f,.20f,.05f,.05f,.02f}, {0}, 2, 0,0,0, .20f,2, .06f,.05f,1800, 3.0f,.5f,.25f,1.4f, 0,0, 13,1.2f },
    { 13,{1,2.001f,3.004f,4.009f,5.017f,6.03f,7.05f,8.08f,9.11f,10.2f,11.2f,12.3f,13.4f}, {1,.55f,.30f,.21f,.13f,.10f,.06f,.05f,.035f,.025f,.018f,.012f,.008f}, {2.4f,1.7f,1.25f,.95f,.75f,.6f,.48f,.4f,.32f,.26f,.2f,.16f,.12f}, 2.2f, 0,0,0, 0,0, .16f,.012f,750, 3.2f,1.6f,.45f,1.4f, 0,0, 0,2.4f },
    { 7, {1,2,2.32f,4.25f,6.63f,9.38f,.5f}, {1,.12f,.16f,.09f,.045f,.02f,.05f}, {0,0,6,4,3,2,0}, 4, 0,0,0, .04f,5, 0,0,0, 4.0f,0,1,1.4f, 0,0, 5,2.6f },
    { 11,{.5f,1,1.19f,1.5f,2,2.51f,2.66f,3.01f,4.17f,5.43f,6.8f}, {.55f,.8f,.55f,.38f,.62f,.24f,.18f,.24f,.16f,.10f,.05f}, {6,3.6f,3,2.6f,2.2f,1.3f,1.2f,1,.6f,.4f,.25f}, 3, 0,0,0, 0,0, .10f,.010f,1500, 4.0f,.7f,.5f,1.4f, 0,0, 0,3.4f },
    { 1, {.5f}, {.05f}, {.5f}, 0, 0,0,0, 0,0, .06f,.004f,1700, 2.4f,.8f,.35f,1.4f, 0,1, 0,2.6f } },
  { {0},{0},{0},{0},{0},{0} }
};

/* ---- Voices ---- */
typedef struct {
    uint8_t on, gate, layer, eng, note;
    float  vel, vel_to, e_end, hz, hz_to, env, age, rel_age, pan, drift, drift_to, vibph;
    float  re[HD_NP * 2], im[HD_NP * 2], cr[HD_NP * 2], ci[HD_NP * 2], g[HD_NP * 2];
    float  saw_ph[HD_NSAW], saw_det[HD_NSAW], saw_pan[HD_NSAW];
    hd_svf f1[2], f2[2], br[2], vf[2][3], hs;
    int ks_w; float ks_lp[2], ks_len[2];
    float ks[2][HD_KS];                      /* last: too big to clear for every note */
} hd_voice;

/* ---- Weather: every drop and ember is its own event ---- */
#define HD_DROPS 64
typedef struct { float a, at, d, ph, w, up, l, r; } hd_drop;
/* ---- 2x -> 1x decimator ---- */
#define HD_FIR 63
typedef struct { float h[HD_FIR], z[2][HD_FIR * 2]; int w; } hd_dec;
static void hd_dec_init(hd_dec *d)
{
    memset(d, 0, sizeof *d); float sum = 0.0f; int m = HD_FIR / 2;
    for (int i = 0; i < HD_FIR; i++) { float t = (float)(i - m), fc = 0.225f, s = t == 0.0f ? 2.0f * fc : sinf(HD_TAU * fc * t) / (3.14159265f * t), w = 0.42f + 0.5f * cosf(3.14159265f * t / (m + 1)) + 0.08f * cosf(HD_TAU * t / (m + 1)); d->h[i] = s * w; sum += d->h[i]; }
    for (int i = 0; i < HD_FIR; i++) d->h[i] /= sum;
}
static inline void hd_dec_push(hd_dec *d, float l, float r) { d->z[0][d->w] = d->z[0][d->w + HD_FIR] = l; d->z[1][d->w] = d->z[1][d->w + HD_FIR] = r; if (++d->w == HD_FIR) d->w = 0; }
static inline void hd_dec_read(const hd_dec *d, float *l, float *r) { const float *a = d->z[0] + d->w, *b = d->z[1] + d->w; float x = 0.0f, y = 0.0f; for (int i = 0; i < HD_FIR; i++) { x += a[i] * d->h[i]; y += b[i] * d->h[i]; } *l = x; *r = y; }


/* ---- Effects (1x rate). One echo and one cathedral per layer. ---- */
#define HD_VL 16384
#define HD_DL 65536
#define HD_CL 4096
#define HD_GRAIN 5200.0f
typedef struct { float t60, shimmer, dampc, wet, dfb, wow, send, in; } hd_fxc;   /* everything here glides */
typedef struct {
    float ap[2][4][2048]; int apw;
    float line[16][HD_VL], damp[16]; int w;
    float shb[HD_VL * 2], shph; int shw; hd_svf shf[3], in_hp[2];
    float dl[2][HD_DL], dlen; int dw; hd_svf dlp[2], dhp[2];
    float ch[2][HD_CL]; int cw; float cph, vph, wph;
    hd_fxc now, to; float dtime, chorus; int primed;
} hd_fx;
static const int HD_LEN[16] = { 1327, 1499, 1693, 1873, 2081, 2293, 2539, 2801, 3089, 3407, 3761, 4157, 4583, 5051, 5573, 6143 };
static const int HD_AP[2][4] = { { 211, 337, 557, 863 }, { 241, 359, 523, 907 } };

/* wl / wr collect the effects only, so the dry sound can be ducked against them later */
static void hd_fx_run(hd_fx *f, float *l, float *r, float *wl, float *wr, int n)
{
    float g[16], g1[16]; int i, k; hd_fxc c0 = f->now, c1;
    if (!f->primed) { f->primed = 1; c0 = f->to; f->dlen = f->dtime; }
    {   /* glide every control towards its target; within the block it moves in a straight line */
        const float *a = (const float *)&c0, *t = (const float *)&f->to; float *o = (float *)&c1, q = 1.0f - expf(-(float)n / (0.12f * HD_BASE));
        for (i = 0; i < (int)(sizeof(hd_fxc) / sizeof(float)); i++) o[i] = a[i] + (t[i] - a[i]) * q;
    }
    f->now = c1;
    for (i = 0; i < 16; i++) { g[i] = powf(0.001f, HD_LEN[i] / HD_BASE / c0.t60); g1[i] = (powf(0.001f, HD_LEN[i] / HD_BASE / c1.t60) - g[i]) / n; }
    const float in = 1.0f / n;
    float shimmer = c0.shimmer, dampc = c0.dampc, wet = c0.wet, dfb = c0.dfb, wowa = c0.wow, send = c0.send, inp = c0.in;
    const float d_sh = (c1.shimmer - c0.shimmer) * in, d_da = (c1.dampc - c0.dampc) * in, d_we = (c1.wet - c0.wet) * in, d_fb = (c1.dfb - c0.dfb) * in, d_wo = (c1.wow - c0.wow) * in, d_se = (c1.send - c0.send) * in, d_in = (c1.in - c0.in) * in;
    const hd_co ihp = hd_coef(210, 1.3f, HD_BASE), dl = hd_coef(3400, 1.3f, HD_BASE), dh = hd_coef(210, 1.3f, HD_BASE), sl = hd_coef(1100, 1.4f, HD_BASE), so = hd_coef(2200, 1.4f, HD_BASE), sh = hd_coef(420, 1.4f, HD_BASE);
    for (k = 0; k < n; k++) {
        float L = l[k], R = r[k];
        shimmer += d_sh; dampc += d_da; wet += d_we; dfb += d_fb; wowa += d_wo; send += d_se; inp += d_in;
        /* ensemble chorus */
        f->ch[0][f->cw] = L; f->ch[1][f->cw] = R;
        if (f->chorus > 0.0f) {
            f->cph += 0.33f / HD_BASE; if (f->cph > 1.0f) f->cph -= 1.0f;
            float aL = 0.0f, aR = 0.0f;
            for (i = 0; i < 3; i++) {
                float d = 520.0f + 210.0f * i + 150.0f * sinf((f->cph + i / 3.0f) * HD_TAU), p = (float)f->cw - d; if (p < 0.0f) p += HD_CL;
                int a = (int)p; float q = p - a, x = f->ch[0][a & (HD_CL - 1)] * (1 - q) + f->ch[0][(a + 1) & (HD_CL - 1)] * q, y = f->ch[1][a & (HD_CL - 1)] * (1 - q) + f->ch[1][(a + 1) & (HD_CL - 1)] * q;
                aL += (i == 0 ? x : (i == 1 ? 0.7f * x : 0.3f * y)); aR += (i == 2 ? y : (i == 1 ? 0.7f * y : 0.3f * x));
            }
            L = L * 0.8f + aL * f->chorus * 0.5f; R = R * 0.8f + aR * f->chorus * 0.5f;
        }
        f->cw = (f->cw + 1) & (HD_CL - 1);
        float sL = L * send * inp, sR = R * send * inp;
        /* ping-pong tape echo */
        f->wph += 0.55f / HD_BASE; if (f->wph > 1.0f) f->wph -= 1.0f;
        f->dlen += (f->dtime - f->dlen) * 0.0002f;
        float tap[2], wow = wowa * sinf(f->wph * HD_TAU) + wowa * 0.35f * sinf(f->wph * HD_TAU * 7.0f);
        for (i = 0; i < 2; i++) { float p = (float)f->dw - f->dlen * (i ? 0.75f : 1.0f) - (i ? -wow : wow) - 90.0f; if (p < 0.0f) p += HD_DL; int a = (int)p; float q = p - a; tap[i] = f->dl[i][a & (HD_DL - 1)] * (1 - q) + f->dl[i][(a + 1) & (HD_DL - 1)] * q; }
        float eL = hd_hp(&f->dhp[0], &dh, hd_lp(&f->dlp[0], &dl, tap[0])), eR = hd_hp(&f->dhp[1], &dh, hd_lp(&f->dlp[1], &dl, tap[1]));
        f->dl[0][f->dw] = hd_sat(sL + eR * dfb); f->dl[1][f->dw] = hd_sat(sR + eL * dfb); f->dw = (f->dw + 1) & (HD_DL - 1);
        /* cathedral */
        float x[2] = { hd_hp(&f->in_hp[0], &ihp, sL + eL * 0.35f * inp), hd_hp(&f->in_hp[1], &ihp, sR + eR * 0.35f * inp) };
        for (int c = 0; c < 2; c++) for (i = 0; i < 4; i++) { float *b = f->ap[c][i], d = b[(f->apw - HD_AP[c][i]) & 2047], v = x[c] - 0.62f * d; b[f->apw] = v; x[c] = d + 0.62f * v; }
        f->apw = (f->apw + 1) & 2047;
        /* Octave shimmer. The grain position keeps its own clock: tying it to the write position made it jump
         * (and tick) every time the buffer wrapped. Darkened going in and coming out, so octaves cannot pile up. */
        f->shph += 1.0f / HD_GRAIN; if (f->shph >= 1.0f) f->shph -= 1.0f;
        float o = 0.0f;
        for (i = 0; i < 2; i++) {
            float q = f->shph + i * 0.5f; if (q >= 1.0f) q -= 1.0f;
            float p = (float)f->shw - 60.0f - HD_GRAIN * (1.0f - q); if (p < 0.0f) p += HD_VL * 2;
            int a = (int)p; float u = p - a, w = sinf(q * 3.14159265f);
            o += (f->shb[a & (HD_VL * 2 - 1)] * (1 - u) + f->shb[(a + 1) & (HD_VL * 2 - 1)] * u) * w * w;
        }
        o = hd_hp(&f->shf[1], &sh, hd_lp(&f->shf[0], &so, o)) * shimmer;
        f->vph += 0.21f / HD_BASE; if (f->vph > 1.0f) f->vph -= 1.0f;
        float v[16], m1 = sinf(f->vph * HD_TAU) * 9.0f, m2 = cosf(f->vph * HD_TAU) * 9.0f, sum = 0.0f;
        for (i = 0; i < 16; i++) {
            float md = (i & 1) ? m1 : m2; if (i & 2) md = -md;
            float p = (float)(f->w - HD_LEN[i]) - 12.0f + md; if (p < 0.0f) p += HD_VL; int a = (int)p; float q = p - a;
            float y = f->line[i][a & (HD_VL - 1)] * (1 - q) + f->line[i][(a + 1) & (HD_VL - 1)] * q;
            g[i] += g1[i]; f->damp[i] += (y - f->damp[i]) * (1.0f - dampc); v[i] = f->damp[i] * g[i]; sum += v[i];
        }
        sum *= 0.125f;
        float wL = 0.0f, wR = 0.0f;
        for (i = 0; i < 16; i++) {
            f->line[i][f->w] = v[i] - sum + ((i & 1) ? x[1] : x[0]) * 0.30f + o * ((i & 4) ? 0.25f : -0.25f);
            float s2 = (i & 4) ? -1.0f : 1.0f; if (i & 1) wR += v[i] * s2; else wL += v[i] * s2;
        }
        f->w = (f->w + 1) & (HD_VL - 1);
        f->shb[f->shw] = hd_lp(&f->shf[2], &sl, (wL + wR) * 0.35f); f->shw = (f->shw + 1) & (HD_VL * 2 - 1);
        l[k] = L; r[k] = R;
        wl[k] = eL * 0.45f + (wL + 0.25f * wR) * wet; wr[k] = eR * 0.45f + (wR + 0.25f * wL) * wet;
    }
}

/* ---- The whole instrument. No globals: every copy owns one of these. ---- */
#define HD_LOOK 256                      /* limiter look-ahead, in samples (5.8 ms of latency) */
typedef struct {
    hd_voice v[HD_VOICES]; hd_drop dr[HD_DROPS]; hd_fx fx[4]; hd_dec dn[4];
    uint32_t seed, events, hash; int side;
    float plop, time, trem, gain[4], cal[4];
    hd_svf w[2][6]; float pk[2][3], gust[4], gto[4], thun, ping, pph, sm, spg;
    float sorrow, sad;                       /* how sorrowful the mix is, 0..1: the setting, and the value right now */
    float grief, storm, dark, space, cut[4], timb[4]; int primed;
    hd_svf ms[4], eq[4][2][2], air[2], dc[2], mf[2]; float duck, pad_duck, width, drive, mfq, vol, dustlp;
    float look[2][HD_LOOK], lim, hold; int lw, hcnt;
} hd_engine;
static void hd_log(hd_engine *E, uint32_t a) { E->hash = (E->hash ^ a) * 16777619u; }

static float hd_hz(float midi) { return 440.0f * powf(2.0f, (midi - 69.0f) / 12.0f); }

static void hd_note_on(hd_engine *E, const synth_t *s, uint8_t layer, uint8_t note, uint8_t vel)
{
    E->events++; hd_log(E, ((uint32_t)layer << 16) | ((uint32_t)note << 8) | vel);
    if (layer >= LAY_COUNT) return;
    if (layer == LAY_ATMOS) { E->plop = 1.0f; return; }
    int m = (int)note + s->lay[layer].octave * 12, i, held = 0, slot = -1;
    if (layer == LAY_DRONE) { while (m < 38) m += 12; while (m > 56) m -= 12; }
    m = m < 24 ? 24 : (m > 108 ? 108 : m);
    hd_voice *old = NULL;
    for (i = 0; i < HD_VOICES; i++) {
        hd_voice *v = &E->v[i];
        if (!v->on) { if (slot < 0) slot = i; continue; }
        if (v->layer != layer || !v->gate) continue;
        if (layer == LAY_DRONE) { v->hz_to = hd_hz((float)m); v->note = note; v->vel_to = vel / 127.0f; return; }   /* the drone glides */
        if (layer == LAY_SHADE && v->note == note) { v->vel_to = vel / 127.0f; return; }                           /* held chord tones stay */
        held++; if (!old || v->age > old->age) old = v;
    }
    if (held >= 3 && old) old->gate = 0;
    if (slot < 0) {                                             /* never expected with 48 voices */
        float q = 9.0f; for (i = 0; i < HD_VOICES; i++) if (!E->v[i].gate && E->v[i].env < q) { q = E->v[i].env; slot = i; }
        if (slot < 0) return;
    }
    hd_voice *v = &E->v[slot];
    memset(v, 0, offsetof(hd_voice, ks)); 
    v->on = v->gate = 1; v->layer = layer; v->eng = s->lay[layer].engine % 6u; v->note = note; v->vel = v->vel_to = vel / 127.0f;
    v->hz = v->hz_to = hd_hz((float)m); v->vibph = hd_uni();
    const hd_patch *p = &HD_PATCH[layer][v->eng];
    E->side++;
    v->pan = layer == LAY_DRONE ? 0.0f : (layer == LAY_SHADE ? (float)(E->side % 3 - 1) * 0.70f : ((E->side & 1) ? 0.42f : -0.42f));
    for (i = 0; i < p->np * 2; i++) { float a = layer == LAY_BELLS ? 0.0f : 2.4f * (float)((i >> 1) * (i >> 1)); v->re[i] = cosf(a); v->im[i] = sinf(a); }
    for (i = 0; i < p->saws; i++) {
        float q = p->saws > 1 ? (float)i / (float)(p->saws - 1) * 2.0f - 1.0f : 0.0f;
        v->saw_ph[i] = hd_uni(); v->saw_det[i] = q * (1.0f + 0.15f * hd_noise()); v->saw_pan[i] = (i & 1) ? q : -q;
    }
    if (p->pluck) {                                             /* two strings, slightly apart, plucked near the bridge */
        for (int c = 0; c < 2; c++) {
            memset(v->ks[c], 0, sizeof(float) * HD_KS);
            float per = HD_SR / (v->hz * powf(2.0f, (c ? 1.6f : -1.6f) / 1200.0f)), lp = 0.0f, mean = 0.0f;
            int n = (int)per, pk = (int)(per * 0.17f); float *b = v->ks[c];
            for (i = 0; i < n; i++) { lp += (hd_noise() - lp) * (0.05f + 0.13f * v->vel); b[i] = lp; mean += lp; }
            mean /= n; for (i = 0; i < n; i++) b[i] -= mean;
            for (i = n - 1; i >= pk; i--) b[i] -= 0.45f * b[i - pk];
            v->ks_len[c] = per; v->ks_w = n;
        }
    }
}
static void hd_note_off(hd_engine *E, uint8_t layer, uint8_t note)
{
    hd_log(E, 0x1000000u | ((uint32_t)layer << 16) | note);
    for (int i = 0; i < HD_VOICES; i++) if (E->v[i].on && E->v[i].gate && E->v[i].layer == layer && E->v[i].note == note) E->v[i].gate = 0;
}
static void hd_all_off(hd_engine *E) { for (int i = 0; i < HD_VOICES; i++) E->v[i].gate = 0; }

static float hd_cut_hz(int idx) { idx = idx < 0 ? 0 : (idx > 127 ? 127 : idx); return asinf(hd_clamp(DSP_SVF_F[idx] / 65536.0f, 0.0f, 0.99f)) / 3.14159265f * HD_BASE; }

/* The ear is most sensitive between about 1.5 and 5 kHz. Overtones up there are rolled off gently, and very
 * high melody notes are played softer, so held tones stay sweet instead of piercing. */
static inline float hd_soft_top(float f) { float q = f / 1700.0f; return 1.0f / sqrtf(1.0f + q * q); }
static inline float hd_high_note(int layer, float hz) { return layer == LAY_DRONE ? 1.0f : 1.0f / (1.0f + hd_clamp((hz - 620.0f) / 900.0f, 0.0f, 1.5f)); }

/* ---- Voice block: HD_CTRL oversampled frames added to l/r ---- */
static void hd_voice_block(hd_engine *E, const synth_t *s, hd_voice *v, float *l, float *r)
{
    const hd_patch *p = &HD_PATCH[v->layer][v->eng];
    const layer_params_t *lp = &s->lay[v->layer];
    const float dt = HD_CTRL / HD_SR, grief = E->grief;
    float bright = powf(2.0f, (E->timb[v->layer] - 44.0f) / 60.0f) * (0.62f + 0.5f * v->vel);
    float det = hd_clamp(lp->detune * 0.75f + s->seed_det_off[v->layer], 4.0f, 86.0f) / 34.0f;

    v->vel += (v->vel_to - v->vel) * (1.0f - expf(-dt / 0.12f));

    /* pitch: glide, slow drift per voice, late vibrato, a tired sag on release */
    v->hz += (v->hz_to - v->hz) * (1.0f - expf(-dt / 0.09f));
    if (hd_uni() < dt * 1.5f) v->drift_to = hd_noise() * (1.6f + grief * 2.5f + E->sad * 1.6f);
    v->drift += (v->drift_to - v->drift) * dt * 1.2f;
    v->vibph += dt * (4.6f - 0.9f * E->sad + 0.5f * v->drift * 0.2f); if (v->vibph > 1.0f) v->vibph -= 1.0f;
    float cents = v->drift + p->vib * hd_clamp((v->age - 0.35f) / 0.9f, 0.0f, 1.0f) * sinf(v->vibph * HD_TAU);
    if (!v->gate) { v->rel_age += dt; cents -= (2.0f + 9.0f * grief + (v->layer == LAY_DRONE ? 3.0f : 11.0f) * E->sad) * hd_clamp(v->rel_age, 0.0f, 2.0f); }
    float hz = v->hz * powf(2.0f, cents / 1200.0f);

    /* amplitude envelope target for the end of this block */
    float a_s = 32767.0f / (float)synth_atk_step(lp->attack) / HD_BASE;
    if (v->layer == LAY_BELLS && !(v->eng == 1 || v->eng == 3)) a_s = 0.004f;                 /* fast, but never a click */
    if (a_s < 0.004f) a_s = 0.004f;
    a_s *= 1.0f + (v->layer == LAY_BELLS ? 3.0f : 0.35f) * E->sad;                    /* softer fingers, slower breath */
    float env0 = v->env, r_t = (0.10f + 0.0036f * (float)lp->decay + 0.003f * ((float)s->gen_sustain_hold - 48.0f)) * p->rel * (1.0f + 0.3f * E->sad);
    if (v->gate) { v->env += dt / a_s; if (v->env > 1.0f) v->env = 1.0f; }
    else v->env *= expf(-dt / (r_t < 0.05f ? 0.05f : r_t));
    float e0, e1 = v->gate ? v->env * v->env * (3.0f - 2.0f * v->env) : v->env;
    if (!v->gate && v->rel_age <= dt * 1.5f) { e0 = env0 * env0 * (3.0f - 2.0f * env0); v->env = e0 * expf(-dt / r_t); e1 = v->env; }   /* hand the curve over without a step */
    float amp = 0.20f * (0.35f + 0.65f * v->vel * v->vel) * hd_high_note(v->layer, v->hz);
    e1 *= amp; if (!v->gate && v->env < 0.0002f) { v->on = 0; e1 = 0.0f; }
    e0 = v->e_end; v->e_end = e1;                               /* always start where the last block ended */

    /* partials */
    int np2 = p->np * 2, i, n; float dscale = powf(261.6f / v->hz, 0.6f);
    float g0[HD_NP * 2] = {0}, dg[HD_NP * 2] = {0};
    for (i = 0; i < np2; i++) {
        int k = i >> 1; float f = hz * p->ratio[k] * powf(2.0f, ((i & 1) ? 0.5f : -0.5f) * p->beat * det * (1.0f + 0.13f * k) * hd_clamp((hz * p->ratio[k] - 110.0f) / 150.0f, 0.0f, 1.0f) / 1200.0f), w = HD_TAU * f / HD_SR;
        float a = f > HD_BASE * 0.42f ? 0.0f : p->amp[k] * hd_soft_top(f) * powf(bright, log2f(p->ratio[k] < 1.0f ? 1.0f : p->ratio[k]));
        if (p->dec[k] > 0.0f) a *= 0.82f * expf(-v->age / (p->dec[k] * dscale)) + 0.18f * expf(-v->age / (p->dec[k] * dscale * 2.8f));  /* quick bloom, long tail */
        g0[i] = v->age == 0.0f ? a : v->g[i]; dg[i] = (a - g0[i]) / HD_CTRL; v->g[i] = a;
        v->cr[i] = cosf(w); v->ci[i] = sinf(w);
        float m = 1.5f - 0.5f * (v->re[i] * v->re[i] + v->im[i] * v->im[i]); v->re[i] *= m; v->im[i] *= m;
    }
    /* filters */
    float lfo = sinf(s->lfo_ph[v->layer] / 4294967296.0f * HD_TAU + v->pan * 2.0f) * lp->lfo_depth / 127.0f;
    float fc = E->cut[v->layer] * p->fmul * powf(2.0f, lfo * 0.7f);
    fc = (fc + hz * 1.2f) * (1.0f + p->fenv * expf(-v->age / p->fdec)) * (0.7f + 0.45f * v->vel);
    hd_co cf = hd_coef(hd_clamp(fc, 90.0f, 17000.0f), p->fk, HD_SR), cb = {0}, ch = {0}, cv[3] = {{0}};
    if (p->breath > 0.0f) cb = hd_coef(hd_clamp(hz * p->breath_f, 300.0f, 9000.0f), 0.9f, HD_SR);
    if (p->hit > 0.0f)    ch = hd_coef(p->hit_f * (0.6f + 0.7f * v->vel), 1.1f, HD_SR);
    if (p->vowel) {                                             /* slow walk between OO and AH */
        float q = 0.5f + 0.5f * sinf(E->time * 0.23f + v->pan * 3.0f) * (0.5f + lp->lfo_depth / 254.0f);
        cv[0] = hd_coef(hd_mix(320, 700, q), 0.22f, HD_SR); cv[1] = hd_coef(hd_mix(800, 1150, q), 0.16f, HD_SR); cv[2] = hd_coef(hd_mix(2300, 2600, q), 0.12f, HD_SR);
    }
    float sinc[HD_NSAW], sl[HD_NSAW], sr[HD_NSAW], sg = p->saws ? p->saw / sqrtf((float)p->saws) : 0.0f;
    for (i = 0; i < p->saws; i++) {
        sinc[i] = hz * powf(2.0f, v->saw_det[i] * p->spread * det / 1200.0f) / HD_SR;
        sl[i] = sg * (1.0f - 0.6f * v->saw_pan[i]); sr[i] = sg * (1.0f + 0.6f * v->saw_pan[i]);
    }
    float hit = p->hit > 0.0f ? p->hit * (1.0f - 0.55f * E->sad) * v->vel * 6.0f * expf(-v->age / p->hit_dec) : 0.0f, hitd = p->hit > 0.0f ? expf(-1.0f / (HD_SR * p->hit_dec)) : 0.0f;
    float airs = p->breath * (0.6f + 0.9f * expf(-v->age / 0.12f));
    float pl = cosf((v->pan + 1.0f) * 0.785398f) * 1.414f, pr = sinf((v->pan + 1.0f) * 0.785398f) * 1.414f, ed = (e1 - e0) / HD_CTRL;
    float kfb = 0.0f, kd = 0.0f;
    if (p->pluck) { float t60 = (v->gate ? 5.5f : 2.2f) * dscale; kfb = powf(0.001f, 1.0f / (v->hz * t60)); kd = hd_clamp(0.38f - 0.10f * bright + 0.08f * E->sad, 0.16f, 0.48f); }

    for (n = 0; n < HD_CTRL; n++) {
        float sL = 0.0f, sR = 0.0f;
        for (i = 0; i < HD_NP * 2; i++) {                       /* fixed length so the compiler vectorises it */
            float re = v->re[i] * v->cr[i] - v->im[i] * v->ci[i], im = v->re[i] * v->ci[i] + v->im[i] * v->cr[i];
            v->re[i] = re; v->im[i] = im; g0[i] += dg[i];
        }
        for (i = 0; i < np2; i += 2) { sL += v->im[i] * g0[i]; sR += v->im[i + 1] * g0[i + 1]; }
        float wL = 0.0f, wR = 0.0f;
        for (i = 0; i < p->saws; i++) {
            float t = v->saw_ph[i] + sinc[i]; if (t >= 1.0f) t -= 1.0f; v->saw_ph[i] = t;
            float w = 2.0f * t - 1.0f - hd_blep(t, sinc[i]); wL += w * sl[i]; wR += w * sr[i];
        }
        if (p->breath > 0.0f) { wL += hd_bp(&v->br[0], &cb, hd_noise()) * airs * 2.0f; wR += hd_bp(&v->br[1], &cb, hd_noise()) * airs * 2.0f; }
        if (p->vowel) {
            float a = wL, b = wR; wL = a * 0.10f; wR = b * 0.10f;
            wL += hd_bp(&v->vf[0][0], &cv[0], a) * 1.5f + hd_bp(&v->vf[0][1], &cv[1], a) * 0.9f + hd_bp(&v->vf[0][2], &cv[2], a) * 0.45f;
            wR += hd_bp(&v->vf[1][0], &cv[0], b) * 1.5f + hd_bp(&v->vf[1][1], &cv[1], b) * 0.9f + hd_bp(&v->vf[1][2], &cv[2], b) * 0.45f;
        }
        sL += wL; sR += wR;
        if (p->pluck) {
            for (int c = 0; c < 2; c++) {
                float *b = v->ks[c], pos = (float)v->ks_w - (v->ks_len[c] - kd / (1.0f - kd)); if (pos < 0.0f) pos += HD_KS;
                int i0 = (int)pos; float fr = pos - i0, y = b[i0 & (HD_KS - 1)] * (1.0f - fr) + b[(i0 + 1) & (HD_KS - 1)] * fr;
                v->ks_lp[c] += (y - v->ks_lp[c]) * (1.0f - kd); b[v->ks_w] = v->ks_lp[c] * kfb;
                if (c) sR += y * 9.0f; else sL += y * 9.0f;
            }
            v->ks_w = (v->ks_w + 1) & (HD_KS - 1);
        }
        if (hit > 0.00001f) { float h = hd_bp(&v->hs, &ch, hd_noise()) * hit; hit *= hitd; sL += h; sR += h; }
        sL = hd_lp(&v->f2[0], &cf, hd_lp(&v->f1[0], &cf, sL)); sR = hd_lp(&v->f2[1], &cf, hd_lp(&v->f1[1], &cf, sR));
        e0 += ed; l[n] += sL * e0 * pl; r[n] += sR * e0 * pr;
    }
    v->age += dt;
}

/* ---- Weather ---- */
static float hd_pink(hd_engine *E, int c)
{
    float w = hd_noise(), *b = E->pk[c];
    b[0] = 0.99765f * b[0] + w * 0.0990460f; b[1] = 0.96300f * b[1] + w * 0.2965164f; b[2] = 0.57000f * b[2] + w * 1.0526913f;
    return (b[0] + b[1] + b[2] + w * 0.1848f) * 0.16f;
}
static void hd_spawn(hd_engine *E, float hz, float dec, float amp, float up)
{
    hd_drop *q = &E->dr[0]; for (int i = 0; i < HD_DROPS; i++) { if (E->dr[i].a < 1e-5f) { q = &E->dr[i]; break; } if (E->dr[i].a < q->a) q = &E->dr[i]; }
    float p = hd_uni() * 1.5708f; q->a = amp; q->at = 0.0f; q->d = expf(-1.0f / (dec * HD_SR)); q->ph = 0.0f; q->w = HD_TAU * hz / HD_SR; q->up = 1.0f + up / HD_SR; q->l = cosf(p); q->r = sinf(p);
}
static void hd_atmos_block(hd_engine *E, const synth_t *s, float *l, float *r)
{
    const layer_params_t *a = &s->lay[LAY_ATMOS]; const int eng = a->engine % 6u; const float dt = HD_CTRL / HD_SR;
    float storm = E->storm, grief = E->grief; int i, n;
    for (i = 0; i < 4; i++) { if (hd_uni() < dt * (0.22f + 0.1f * i)) E->gto[i] = hd_uni(); E->gust[i] += (E->gto[i] - E->gust[i]) * dt * 0.7f; }
    float g = E->gust[0], pan = E->gust[1] * 1.2f - 0.6f, base = hd_cut_hz(a->cutoff - (int)(6.0f * E->sad));
    hd_co c0 = {0}, c1 = {0}, c2 = {0}, c3 = {0};
    float rate = 0.0f;
    if (eng == 0) { c0 = hd_coef(base * (0.45f + 0.9f * g), 0.35f, HD_SR); c1 = hd_coef(base * (1.1f + 1.4f * E->gust[2]), 0.12f, HD_SR); c2 = hd_coef(130.0f + 120.0f * g, 1.0f, HD_SR); c3 = hd_coef(3800, 1.2f, HD_SR); }
    if (eng == 1) { c0 = hd_coef(900, 1.2f, HD_SR); c1 = hd_coef((5200 + 2500 * g) * (1.0f - 0.6f * E->sad), 1.2f, HD_SR); c2 = hd_coef(420, 1.2f, HD_SR); rate = 40.0f + 150.0f * storm * (0.5f + g); }
    if (eng == 2) { c0 = hd_coef(75 + 60 * storm, 1.0f, HD_SR); c1 = hd_coef(210 + 260 * E->thun, 1.2f, HD_SR); if (hd_uni() < dt * (0.018f + 0.05f * storm)) E->ping = 1.0f; E->ping *= expf(-dt / 1.4f); E->thun += (E->ping - E->thun) * dt * 5.0f; }
    if (eng == 3) { c0 = hd_coef(260 + 160 * g, 1.1f, HD_SR); c1 = hd_coef(1500, 1.0f, HD_SR); rate = 7.0f + 26.0f * storm * g; }
    if (eng == 4) { c0 = hd_coef(2200, 1.2f, HD_SR); c1 = hd_coef(7500 * (1.0f - 0.45f * E->sad), 1.2f, HD_SR); rate = 3.0f + 5.0f * grief; }
    if (eng == 5) { c0 = hd_coef(base, 0.3f, HD_SR); if (hd_uni() < dt * (0.10f + 0.12f * storm)) E->ping = 1.0f; E->ping *= expf(-dt / 0.9f); }
    if (E->plop > 0.0f) { E->plop = 0.0f; if (eng == 1) hd_spawn(E, 700 + 500 * hd_uni(), 0.05f, 0.05f, 5.0f); if (eng == 5) E->ping = 1.0f; E->gto[0] = 1.0f; }
    if (rate > 0.0f && hd_uni() < rate * dt) {
        if (eng == 1) { if (hd_uni() < 0.10f) hd_spawn(E, 500 + 900 * hd_uni(), 0.022f, 0.035f * hd_uni(), 9.0f); else hd_spawn(E, (1800 + 5200 * hd_uni()) * (1.0f - 0.5f * E->sad), 0.0025f + 0.006f * hd_uni(), 0.05f * hd_uni() * hd_uni() + 0.004f, 0.0f); }
        else if (eng == 3) { int k = 1 + (int)(hd_uni() * 3.0f); while (k--) hd_spawn(E, 900 + 5200 * hd_uni(), 0.0008f + 0.004f * hd_uni(), 0.11f * hd_uni() * hd_uni() + 0.01f, 0.0f); }
        else hd_spawn(E, 2500 + 3000 * hd_uni(), 0.0009f, 0.05f * hd_uni(), 0.0f);
    }
    float pf = hd_hz(48.0f + s->atmos_root % 12u) * 0.5f / HD_SR, pp = E->ping * E->ping;
    float gl = 1.0f - 0.45f * pan, gr = 1.0f + 0.45f * pan, breathe = 0.35f + 0.9f * g * (0.5f + storm * 0.7f);
    float sm0 = E->sm, dsm = (breathe - E->sm) / HD_CTRL * 0.05f; E->sm += dsm * HD_CTRL;
    for (n = 0; n < HD_CTRL; n++) {
        float x = hd_pink(E, 0), y = hd_pink(E, 1), L = 0.0f, R = 0.0f; sm0 += dsm;
        if (eng == 0) {
            L = hd_bp(&E->w[0][0], &c0, x) * 1.5f + hd_bp(&E->w[0][1], &c1, x) * 0.6f * g + hd_lp(&E->w[0][2], &c2, x) * 0.7f;
            R = hd_bp(&E->w[1][0], &c0, y) * 1.5f + hd_bp(&E->w[1][1], &c1, y) * 0.6f * g + hd_lp(&E->w[1][2], &c2, y) * 0.7f;
            L = hd_lp(&E->w[0][3], &c3, L) * sm0 * gl; R = hd_lp(&E->w[1][3], &c3, R) * sm0 * gr;
        } else if (eng == 1) {
            L = hd_lp(&E->w[0][1], &c1, hd_hp(&E->w[0][0], &c0, x)) * 0.20f * sm0 + hd_lp(&E->w[0][2], &c2, x) * 0.12f;
            R = hd_lp(&E->w[1][1], &c1, hd_hp(&E->w[1][0], &c0, y)) * 0.20f * sm0 + hd_lp(&E->w[1][2], &c2, y) * 0.12f;
        } else if (eng == 2) {
            L = hd_lp(&E->w[0][0], &c0, x) * sm0 + hd_lp(&E->w[0][1], &c1, x) * E->thun * 1.6f; R = hd_lp(&E->w[1][0], &c0, y) * sm0 + hd_lp(&E->w[1][1], &c1, y) * E->thun * 1.6f;
        } else if (eng == 3) {
            L = hd_lp(&E->w[0][0], &c0, x) * 0.5f * sm0 + hd_lp(&E->w[0][1], &c1, x) * 0.05f; R = hd_lp(&E->w[1][0], &c0, y) * 0.5f * sm0 + hd_lp(&E->w[1][1], &c1, y) * 0.05f;
        } else if (eng == 4) {
            L = hd_lp(&E->w[0][1], &c1, hd_hp(&E->w[0][0], &c0, x)) * 0.35f; R = hd_lp(&E->w[1][1], &c1, hd_hp(&E->w[1][0], &c0, y)) * 0.35f;
        } else {
            E->pph += pf; if (E->pph > 1.0f) E->pph -= 1.0f; E->spg += (pp - E->spg) * 0.0006f;
            float t = (sinf(E->pph * HD_TAU) + 0.25f * sinf(E->pph * HD_TAU * 2.0f)) * E->spg * 0.5f;
            L = t + hd_bp(&E->w[0][0], &c0, x) * 0.5f * sm0; R = t + hd_bp(&E->w[1][0], &c0, y) * 0.5f * sm0;
        }
        for (i = 0; i < HD_DROPS; i++) { hd_drop *q = &E->dr[i]; if (q->a < 1e-5f) continue; q->ph += q->w; if (q->ph > HD_TAU) q->ph -= HD_TAU; q->w *= q->up; q->at += (1.0f - q->at) * 0.03f; float o = sinf(q->ph) * q->a * q->at; q->a *= q->d; L += o * q->l; R += o * q->r; }
        l[n] += L; r[n] += R;
    }
}

/* ---- Mix. In the offline version ffmpeg balanced the layers after the fact; a live synth does it here. ---- */
/* Measured level of each voice in dB, so that changing voice or world does not change the balance.
 * desktop/tools/dd_render.c "cal" prints the numbers. */
static const float HD_CAL[4][6] = {
#include "dd_cal.inc"
};
static void hd_init(hd_engine *E, uint32_t seed)
{
    memset(E, 0, sizeof *E); E->seed = seed ? seed : 1u; E->hash = 2166136261u; E->lim = E->hold = 1.0f; E->sorrow = 1.0f;
    for (int i = 0; i < 4; i++) { hd_dec_init(&E->dn[i]); E->gain[i] = 0.5f; }
}

static void hd_controls(hd_engine *E, synth_t *s, float sec)
{
    float q = E->primed ? 1.0f - expf(-sec / 0.25f) : 1.0f;
    E->grief += (s->grief_level / 127.0f - E->grief) * q; E->storm += (s->atmos_intensity / 127.0f - E->storm) * q;
    E->dark += ((float)s->evolve_dark - E->dark) * q; E->space += (s->evolve_space / 127.0f - E->space) * q;
    /* Sorrow deepens as the days pass and lifts again only while the Final Hour dissolves into dawn */
    const float bloom = s->culmination_shimmer / 127.0f, sad = E->sorrow * (0.75f + 0.25f * hd_clamp(E->grief * 1.6f, 0.0f, 1.0f)) * (1.0f - 0.6f * bloom * bloom);
    E->sad += (sad - E->sad) * q;
    static const float DIM[4] = { 3.0f, 11.0f, 13.0f, 6.0f }, DULL[4] = { 0.0f, 12.0f, 16.0f, 0.0f }, WEIGHT[4] = { 2.5f, 1.5f, -3.0f, 2.0f };
    for (int l = 0; l < 4; l++) {
        const layer_params_t *p = &s->lay[l];
        float idx = hd_clamp(24.0f + p->cutoff * 76.0f / 128.0f + s->seed_cut_off[l] + E->dark - DIM[l] * E->sad, 0.0f, 126.0f); int a = (int)idx;
        float hz = hd_mix(hd_cut_hz(a), hd_cut_hz(a + 1), idx - a);
        E->cut[l] += (hz - E->cut[l]) * q; E->timb[l] += ((float)p->timbre + s->seed_timb_off[l] - DULL[l] * E->sad - E->timb[l]) * q;
        E->cal[l] += (powf(10.0f, (HD_CAL[l][p->engine % 6u] + WEIGHT[l] * E->sad) / 20.0f) - E->cal[l]) * q;
    }
    E->primed = 1;
}

static inline float hd_shelf(hd_svf *s, const hd_co *c, float x, float cut) { return x - cut * hd_hp(s, c, x); }

/* one layer, dry in l/r, effects in wl/wr */
static void hd_layer(hd_engine *E, synth_t *s, int lay, float *l1, float *r1, float *wl, float *wr, int frames, float t0)
{
    const layer_params_t *p = &s->lay[lay]; int done = 0, i; hd_fx *f = &E->fx[lay];
    const uint8_t pf = s->fx.perf_flags; const int frz = s->fx.freeze || (pf & PFX_FREEZE);
    static const float SW[4] = { 0.20f, 0.26f, 0.12f, 0.10f }, SP[4] = { 41.0f, 29.0f, 53.0f, 37.0f };
    f->to.t60     = frz ? 400.0f : 1.7f + 3.9f * hd_clamp(s->fx.verb_size / 127.0f + E->space, 0.1f, 1.0f);
    f->to.in      = frz ? 0.0f : 1.0f;
    f->to.shimmer = hd_clamp((s->fx.verb_shimmer * 0.75f * (1.0f - 0.65f * E->sad) + s->culmination_shimmer * 0.5f + (s->gen_ghost - 38.0f) * 0.4f + ((pf & PFX_SHIMMER) ? 40.0f : 0.0f)) / 127.0f, 0.0f, 0.70f) * (lay == LAY_BELLS ? 0.65f : (lay == LAY_SHADE ? 0.70f : 0.20f)) * (frz ? 0.0f : 1.0f);
    f->to.dampc   = frz ? 0.0f : 0.26f + 0.12f * E->sad + 0.42f * hd_clamp((s->fx.verb_damp - E->dark * 0.5f) / 127.0f, 0.2f, 1.0f);
    f->to.wet     = hd_clamp(s->fx.verb_mix / 127.0f + E->space, 0.0f, 1.0f) * 0.62f;
    f->to.dfb     = hd_clamp((s->fx.dly_fb + s->evolve_dly_fb) / 170.0f, 0.05f, 0.58f);
    f->to.wow     = (s->fx.tape_wow + s->moon_wow) * 0.35f * (1.0f + 0.5f * E->sad);
    f->to.send    = p->fx_send / 127.0f * (lay == LAY_DRONE ? 0.30f : (lay == LAY_ATMOS ? 0.25f : 0.72f + (lay == LAY_BELLS ? 0.22f * E->sad : 0.0f)));
    f->dtime      = 4200.0f + s->fx.dly_time * 92.0f;
    f->chorus     = lay == LAY_SHADE ? 0.8f : (lay == LAY_BELLS ? 0.18f : 0.0f);
    float eg = s->evolve_gain[lay] ? s->evolve_gain[lay] : 100.0f;
    while (done < frames) {
        float l[HD_CTRL] = {0}, r[HD_CTRL] = {0}; const float t = t0 + (float)done / HD_BASE;
        if (lay == LAY_ATMOS) hd_atmos_block(E, s, l, r);
        else for (i = 0; i < HD_VOICES; i++) if (E->v[i].on && E->v[i].layer == lay) hd_voice_block(E, s, &E->v[i], l, r);
        float tgt = p->mute ? 0.0f : p->level / 110.0f * eg / 100.0f * (lay == LAY_ATMOS ? hd_clamp(s->atmos_activity / 100.0f, 0, 1) : 1.0f - E->grief * 0.14f * (0.5f + 0.5f * sinf((E->trem + (0.7f + E->grief) * (t - t0)) * HD_TAU)));
        tgt *= 1.0f + SW[lay] * sinf(t * HD_TAU / SP[lay] + lay * 1.9f);     /* long swells that never line up */
        float g0 = E->gain[lay], dg = (tgt - g0) * 0.01f / HD_CTRL; E->gain[lay] = g0 + dg * HD_CTRL;
        for (i = 0; i < HD_CTRL; i++) {
            g0 += dg; float a = l[i] * g0, b = r[i] * g0;
            if (lay != LAY_ATMOS) { float dr = lay == LAY_DRONE ? 2.6f : 0.9f; a = hd_sat(a * dr) / dr; b = hd_sat(b * dr) / dr; }
            hd_dec_push(&E->dn[lay], a, b);
            if (i & 1) { hd_dec_read(&E->dn[lay], &l1[done + (i >> 1)], &r1[done + (i >> 1)]); l1[done + (i >> 1)] *= E->cal[lay]; r1[done + (i >> 1)] *= E->cal[lay]; }
        }
        done += HD_CTRL / HD_OS;
    }
    /* each layer keeps to its own part of the spectrum */
    static const float HP[4] = { 34, 130, 170, 100 }, TOP[4] = { 2500, 2200, 1500, 3500 }, CUT[4] = { 0.2f, 0.30f, 0.50f, 0.45f };
    const hd_co hp = hd_coef(HP[lay], 1.41f, HD_BASE), hs = hd_coef(TOP[lay], 1.41f, HD_BASE); const float cut = CUT[lay] + (lay == LAY_DRONE ? 0.0f : 0.2f) * E->sad;
    for (i = 0; i < frames; i++) {
        l1[i] = hd_shelf(&E->eq[lay][0][1], &hs, hd_hp(&E->eq[lay][0][0], &hp, l1[i]), cut);
        r1[i] = hd_shelf(&E->eq[lay][1][1], &hs, hd_hp(&E->eq[lay][1][0], &hp, r1[i]), cut);
    }
    hd_fx_run(f, l1, r1, wl, wr, frames);
}

/* One block of the finished stereo mix. frames must be DD_BLOCK (a multiple of 32, at most 256). solo: -1 = all layers */
static void hd_render(hd_engine *E, synth_t *s, float *outL, float *outR, int frames, int solo)
{
    float d[4][2][256], w[4][2][256]; int i, l; const float sec = frames / HD_BASE, t0 = E->time;
    memset(d, 0, sizeof d); memset(w, 0, sizeof w);
    hd_controls(E, s, sec);
    for (l = 0; l < 4; l++) { s->lfo_ph[l] += synth_lfo_inc(s->lay[l].lfo_rate) * (uint32_t)frames; hd_layer(E, s, l, d[l][0], d[l][1], w[l][0], w[l][1], frames, t0); }
    E->time += sec; E->trem += (0.7f + E->grief) * sec; E->trem -= floorf(E->trem);

    const uint8_t pf = s->fx.perf_flags; const float mf = (pf & PFX_DEEPLP) ? 14.0f : s->fx.master_filt;
    const float duckamt = s->fx.tail_duck / 127.0f, dust = s->fx.tape_dust > 2 ? s->fx.tape_dust / 127.0f * 0.0011f : 0.0f;
    const float wd_to = hd_clamp(0.02f + s->fx.stereo_width / 96.0f, 0.0f, 1.8f), dr_to = 1.0f + s->fx.tape_drive / 127.0f * 1.6f, vol_to = s->master_vol / 127.0f * s->master_vol / 127.0f * 1.25f;
    const float cq = 1.0f - expf(-1.0f / (0.02f * HD_BASE));
    if (E->width == 0.0f) { E->width = wd_to; E->drive = dr_to; E->vol = vol_to; E->mfq = 64.0f; }
    E->mfq += (mf - E->mfq) * (1.0f - expf(-sec / 0.15f));
    const float lpm = hd_clamp((60.0f - E->mfq) / 10.0f, 0.0f, 1.0f), hpm = hd_clamp((E->mfq - 68.0f) / 10.0f, 0.0f, 1.0f);
    const hd_co side = hd_coef(190.0f, 1.41f, HD_BASE), sided = hd_coef(260.0f, 1.41f, HD_BASE), air = hd_coef(3600.0f, 1.41f, HD_BASE), dc = hd_coef(24.0f, 1.41f, HD_BASE);
    const hd_co mc = hd_coef(E->mfq < 64.0f ? 180.0f * powf(2.0f, E->mfq / 60.0f * 6.0f) : 30.0f * powf(2.0f, (E->mfq - 64.0f) / 63.0f * 5.0f), 1.3f, HD_BASE);
    const float up = 1.0f - expf(-1.0f / (0.06f * HD_BASE)), dn = 1.0f - expf(-1.0f / (0.70f * HD_BASE)), rel = 1.0f - expf(-1.0f / (0.25f * HD_BASE));
    for (i = 0; i < frames; i++) {
        E->width += (wd_to - E->width) * cq; E->drive += (dr_to - E->drive) * cq; E->vol += (vol_to - E->vol) * cq;
        /* the pads make room for the melody, and echoes make room for what is being played */
        float key = fabsf(d[2][0][i]) + fabsf(d[2][1][i]); E->pad_duck += (key - E->pad_duck) * (key > E->pad_duck ? up : dn);
        float pg = 1.0f / (1.0f + hd_clamp(E->pad_duck * 2.0f, 0.0f, 0.35f)), dry = key + fabsf(d[1][0][i]) + fabsf(d[1][1][i]);
        E->duck += (dry - E->duck) * (dry > E->duck ? up : dn); float wg = 1.0f / (1.0f + duckamt * hd_clamp(E->duck * 4.0f, 0.0f, 2.0f));
        float L = 0.0f, R = 0.0f;
        for (l = 0; l < 4; l++) {
            if (solo >= 0 && l != solo) continue;
            float g = l == 1 ? pg : 1.0f, a = (d[l][0][i] + w[l][0][i] * wg) * g, b = (d[l][1][i] + w[l][1][i] * wg) * g;
            float m = 0.5f * (a + b), sd = hd_hp(&E->ms[l], l == 0 ? &sided : &side, 0.5f * (a - b)); L += m + sd * (l == 0 ? 0.7f : 1.0f) * E->width; R += m - sd * (l == 0 ? 0.7f : 1.0f) * E->width;
        }
        if (dust > 0.0f) { E->dustlp += (hd_noise() - E->dustlp) * 0.35f; L += E->dustlp * dust; R -= E->dustlp * dust * 0.5f; }
        L = hd_hp(&E->dc[0], &dc, L); R = hd_hp(&E->dc[1], &dc, R);
        L = hd_shelf(&E->air[0], &air, L, 0.22f + 0.2f * E->sad); R = hd_shelf(&E->air[1], &air, R, 0.22f + 0.2f * E->sad);
        { float a, b, x; hd_svf_run(&E->mf[0], &mc, L, &a, &b); x = L - mc.k * b - a; L += (a - L) * lpm + (x - L) * hpm; hd_svf_run(&E->mf[1], &mc, R, &a, &b); x = R - mc.k * b - a; R += (a - R) * lpm + (x - R) * hpm; }
        L = hd_sat(L * E->drive) / E->drive * E->vol; R = hd_sat(R * E->drive) / E->drive * E->vol;
        /* look-ahead limiter: normally idle, it only guarantees that nothing passes -1 dBFS */
        float oL = E->look[0][E->lw], oR = E->look[1][E->lw]; E->look[0][E->lw] = L; E->look[1][E->lw] = R; E->lw = (E->lw + 1) % HD_LOOK;
        float pk = fabsf(L) > fabsf(R) ? fabsf(L) : fabsf(R), want = pk > 0.85f ? 0.85f / pk : 1.0f;
        if (want < E->hold) { E->hold = want; E->hcnt = HD_LOOK * 2; } else if (E->hcnt > 0) E->hcnt--; else E->hold += (1.0f - E->hold) * rel;
        E->lim += (E->hold - E->lim) * 0.022f;
        outL[i] = hd_clamp(oL * E->lim, -0.89f, 0.89f); outR[i] = hd_clamp(oR * E->lim, -0.89f, 0.89f);
    }
}
