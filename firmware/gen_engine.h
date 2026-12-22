/* SPDX-License-Identifier: MPL-2.0
 * Dusk & Dawn v2.0.0 — Seed-Based Dark Ambient Generative Brain
 *
 * Combines the finest generative ambient techniques into one customizable FM-1 engine:
 *   - 6-digit deterministic World Seeds (000000..999999) reproducing both music & landscape
 *   - 12 curated dark & foreboding "Lost Hero" Realms
 *   - 9 haunting scales (Phrygian, Natural/Harmonic Minor, Locrian, Dorian, Hirajoshi, etc.)
 *   - 4 unequal Brian-Eno coprime tape-loop clocks (DRONE, SHADE, BELLS, ATMOS)
 *   - Mutable Marbles / Turing-Machine pitch register with Deja Vu lock (0..100%) & Drift
 *   - Long-form autonomous Director/Evolve tension arc (LOST -> DREAD -> OMEN -> GLIMMER)
 *   - Elastic anchor-bounded Mutate & one-finger dark chord voicing engine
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

/* ---- 9 Scales: Bittersweet Majora-Style Melancholy + Preserved Dark Scales ---- */
typedef struct {
    const char *name;
    const char *short_name;
    uint16_t    pc_mask;      /* relative to root 0 (C) */
    uint8_t     intervals[7];
    uint8_t     count;
    uint8_t     bright_family;/* 1 = cheery-melancholy major/modal family (darkens on Final Day!) */
} ambient_scale_t;

static const ambient_scale_t AMBIENT_SCALES[SCALE_COUNT] = {
    /* 0: Major (1 2 3 4 5 6 7) — nostalgic bright Clock Town / Romani warmth */
    { "MAJOR    ", "MAJOR", (1u<<0)|(1u<<2)|(1u<<4)|(1u<<5)|(1u<<7)|(1u<<9)|(1u<<11),  {0,2,4,5,7,9,11}, 7, 1 },
    /* 1: Natural Minor (1 2 b3 4 5 b6 b7) — ABYSSAL SEA & bittersweet Final Hours */
    { "NAT MINOR", "MINOR", (1u<<0)|(1u<<2)|(1u<<3)|(1u<<5)|(1u<<7)|(1u<<8)|(1u<<10),  {0,2,3,5,7,8,10}, 7, 0 },
    /* 2: Lydian (1 2 3 #4 5 6 7) — dreamy floating Astral Observatory wonder */
    { "LYDIAN   ", "LYDIA", (1u<<0)|(1u<<2)|(1u<<4)|(1u<<6)|(1u<<7)|(1u<<9)|(1u<<11),  {0,2,4,6,7,9,11}, 7, 1 },
    /* 3: Dorian (1 2 b3 4 5 6 b7) — Song of Healing wistful comforting warmth */
    { "DORIAN   ", "DORIA", (1u<<0)|(1u<<2)|(1u<<3)|(1u<<5)|(1u<<7)|(1u<<9)|(1u<<10),  {0,2,3,5,7,9,10}, 7, 1 },
    /* 4: Mixolydian (1 2 3 4 5 6 b7) — folkloric bittersweet autumn meadow / Deku groove */
    { "MIXOLYDN ", "MIXOL", (1u<<0)|(1u<<2)|(1u<<4)|(1u<<5)|(1u<<7)|(1u<<9)|(1u<<10),  {0,2,4,5,7,9,10}, 7, 1 },
    /* 5: Phrygian Dominant (1 b2 3 4 5 b6 b7) — HOLLOW WIND cursed mountain pass */
    { "PHRYG DOM", "PHRDM", (1u<<0)|(1u<<1)|(1u<<4)|(1u<<5)|(1u<<7)|(1u<<8)|(1u<<10),  {0,1,4,5,7,8,10}, 7, 0 },
    /* 6: Major Pentatonic (1 2 3 5 6) — innocent sparkling music-box / Fairy Fountain */
    { "MAJ PENT ", "MJPEN", (1u<<0)|(1u<<2)|(1u<<4)|(1u<<7)|(1u<<9),                   {0,2,4,7,9,0,0},  5, 1 },
    /* 7: Hirajoshi (1 2 b3 5 b6) — wistful misty coastal chimes */
    { "HIRAJOSHI", "HIRAJ", (1u<<0)|(1u<<2)|(1u<<3)|(1u<<7)|(1u<<8),                   {0,2,3,7,8,0,0},  5, 0 },
    /* 8: Phrygian (1 b2 b3 4 5 b6 b7) — ancient foreboding Stone Tower shadow */
    { "PHRYGIAN ", "PHRYG", (1u<<0)|(1u<<1)|(1u<<3)|(1u<<5)|(1u<<7)|(1u<<8)|(1u<<10),  {0,1,3,5,7,8,10}, 7, 0 },
};

static const char *const NOTE_NAMES[12] = {
    "C ", "Db", "D ", "Eb", "E ", "F ", "Gb", "G ", "Ab", "A ", "Bb", "B "
};

static const char *const DIRECTOR_PHASES[4] = {
    "WISTFUL", "NOSTALG", "SOMBER ", "ENDINGS"
};

/* ---- 12 Curated Realms (ABYSSAL SEA & HOLLOW WIND kept intact; 10 bittersweet-cheery Majora-spirit worlds!) ---- */
typedef struct {
    const char *name;
    const char *lore;          /* short evocative subtitle */
    uint32_t    seed;
    uint8_t     scale;
    uint8_t     root;          /* 0..11 (C..B) */
    uint8_t     bpm;           /* 44..90 ambient / waltz pulse */
    uint8_t     theme;         /* default THEME_* */
    uint8_t     engines[4];    /* DRONE, SHADE, BELLS, ATMOS engines (0..5) */
    uint8_t     levels[4];     /* default layer levels */
    uint8_t     cutoffs[4];    /* default layer cutoffs */
    uint8_t     density;       /* 0..100 overall event density */
    uint8_t     deja_vu;       /* 0..100 Turing lock */
    uint8_t     verb_size;
    uint8_t     shimmer;
    uint8_t     dly_fb;
    uint8_t     drive;
} dark_realm_t;

static const dark_realm_t DARK_REALMS[REALM_COUNT] = {
    /* Name            Lore                       Seed     Sc Rt BPM  Theme            Engs       DRON SHAD BELL ATMO   Cutoffs        Dns Dja Vrb Shm Dly Drv */
    { "CLOCKWORK  ", "BRIGHT CHIMES AT DAWN ",  41729u, 0,  0, 82, THEME_LANTERN,   {2,1,2,0}, { 64, 102, 118, 34}, {52,72, 98,54}, 66, 78, 102, 56, 62, 14 },
    { "STAR TOWER ", "FLOATING GLASS WALTZ  ", 108442u, 2,  5, 72, THEME_GHOSTMIST, {0,3,1,4}, { 66, 106, 116, 40}, {50,74,102,52}, 62, 74, 116, 76, 70, 12 },
    { "HEALING SNG", "BITTERSWEET LULLABY   ", 319004u, 3,  9, 64, THEME_LANTERN,   {4,0,5,3}, { 68, 110, 114, 44}, {48,68, 92,48}, 58, 76, 112, 54, 66, 14 },
    { "ABYSSAL SEA", "BENEATH BLACK TIDES   ", 502817u, 1,  9, 44, THEME_GHOSTMIST, {0,3,1,5}, { 88, 106, 104, 60}, {38,52, 74,44}, 46, 62, 120, 64, 78, 16 },
    { "FAIRY FOUNT", "SHIMMERING SPRING     ", 664120u, 6,  7, 78, THEME_MOSSRUIN,  {0,1,1,1}, { 60, 104, 118, 42}, {52,76,104,54}, 68, 80, 116, 78, 72, 10 },
    { "AUTUMN MILL", "GOLDEN MEADOW BREEZE  ", 227905u, 4,  2, 76, THEME_LANTERN,   {5,4,3,0}, { 66, 106, 116, 42}, {52,72, 96,52}, 64, 74, 104, 48, 62, 16 },
    { "HOLLOW WIND", "CURSED MOUNTAIN PASS  ", 774312u, 5,  0, 56, THEME_LANTERN,   {4,0,1,0}, { 74, 108, 112, 64}, {46,60, 84,56}, 50, 54, 116, 58, 74, 18 },
    { "OLD CARNVAL", "RUSTED CAROUSEL TUNE  ",  93518u, 0,  7, 84, THEME_BLOODMOON, {2,2,2,4}, { 66, 104, 118, 46}, {50,68, 96,52}, 68, 76, 106, 50, 66, 18 },
    { "LANTERN INN", "WARM HEARTH AT DUSK   ", 881203u, 3,  2, 66, THEME_LANTERN,   {0,4,5,3}, { 68, 108, 116, 48}, {48,68, 90,50}, 60, 74, 108, 46, 64, 16 },
    { "DEKU GROVE ", "SUNLIT MOSSY HOLLOW   ", 440911u, 4,  5, 86, THEME_MOSSRUIN,  {5,0,3,1}, { 64, 102, 118, 46}, {54,74, 98,54}, 70, 72, 102, 52, 62, 16 },
    { "MISTY SHORE", "DISTANT OCEAN CHIMES  ", 159607u, 7,  4, 62, THEME_GHOSTMIST, {0,3,0,1}, { 68, 108, 114, 52}, {46,66, 92,52}, 56, 70, 116, 66, 72, 14 },
    { "FINAL HOURS", "ONE LAST GENTLE CHIME ", 992041u, 1,  2, 54, THEME_BLOODMOON, {2,0,2,0}, { 70, 112, 116, 48}, {44,62, 86,46}, 52, 82, 120, 62, 74, 14 },
};

/* ---- Generative Engine State ---- */
typedef struct {
    uint32_t seed;                   /* 0..999999 deterministic world seed */
    uint8_t  realm;                  /* 0..11 current archetype */
    uint8_t  scale;                  /* 0..8 current scale */
    uint8_t  root;                   /* 0..11 root pitch class */
    uint8_t  bpm;                    /* 32..130 ambient pulse */
    uint8_t  playing;                /* 1 = autonomous generative world running */
    uint8_t  active_layer;           /* 0..3 selected layer */
    int8_t   octave_shift;           /* -2..+2 keyboard octave */
    uint8_t  scale_lock;             /* 0 = free play, 1 = snap keys to scale */
    uint8_t  chord_assist;           /* 1 = 1-finger voicings on SHADE/BELLS */
    uint8_t  hold_latch;             /* 1 = Ambient-0 style note/drone latch */

    /* Customizable Generative Controls (0..100) */
    uint8_t  density;                /* event trigger probability */
    uint8_t  deja_vu;                /* 0 = infinite wander, 100 = locked motif */
    uint8_t  drift;                  /* harmonic / octave wander amount */
    uint8_t  evolve;                 /* Director long-form arc depth (0..100) */

    /* 6-Phase Escalating 3-Day Dawn/Dusk Cycle (0=Dawn1, 1=Dusk1 .. 5=Dusk3) */
    uint8_t  cycle_phase;

    /* 4 Unequal Brian-Eno Tape Loops (coprime lengths 3..16) */
    uint8_t  loop_len[LAY_COUNT];
    uint8_t  loop_step[LAY_COUNT];
    uint16_t gate_mask[LAY_COUNT];   /* 16-bit editable step gates per layer! */

    /* Turing-Machine Pitch Memory Register (16 slots) */
    uint8_t  turing_deg[MAX_LOOP_STEPS];
    int8_t   turing_oct[MAX_LOOP_STEPS];

    /* Runtime Clock & Harmonic Arc */
    uint32_t sample_acc;
    uint32_t step_samples;
    uint32_t tick_count;
    uint32_t rng;                    /* live stepping PRNG seeded from seed */
    uint8_t  chord_slot;             /* 0..3 progression index */
    uint8_t  director_phase;         /* 0..3 (WISTFUL/NOSTALG/SOMBER/ENDINGS) */
    uint8_t  cur_chord_root;         /* current harmonic root MIDI */
    uint8_t  gen_prev_shade[3];
    uint8_t  gen_shade_gate;
    uint8_t  gen_prev_bell;
    uint8_t  gen_bell_gate;
    uint32_t held_keys;              /* live physical key mask */
    uint32_t latched_keys;           /* keys held via LFO latch */

    /* Procedural "Lost Hero" Landscape Geometry (derived deterministically from seed!) */
    uint8_t  mtn_far[32];            /* far peak silhouette heights */
    uint8_t  mtn_mid[32];            /* mid ridge / ruins silhouette */
    uint8_t  moon_x;                 /* legacy seed value (moon position is locked to Day/Dusk cycle!) */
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

/* Gently darkens Major 3rds/6ths/7ths during Day 3 Dawn/Dusk so cheery melodies turn heartbreaking! */
static uint8_t gen_apply_melancholy_semitone(uint8_t scale, uint8_t root, uint8_t midi, uint8_t phase)
{
    const ambient_scale_t *sc = &AMBIENT_SCALES[scale % SCALE_COUNT];
    if (!sc->bright_family || phase < 4u) return midi;
    uint32_t pc = ((uint32_t)midi + 12u - (uint32_t)(root % 12u)) % 12u;
    /* Phase 4 (Dawn 3): lower major 6th & 7th for nostalgic modal ache;
     * Phase 5 (Final Dusk): also lower major 3rd -> minor 3rd (Final Hours heartbreak!) */
    if (phase >= 5u && pc == 4u && midi > 24u) return (uint8_t)(midi - 1u);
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

/* Build a haunting 3-note open voicing from any root note */
static void gen_build_dark_voicing(uint8_t scale, uint8_t root, uint8_t base_midi, uint8_t out[3])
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
    int32_t s2 = (int32_t)sc->intervals[d2] - (int32_t)sc->intervals[deg];
    if (s2 <= 0) s2 += 12;
    int32_t s3 = (int32_t)sc->intervals[d3] - (int32_t)sc->intervals[deg];
    if (s3 <= 0) s3 += 12;
    /* Open cinematic voicing: Root, 5th, and upper-octave 3rd for shimmering bittersweet air */
    out[0] = snapped;
    out[1] = (uint8_t)clamp_i32((int32_t)snapped + s3, 24, 108);
    out[2] = (uint8_t)clamp_i32((int32_t)snapped + s2 + (snapped < 64u ? 12 : 0), 24, 108);
}

static void gen_update_tempo(gen_engine_t *g)
{
    /* Escalating tempo gravitas: Dawn 1 lilts brighter (+8%), Final Dusk breathes solemnly (-15%)! */
    static const uint8_t PHASE_BPM_PCT[CYCLE_PHASE_COUNT] = { 108, 102, 100, 95, 90, 85 };
    uint32_t base_bpm = g->bpm < 32u ? 32u : (g->bpm > 130u ? 130u : g->bpm);
    uint32_t eff_bpm = (base_bpm * PHASE_BPM_PCT[g->cycle_phase % CYCLE_PHASE_COUNT]) / 100u;
    if (eff_bpm < 28u) eff_bpm = 28u;
    if (eff_bpm > 140u) eff_bpm = 140u;
    /* Eighth-note pulse ticks: (44118 * 30) / eff_bpm */
    g->step_samples = (NOCT_SAMPLE_RATE * 30u) / eff_bpm;
}

/* ---- Deterministic Seed World Builder (Music + Procedural "Lost Hero" Landscape!) ---- */
static void gen_rebuild_from_seed(gen_engine_t *g, uint32_t new_seed)
{
    g->seed = new_seed % 1000000u;
    g->rng  = gen_hash(g->seed, 0x11u) | 1u;

    /* 4 Coprime / Unequal Brian-Eno Tape Loop Lengths so layers phase organically */
    static const uint8_t L_DRONE[4] = { 12, 14, 15, 16 };
    static const uint8_t L_SHADE[4] = {  9, 11, 13, 15 };
    static const uint8_t L_BELLS[4] = {  7, 10, 11, 13 };
    static const uint8_t L_ATMOS[4] = { 11, 13, 14, 16 };
    uint32_t h0 = gen_hash(g->seed, 1u);
    g->loop_len[LAY_DRONE] = L_DRONE[h0 & 3u];
    g->loop_len[LAY_SHADE] = L_SHADE[(h0 >> 2) & 3u];
    g->loop_len[LAY_BELLS] = L_BELLS[(h0 >> 4) & 3u];
    g->loop_len[LAY_ATMOS] = L_ATMOS[(h0 >> 6) & 3u];

    /* Seeded 16-step generative gate masks (lilting & musical, guaranteed never silent!) */
    uint32_t i, l;
    uint8_t is_bright = AMBIENT_SCALES[g->scale % SCALE_COUNT].bright_family;
    for (l = 0; l < LAY_COUNT; l++) {
        uint16_t m = 1u; /* Beat 0 always anchored! */
        uint32_t hl = gen_hash(g->seed, 10u + l);
        uint32_t thresh = (l == LAY_DRONE) ? 4u :
                          ((l == LAY_SHADE) ? 6u :
                          ((l == LAY_BELLS) ? (is_bright ? 9u : 7u) : 5u));
        uint32_t cnt = 1u;
        for (i = 1u; i < MAX_LOOP_STEPS; i++) {
            uint32_t r = gen_hash(hl, i) & 15u;
            if (r < thresh) { m |= (uint16_t)(1u << i); cnt++; }
        }
        /* Guarantee SHADE & BELLS always have musical phrase gates within their loop length */
        if ((l == LAY_BELLS || l == LAY_SHADE) && cnt < 4u) {
            uint8_t len = g->loop_len[l];
            m |= (uint16_t)(1u << (len / 3u));
            m |= (uint16_t)(1u << ((len * 2u) / 3u));
        }
        g->gate_mask[l] = m;
        g->loop_step[l] = 0;
    }

    /* Seeded Turing-Machine Melodic Register (wistful stepwise & fifth-leaping phrases) */
    uint8_t sc_cnt = AMBIENT_SCALES[g->scale % SCALE_COUNT].count;
    uint32_t deg = 0;
    for (i = 0; i < MAX_LOOP_STEPS; i++) {
        uint32_t hr = gen_hash(g->seed, 40u + i);
        if (i == 0u) {
            deg = 0;
        } else {
            int32_t step = (int32_t)(hr % 5u) - 2; /* -2..+2 stepwise melody */
            int32_t nd = (int32_t)deg + step;
            if (nd < 0) nd += (int32_t)sc_cnt;
            deg = (uint32_t)(nd % (int32_t)sc_cnt);
        }
        g->turing_deg[i] = (uint8_t)deg;
        g->turing_oct[i] = ((hr >> 8) & 7u) == 0u ? 1 : (((hr >> 12) & 7u) == 0u ? -1 : 0);
    }

    /* Seeded Procedural "Lost Hero" Landscape Geometry (Moon X/Y is owned by Day/Dusk cycle!) */
    uint32_t hs = gen_hash(g->seed, 99u);
    g->moon_x     = 134u;
    g->moon_y     = 41u;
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
    /* Keep the Hero's standing ridge (left-center x~6..11) clear & dramatic */
    g->mtn_mid[7] = 28; g->mtn_mid[8] = 31; g->mtn_mid[9] = 30; g->mtn_mid[10] = 24;

    g->chord_slot     = 0;
    g->director_phase = 0;
    g->cur_chord_root = (uint8_t)(36u + (g->root % 12u));
    gen_update_tempo(g);
}

/* Load one of the 12 curated Realms into both gen_engine & synth (never resets Day/Dusk cycle!) */
static void gen_apply_realm(gen_engine_t *g, synth_t *s, uint8_t realm_idx, uint8_t *out_theme)
{
    uint8_t r = realm_idx % REALM_COUNT;
    const dark_realm_t *rm = &DARK_REALMS[r];
    uint32_t l;

    g->realm   = r;
    g->scale   = rm->scale;
    g->root    = rm->root;
    g->bpm     = rm->bpm;
    g->density = rm->density;
    g->deja_vu = rm->deja_vu;
    g->drift   = 42;
    g->evolve  = 56;

    static const uint8_t CLEAN_TIMBRE[LAY_COUNT] = { 32, 42, 36, 38 };
    for (l = 0; l < LAY_COUNT; l++) {
        s->lay[l].engine = rm->engines[l];
        s->lay[l].level  = rm->levels[l];
        s->lay[l].cutoff = rm->cutoffs[l];
        s->lay[l].timbre = CLEAN_TIMBRE[l];
        s->lay[l].octave = 0;
        s->lay[l].mute   = 0;
    }
    s->fx.verb_size    = rm->verb_size;
    s->fx.verb_shimmer = rm->shimmer;
    s->fx.dly_fb       = rm->dly_fb;
    s->fx.tape_drive   = rm->drive;
    s->fx.freeze       = 0;

    if (out_theme) *out_theme = rm->theme;
    gen_rebuild_from_seed(g, rm->seed);
    g->sample_acc = g->step_samples; /* Trigger generative bells/layers right away! */

    /* Bloom the realm immediately with both silky DRONE foundation AND a 3-voice SHADE cloud */
    synth_release_owner(s, VOICE_OWNER_GEN);
    synth_note_on_ex(s, LAY_DRONE, (uint8_t)(48u + g->root), 100, VOICE_OWNER_GEN);
    {
        uint8_t tri[3];
        uint32_t c;
        gen_build_dark_voicing(g->scale, g->root, (uint8_t)(60u + g->root), tri);
        for (c = 0; c < 3u; c++) {
            uint8_t n = gen_apply_melancholy_semitone(g->scale, g->root, tri[c], g->cycle_phase);
            g->gen_prev_shade[c] = n;
            synth_note_on_ex(s, LAY_SHADE, n, (uint8_t)(86u + c * 4u), VOICE_OWNER_GEN);
        }
        g->gen_shade_gate = 6u;
    }
}

/* Roll a fresh 6-digit seed while keeping user's chosen sound engines & current Day/Dusk phase */
static uint32_t gen_roll_seed(gen_engine_t *g, synth_t *s, uint32_t entropy_ms)
{
    uint32_t ns = gen_hash(g->seed ^ entropy_ms, g->tick_count + 73u) % 1000000u;
    if (ns == g->seed) ns = (ns + 13719u) % 1000000u;
    g->root = (uint8_t)(gen_hash(ns, 301u) % 12u);
    gen_rebuild_from_seed(g, ns);
    if (g->playing) {
        synth_note_on_ex(s, LAY_DRONE, (uint8_t)(36u + g->root), 104, VOICE_OWNER_GEN);
    }
    return ns;
}

/* Elastic Anchor-Bounded Mutate: gently shifts 1-2 gates & Turing notes without losing the world */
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

static void gen_init(gen_engine_t *g, synth_t *s, uint8_t *out_theme)
{
    uint32_t i;
    for (i = 0; i < sizeof(*g); i++) ((uint8_t *)g)[i] = 0;
    g->playing      = 1; /* Plays itself gently from boot! */
    g->active_layer = LAY_BELLS;
    g->scale_lock   = 0; /* Free play by default */
    g->chord_assist = 0;
    g->hold_latch   = 0;
    g->cycle_phase  = 0; /* Begins at Dawn of the First Day */
    gen_apply_realm(g, s, 0, out_theme);
}

/* ---- Sample-Accurate Generative Stepper (called inside ALNK0 audio ISR!) ---- */
static void gen_tick_audio(gen_engine_t *g, synth_t *s, uint32_t frames)
{
    if (!g->playing) return;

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

    /* 6-Phase Escalating Melancholy Bias:
     * Dawn 1 (0): bright, warm, cheery-melancholy -> Final Dusk (5): solemn, deep cathedral ache! */
    uint8_t ph = g->cycle_phase % CYCLE_PHASE_COUNT;
    static const int8_t  PHASE_DARK[CYCLE_PHASE_COUNT]  = {  10,   2,  -4, -10, -16, -22 };
    static const int8_t  PHASE_SPACE[CYCLE_PHASE_COUNT] = {  -4,   2,   6,  11,  16,  22 };
    static const uint8_t PHASE_WOW[CYCLE_PHASE_COUNT]   = {   0,   4,   8,  14,  22,  30 };

    int32_t ev_dark = PHASE_DARK[ph];
    int32_t ev_spc  = PHASE_SPACE[ph];
    if (g->evolve > 0u) {
        uint32_t arc_ph = (g->tick_count << 24); /* slow breathing sine arc */
        int32_t sw = dsp_sin(arc_ph); /* -32767..32767 */
        int32_t ev = (int32_t)g->evolve;
        ev_dark += (mul_q15(sw, ev * 64)) >> 8;
        ev_spc  += (mul_q15(-sw, ev * 44)) >> 8;
    }
    s->evolve_dark  = (int8_t)clamp_i32(ev_dark, -44, 32);
    s->evolve_space = (int8_t)clamp_i32(ev_spc,  -20, 38);
    s->moon_wow     = PHASE_WOW[ph];
    g->director_phase = (uint8_t)(ph < 2u ? 0u : (ph < 4u ? 1u : (ph == 4u ? 2u : 3u)));

    /* Harmonic Progression Shifts Across the 3 Days:
     * Bright realms: Day 1 (I->V->vi->IV wistful-cheery) -> Day 2 (vi->IV->I->V bittersweet)
     *                -> Day 3 (vi->ii->V->I / Final Hours melancholy!)
     * Dark realms (ABYSSAL SEA / HOLLOW WIND / FINAL HOURS): classic cinematic minor arc */
    static const int8_t PROG_DAY1[4] = { 0, 4, 5, 3 };
    static const int8_t PROG_DAY2[4] = { 5, 3, 0, 4 };
    static const int8_t PROG_DARK[4] = { 0, 5, 1, 4 };
    uint8_t is_bright = AMBIENT_SCALES[g->scale % SCALE_COUNT].bright_family;
    const int8_t *prog = (!is_bright || ph >= 4u) ? PROG_DARK : (ph < 2u ? PROG_DAY1 : PROG_DAY2);

    /* 1. DRONE Loop: slow harmonic gravity shifts */
    {
        uint8_t st = g->loop_step[LAY_DRONE];
        if ((g->gate_mask[LAY_DRONE] & (1u << st)) && !s->lay[LAY_DRONE].mute) {
            g->rng = gen_hash(g->rng, g->tick_count + 1u);
            if ((g->rng % 100u) < (uint32_t)(34u + (g->drift >> 1))) {
                g->chord_slot = (uint8_t)((g->chord_slot + 1u) & 3u);
            }
            uint8_t dnote = gen_degree_to_midi(g->scale, g->root, 4u, prog[g->chord_slot]);
            dnote = gen_apply_melancholy_semitone(g->scale, g->root, dnote, ph);
            if (dnote > 54u) dnote -= 12u;
            g->cur_chord_root = dnote;
            synth_note_on_ex(s, LAY_DRONE, dnote, 100, VOICE_OWNER_GEN);
        }
    }

    /* 2. SHADE Loop: 3-voice warm nostalgic pad / ghost choir swells */
    {
        uint8_t st = g->loop_step[LAY_SHADE];
        if ((g->gate_mask[LAY_SHADE] & (1u << st)) && !s->lay[LAY_SHADE].mute) {
            g->rng = gen_hash(g->rng, g->tick_count + 2u);
            if (st == 0u || (g->rng % 100u) < (uint32_t)(g->density + 24u)) {
                uint8_t base = gen_degree_to_midi(g->scale, g->root, 4u, prog[g->chord_slot]);
                uint8_t tri[3];
                gen_build_dark_voicing(g->scale, g->root, base, tri);
                uint32_t c;
                for (c = 0; c < 3u; c++) {
                    if (g->gen_prev_shade[c])
                        synth_note_off_ex(s, LAY_SHADE, g->gen_prev_shade[c], VOICE_OWNER_GEN);
                    uint8_t n = gen_apply_melancholy_semitone(g->scale, g->root, tri[c], ph);
                    g->gen_prev_shade[c] = n;
                    synth_note_on_ex(s, LAY_SHADE, n, (uint8_t)(86u + c * 6u), VOICE_OWNER_GEN);
                }
                g->gen_shade_gate = 5u + (uint8_t)(g->rng & 3u); /* long overlapping cloud swell */
            }
        }
    }

    /* 3. BELLS Loop: Turing-Machine / Marbles Deja Vu melodies (sparkles on Day 1 -> solemn on Final Dusk!) */
    {
        uint8_t st = g->loop_step[LAY_BELLS];
        if ((g->gate_mask[LAY_BELLS] & (1u << st)) && !s->lay[LAY_BELLS].mute) {
            g->rng = gen_hash(g->rng, g->tick_count + 3u);
            /* Slight natural thinning in Final Hours so every bell chime hangs in cathedral silence */
            int32_t bell_prob = (int32_t)g->density + 24 - (int32_t)ph * 4;
            if (bell_prob < 28) bell_prob = 28;
            if (st == 0u || (g->rng % 100u) < (uint32_t)bell_prob) {
                uint8_t sc_cnt = AMBIENT_SCALES[g->scale % SCALE_COUNT].count;
                /* Deja Vu lock check: if unlocked, mutate this slot via melodic stepwise Markov walk */
                if ((g->rng % 100u) >= g->deja_vu) {
                    uint32_t hr = gen_hash(g->rng, st + 91u);
                    int32_t move = (int32_t)(hr % 5u) - 2;
                    int32_t nd = ((int32_t)g->turing_deg[st] + move) % (int32_t)sc_cnt;
                    if (nd < 0) nd += (int32_t)sc_cnt;
                    g->turing_deg[st] = (uint8_t)nd;
                    if ((hr & 15u) == 0u && g->drift > 30u) {
                        g->turing_oct[st] = (int8_t)((hr & 16u) ? 1 : 0);
                    }
                }
                int32_t oct = 5 + g->turing_oct[st];
                /* On Day 1 Dawn bright realms sparkle lightly higher; on Final Dusk drop gently softer/lower */
                if (ph == 0u && is_bright && oct < 6 && (st & 3u) == 2u) oct++;
                if (ph >= 5u && oct > 4 && (st & 1u) == 1u) oct--;
                uint8_t bnote = gen_degree_to_midi(g->scale, g->root, (uint8_t)oct, g->turing_deg[st]);
                bnote = gen_apply_melancholy_semitone(g->scale, g->root, bnote, ph);
                if (g->gen_prev_bell) synth_note_off_ex(s, LAY_BELLS, g->gen_prev_bell, VOICE_OWNER_GEN);
                g->gen_prev_bell = bnote;
                g->gen_bell_gate = (ph >= 4u) ? 4u : 3u;
                synth_note_on_ex(s, LAY_BELLS, bnote, (uint8_t)(86u + (g->rng & 27u)), VOICE_OWNER_GEN);
            }
        }
    }

    /* 4. ATMOS Loop: occasional distant abyssal sonar / gust punctuation */
    {
        uint8_t st = g->loop_step[LAY_ATMOS];
        if ((g->gate_mask[LAY_ATMOS] & (1u << st)) && !s->lay[LAY_ATMOS].mute) {
            g->rng = gen_hash(g->rng, g->tick_count + 4u);
            if ((g->rng % 100u) < 40u) {
                s->atmos.sonar_ph   = 0;
                s->atmos.sonar_env  = 21000;
                s->atmos.drop_env_l = 16000;
            }
        }
    }

    /* Advance all 4 Unequal Coprime Tape Loops AFTER evaluating the current step */
    uint32_t l;
    for (l = 0; l < LAY_COUNT; l++) {
        uint8_t len = g->loop_len[l] < 3u ? 3u : (g->loop_len[l] > MAX_LOOP_STEPS ? MAX_LOOP_STEPS : g->loop_len[l]);
        g->loop_step[l] = (uint8_t)((g->loop_step[l] + 1u) % len);
    }
}
