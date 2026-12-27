/* SPDX-License-Identifier: MPL-2.0
 * Dusk & Dawn v0.6.1 — Seed-Driven Melancholic Generative Engine (by Xuneza)
 *
 * Original procedural generative architecture for the M-VAVE FM-1:
 *   - 6-digit deterministic World Seeds (000000..999999) deriving FULL musical & timbral DNA:
 *     harmonic progression, waltz/vigil meter, lullaby contour, tempo, voicing, and synth tone!
 *   - 12 original bittersweet healing-lullaby Worlds, each with its own special melodic motif
 *   - 27-key & USB-MIDI Seed Input (keys reshape the living seed & motif memory — no live play)
 *   - Per-layer Global Instrument Frequency controls (DRON / SHAD / BELL / ATMO, 0..100%)
 *   - 7-Phase escalating Dawn/Dusk/Final Hour arc culminating in an original Countdown Elegy
 *     and seamless white-gold cathedral shimmer rebirth back into Dawn of the First Day!
 */
#pragma once
#include <stdint.h>
#include "nocturne_config.h"
#include "synth.h"

/* ---- Deterministic 32-bit Seed Hash (zero 64-bit multiply -> CPU.md safe!) ---- */
static uint32_t gen_hash(uint32_t seed, uint32_t salt)
{
    uint32_t x = seed ^ (salt * 0x9E3779B9u) ^ 0xA511E9B3u;
    x ^= x >> 16;
    x *= 0x7FEB352Du;
    x ^= x >> 15;
    x *= 0x846CA68Bu;
    x ^= x >> 16;
    return x;
}

/* ---- 9 Scales: Bittersweet Nostalgic Warmth + Deep Nocturnal Grief ---- */
typedef struct {
    const char *name;
    const char *short_name;
    uint16_t    pc_mask;      /* relative to root 0 (C) */
    uint8_t     intervals[7];
    uint8_t     count;
    uint8_t     bright_family;/* 1 = bittersweet major/modal family (darkens on Day 3 & Final Hour!) */
} ambient_scale_t;

static const ambient_scale_t AMBIENT_SCALES[SCALE_COUNT] = {
    /* 0: Major (1 2 3 4 5 6 7) — fragile nostalgic dawn warmth that fractures in grief */
    { "MAJOR    ", "MAJOR", (1u<<0)|(1u<<2)|(1u<<4)|(1u<<5)|(1u<<7)|(1u<<9)|(1u<<11),  {0,2,4,5,7,9,11}, 7, 1 },
    /* 1: Natural Minor (1 2 b3 4 5 b6 b7) — weeping twilight lullaby */
    { "NAT MINOR", "MINOR", (1u<<0)|(1u<<2)|(1u<<3)|(1u<<5)|(1u<<7)|(1u<<8)|(1u<<10),  {0,2,3,5,7,8,10}, 7, 0 },
    /* 2: Lydian (1 2 3 #4 5 6 7) — hopeful dreaming wonder over aching shadow */
    { "LYDIAN   ", "LYDIA", (1u<<0)|(1u<<2)|(1u<<4)|(1u<<6)|(1u<<7)|(1u<<9)|(1u<<11),  {0,2,4,6,7,9,11}, 7, 1 },
    /* 3: Dorian (1 2 b3 4 5 6 b7) — bittersweet healing lullaby (minor ache + hopeful 6th) */
    { "DORIAN   ", "DORIA", (1u<<0)|(1u<<2)|(1u<<3)|(1u<<5)|(1u<<7)|(1u<<9)|(1u<<10),  {0,2,3,5,7,9,10}, 7, 1 },
    /* 4: Mixolydian (1 2 3 4 5 6 b7) — wistful autumn dusk ballad */
    { "MIXOLYDN ", "MIXOL", (1u<<0)|(1u<<2)|(1u<<4)|(1u<<5)|(1u<<7)|(1u<<9)|(1u<<10),  {0,2,4,5,7,9,10}, 7, 1 },
    /* 5: Phrygian Dominant (1 b2 3 4 5 b6 b7) — desolate canyon lament */
    { "PHRYG DOM", "PHRDM", (1u<<0)|(1u<<1)|(1u<<4)|(1u<<5)|(1u<<7)|(1u<<8)|(1u<<10),  {0,1,4,5,7,8,10}, 7, 0 },
    /* 6: Major Pentatonic (1 2 3 5 6) — innocent fragile music-box memory */
    { "MAJ PENT ", "MJPEN", (1u<<0)|(1u<<2)|(1u<<4)|(1u<<7)|(1u<<9),                   {0,2,4,7,9,0,0},  5, 1 },
    /* 7: Hirajoshi (1 2 b3 5 b6) — frozen glassy winter lullaby */
    { "HIRAJOSHI", "HIRAJ", (1u<<0)|(1u<<2)|(1u<<3)|(1u<<7)|(1u<<8),                   {0,2,3,7,8,0,0},  5, 0 },
    /* 8: Phrygian (1 b2 b3 4 5 b6 b7) — solemn ancient doom & farewell */
    { "PHRYGIAN ", "PHRYG", (1u<<0)|(1u<<1)|(1u<<3)|(1u<<5)|(1u<<7)|(1u<<8)|(1u<<10),  {0,1,3,5,7,8,10}, 7, 0 },
};

static const char *const NOTE_NAMES[12] = {
    "C ", "Db", "D ", "Eb", "E ", "F ", "Gb", "G ", "Ab", "A ", "Bb", "B "
};

static const char *const DIRECTOR_PHASES[4] = {
    "WISTFUL", "GRIEF  ", "FADING ", "ENDINGS"
};

/* ---- 12 Original Bittersweet Healing-Lullaby Worlds (every world has its own theme & motif!) ---- */
typedef struct {
    const char *name;
    const char *lore;          /* 22-char evocative subtitle */
    uint32_t    seed;
    uint8_t     scale;
    uint8_t     root;          /* 0..11 (C..B) */
    uint8_t     bpm;           /* 36..54 tender lamenting tempo */
    uint8_t     theme;         /* default THEME_* */
    uint8_t     engines[4];    /* DRONE, SHADE, BELLS, ATMOS engines (0..5) */
    uint8_t     levels[4];     /* default layer mix levels */
    uint8_t     cutoffs[4];    /* default layer cutoffs */
    uint8_t     lay_freq[4];   /* default global instrument frequencies (0..100%) */
    int8_t      motif[8];      /* world's signature bittersweet lullaby scale-degree contour */
    uint8_t     meter;         /* 0=3/4 waltz, 1=6/8 sway, 2=4/4 vigil, 3=5/4 drift */
    uint8_t     prog_style;    /* 0..5 harmonic progression archetype */
    uint8_t     density;       /* 0..100 overall event density */
    uint8_t     deja_vu;       /* 0..100 pattern memory lock */
    uint8_t     verb_size;
    uint8_t     shimmer;
    uint8_t     dly_fb;
    uint8_t     drive;
} dark_realm_t;

static const dark_realm_t DARK_REALMS[REALM_COUNT] = {
    /* 0: ASHEN DAWN — warm felt piano + tender harmonium hymn in 3/4 waltz (hopeful ache) */
    { "ASHEN DAWN ", "A COLD FIRE REKINDLED ", 118403u, 3,  2, 46, THEME_LANTERN,
      {0,0,2,0}, { 68, 108, 112, 34}, {42,52, 74,48}, { 74, 78, 82, 48},
      { 4, 3, 1, 2, 4, 3, 0, -1 }, 0, 0, 52, 76, 114, 48, 68, 12 },

    /* 1: HOLLOW ROAD — antique winding lullaby box + worn reeds (long walk through mist) */
    { "HOLLOW ROAD", "FOOTSTEPS IN THE MIST ", 249117u, 1,  9, 44, THEME_LANTERN,
      {1,3,0,4}, { 70, 106, 112, 38}, {40,48, 74,48}, { 72, 74, 84, 52},
      { 5, 4, 2, 0, 4, 3, 1,  0 }, 0, 1, 50, 80, 116, 52, 70, 14 },

    /* 2: LANTERN LOW — bronze tower tolls + ash choir + cassette hiss (dimming flame) */
    { "LANTERN LOW", "THE LAST WARM FLAME   ", 372809u, 1,  0, 48, THEME_BLOODMOON,
      {4,2,4,4}, { 72, 108, 110, 40}, {38,48, 72,48}, { 80, 72, 76, 54},
      { 4, 0, 3, 2, 5, 4, 1,  0 }, 2, 4, 48, 78, 118, 46, 72, 14 },

    /* 3: MUD & REEDS — breathy ceramic vessel flute + weeping strings + western marsh wind */
    { "MUD & REEDS", "SINKING IN STILL MARSH", 483219u, 3,  4, 42, THEME_MOSSRUIN,
      {2,1,1,0}, { 68, 108, 110, 40}, {42,50, 76,50}, { 70, 76, 78, 52},
      { 2, 4, 3, 2, 1, 2, 0, -1 }, 1, 2, 46, 74, 114, 50, 68, 12 },

    /* 4: RAIN REQUIM — weeping lute + ash choir under soft rain */
    { "RAIN REQUIM", "TEARS ON QUIET STONE  ", 591406u, 1,  6, 44, THEME_GHOSTMIST,
      {0,2,5,1}, { 68, 108, 110, 42}, {40,50, 74,48}, { 72, 76, 80, 58},
      { 6, 4, 3, 2, 4, 2, 1,  0 }, 3, 1, 50, 70, 118, 58, 72, 10 },

    /* 5: CINDER PEAK — bowed glass + glass veil in delicate Hirajoshi northern wind */
    { "CINDER PEAK", "SMOKE ABOVE THE PASS  ", 614782u, 7, 11, 40, THEME_GHOSTMIST,
      {3,4,3,0}, { 70, 106, 110, 38}, {40,52, 78,50}, { 68, 74, 78, 52},
      { 4, 3, 2, 0, 3, 2, 1,  0 }, 0, 3, 44, 76, 120, 62, 70, 10 },

    /* 6: SUNK CHORUS — hollow cathedral choir + weeping lute + gentle distant pulse */
    { "SUNK CHORUS", "VOICES IN STILL WATER ", 708351u, 1,  9, 42, THEME_GHOSTMIST,
      {3,2,5,5}, { 72, 108, 108, 42}, {40,50, 74,48}, { 78, 76, 72, 56},
      { 0, 2, 4, 3, 2, 0, -1, 0 }, 1, 3, 46, 68, 118, 60, 74, 12 },

    /* 7: EMBER VIGIL — warm felt piano + healing hymn beside a glowing campfire */
    { "EMBER VIGIL", "WARMTH BEFORE THE ASH ", 829144u, 3,  7, 46, THEME_LANTERN,
      {0,0,2,3}, { 68, 108, 112, 40}, {42,50, 74,46}, { 74, 78, 82, 54},
      { 2, 3, 5, 4, 2, 1, 2,  0 }, 0, 0, 50, 78, 114, 46, 68, 14 },

    /* 8: WALTZ ASHES — fragile 3/4 twilight music-box waltz over sighing reed lament */
    { "WALTZ ASHES", "DANCING AS NIGHT FALLS", 915620u, 1,  4, 50, THEME_BLOODMOON,
      {1,3,0,4}, { 70, 106, 112, 38}, {40,48, 74,48}, { 76, 74, 86, 50},
      { 4, 2, 0, 5, 4, 2, 3,  1 }, 0, 4, 54, 80, 114, 48, 70, 14 },

    /* 9: EMPTY GRAVE — lonely clay flute + muted distant brass in crimson rain */
    { "EMPTY GRAVE", "PRAYER IN RED RAIN    ", 306788u, 5,  2, 48, THEME_BLOODMOON,
      {5,1,1,2}, { 72, 108, 112, 44}, {44,54, 76,52}, { 76, 74, 78, 56},
      { 4, 3, 2, 1, 0, 2, 1,  0 }, 2, 5, 48, 66, 114, 52, 70, 14 },

    /* 10: MOSS CRADLE — hopeful Lydian bowed glass + airy flute-pad in ancient moss */
    { "MOSS CRADLE", "REST IN ANCIENT ROOTS ", 452910u, 2,  5, 44, THEME_MOSSRUIN,
      {2,5,3,1}, { 66, 108, 110, 40}, {42,52, 76,48}, { 70, 76, 80, 54},
      { 4, 6, 4, 2, 3, 2, 1,  0 }, 1, 2, 48, 74, 116, 56, 68, 12 },

    /* 11: FINAL VIGIL — cathedral toll + bowed grief strings in ancient Phrygian farewell */
    { "FINAL VIGIL", "WHEN THE TOWER TOLLS  ", 994021u, 8,  2, 38, THEME_BLOODMOON,
      {4,1,4,0}, { 72, 110, 110, 40}, {38,46, 70,48}, { 80, 78, 72, 52},
      { 4, 3, 1, 0, 2, 1, 0, -1 }, 2, 5, 42, 84, 120, 54, 74, 14 },
};

/* ---- Generative Engine State ---- */
typedef struct {
    uint32_t seed;                   /* 0..999999 deterministic world seed */
    uint8_t  realm;                  /* 0..11 current themed world */
    uint8_t  scale;                  /* 0..8 current scale */
    uint8_t  root;                   /* 0..11 root pitch class */
    uint8_t  bpm;                    /* 32..84 curated ambient pulse */
    uint8_t  playing;                /* 1 = autonomous generative world running */
    uint8_t  active_layer;           /* 0..3 selected layer */
    int8_t   octave_shift;           /* -2..+2 keyboard seed-input register offset */
    uint8_t  scale_lock;             /* 1 = snap seed-input pitches to active scale */
    uint8_t  motif_lock;             /* 1 = lock current lullaby motif (formerly hold_latch / LFO) */

    /* Customizable Generative Controls (0..100, MODE_GEN Pages 1 & 2) */
    uint8_t  density;                /* global event density */
    uint8_t  deja_vu;                /* 0 = infinite wander, 100 = locked motif */
    uint8_t  drift;                  /* harmonic / octave wander amount */
    uint8_t  evolve;                 /* Director long-form arc depth (0..100) */
    uint8_t  pace;                   /* 0..100 phrase breath / rest spacing */
    uint8_t  sustain_hold;           /* 0..100 ambient tail stretch */
    uint8_t  spread;                 /* 0..100 voicing register spread */
    uint8_t  ghost;                  /* 0..100 ethereal harmonic shimmer swell */
    uint8_t  intro_hold;             /* 1 = hold generative drone silent during boot intro */

    /* Global Per-Instrument Frequency Controls (0..100% — mapped to GLO KNOB 1..4!) */
    uint8_t  lay_freq[LAY_COUNT];

    /* Seed DNA — derived deterministically from seed so every seed sounds genuinely distinct! */
    int8_t   seed_bpm_off;           /* -8..+10 BPM shift from seed */
    uint8_t  seed_prog_idx;          /* 0..5 harmonic progression archetype */
    uint8_t  seed_meter;             /* 0=3/4 waltz, 1=6/8 sway, 2=4/4 vigil, 3=5/4 drift */
    uint8_t  seed_voicing;           /* 0=close weep, 1=open fifth, 2=inverted bass, 3=wide cathedral */
    int8_t   seed_reg_bias;          /* -1..+1 lullaby register lean */
    int8_t   seed_cut_off[LAY_COUNT];
    int8_t   seed_timb_off[LAY_COUNT];
    int8_t   seed_det_off[LAY_COUNT];

    /* Seed Input Memory (keys sculpt the seed & motif instead of playing live notes) */
    uint8_t  seed_in_pos;            /* 0..15 next motif slot to weave input pitch into */
    uint8_t  last_input_midi;        /* previous key pressed for interval-aware seed hashing */
    uint8_t  seed_input_count;       /* count of keys fed into seed */

    /* 7-Phase Escalating Cycle (0=Dawn1, 1=Dusk1 .. 5=Dusk3, 6=Final Hour) */
    uint8_t  cycle_phase;
    uint8_t  culmination;            /* 0..127 final moment bloom before Dawn 1 rebirth */
    uint8_t  culm_toll_stage;        /* 0..2 fires solemn clock-tower tolls at culmination */

    /* 4 Unequal Coprime Polyrhythmic Loops (lengths 3..16) */
    uint8_t  loop_len[LAY_COUNT];
    uint8_t  loop_step[LAY_COUNT];
    uint16_t gate_mask[LAY_COUNT];   /* 16-bit editable step gates per layer! */

    /* Shift-Register Pitch Memory (16 slots) */
    uint8_t  turing_deg[MAX_LOOP_STEPS];
    int8_t   turing_oct[MAX_LOOP_STEPS];

    /* Runtime Clock & Harmonic Conductor */
    uint32_t sample_acc;
    uint32_t step_samples;
    uint32_t tick_count;
    uint32_t rng;                    /* live stepping PRNG seeded from seed */
    uint8_t  chord_slot;             /* 0..3 progression index */
    uint8_t  bar_pos;                /* 0..bar_len-1 synchronized harmonic bar position */
    int8_t   cur_chord_deg;          /* active harmonic chord degree shared by DRONE, SHADE & BELLS */
    uint8_t  bell_cooldown;          /* breath-spacing guard preventing jumbled back-to-back lead notes */
    uint8_t  director_phase;         /* 0..3 (WISTFUL/GRIEF/FADING/ENDINGS) */
    uint8_t  cur_chord_root;         /* current harmonic root MIDI */
    uint8_t  gen_prev_shade[3];
    uint8_t  gen_shade_gate;
    uint8_t  gen_prev_bell;
    uint8_t  gen_bell_gate;
    uint32_t held_keys;              /* physical keys currently depressed (visual LED feedback only) */
    uint8_t  final_ost_step;         /* 0..15 Final Hour countdown pendulum & elegy phrase step */

    /* Procedural Landscape Geometry (derived deterministically from seed!) */
    uint8_t  mtn_far[32];            /* far peak silhouette heights */
    uint8_t  mtn_mid[32];            /* mid ridge / ruins silhouette */
    uint8_t  moon_x;                 /* fixed to 134 (moon track is owned by 7-phase cycle!) */
    uint8_t  moon_y;
    uint8_t  moon_phase;
    uint8_t  ruin_x;                 /* ancient spire/monolith position */
    uint8_t  ruin_style;             /* 0=cathedral spire, 1=broken arch, 2=monoliths, 3=dead pines */
} gen_engine_t;

static gen_engine_t g_gen;

/* ---- Music Theory Helpers ---- */

static inline uint8_t gen_scale_contains(uint8_t scale, uint8_t root, uint8_t midi)
{
    uint32_t pc = ((uint32_t)midi + 12u - (uint32_t)(root % 12u)) % 12u;
    return (AMBIENT_SCALES[scale % SCALE_COUNT].pc_mask & (1u << pc)) != 0u;
}

static inline uint8_t gen_scale_is_root(uint8_t scale, uint8_t root, uint8_t midi)
{
    (void)scale;
    return ((uint32_t)midi % 12u) == ((uint32_t)root % 12u);
}

static uint8_t gen_scale_snap(uint8_t scale, uint8_t root, uint8_t midi)
{
    if (gen_scale_contains(scale, root, midi)) return midi;
    if (midi > 0u && gen_scale_contains(scale, root, (uint8_t)(midi - 1u))) return (uint8_t)(midi - 1u);
    if (midi < 127u && gen_scale_contains(scale, root, (uint8_t)(midi + 1u))) return (uint8_t)(midi + 1u);
    return midi;
}

static uint8_t gen_midi_to_degree(uint8_t scale, uint8_t root, uint8_t midi)
{
    const ambient_scale_t *sc = &AMBIENT_SCALES[scale % SCALE_COUNT];
    uint8_t snapped = gen_scale_snap(scale, root, midi);
    uint32_t rel = ((uint32_t)snapped + 12u - (uint32_t)(root % 12u)) % 12u;
    uint32_t i, best = 0, best_d = 99u;
    for (i = 0; i < sc->count; i++) {
        uint32_t iv = sc->intervals[i];
        uint32_t d = iv > rel ? iv - rel : rel - iv;
        if (d < best_d) { best_d = d; best = i; }
    }
    return (uint8_t)best;
}

/* Gently darkens Major 3rds/6ths/7ths during Day 3 & The Final Hour so hopeful melodies dissolve in grief! */
static uint8_t gen_apply_melancholy_semitone(uint8_t scale, uint8_t root, uint8_t midi, uint8_t phase)
{
    const ambient_scale_t *sc = &AMBIENT_SCALES[scale % SCALE_COUNT];
    if (!sc->bright_family || phase < 6u) return midi;
    uint32_t pc = ((uint32_t)midi + 12u - (uint32_t)(root % 12u)) % 12u;
    /* Phase 6-7 (Dawn 3 / Day 3): lower major 6th & 7th for nostalgic modal ache;
     * Phase 8-9 (Dusk 3 & Final Hour): also lower major 3rd -> minor 3rd (grieving minor close!) */
    if (phase >= 8u && pc == 4u && midi > 24u) return (uint8_t)(midi - 1u);
    if ((pc == 9u || pc == 11u) && midi > 24u) return (uint8_t)(midi - 1u);
    return midi;
}

static uint8_t gen_degree_to_midi(uint8_t scale, uint8_t root, uint8_t base_oct, int32_t deg)
{
    const ambient_scale_t *sc = &AMBIENT_SCALES[scale % SCALE_COUNT];
    int32_t oct_add = 0;
    while (deg < 0) { deg += (int32_t)sc->count; oct_add--; }
    while (deg >= (int32_t)sc->count) { deg -= (int32_t)sc->count; oct_add++; }
    int32_t m = (int32_t)base_oct * 12 + (int32_t)(root % 12u) + (int32_t)sc->intervals[deg] + oct_add * 12;
    if (m < 24) m = 24;
    if (m > 108) m = 108;
    return (uint8_t)m;
}

static void gen_format_note(uint8_t midi, char out[8])
{
    const char *nm = NOTE_NAMES[midi % 12u];
    int32_t oct = (int32_t)(midi / 12u) - 1;
    uint32_t k = 0;
    out[k++] = nm[0];
    if (nm[1] != ' ') out[k++] = nm[1];
    if (oct < 0) { out[k++] = '-'; oct = -oct; }
    out[k++] = (char)('0' + (oct % 10));
    out[k] = '\0';
}

/* Build an expressive, somber 3-note voicing with Seed-DNA voicing variation (cello/choir register) */
static void gen_build_dark_voicing_ex(uint8_t scale, uint8_t root, uint8_t base_midi,
                                      uint8_t voicing_style, uint8_t out[3])
{
    const ambient_scale_t *sc = &AMBIENT_SCALES[scale % SCALE_COUNT];
    uint8_t snapped = gen_scale_snap(scale, root, base_midi);
    uint32_t rel = ((uint32_t)snapped + 12u - (uint32_t)(root % 12u)) % 12u;
    uint32_t deg = 0, i;
    for (i = 0; i < sc->count; i++) {
        if (sc->intervals[i] == rel) { deg = i; break; }
    }
    uint32_t d2 = (deg + 2u) % sc->count;
    uint32_t d3 = (deg + 4u) % sc->count;
    uint32_t d4 = (deg + 1u) % sc->count; /* sus2 aching color */
    int32_t s2 = (int32_t)sc->intervals[d2] - (int32_t)sc->intervals[deg];
    if (s2 <= 0) s2 += 12;
    int32_t s3 = (int32_t)sc->intervals[d3] - (int32_t)sc->intervals[deg];
    if (s3 <= 0) s3 += 12;
    int32_t s4 = (int32_t)sc->intervals[d4] - (int32_t)sc->intervals[deg];
    if (s4 <= 0) s4 += 12;

    uint8_t vs = voicing_style & 3u;
    if (vs == 0u) {
        /* Intimate grieving close voicing: Root, close 3rd, hollow 5th */
        out[0] = snapped;
        out[1] = (uint8_t)clamp_i32((int32_t)snapped + s2, 30, 88);
        out[2] = (uint8_t)clamp_i32((int32_t)snapped + s3, 30, 88);
    } else if (vs == 1u) {
        /* Hollow open fifth + tender suspended 9th ache */
        out[0] = snapped;
        out[1] = (uint8_t)clamp_i32((int32_t)snapped + s3, 30, 88);
        out[2] = (uint8_t)clamp_i32((int32_t)snapped + s4 + 12, 36, 92);
    } else if (vs == 2u) {
        /* First-inversion weeping bass (3rd below, root & 5th floating above) */
        out[0] = (uint8_t)clamp_i32((int32_t)snapped + s2 - 12, 36, 84);
        out[1] = snapped;
        out[2] = (uint8_t)clamp_i32((int32_t)snapped + s3, 36, 90);
    } else {
        /* Wide cathedral spread: Root, 5th, high 10th (bittersweet hopeful upper voice!) */
        out[0] = snapped;
        out[1] = (uint8_t)clamp_i32((int32_t)snapped + s3, 34, 88);
        out[2] = (uint8_t)clamp_i32((int32_t)snapped + s2 + 12, 42, 92);
    }
}

static void gen_build_dark_voicing(uint8_t scale, uint8_t root, uint8_t base_midi, uint8_t out[3])
{
    gen_build_dark_voicing_ex(scale, root, base_midi, 0u, out);
}

/* Consonant Harmonic Gravity: locks lead melodies to lush chord tones on strong beats
 * and singing suspensions/add9s on weak beats so no seed or knob combination ever jumbles! */
static int32_t gen_harmonize_lead_deg(uint8_t scale, int32_t chord_deg, int32_t cand_deg, uint8_t is_strong)
{
    int32_t sc_cnt = (int32_t)AMBIENT_SCALES[scale % SCALE_COUNT].count;
    int32_t c = chord_deg % sc_cnt;
    if (c < 0) c += sc_cnt;
    int32_t d = cand_deg % sc_cnt;
    if (d < 0) d += sc_cnt;
    int32_t rel = (d - c + sc_cnt) % sc_cnt;

    if (sc_cnt == 7) {
        /* 7-note scales:
         * Strong beats -> chord tones {0=root, 2=3rd, 4=5th, 6=luminous 7th} (zero 2nd/4th/b6 clashes)
         * Weak beats   -> chord tones + lush 9th/sus2 {0, 1, 2, 4, 6} (avoids harsh 4th & b6 rubs!) */
        static const int8_t STRONG_MAP[7] = { 0, 2, 2, 4, 4, 4, 6 };
        static const int8_t WEAK_MAP[7]   = { 0, 1, 2, 2, 4, 4, 6 };
        rel = is_strong ? STRONG_MAP[rel] : WEAK_MAP[rel];
    } else if (sc_cnt == 5) {
        /* 5-note scales (Maj Pent & Hirajoshi): degrees {0, 2, 3} are Root, 3rd, and 5th! */
        if (is_strong) {
            static const int8_t PENT_STRONG[5] = { 0, 0, 2, 3, 3 };
            rel = PENT_STRONG[rel];
        }
    }
    return (c + rel) % sc_cnt;
}

static void gen_update_tempo(gen_engine_t *g)
{
    /* 10-Phase emotional tempo arc:
     * Dawn1(106) -> Day1(108, traveling) -> Dusk1(100) -> Dawn2(96) -> Day2(94) ->
     * Dusk2(88) -> Dawn3(82) -> Day3(78) -> Dusk3(72, graveyard prayer) -> Final Hour(82, solemn pendulum) */
    static const uint8_t PHASE_BPM_PCT[CYCLE_PHASE_COUNT] = { 106, 108, 100, 96, 94, 88, 82, 78, 72, 82 };
    int32_t seeded_bpm = (int32_t)g->bpm + (int32_t)g->seed_bpm_off;
    if (seeded_bpm < 32) seeded_bpm = 32;
    if (seeded_bpm > 84) seeded_bpm = 84;
    uint32_t eff_bpm = ((uint32_t)seeded_bpm * PHASE_BPM_PCT[g->cycle_phase % CYCLE_PHASE_COUNT]) / 100u;
    if (eff_bpm < 26u) eff_bpm = 26u;
    if (eff_bpm > 90u) eff_bpm = 90u;
    /* Spacious ambient waltz/vigil pulse (~0.62 - 1.75 s per tick) */
    g->step_samples = (NOCT_SAMPLE_RATE * 52u) / eff_bpm;
}

/* Push Seed DNA timbral offsets, key root & ATMOS activity into synth_t cleanly */
static void gen_sync_synth_dna(const gen_engine_t *g, synth_t *s)
{
    uint32_t l;
    for (l = 0; l < LAY_COUNT; l++) {
        s->seed_cut_off[l]  = g->seed_cut_off[l];
        s->seed_timb_off[l] = g->seed_timb_off[l];
        s->seed_det_off[l]  = g->seed_det_off[l];
    }
    s->atmos_activity = g->lay_freq[LAY_ATMOS];
    s->atmos_root     = g->root % 12u;
}

/* ---- Deterministic Seed DNA World Builder (Full Musical, Timbral & Landscape DNA!) ---- */
static void gen_rebuild_from_seed(gen_engine_t *g, uint32_t new_seed)
{
    const dark_realm_t *rm = &DARK_REALMS[g->realm % REALM_COUNT];
    g->seed = new_seed % 1000000u;
    g->rng  = gen_hash(g->seed, 0x11u) | 1u;

    /* 1. Seed DNA: Tempo nuance, Harmonic Progression, Meter, Voicing, Register & Timbre Offsets!
     * When seed equals the World's signature seed, honor the World's curated meter/progression
     * with zero tempo drift; any other seed branches boldly into its own unique musical world! */
    uint8_t is_world_sig = (g->seed == rm->seed) ? 1u : 0u;
    uint32_t hdna = gen_hash(g->seed, 0x77u);
    uint32_t htim = gen_hash(g->seed, 0xB3u);

    if (is_world_sig) {
        g->seed_bpm_off  = 0;
        g->seed_prog_idx = rm->prog_style % 6u;
        g->seed_meter    = rm->meter & 3u;
        g->seed_voicing  = (uint8_t)((g->realm) & 3u);
        g->seed_reg_bias = 0;
    } else {
        g->seed_bpm_off  = (int8_t)((int32_t)(hdna % 19u) - 8);   /* -8..+10 BPM */
        g->seed_prog_idx = (uint8_t)((hdna >> 6) % 6u);          /* 6 distinct chord progressions */
        g->seed_meter    = (uint8_t)((hdna >> 10) & 3u);         /* 3/4, 6/8, 4/4, 5/4 */
        g->seed_voicing  = (uint8_t)((hdna >> 12) & 3u);         /* 4 distinct chord voicings */
        int32_t rb       = (int32_t)((hdna >> 14) % 3u) - 1;     /* -1, 0, +1 octave lean */
        g->seed_reg_bias = (int8_t)rb;
    }

    uint32_t l;
    for (l = 0; l < LAY_COUNT; l++) {
        uint32_t hl = gen_hash(htim, 0x20u + l);
        if (is_world_sig) {
            g->seed_cut_off[l]  = 0;
            g->seed_timb_off[l] = 0;
            g->seed_det_off[l]  = 0;
        } else {
            g->seed_cut_off[l]  = (int8_t)((int32_t)(hl % 29u) - 14);         /* -14..+14 cutoff */
            g->seed_timb_off[l] = (int8_t)((int32_t)((hl >> 8) % 33u) - 16);  /* -16..+16 timbre */
            g->seed_det_off[l]  = (int8_t)((int32_t)((hl >> 16) % 31u) - 10); /* -10..+20 detune */
        }
    }

    /* 2. Meter-Aware Coprime Polyrhythmic Loop Lengths (3/4 waltz favors multiples of 3, etc.) */
    static const uint8_t METER_L_DRONE[4] = { 12, 12, 16, 15 };
    static const uint8_t METER_L_SHADE[4] = {  9, 12, 12, 10 };
    static const uint8_t METER_L_BELLS[4] = {  9, 12,  8, 10 };
    static const uint8_t METER_L_ATMOS[4] = { 11, 13, 14, 15 };
    uint32_t h0 = gen_hash(g->seed, 1u);
    uint8_t mt = g->seed_meter & 3u;
    g->loop_len[LAY_DRONE] = (uint8_t)clamp_i32((int32_t)METER_L_DRONE[mt] + (int32_t)(h0 & 3u) - 1, 8, 16);
    g->loop_len[LAY_SHADE] = (uint8_t)clamp_i32((int32_t)METER_L_SHADE[mt] + (int32_t)((h0 >> 2) & 3u) - 1, 6, 15);
    g->loop_len[LAY_BELLS] = (uint8_t)clamp_i32((int32_t)METER_L_BELLS[mt] + (int32_t)((h0 >> 4) & 3u) - 1, 6, 14);
    g->loop_len[LAY_ATMOS] = METER_L_ATMOS[(mt + ((h0 >> 6) & 3u)) & 3u];

    /* 3. Seeded Meter-Aware Gate Masks (waltz lullaby breathing + coprime drift!) */
    uint32_t i;
    uint8_t beat_grp = (mt == 0u || mt == 1u) ? 3u : ((mt == 2u) ? 4u : 5u);
    for (l = 0; l < LAY_COUNT; l++) {
        uint16_t m = 1u; /* Downbeat 0 always anchored! */
        uint32_t hl = gen_hash(g->seed, 10u + l);
        uint32_t base_thresh = (l == LAY_DRONE) ? 3u :
                               ((l == LAY_SHADE) ? 5u :
                               ((l == LAY_BELLS) ? 7u : 4u));
        uint32_t cnt = 1u;
        for (i = 1u; i < MAX_LOOP_STEPS; i++) {
            uint32_t r = gen_hash(hl, i) & 15u;
            /* Gently favor metrical beats (e.g. waltz beat 0/3/6/9) for natural lullaby sway! */
            uint32_t bonus = ((i % beat_grp) == 0u) ? 3u : 0u;
            if (r < base_thresh + bonus) { m |= (uint16_t)(1u << i); cnt++; }
        }
        if ((l == LAY_BELLS || l == LAY_SHADE) && cnt < 4u) {
            uint8_t len = g->loop_len[l];
            m |= (uint16_t)(1u << (len / 3u));
            m |= (uint16_t)(1u << ((len * 2u) / 3u));
        }
        g->gate_mask[l] = m;
        g->loop_step[l] = 0;
    }

    /* 4. Seeded Bittersweet Lullaby Motif Memory (combines World theme contour + Seed DNA!) */
    uint8_t sc_cnt = AMBIENT_SCALES[g->scale % SCALE_COUNT].count;
    int32_t transpose = is_world_sig ? 0 : (int32_t)((hdna >> 18) % sc_cnt);
    uint8_t invert    = (!is_world_sig && ((hdna >> 22) & 1u)) ? 1u : 0u;
    int32_t deg = 0;
    for (i = 0; i < MAX_LOOP_STEPS; i++) {
        uint32_t hr = gen_hash(g->seed, 40u + i);
        if (i < 8u && is_world_sig) {
            /* First 8 slots carry the World's signature hopeful-yet-depressing lullaby motif */
            deg = (int32_t)rm->motif[i];
        } else if (i < 8u) {
            /* Non-default seeds warp the motif with seed-derived sighing leaps & transpositions */
            int32_t base_m = (int32_t)rm->motif[i];
            if (invert) base_m = (int32_t)sc_cnt - base_m;
            int32_t nudge = (int32_t)(hr % 5u) - 2;
            deg = base_m + transpose + nudge;
        } else {
            /* Slots 8..15: tender answering counter-phrase with sighing downward resolution */
            int32_t prev_d = (int32_t)g->turing_deg[i - 8u];
            int32_t sigh = (i == 15u) ? 0 : ((hr & 3u) == 0u ? 1 : -1);
            deg = (i == 15u) ? 0 : (prev_d + sigh);
        }
        while (deg < 0) deg += (int32_t)sc_cnt;
        g->turing_deg[i] = (uint8_t)((uint32_t)deg % sc_cnt);
        int8_t oct = 0;
        if (i == 0u || i == 4u) oct = g->seed_reg_bias;
        else if (((hr >> 8) & 7u) == 0u) oct = 1;
        else if (((hr >> 12) & 7u) == 0u) oct = -1;
        g->turing_oct[i] = oct;
    }

    /* 5. Seeded Procedural Landscape Geometry (Moon X/Y is owned by 7-Phase Cycle!) */
    uint32_t hs = gen_hash(g->seed, 99u);
    g->moon_x     = 134u;
    g->moon_y     = 39u;
    g->moon_phase = 0u;
    g->ruin_x     = (uint8_t)(138u + ((hs >> 20) % 68u));
    g->ruin_style = (uint8_t)((hs >> 24) & 3u);

    /* Smooth craggy far mountains & mid valley ridges via 1D seeded value noise */
    int32_t f_h = 34 + (int32_t)(hs & 15u);
    int32_t m_h = 20 + (int32_t)((hs >> 4) & 11u);
    for (i = 0; i < 32u; i++) {
        uint32_t hp = gen_hash(g->seed, 200u + i);
        f_h += (int32_t)(hp % 13u) - 6;
        if (f_h < 18) f_h = 18;
        if (f_h > 62) f_h = 62;
        g->mtn_far[i] = (uint8_t)f_h;

        m_h += (int32_t)((hp >> 8) % 9u) - 4;
        if (m_h < 10) m_h = 10;
        if (m_h > 40) m_h = 40;
        g->mtn_mid[i] = (uint8_t)m_h;
    }
    /* Keep the Hero's standing cliff ridge (left-center x~6..11) clear & dramatic */
    g->mtn_mid[7] = 28; g->mtn_mid[8] = 31; g->mtn_mid[9] = 30; g->mtn_mid[10] = 24;

    g->chord_slot     = 0;
    g->bar_pos        = 0;
    g->cur_chord_deg  = 0;
    g->bell_cooldown  = 0;
    g->director_phase = 0;
    g->final_ost_step = 0;
    g->cur_chord_root = (uint8_t)(36u + (g->root % 12u));
    gen_update_tempo(g);
}

/* Load one of the 12 themed Worlds into both gen_engine & synth (never resets 7-Phase cycle!) */
static void gen_apply_realm(gen_engine_t *g, synth_t *s, uint8_t realm_idx, uint8_t *out_theme)
{
    uint8_t r = realm_idx % REALM_COUNT;
    const dark_realm_t *rm = &DARK_REALMS[r];
    uint32_t l;

    g->realm   = r;
    g->scale   = rm->scale;
    g->root    = rm->root;
    g->bpm     = rm->bpm;
    g->density      = rm->density;
    g->deja_vu      = (uint8_t)(rm->deja_vu > 14u ? rm->deja_vu - 12u : rm->deja_vu);
    g->drift        = 52;
    g->evolve       = 80;
    g->pace         = 40;
    g->sustain_hold = 48;
    g->spread       = 50;
    g->ghost        = 38;

    static const uint8_t CLEAN_TIMBRE[LAY_COUNT] = { 34, 40, 38, 36 };
    static const uint8_t AMBIENT_ATK[LAY_COUNT]  = { 102, 102,  10, 72 };
    static const uint8_t AMBIENT_DEC[LAY_COUNT]  = { 114, 108, 108, 92 };
    for (l = 0; l < LAY_COUNT; l++) {
        s->lay[l].engine = rm->engines[l];
        s->lay[l].level  = rm->levels[l];
        s->lay[l].cutoff = rm->cutoffs[l];
        s->lay[l].timbre = CLEAN_TIMBRE[l];
        s->lay[l].attack = AMBIENT_ATK[l];
        s->lay[l].decay  = AMBIENT_DEC[l];
        s->lay[l].octave = 0;
        s->lay[l].mute   = 0;
        g->lay_freq[l]   = rm->lay_freq[l];
    }
    /* Clay Flute (BELL eng 1) & Bowed Glass (BELL eng 3) sing with tender breathy swells */
    if (rm->engines[LAY_BELLS] == 1u) {
        s->lay[LAY_BELLS].attack = 42u;
        s->lay[LAY_BELLS].decay  = 104u;
    } else if (rm->engines[LAY_BELLS] == 3u) {
        s->lay[LAY_BELLS].attack = 46u;
        s->lay[LAY_BELLS].decay  = 108u;
    }

    s->fx.verb_size    = rm->verb_size;
    s->fx.verb_shimmer = rm->shimmer;
    s->fx.dly_fb       = rm->dly_fb;
    s->fx.tape_drive   = rm->drive;
    s->fx.freeze       = 0;
    s->gen_sustain_hold = g->sustain_hold;
    s->gen_ghost        = g->ghost;

    if (out_theme) *out_theme = rm->theme;
    gen_rebuild_from_seed(g, rm->seed);
    gen_sync_synth_dna(g, s);
    g->sample_acc = g->step_samples; /* Bloom immediately! */

    /* During boot intro, keep generative drone silent until Dawn 1 awakens */
    if (g->intro_hold) return;

    /* Bloom the world immediately with mourning DRONE + bittersweet SHADE cloud */
    synth_release_owner(s, VOICE_OWNER_GEN);
    if (g->lay_freq[LAY_DRONE] > 0u) {
        synth_note_on_ex(s, LAY_DRONE, (uint8_t)(48u + g->root), 94, VOICE_OWNER_GEN);
    }
    if (g->lay_freq[LAY_SHADE] > 0u) {
        uint8_t tri[3];
        uint32_t c;
        gen_build_dark_voicing_ex(g->scale, g->root, (uint8_t)(48u + g->root), g->seed_voicing, tri);
        for (c = 0; c < 3u; c++) {
            uint8_t n = gen_apply_melancholy_semitone(g->scale, g->root, tri[c], g->cycle_phase);
            g->gen_prev_shade[c] = n;
            synth_note_on_ex(s, LAY_SHADE, n, (uint8_t)(80u + c * 4u), VOICE_OWNER_GEN);
        }
        g->gen_shade_gate = 7u;
    }
}

/* Roll a fresh 6-digit seed with FULL audible divergence (root, scale mood, DNA, FX echo/shimmer!) */
static uint32_t gen_roll_seed(gen_engine_t *g, synth_t *s, uint32_t entropy_ms)
{
    uint32_t ns = gen_hash(g->seed ^ entropy_ms, g->tick_count + 73u) % 1000000u;
    if (ns == g->seed) ns = (ns + 13719u) % 1000000u;
    uint32_t hm = gen_hash(ns, 301u);
    g->root = (uint8_t)(hm % 12u);
    /* Pick a melancholic/bittersweet scale family biased by the new seed */
    static const uint8_t SEED_SCALES[8] = { 1, 3, 1, 7, 2, 8, 3, 5 };
    g->scale = SEED_SCALES[(hm >> 4) & 7u];
    /* Give each rolled seed its own spatial & tape echo nuance */
    s->fx.dly_time     = (uint8_t)(52u + ((hm >> 8) % 64u));
    s->fx.verb_shimmer = (uint8_t)(28u + ((hm >> 14) % 52u));

    gen_rebuild_from_seed(g, ns);
    gen_sync_synth_dna(g, s);
    g->sample_acc = g->step_samples; /* Next tick blooms with the new seed immediately */
    if (g->playing && g->lay_freq[LAY_DRONE] > 0u) {
        synth_note_on_ex(s, LAY_DRONE, (uint8_t)(48u + g->root), 96, VOICE_OWNER_GEN);
    }
    return ns;
}

/* Key-Seeded Generative Input (keys sculpt the seed & motif memory — zero direct live note playback!)
 * Every pressed key hashes its pitch & melodic interval into the world seed, weaves its note
 * into the lullaby motif memory, and shifts the generative organism cleanly on the next beat! */
static uint32_t gen_inject_key_seed(gen_engine_t *g, synth_t *s, uint8_t midi_note)
{
    uint8_t note = g->scale_lock ? gen_scale_snap(g->scale, g->root, midi_note) : midi_note;
    int32_t iv = g->last_input_midi ? ((int32_t)note - (int32_t)g->last_input_midi) : (int32_t)(note % 12u);
    if (iv < -24) iv = -24;
    if (iv > 24)  iv = 24;
    g->last_input_midi = note;
    g->seed_input_count++;

    /* Gentle, non-sudden seed morph: only pull root on deliberate bass presses (F3..B3, MIDI < 60),
     * and weave 1-2 motif slots per key so the living piece drifts organically instead of jumping! */
    if (note < 60u) {
        g->root = (uint8_t)(note % 12u);
    }

    uint32_t salt = ((uint32_t)(iv + 32) << 8) ^ ((uint32_t)note * 37u) ^ 0x5Au;
    uint32_t ns = gen_hash(g->seed ^ ((uint32_t)note * 2654435761u), salt) % 1000000u;
    if (ns == g->seed) ns = (ns + 7919u) % 1000000u;
    g->seed = ns;
    g->rng  = gen_hash(ns, 0x9E3779B9u);

    /* Weave pressed pitch + tender neighbor into just 2 motif slots, preserving the rest of the phrase */
    uint8_t sc_cnt = AMBIENT_SCALES[g->scale % SCALE_COUNT].count;
    uint8_t deg = gen_midi_to_degree(g->scale, g->root, note);
    int8_t  oct = (note >= 72u) ? 1 : ((note < 60u) ? -1 : 0);
    uint8_t pos = g->seed_in_pos & 15u;
    g->turing_deg[pos] = deg;
    g->turing_oct[pos] = oct;
    uint8_t next_pos = (uint8_t)((pos + 1u) & 15u);
    g->turing_deg[next_pos] = (uint8_t)((deg + sc_cnt - 1u) % sc_cnt);
    g->turing_oct[next_pos] = oct;
    g->seed_in_pos = (uint8_t)((pos + 2u) & 15u);

    /* Nudge seed timbral DNA & tape echo spacing gently (+/- 3) so there is zero sudden jump */
    int32_t target_dly = clamp_i32(56 + ((int32_t)(note % 12u) * 5) + iv, 40, 114);
    int32_t d_step = clamp_i32(target_dly - (int32_t)s->fx.dly_time, -4, 4);
    s->fx.dly_time = (uint8_t)clamp_i32((int32_t)s->fx.dly_time + d_step, 36, 118);

    uint32_t l;
    for (l = 0; l < LAY_COUNT; l++) {
        int32_t t_cut = (int32_t)((gen_hash(ns, 60u + l) % 15u)) - 7;
        g->seed_cut_off[l] = (int8_t)clamp_i32((int32_t)g->seed_cut_off[l] + clamp_i32(t_cut - (int32_t)g->seed_cut_off[l], -2, 2), -14, 14);
    }
    gen_sync_synth_dna(g, s);
    return ns;
}

/* Elastic Anchor-Bounded Mutate: gently shifts gates & motif notes without losing the world */
static void gen_mutate(gen_engine_t *g)
{
    uint32_t l;
    uint8_t sc_cnt = AMBIENT_SCALES[g->scale % SCALE_COUNT].count;
    for (l = 0; l < LAY_COUNT; l++) {
        g->rng = gen_hash(g->rng, l + 17u);
        uint32_t bit = 1u + (g->rng % (g->loop_len[l] > 1u ? g->loop_len[l] - 1u : 1u));
        g->gate_mask[l] ^= (uint16_t)(1u << (bit & 15u));
    }
    for (l = 0; l < 3u; l++) {
        g->rng = gen_hash(g->rng, l + 55u);
        uint32_t slot = g->rng & 15u;
        int32_t delta = (g->rng & 16u) ? 1 : -1;
        int32_t nd = ((int32_t)g->turing_deg[slot] + delta) % (int32_t)sc_cnt;
        if (nd < 0) nd += (int32_t)sc_cnt;
        g->turing_deg[slot] = (uint8_t)nd;
    }
}

static void gen_stop_voices(gen_engine_t *g, synth_t *s)
{
    synth_release_owner(s, VOICE_OWNER_GEN);
    g->gen_shade_gate = 0;
    g->gen_bell_gate  = 0;
}

/* Seamless Musical Rebirth: Final Hour shimmer tail melts directly into Dawn of the First Day,
 * forcing a brand-new deterministic seed swap (caller archives outgoing seed to Save menu first)! */
static void gen_on_dawn_rebirth(gen_engine_t *g, synth_t *s)
{
    /* Force a fresh seed swap on the new dawn */
    uint32_t ns = gen_hash(g->seed ^ 0x517CC1B7u, g->tick_count + 131u) % 1000000u;
    if (ns == g->seed) ns = (ns + 19381u) % 1000000u;
    gen_rebuild_from_seed(g, ns);
    gen_sync_synth_dna(g, s);

    g->cycle_phase          = 0u;
    g->culmination          = 0u;
    g->culm_toll_stage      = 0u;
    g->chord_slot           = 0u;
    g->bar_pos              = 0u;
    g->cur_chord_deg        = 0;
    g->bell_cooldown        = 1u;
    g->director_phase       = 0u;
    g->final_ost_step       = 0u;
    s->culmination_shimmer  = 0u;
    s->moon_wow             = 6u;
    s->grief_level          = 8u;
    s->evolve_dark          = 10;
    s->evolve_space         = 12; /* lingers softly while the final shimmer decays */
    s->evolve_dly_fb        = -6;
    s->atmos_intensity      = 22u;
    s->evolve_gain[LAY_DRONE] = 68u;
    s->evolve_gain[LAY_SHADE] = 84u;
    s->evolve_gain[LAY_BELLS] = 118u;
    s->evolve_gain[LAY_ATMOS] = 72u;
    gen_update_tempo(g);

    if (!g->playing) return;

    /* Softly release Final Hour dark voices and bloom a tender Day 1 chord + solitary Dawn chime */
    synth_release_owner(s, VOICE_OWNER_GEN);
    uint8_t tonic = (uint8_t)(48u + (g->root % 12u));
    g->cur_chord_root = tonic;
    if (!s->lay[LAY_DRONE].mute && g->lay_freq[LAY_DRONE] > 0u) {
        synth_note_on_ex(s, LAY_DRONE, tonic, 88u, VOICE_OWNER_GEN);
    }
    if (!s->lay[LAY_SHADE].mute && g->lay_freq[LAY_SHADE] > 0u) {
        uint8_t tri[3];
        uint32_t c;
        gen_build_dark_voicing_ex(g->scale, g->root, tonic, g->seed_voicing, tri);
        for (c = 0; c < 3u; c++) {
            g->gen_prev_shade[c] = tri[c];
            synth_note_on_ex(s, LAY_SHADE, tri[c], (uint8_t)(78u + c * 4u), VOICE_OWNER_GEN);
        }
        g->gen_shade_gate = 8u;
    }
    if (!s->lay[LAY_BELLS].mute && g->lay_freq[LAY_BELLS] > 0u) {
        /* Single haunting morning bell (fifth above octave) ringing through the lifting golden haze */
        uint8_t dawn_bell = (uint8_t)clamp_i32(60 + (int32_t)(g->root % 12u) + 7, 48, 84);
        g->gen_prev_bell = dawn_bell;
        g->gen_bell_gate = 6u;
        synth_note_on_ex(s, LAY_BELLS, dawn_bell, 88u, VOICE_OWNER_GEN);
    }
    g->sample_acc = 0u;
}

static void gen_init(gen_engine_t *g, synth_t *s, uint8_t *out_theme)
{
    uint32_t i;
    for (i = 0; i < sizeof(*g); i++) ((uint8_t *)g)[i] = 0;
    g->playing      = 1; /* Plays itself gently from boot! */
    g->active_layer = LAY_BELLS;
    g->scale_lock   = 1; /* Snap seed-input keys to active scale by default */
    g->motif_lock   = 0;
    g->cycle_phase  = 0; /* Begins at Dawn of the First Day */
    gen_apply_realm(g, s, 0, out_theme);
}

/* ---- Sample-Accurate Generative Stepper (called inside ALNK0 audio ISR!) ---- */
static void gen_tick_audio(gen_engine_t *g, synth_t *s, uint32_t frames)
{
    /* Sync live tight ambient generation controls to synth DSP */
    s->gen_sustain_hold = g->sustain_hold;
    s->gen_ghost        = g->ghost;
    s->atmos_root       = g->root % 12u;

    /* During boot intro animation, hold generative engine quiet (only preset intro notes + faint wind) */
    if (g->intro_hold) {
        s->atmos_activity = 22u;
        return;
    }

    /* Keep ATMOS frequency responsive even between steps */
    s->atmos_activity = g->lay_freq[LAY_ATMOS];
    /* Let SPREAD control voicing archetype cleanly */
    g->seed_voicing = (uint8_t)((g->spread * 3u + 50u) / 100u);
    if (g->seed_voicing > 3u) g->seed_voicing = 3u;

    if (!g->playing) return;

    /* Immediately silence any layer whose global frequency knob was dialed down to 0% */
    if (g->lay_freq[LAY_DRONE] == 0u && s->drone.owner == VOICE_OWNER_GEN) {
        s->drone.gate = 0u;
    }
    if (g->lay_freq[LAY_SHADE] == 0u && g->gen_shade_gate > 0u) {
        uint32_t c;
        for (c = 0; c < 3u; c++) {
            if (g->gen_prev_shade[c]) {
                synth_note_off_ex(s, LAY_SHADE, g->gen_prev_shade[c], VOICE_OWNER_GEN);
                g->gen_prev_shade[c] = 0u;
            }
        }
        g->gen_shade_gate = 0u;
    }
    if (g->lay_freq[LAY_BELLS] == 0u && g->gen_bell_gate > 0u) {
        if (g->gen_prev_bell) {
            synth_note_off_ex(s, LAY_BELLS, g->gen_prev_bell, VOICE_OWNER_GEN);
            g->gen_prev_bell = 0u;
        }
        g->gen_bell_gate = 0u;
    }

    g->sample_acc += frames;
    if (g->sample_acc < g->step_samples) return;
    g->sample_acc -= g->step_samples;
    g->tick_count++;

    /* Release expired generative gates cleanly */
    if (g->gen_bell_gate > 0u) {
        g->gen_bell_gate--;
        if (g->gen_bell_gate == 0u && g->gen_prev_bell) {
            synth_note_off_ex(s, LAY_BELLS, g->gen_prev_bell, VOICE_OWNER_GEN);
            g->gen_prev_bell = 0;
        }
    }
    if (g->gen_shade_gate > 0u) {
        g->gen_shade_gate--;
        if (g->gen_shade_gate == 0u) {
            uint32_t c;
            for (c = 0; c < 3u; c++) {
                if (g->gen_prev_shade[c]) {
                    synth_note_off_ex(s, LAY_SHADE, g->gen_prev_shade[c], VOICE_OWNER_GEN);
                    g->gen_prev_shade[c] = 0;
                }
            }
        }
    }

    /* =========================================================================
     * 10-CHAPTER JOURNEY EVOLUTION + 4-ACT LIVING ARRANGEMENT ENGINE
     * Open, sunlit wistful Daytimes (Fields -> Swamp -> Volcano -> Graveyard),
     * warm twilight Campfire Dusks, and poignant non-oppressive Day 3 & Final Hour!
     * ========================================================================= */
    uint8_t ph = g->cycle_phase % CYCLE_PHASE_COUNT;
    static const int8_t  PHASE_DARK[CYCLE_PHASE_COUNT]      = {  14,  18,   4,   2,   8,  -6, -10,  -6, -18, -14 };
    static const int8_t  PHASE_SPACE[CYCLE_PHASE_COUNT]     = {  -4,  -6,   4,   6,   2,  12,  16,  14,  24,  28 };
    static const int8_t  PHASE_DLYFB[CYCLE_PHASE_COUNT]     = {  -8, -10,   0,   2,  -2,   6,  10,   8,  14,  14 };
    static const uint8_t PHASE_WOW[CYCLE_PHASE_COUNT]       = {   4,   4,  10,  14,  14,  20,  24,  28,  34,  38 };
    static const uint8_t PHASE_GRIEF[CYCLE_PHASE_COUNT]     = {   6,   8,  18,  24,  28,  42,  54,  62,  78,  88 };
    static const uint8_t PHASE_ATMOS_INT[CYCLE_PHASE_COUNT] = {  14,  12,  26,  28,  22,  38,  48,  52,  64,  68 };

    /* Distinct per-phase 4-layer mix balance (DRON, SHAD, BELL, ATMO; 100 = unity) */
    static const uint8_t PHASE_GAIN[CYCLE_PHASE_COUNT][LAY_COUNT] = {
        {  64,  86, 118,  52 }, /* 0 Dawn 1 (Fields campfire): fragile bright morning warmth */
        {  62,  92, 120,  48 }, /* 1 Noon 1 (Fields travel): open sunlit wistful wandering */
        {  82, 102, 108,  66 }, /* 2 Dusk 1 (Swamp campfire): warm twilight shadows & fireflies */
        {  80,  98, 108,  68 }, /* 3 Dawn 2 (Swamp campfire): pale misty swamp morning */
        {  84, 104, 110,  62 }, /* 4 Noon 2 (Swamp -> Volcano): wistful overcast march */
        {  96, 108, 100,  76 }, /* 5 Dusk 2 (Volcano campfire): ember dusk & weary strings */
        { 102, 108,  96,  84 }, /* 6 Dawn 3 (Volcano blood rain): bruised dawn & first tears */
        { 104, 106,  98,  86 }, /* 7 Noon 3 (Volcano -> Graveyard): weary trudge in blood rain */
        { 108, 104,  88,  92 }, /* 8 Dusk 3 (Graveyard prayer): kneeling elegy in blood rain */
        { 108, 110, 116,  90 }, /* 9 Final Hour (Graveyard): soaring Countdown Elegy */
    };

    /* 4-Act living arrangement spotlight (cycles every 16 ticks = ~16-24 s) */
    uint8_t section_act = (uint8_t)((g->tick_count >> 4) & 3u);
    uint8_t phrase_bar  = (uint8_t)((g->tick_count >> 2) & 3u);
    static const uint8_t ACT_GAIN[4][LAY_COUNT] = {
        {  72,  78, 120,  92 }, /* Act 0: Fragile Lead & Soft Air */
        { 100, 116, 104,  84 }, /* Act 1: Blooming Swell (warm harmony embraces lullaby) */
        { 112, 118, 112,  98 }, /* Act 2: Emotional Peak / B-Section Bridge */
        {  84,  82,  76, 104 }, /* Act 3: Gentle Receding (music breathes open) */
    };
    static const int8_t ACT_DARK[4]  = {  6,  2, -4,  -8 };
    static const int8_t ACT_SPACE[4] = { -4,  4,  8,  12 };
    static const int8_t ACT_DLY[4]   = { -4,  4, 12,  10 };

    int32_t ev_dark  = PHASE_DARK[ph];
    int32_t ev_spc   = PHASE_SPACE[ph];
    int32_t ev_dly   = PHASE_DLYFB[ph];
    int32_t ev_grief = PHASE_GRIEF[ph];
    int32_t ev_atmo  = PHASE_ATMOS_INT[ph];

    int32_t ev = (int32_t)g->evolve; /* 0..100 */
    if (ev > 0) {
        /* Smooth multi-bar breathing wave + 4-Act arrangement contrast */
        uint32_t arc_ph = g->tick_count * 0x09800000u; /* ~45-tick sweeping wave */
        int32_t sw = dsp_sin(arc_ph); /* -32767..32767 */
        ev_dark  += ((mul_q15(sw,  ev * 72)) >> 8) + ((ACT_DARK[section_act] * ev) / 100);
        ev_spc   += ((mul_q15(-sw, ev * 56)) >> 8) + ((ACT_SPACE[section_act] * ev) / 100);
        ev_dly   += ((ACT_DLY[section_act] * ev) / 100);
        ev_grief += ((mul_q15(-sw, ev * 32)) >> 8);
        ev_atmo  += ((mul_q15(-sw, ev * 56)) >> 8) + ((section_act == 3u) ? 12 : ((section_act == 0u) ? -8 : 4));
    }

    /* Blend per-phase & 4-act arrangement gains into synth_t smoothly */
    uint32_t li;
    for (li = 0; li < LAY_COUNT; li++) {
        int32_t pg = (int32_t)PHASE_GAIN[ph][li];
        int32_t ag = (int32_t)ACT_GAIN[section_act][li];
        int32_t blend_w = (ev * 64) / 100; /* 0..64 out of 128 */
        int32_t g_out = ((pg * (128 - blend_w)) + (ag * blend_w)) >> 7;
        s->evolve_gain[li] = (uint8_t)clamp_i32(g_out, 45, 127);
    }

    /* Final Moment Culmination Crescendo: opens darkness into golden shimmer before Dawn 1! */
    int32_t culm = (ph == (CYCLE_PHASE_COUNT - 1u)) ? (int32_t)g->culmination : 0;
    if (culm > 0) {
        ev_dark  += (culm * 48) >> 7;
        ev_spc   += (culm * 14) >> 7;
        ev_grief -= (culm * 72) >> 7;
        ev_atmo  -= (culm * 60) >> 7;
        s->evolve_gain[LAY_SHADE] = (uint8_t)clamp_i32((int32_t)s->evolve_gain[LAY_SHADE] + (culm >> 3), 60, 127);
        s->evolve_gain[LAY_BELLS] = (uint8_t)clamp_i32((int32_t)s->evolve_gain[LAY_BELLS] + (culm >> 3), 60, 127);
    }
    s->evolve_dark         = (int8_t)clamp_i32(ev_dark, -28, 24);
    s->evolve_space        = (int8_t)clamp_i32(ev_spc,  -14, 36);
    s->evolve_dly_fb       = (int8_t)clamp_i32(ev_dly,  -16, 22);
    s->grief_level         = (uint8_t)clamp_i32(ev_grief, 4, 108);
    s->atmos_intensity     = (uint8_t)clamp_i32(ev_atmo, 10, 104);
    s->moon_wow            = (uint8_t)clamp_i32((int32_t)PHASE_WOW[ph] - ((culm * 28) >> 7), 4, 38);
    s->culmination_shimmer = (uint8_t)culm;
    g->director_phase      = (uint8_t)(ph < 3u ? 0u : (ph < 6u ? 1u : (ph < 9u ? 2u : 3u)));

    /* During peak culmination (culm > 72), hold pure radiant tonic serenity instead of busy notes */
    if (culm > 72) {
        if (!s->lay[LAY_SHADE].mute && g->lay_freq[LAY_SHADE] > 0u && g->gen_shade_gate == 0u) {
            uint8_t tri[3];
            uint32_t c;
            gen_build_dark_voicing_ex(g->scale, g->root, (uint8_t)(48u + (g->root % 12u)), g->seed_voicing, tri);
            for (c = 0; c < 3u; c++) {
                g->gen_prev_shade[c] = tri[c];
                synth_note_on_ex(s, LAY_SHADE, tri[c], 84u, VOICE_OWNER_GEN);
            }
            g->gen_shade_gate = 6u;
        }
        return;
    }

    /* =========================================================================
     * PHASE 9: THE FINAL HOUR — 16-STEP ORIGINAL COUNTDOWN ELEGY MODE
     * Verse A (steps 0..7): Inevitable lament descent (i -> bVII -> bVI -> V)
     * Verse B (steps 8..15): Heartbreaking reach for hope & collapse (iv -> bVI -> bII -> V)
     * ========================================================================= */
    if (ph == (CYCLE_PHASE_COUNT - 1u)) {
        uint8_t ost = g->final_ost_step & 15u;
        g->final_ost_step = (uint8_t)((g->final_ost_step + 1u) & 15u);

        static const int8_t FINAL_BASS[16] = {
            0, 0, 6, 6, 5, 5, 4, 4,   /* Verse A: descending lament bass i -> bVII -> bVI -> v */
            3, 3, 5, 5, 1, 1, 4, 0    /* Verse B: desperate climb & tragic bII -> v -> i fall */
        };
        static const int8_t FINAL_CHORD[8] = { 0, 6, 5, 4, 3, 5, 1, 4 };
        static const int8_t FINAL_MEL[16]  = {
            4, 3, 2, 0,  5, 4, 2, 1,  /* Verse A: tender descending weeping lament */
            6, 5, 4, 2,  5, 3, 1, 0   /* Verse B: soaring high reach before final sigh to tonic */
        };

        uint8_t sc_cnt = AMBIENT_SCALES[g->scale % SCALE_COUNT].count;
        uint8_t cidx   = (ost >> 1) & 7u;
        g->cur_chord_deg = (int8_t)((((int32_t)FINAL_CHORD[cidx] % (int32_t)sc_cnt) + (int32_t)sc_cnt) % (int32_t)sc_cnt);

        /* 1. Relentless low pendulum pulse on DRONE (every 2 ticks, locked to active chord!) */
        if (!s->lay[LAY_DRONE].mute && g->lay_freq[LAY_DRONE] > 0u && (ost & 1u) == 0u) {
            g->rng = gen_hash(g->rng, g->tick_count + 11u);
            if (ost == 0u || ost == 8u || (g->rng % 100u) < (uint32_t)g->lay_freq[LAY_DRONE] + 25u) {
                uint8_t dnote = gen_degree_to_midi(g->scale, g->root, 4u, FINAL_BASS[ost]);
                dnote = gen_apply_melancholy_semitone(g->scale, g->root, dnote, ph);
                if (dnote > 53u) dnote -= 12u;
                g->cur_chord_root = dnote;
                synth_note_on_ex(s, LAY_DRONE, dnote, (ost >= 8u) ? 96u : 90u, VOICE_OWNER_GEN);
            }
        }

        /* 2. Sinking fatalistic cathedral chords on SHADE (clean 4-tick harmonic bars, zero overlap!) */
        if (!s->lay[LAY_SHADE].mute && g->lay_freq[LAY_SHADE] > 0u && (ost % 4u) == 0u) {
            g->rng = gen_hash(g->rng, g->tick_count + 12u);
            if (ost == 0u || ost == 8u || (g->rng % 100u) < (uint32_t)g->lay_freq[LAY_SHADE] + 25u) {
                uint8_t base = gen_degree_to_midi(g->scale, g->root, 4u, FINAL_CHORD[cidx]);
                if (base > 56u) base -= 12u;
                uint8_t tri[3];
                /* Use wide cathedral spread on Verse B for heart-wrenching grandeur! */
                gen_build_dark_voicing_ex(g->scale, g->root, base, (ost >= 8u) ? 3u : g->seed_voicing, tri);
                uint32_t c;
                for (c = 0; c < 3u; c++) {
                    if (g->gen_prev_shade[c])
                        synth_note_off_ex(s, LAY_SHADE, g->gen_prev_shade[c], VOICE_OWNER_GEN);
                    uint8_t n = gen_apply_melancholy_semitone(g->scale, g->root, tri[c], ph);
                    g->gen_prev_shade[c] = n;
                    synth_note_on_ex(s, LAY_SHADE, n, (uint8_t)(76u + c * 4u), VOICE_OWNER_GEN);
                }
                g->gen_shade_gate = 4u;
            }
        }

        /* 3. Soaring fragile weeping high melody on BELLS (harmonized cleanly against FINAL_CHORD!) */
        if (!s->lay[LAY_BELLS].mute && g->lay_freq[LAY_BELLS] > 0u) {
            if (g->bell_cooldown > 0u) {
                g->bell_cooldown--;
            } else {
                g->rng = gen_hash(g->rng, g->tick_count + 13u);
                uint32_t bp = ((uint32_t)g->lay_freq[LAY_BELLS] * (60u + ((uint32_t)g->density >> 1))) / 100u;
                if (ost == 0u || ost == 8u || ((ost & 1u) == 0u && (g->rng % 100u) < bp)) {
                    int32_t raw_deg = ((ost & 3u) == 2u) ? (int32_t)g->turing_deg[ost] : (int32_t)FINAL_MEL[ost];
                    int32_t hdeg    = gen_harmonize_lead_deg(g->scale, (int32_t)g->cur_chord_deg, raw_deg, (ost & 3u) == 0u ? 1u : 0u);
                    /* Verse B lifts into aching high octave-6 tears! */
                    uint8_t oct   = (ost >= 8u && ost < 14u) ? 6u : 5u;
                    uint8_t bnote = gen_degree_to_midi(g->scale, g->root, oct, hdeg);
                    bnote = gen_apply_melancholy_semitone(g->scale, g->root, bnote, ph);
                    if (g->gen_prev_bell) synth_note_off_ex(s, LAY_BELLS, g->gen_prev_bell, VOICE_OWNER_GEN);
                    g->gen_prev_bell = bnote;
                    g->gen_bell_gate = 3u;
                    g->bell_cooldown = 1u; /* Always leaves at least 1 tick of breath! */
                    synth_note_on_ex(s, LAY_BELLS, bnote, (uint8_t)(76u + (ost >= 8u ? 12u : 0u) + (g->rng & 11u)), VOICE_OWNER_GEN);
                }
            }
        }

        /* 4. Rhythmic distant clockwork tick & solemn heartbeat on ATMOS */
        if (!s->lay[LAY_ATMOS].mute && g->lay_freq[LAY_ATMOS] > 0u) {
            if ((ost & 3u) == 0u) {
                s->atmos.sonar_ph   = 0;
                s->atmos.sonar_env  = (int32_t)g->lay_freq[LAY_ATMOS] * 210;
            }
            if ((ost & 1u) == 1u) {
                s->atmos.drop_env_l = (int32_t)g->lay_freq[LAY_ATMOS] * 140;
                s->atmos.drop_env_r = (int32_t)g->lay_freq[LAY_ATMOS] * 110;
            }
        }

        /* Advance loop steps gently so UI loop cursors stay alive */
        uint32_t l;
        for (l = 0; l < LAY_COUNT; l++) {
            uint8_t len = g->loop_len[l] < 3u ? 3u : (g->loop_len[l] > MAX_LOOP_STEPS ? MAX_LOOP_STEPS : g->loop_len[l]);
            g->loop_step[l] = (uint8_t)((g->loop_step[l] + 1u) % len);
        }
        return;
    }

    /* =========================================================================
     * PHASES 0..5 (DAWN 1 -> DUSK 3): UNIFIED HARMONIC CONDUCTOR +
     * 6 CHAPTER PROGRESSIONS + B-SECTION BRIDGE + 4-BAR PHRASE DEVELOPMENT!
     * DRONE, SHADE, and BELLS always obey the exact same harmonic bar chord,
     * eliminating muddiness and clashing intervals at every knob setting!
     * ========================================================================= */
    static const int8_t PROGS_DAWN1[6][4] = {
        { 0, 2, 5, 4 }, /* hopeful fragile opening (i -> III -> bVI -> v) */
        { 0, 3, 2, 4 }, /* warm bittersweet cradle */
        { 0, 2, 3, 5 }, /* tender morning memory */
        { 0, 4, 2, 5 }, /* luminous dawn suspension */
        { 0, 5, 2, 3 }, /* hopeful-yet-aching lullaby */
        { 0, 2, 4, 5 }, /* pale sunrise cadence */
    };
    static const int8_t PROGS_DUSK1[6][4] = {
        { 0, 5, 3, 4 }, /* shadows lengthen (i -> bVI -> iv -> v) */
        { 0, 6, 5, 4 }, /* descending evening lament */
        { 0, 3, 5, 4 }, /* twilight longing */
        { 0, 5, 4, 3 }, /* fading dusk warmth */
        { 0, 4, 5, 3 }, /* solemn vespers */
        { 0, 6, 3, 4 }, /* drifting nightfall */
    };
    static const int8_t PROGS_DAY2[6][4] = {
        { 3, 5, 0, 4 }, /* Day 2 shifts to aching subdominant bridge (iv -> bVI -> i -> v)! */
        { 0, 6, 5, 3 }, /* cracked nostalgic memory */
        { 5, 3, 0, 4 }, /* bittersweet sighing suspension */
        { 0, 3, 6, 5 }, /* darkening wander */
        { 3, 0, 5, 4 }, /* weary resolve */
        { 0, 1, 5, 3 }, /* uneasy foreboding */
    };
    static const int8_t PROGS_DAY3[6][4] = {
        { 0, 1, 3, 4 }, /* Day 3: tragic Neapolitan/Phrygian grief (i -> bII -> iv -> v)! */
        { 0, 3, 1, 4 }, /* collapsing sorrow */
        { 0, 5, 1, 0 }, /* devastating plagal dirge */
        { 0, 1, 5, 4 }, /* desolate lament */
        { 3, 1, 0, 4 }, /* wounded farewell */
        { 0, 5, 3, 1 }, /* abyssal descent */
    };

    uint8_t sc_cnt = AMBIENT_SCALES[g->scale % SCALE_COUNT].count;
    uint8_t pidx   = g->seed_prog_idx % 6u;
    const int8_t *prog = (ph <= 1u) ? PROGS_DAWN1[pidx] :
                         (ph == 2u) ? PROGS_DUSK1[pidx] :
                         (ph < 6u)  ? PROGS_DAY2[pidx]  : PROGS_DAY3[pidx];
    /* Act 2 modulates to a real B-section bridge (+3 subdominant or +5 submediant) when evolve >= 35! */
    int32_t bridge_off = (section_act == 2u && g->evolve >= 35u) ? ((ph & 1u) ? 5 : 3) : 0;

    /* Meter-Locked Harmonic Bar Boundary: 6 ticks (3/4 & 6/8), 4 ticks (4/4), or 5 ticks (5/4) */
    static const uint8_t METER_BAR_LEN[4] = { 6u, 6u, 4u, 5u };
    uint8_t bar_len      = METER_BAR_LEN[g->seed_meter & 3u];
    uint8_t bar_pos      = g->bar_pos % bar_len;
    uint8_t is_bar_start = (bar_pos == 0u) ? 1u : 0u;
    uint8_t is_strong    = (bar_pos == 0u ||
                            (bar_len == 6u && bar_pos == 3u) ||
                            (bar_len == 4u && bar_pos == 2u) ||
                            (bar_len == 5u && bar_pos == 3u)) ? 1u : 0u;

    {
        int32_t raw_cd = ((int32_t)prog[g->chord_slot] + bridge_off) % (int32_t)sc_cnt;
        if (raw_cd < 0) raw_cd += (int32_t)sc_cnt;
        g->cur_chord_deg = (int8_t)raw_cd;
    }

    /* 1. DRONE Layer: unified harmonic bass foundation (re-anchors cleanly on bar downbeats!) */
    {
        uint8_t st = g->loop_step[LAY_DRONE];
        uint8_t df = g->lay_freq[LAY_DRONE];
        uint8_t want_drone = (is_bar_start || (s->drone.gate == 0u && (g->gate_mask[LAY_DRONE] & (1u << st)))) ? 1u : 0u;
        if (df > 0u && want_drone && !s->lay[LAY_DRONE].mute) {
            g->rng = gen_hash(g->rng, g->tick_count + 1u);
            if (is_bar_start && (df >= 20u || (g->rng % 100u) < (uint32_t)df)) {
                uint8_t dnote = gen_degree_to_midi(g->scale, g->root, 4u, (int32_t)g->cur_chord_deg);
                dnote = gen_apply_melancholy_semitone(g->scale, g->root, dnote, ph);
                if (dnote > 54u) dnote -= 12u;
                g->cur_chord_root = dnote;
                synth_note_on_ex(s, LAY_DRONE, dnote, (ph >= 6u) ? 94u : 88u, VOICE_OWNER_GEN);
            } else if (!is_bar_start && (g->rng % 100u) < (uint32_t)df) {
                uint8_t dnote = gen_degree_to_midi(g->scale, g->root, 4u, (int32_t)g->cur_chord_deg);
                dnote = gen_apply_melancholy_semitone(g->scale, g->root, dnote, ph);
                if (dnote > 54u) dnote -= 12u;
                g->cur_chord_root = dnote;
                synth_note_on_ex(s, LAY_DRONE, dnote, 84u, VOICE_OWNER_GEN);
            }
        }
    }

    /* 2. SHADE Layer: 3-voice bittersweet harmony locked strictly to harmonic bar boundaries!
     *    Zero mid-bar competing chords — every harmony bloom crossfades like velvet! */
    {
        uint8_t st = g->loop_step[LAY_SHADE];
        uint8_t sf = g->lay_freq[LAY_SHADE];
        uint8_t want_shade = (is_bar_start || (g->gen_shade_gate == 0u && is_strong && (g->gate_mask[LAY_SHADE] & (1u << st)))) ? 1u : 0u;
        if (sf > 0u && want_shade && !s->lay[LAY_SHADE].mute) {
            g->rng = gen_hash(g->rng, g->tick_count + 2u);
            uint32_t s_prob = (((uint32_t)g->density + 32u) * (uint32_t)sf) / 100u;
            if (s_prob > 100u) s_prob = 100u;
            if ((is_bar_start && sf >= 25u) || (g->rng % 100u) < s_prob) {
                uint8_t base = gen_degree_to_midi(g->scale, g->root, 4u, (int32_t)g->cur_chord_deg);
                if (base > 57u) base -= 12u;
                /* Voicing morphs organically across acts & days (open -> close weeping -> inverted -> cathedral) */
                uint8_t vstyle = (uint8_t)((g->seed_voicing + section_act + (ph / 3u)) & 3u);
                uint8_t tri[3];
                gen_build_dark_voicing_ex(g->scale, g->root, base, vstyle, tri);
                uint32_t c;
                uint8_t vel_base = (ph >= 6u) ? 78u : 84u;
                for (c = 0; c < 3u; c++) {
                    if (g->gen_prev_shade[c])
                        synth_note_off_ex(s, LAY_SHADE, g->gen_prev_shade[c], VOICE_OWNER_GEN);
                    uint8_t n = gen_apply_melancholy_semitone(g->scale, g->root, tri[c], ph);
                    g->gen_prev_shade[c] = n;
                    synth_note_on_ex(s, LAY_SHADE, n, (uint8_t)(vel_base + c * 4u), VOICE_OWNER_GEN);
                }
                g->gen_shade_gate = bar_len;
            }
        }
    }

    /* 3. BELLS Layer: 4-Bar Phrase Development + Consonant Chord-Tone Gravity + Breath Cooldown!
     *    No matter what seed, density, or custom gates are dialed, melody always sings cleanly! */
    {
        uint8_t st = g->loop_step[LAY_BELLS];
        uint8_t bf = g->lay_freq[LAY_BELLS];
        if (g->bell_cooldown > 0u) {
            g->bell_cooldown--;
        } else if (bf > 0u && (g->gate_mask[LAY_BELLS] & (1u << st)) && !s->lay[LAY_BELLS].mute) {
            g->rng = gen_hash(g->rng, g->tick_count + 3u);
            /* Bar 3 (Hollow Sigh) & Act 3 (Receding) naturally open breathing silence! */
            int32_t bar_mod = (phrase_bar == 3u) ? -14 : ((phrase_bar == 1u) ? 8 : 0);
            int32_t act_mod = (section_act == 3u) ? -16 : ((section_act == 0u) ? 10 : 0);
            int32_t base_p = (int32_t)g->density + 24 - (int32_t)ph * 3 + bar_mod + act_mod;
            if (base_p < 18) base_p = 18;
            if (base_p > 88) base_p = 88;
            uint32_t bell_prob = ((uint32_t)base_p * (uint32_t)bf) / 100u;
            if (bell_prob > 95u) bell_prob = 95u;
            if ((is_bar_start && bf >= 30u) || (g->rng % 100u) < bell_prob) {
                /* Mutate shift-register gently unless Motif Lock (LFO) or Deja Vu 100% holds it */
                if (!g->motif_lock && (g->rng % 100u) >= g->deja_vu) {
                    uint32_t hr = gen_hash(g->rng, st + 91u);
                    int32_t move = (ph >= 5u) ? ((int32_t)(hr % 4u) - 2) : ((int32_t)(hr % 5u) - 2);
                    int32_t nd = ((int32_t)g->turing_deg[st] + move) % (int32_t)sc_cnt;
                    if (nd < 0) nd += (int32_t)sc_cnt;
                    g->turing_deg[st] = (uint8_t)nd;
                    if ((hr & 15u) == 0u && g->drift > 30u) {
                        g->turing_oct[st] = (int8_t)((hr & 16u) ? 1 : 0);
                    }
                }

                /* Apply 4-Bar Musical Phrase Development so the lullaby tells a living story! */
                int32_t pdeg = (int32_t)g->turing_deg[st];
                int32_t poct = 5 + g->turing_oct[st];
                if (phrase_bar == 1u) {
                    /* Bar 1 (Hopeful Answer): lifts +2 degrees into brighter hopeful reach */
                    pdeg += (ph < 6u) ? 2 : 1;
                    if (ph <= 1u && is_bar_start) poct++;
                } else if (phrase_bar == 2u) {
                    /* Bar 2 (Weeping Inversion): mirrors motif downward in poignant reflection */
                    pdeg = (int32_t)sc_cnt + 4 - pdeg;
                } else if (phrase_bar == 3u) {
                    /* Bar 3 (Hollow Cadence): settles gently toward chord tone sigh */
                    pdeg = (pdeg > 0) ? (pdeg - 1) : 0;
                }
                if (bridge_off > 0) pdeg += (bridge_off == 3 ? 2 : 3);

                /* Harmonic Conductor Guardrail: lock to consonant chord tones / lush add9s! */
                pdeg = gen_harmonize_lead_deg(g->scale, (int32_t)g->cur_chord_deg, pdeg, is_strong);

                /* Day 3 sinks into lonely weeping lower register */
                if (ph >= 6u && poct > 4 && ((st & 1u) == 1u || ph == 8u)) poct--;
                if (poct < 4) poct = 4;
                if (poct > 6) poct = 6;

                uint8_t bnote = gen_degree_to_midi(g->scale, g->root, (uint8_t)poct, pdeg);
                bnote = gen_apply_melancholy_semitone(g->scale, g->root, bnote, ph);
                if (g->gen_prev_bell) synth_note_off_ex(s, LAY_BELLS, g->gen_prev_bell, VOICE_OWNER_GEN);
                g->gen_prev_bell = bnote;
                g->gen_bell_gate = (ph >= 6u) ? 4u : 3u;
                uint8_t base_cd = (ph >= 6u || phrase_bar == 3u) ? 2u : 1u;
                uint8_t pace_extra = (g->pace > 75u) ? 2u : ((g->pace > 50u) ? 1u : 0u);
                g->bell_cooldown = (uint8_t)(base_cd + pace_extra - (g->pace < 20u ? 1u : 0u));
                uint8_t bvel = (ph >= 6u) ? (uint8_t)(72u + (g->rng & 15u)) : (uint8_t)(82u + (g->rng & 19u));
                synth_note_on_ex(s, LAY_BELLS, bnote, bvel, VOICE_OWNER_GEN);
            }
        }
    }

    /* 4. ATMOS Loop: evolving environmental impulses (gust swells, distant thunder, embers, sonar) */
    {
        uint8_t st = g->loop_step[LAY_ATMOS];
        uint8_t af = g->lay_freq[LAY_ATMOS];
        if (af > 0u && (g->gate_mask[LAY_ATMOS] & (1u << st)) && !s->lay[LAY_ATMOS].mute) {
            g->rng = gen_hash(g->rng, g->tick_count + 4u);
            uint32_t ap = ((uint32_t)af * (35u + ((uint32_t)s->atmos_intensity >> 1))) / 100u;
            if ((g->rng % 100u) < ap) {
                int32_t mag = 12000 + (int32_t)s->atmos_intensity * 105;
                if (mag > 28000) mag = 28000;
                s->atmos.sonar_ph   = 0;
                s->atmos.sonar_env  = mag;
                s->atmos.drop_env_l = (g->rng & 1u) ? mag : (mag >> 1);
                s->atmos.drop_env_r = (g->rng & 1u) ? (mag >> 1) : mag;
            }
        }
    }

    /* Advance harmonic bar position & all 4 loops AFTER evaluating the current step */
    g->bar_pos = (uint8_t)((bar_pos + 1u) % bar_len);
    if (g->bar_pos == 0u) {
        g->rng = gen_hash(g->rng, g->tick_count + 7u);
        if ((g->rng % 100u) < (uint32_t)(72u + (g->drift >> 2))) {
            g->chord_slot = (uint8_t)((g->chord_slot + 1u) & 3u);
        }
    }
    uint32_t l;
    for (l = 0; l < LAY_COUNT; l++) {
        uint8_t len = g->loop_len[l] < 3u ? 3u : (g->loop_len[l] > MAX_LOOP_STEPS ? MAX_LOOP_STEPS : g->loop_len[l]);
        g->loop_step[l] = (uint8_t)((g->loop_step[l] + 1u) % len);
    }
}
