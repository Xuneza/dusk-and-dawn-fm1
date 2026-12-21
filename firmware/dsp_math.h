/* SPDX-License-Identifier: MPL-2.0
 * NOCTURNE-1 Fixed-Point DSP Math Library (generated exact tables for FS = 24MHz/544)
 *
 * CRITICAL HARDWARE RULE (felucca-bsp/docs/CPU.md):
 * On the JieLi AC79 (pi32v2 @ 360 MHz), inlining 32x32->64-bit multiplies beside
 * 16-bit loads can leave a register one bit off and crash the firmware.
 * ALL 64-bit multiplies are isolated inside explicit __attribute__((noinline))
 * helpers so every multiply completes before any subsequent load.
 * No double-precision float math or 64-bit division is used anywhere.
 */
#pragma once
#include <stdint.h>
#include "nocturne_config.h"

/* ---- Out-of-line 64-bit multiply helpers (CPU.md erratum safe) ---- */

static NOCT_NOINLINE int32_t mul_q15(int32_t a, int32_t b)
{
    return (int32_t)(((int64_t)a * (int64_t)b) >> 15);
}

static NOCT_NOINLINE int32_t mul_q16(int32_t a, int32_t b)
{
    return (int32_t)(((int64_t)a * (int64_t)b) >> 16);
}

static NOCT_NOINLINE int32_t mul_q24(int32_t a, int32_t b)
{
    return (int32_t)(((int64_t)a * (int64_t)b) >> 24);
}

static NOCT_NOINLINE int32_t mul_q31(int32_t a, int32_t b)
{
    return (int32_t)(((int64_t)a * (int64_t)b) >> 31);
}

/* ---- Clamping & Warm Soft Saturation ---- */

static inline int32_t clamp_i32(int32_t x, int32_t lo, int32_t hi)
{
    return x < lo ? lo : (x > hi ? hi : x);
}

static inline int32_t clamp_q15(int32_t x)
{
    return x < -32767 ? -32767 : (x > 32767 ? 32767 : x);
}

/* Warm cubic soft-clipper in Q15 (-32767..32767): analog tape saturation feel.
 * For |x| <= 1.0: y = 1.5*x - 0.5*x^3. */
static inline int32_t soft_clip_q15(int32_t x)
{
    if (x >= 32767)  return 32767;
    if (x <= -32767) return -32767;
    int32_t x2 = mul_q15(x, x);
    int32_t x3 = mul_q15(x2, x);
    int32_t y  = ((x * 3) >> 1) - (x3 >> 1);
    return clamp_q15(y);
}

/* ---- Exact Quarter-Wave Sine Table (257 entries, Q15: 0..32767, stored in XIP flash) ---- */
static const int16_t DSP_SIN_QTR[257] = {
         0,    201,    402,    603,    804,   1005,   1206,   1407,
      1608,   1809,   2009,   2210,   2410,   2611,   2811,   3012,
      3212,   3412,   3612,   3811,   4011,   4210,   4410,   4609,
      4808,   5007,   5205,   5404,   5602,   5800,   5998,   6195,
      6393,   6590,   6786,   6983,   7179,   7375,   7571,   7767,
      7962,   8157,   8351,   8545,   8739,   8933,   9126,   9319,
      9512,   9704,   9896,  10087,  10278,  10469,  10659,  10849,
     11039,  11228,  11417,  11605,  11793,  11980,  12167,  12353,
     12539,  12725,  12910,  13094,  13279,  13462,  13645,  13828,
     14010,  14191,  14372,  14553,  14732,  14912,  15090,  15269,
     15446,  15623,  15800,  15976,  16151,  16325,  16499,  16673,
     16846,  17018,  17189,  17360,  17530,  17700,  17869,  18037,
     18204,  18371,  18537,  18703,  18868,  19032,  19195,  19357,
     19519,  19680,  19841,  20000,  20159,  20317,  20475,  20631,
     20787,  20942,  21096,  21250,  21403,  21554,  21705,  21856,
     22005,  22154,  22301,  22448,  22594,  22739,  22884,  23027,
     23170,  23311,  23452,  23592,  23731,  23870,  24007,  24143,
     24279,  24413,  24547,  24680,  24811,  24942,  25072,  25201,
     25329,  25456,  25582,  25708,  25832,  25955,  26077,  26198,
     26319,  26438,  26556,  26674,  26790,  26905,  27019,  27133,
     27245,  27356,  27466,  27575,  27683,  27790,  27896,  28001,
     28105,  28208,  28310,  28411,  28510,  28609,  28706,  28803,
     28898,  28992,  29085,  29177,  29268,  29358,  29447,  29534,
     29621,  29706,  29791,  29874,  29956,  30037,  30117,  30195,
     30273,  30349,  30424,  30498,  30571,  30643,  30714,  30783,
     30852,  30919,  30985,  31050,  31113,  31176,  31237,  31297,
     31356,  31414,  31470,  31526,  31580,  31633,  31685,  31736,
     31785,  31833,  31880,  31926,  31971,  32014,  32057,  32098,
     32137,  32176,  32213,  32250,  32285,  32318,  32351,  32382,
     32412,  32441,  32469,  32495,  32521,  32545,  32567,  32589,
     32609,  32628,  32646,  32663,  32678,  32692,  32705,  32717,
     32728,  32737,  32745,  32752,  32757,  32761,  32765,  32766,
     32767,
};

/* Linear-interpolated full-wave sine from 32-bit phase -> Q15 (-32767..32767) */
static inline int32_t dsp_sin(uint32_t ph)
{
    uint32_t q    = ph >> 30;
    uint32_t idx  = (ph >> 22) & 255u;
    uint32_t frac = (ph >> 14) & 255u;
    int32_t  a, b, v;
    if (q & 1u) {
        a = DSP_SIN_QTR[256u - idx];
        b = DSP_SIN_QTR[255u - idx];
    } else {
        a = DSP_SIN_QTR[idx];
        b = DSP_SIN_QTR[idx + 1u];
    }
    v = a + (((b - a) * (int32_t)frac) >> 8);
    return (q & 2u) ? -v : v;
}

/* Band-softened sawtooth + sub triangle helpers (Q15) */
static inline int32_t dsp_saw(uint32_t ph)
{
    return (int32_t)(ph >> 16) - 32768;
}

static inline int32_t dsp_tri(uint32_t ph)
{
    int32_t s = (int32_t)(ph >> 16);
    if (s < 32768) return (s << 1) - 32767;
    return 98301 - (s << 1);
}

/* ---- Fast PRNG (Xorshift32) for crisp hats, snares & organic analog drift ---- */
static uint32_t dsp_rng_state = 0x7391A5C3u;
static inline uint32_t dsp_rand32(void)
{
    uint32_t x = dsp_rng_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    dsp_rng_state = x;
    return x;
}
static inline int32_t dsp_noise_q15(void)
{
    return (int32_t)(dsp_rand32() >> 16) - 32768;
}

/* ---- Exact MIDI Note -> 32-bit Phase Increment (A4 = 440 Hz @ 24 MHz / 544 = 44117.647 Hz) ---- */
static const uint32_t DSP_MIDI_INC[128] = {
    0x000C251Fu, 0x000CDE00u, 0x000DA1DFu, 0x000E7164u,
    0x000F4D40u, 0x0010362Eu, 0x00112CF6u, 0x0012326Bu,
    0x0013476Cu, 0x00146CE6u, 0x0015A3D3u, 0x0016ED3Eu,
    0x00184A3Eu, 0x0019BC00u, 0x001B43BEu, 0x001CE2C8u,
    0x001E9A7Fu, 0x00206C5Cu, 0x002259EDu, 0x002464D7u,
    0x00268ED9u, 0x0028D9CCu, 0x002B47A7u, 0x002DDA7Bu,
    0x0030947Du, 0x00337800u, 0x0036877Cu, 0x0039C58Fu,
    0x003D34FEu, 0x0040D8B8u, 0x0044B3DAu, 0x0048C9ADu,
    0x004D1DB2u, 0x0051B399u, 0x00568F4Du, 0x005BB4F6u,
    0x006128FAu, 0x0066F000u, 0x006D0EF9u, 0x00738B1Fu,
    0x007A69FCu, 0x0081B170u, 0x008967B3u, 0x0091935Bu,
    0x009A3B63u, 0x00A36731u, 0x00AD1E9Bu, 0x00B769EDu,
    0x00C251F3u, 0x00CDE000u, 0x00DA1DF1u, 0x00E7163Du,
    0x00F4D3F9u, 0x010362E1u, 0x0112CF66u, 0x012326B6u,
    0x013476C6u, 0x0146CE62u, 0x015A3D35u, 0x016ED3DAu,
    0x0184A3E7u, 0x019BC000u, 0x01B43BE2u, 0x01CE2C7Au,
    0x01E9A7F1u, 0x0206C5C2u, 0x02259ECCu, 0x02464D6Cu,
    0x0268ED8Du, 0x028D9CC4u, 0x02B47A6Bu, 0x02DDA7B4u,
    0x030947CEu, 0x03377FFFu, 0x036877C5u, 0x039C58F5u,
    0x03D34FE2u, 0x040D8B83u, 0x044B3D98u, 0x048C9AD8u,
    0x04D1DB1Au, 0x051B3989u, 0x0568F4D5u, 0x05BB4F67u,
    0x06128F9Cu, 0x066EFFFEu, 0x06D0EF89u, 0x0738B1E9u,
    0x07A69FC4u, 0x081B1706u, 0x08967B30u, 0x091935AFu,
    0x09A3B633u, 0x0A367312u, 0x0AD1E9AAu, 0x0B769ECEu,
    0x0C251F37u, 0x0CDDFFFDu, 0x0DA1DF13u, 0x0E7163D3u,
    0x0F4D3F89u, 0x10362E0Cu, 0x112CF661u, 0x12326B5Eu,
    0x13476C66u, 0x146CE624u, 0x15A3D354u, 0x16ED3D9Cu,
    0x184A3E6Fu, 0x19BBFFFAu, 0x1B43BE26u, 0x1CE2C7A5u,
    0x1E9A7F11u, 0x206C5C19u, 0x2259ECC1u, 0x2464D6BCu,
    0x268ED8CDu, 0x28D9CC48u, 0x2B47A6A8u, 0x2DDA7B39u,
    0x30947CDEu, 0x3377FFF3u, 0x36877C4Bu, 0x39C58F4Au,
    0x3D34FE22u, 0x40D8B831u, 0x44B3D983u, 0x48C9AD78u,
};

static inline uint32_t dsp_midi_inc(int32_t note)
{
    if (note < 0) note = 0;
    if (note > 127) note = 127;
    return DSP_MIDI_INC[note];
}

/* ---- Musical Exponential Cutoff Table (0..127 -> SVF f in Q15, 45 Hz .. 11.5 kHz) ---- */
static const uint16_t DSP_SVF_F[128] = {
       210,    219,    229,    239,    250,    261,    273,    285,
       298,    311,    325,    339,    355,    370,    387,    404,
       422,    441,    461,    481,    503,    525,    549,    573,
       599,    625,    653,    682,    713,    745,    778,    813,
       849,    887,    926,    968,   1011,   1056,   1103,   1152,
      1204,   1257,   1313,   1372,   1433,   1497,   1564,   1634,
      1706,   1783,   1862,   1945,   2032,   2123,   2217,   2316,
      2419,   2527,   2640,   2758,   2881,   3009,   3143,   3283,
      3430,   3583,   3742,   3909,   4083,   4265,   4455,   4654,
      4861,   5077,   5303,   5539,   5786,   6043,   6312,   6593,
      6886,   7192,   7511,   7845,   8193,   8557,   8936,   9332,
      9745,  10177,  10627,  11096,  11586,  12097,  12631,  13187,
     13766,  14371,  15001,  15657,  16341,  17054,  17796,  18568,
     19372,  20209,  21078,  21983,  22922,  23898,  24911,  25962,
     27051,  28000,  28000,  28000,  28000,  28000,  28000,  28000,
     28000,  28000,  28000,  28000,  28000,  28000,  28000,  28000,
};

/* ---- Chamberlin 2-Pole State Variable Filter (2x oversampled for crisp high resonance!) ---- */
typedef struct {
    int32_t lp;
    int32_t bp;
} dsp_svf_t;

/* Process 1 sample through LP SVF. f_q15 = cutoff coeff (16..28000), q_damp = damping (10000..32767, lower = more reso) */
static inline int32_t dsp_svf_lp(dsp_svf_t *s, int32_t in, int32_t f_q15, int32_t q_damp)
{
    int32_t f = f_q15 >> 1; /* 2x oversampled step */
    int32_t hp, i;
    for (i = 0; i < 2; i++) {
        hp = in - s->lp - mul_q15(s->bp, q_damp);
        s->bp = clamp_i32(s->bp + mul_q15(hp, f), -65535, 65535);
        s->lp = clamp_i32(s->lp + mul_q15(s->bp, f), -65535, 65535);
    }
    return clamp_q15(s->lp);
}

static inline int32_t dsp_svf_hp(dsp_svf_t *s, int32_t in, int32_t f_q15, int32_t q_damp)
{
    int32_t f = f_q15 >> 1;
    int32_t hp = 0, i;
    for (i = 0; i < 2; i++) {
        hp = in - s->lp - mul_q15(s->bp, q_damp);
        s->bp = clamp_i32(s->bp + mul_q15(hp, f), -65535, 65535);
        s->lp = clamp_i32(s->lp + mul_q15(s->bp, f), -65535, 65535);
    }
    return clamp_q15(hp);
}

static inline int32_t dsp_svf_bp(dsp_svf_t *s, int32_t in, int32_t f_q15, int32_t q_damp)
{
    int32_t f = f_q15 >> 1;
    int32_t hp, i;
    for (i = 0; i < 2; i++) {
        hp = in - s->lp - mul_q15(s->bp, q_damp);
        s->bp = clamp_i32(s->bp + mul_q15(hp, f), -65535, 65535);
        s->lp = clamp_i32(s->lp + mul_q15(s->bp, f), -65535, 65535);
    }
    return clamp_q15(s->bp);
}
