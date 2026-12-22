/* SPDX-License-Identifier: MPL-2.0
 * Dusk & Dawn — Seed-Based Ambient Generative Brain (by Xuneza)
 *
 * Original procedural generative architecture for the M-VAVE FM-1:
 *   - 6-digit deterministic World Seeds (000000..999999) reproducing both music & landscape
 *   - 12 curated bittersweet & atmospheric Realms (including Abyssal Sea & Hollow Wind)
 *   - 9 scales spanning wistful major/modal warmth and deep nocturnal shadow
 *   - 4 unequal coprime polyrhythmic tape-loop clocks (DRONE, SHADE, BELLS, ATMOS)
 *   - Deterministic shift-register pitch memory with Deja Vu lock (0..100%) & Drift
 *   - 6-phase escalating Dawn/Dusk musical melancholy arc & one-finger chord voicing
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

/* ---- 9 Scales: Bittersweet Nostalgic Warmth + Deep Nocturnal Shadow ---- */
typedef struct {
    const char *name;
    const char *short_name;
    uint16_t    pc_mask;      /* relative to root 0 (C) */
    uint8_t     intervals[7];
    uint8_t     count;
    uint8_t     bright_family;/* 1 = cheery-melancholy major/modal family (darkens on Final Day!) */
} ambient_scale_t;

static const ambient_scale_t AMBIENT_SCALES[SCALE_COUNT] = {
    /* 0: Major (1 2 3 4 5 6 7) — bright nostalgic dawn warmth */
    { "MAJOR    ", "MAJOR", (1u<<0)|(1u<<2)|(1u<<4)|(1u<<5)|(1u<<7)|(1u<<9)|(1u<<11),  {0,2,4,5,7,9,11}, 7, 1 },
    /* 1: Natural Minor (1 2 b3 4 5 b6 b7) — ABYSSAL SEA & bittersweet twilight */
    { "NAT MINOR", "MINOR", (1u<<0)|(1u<<2)|(1u<<3)|(1u<<5)|(1u<<7)|(1u<<8)|(1u<<10),  {0,2,3,5,7,8,10}, 7, 0 },
    /* 2: Lydian (1 2 3 #4 5 6 7) — dreamy floating starlight wonder */
    { "LYDIAN   ", "LYDIA", (1u<<0)|(1u<<2)|(1u<<4)|(1u<<6)|(1u<<7)|(1u<<9)|(1u<<11),  {0,2,4,6,7,9,11}, 7, 1 },
    /* 3: Dorian (1 2 b3 4 5 6 b7) — wistful comforting melancholic warmth */
    { "DORIAN   ", "DORIA", (1u<<0)|(1u<<2)|(1u<<3)|(1u<<5)|(1u<<7)|(1u<<9)|(1u<<10),  {0,2,3,5,7,9,10}, 7, 1 },
    /* 4: Mixolydian (1 2 3 4 5 6 b7) — folkloric bittersweet autumn meadow groove */
    { "MIXOLYDN ", "MIXOL", (1u<<0)|(1u<<2)|(1u<<4)|(1u<<5)|(1u<<7)|(1u<<9)|(1u<<10),  {0,2,4,5,7,9,10}, 7, 1 },
    /* 5: Phrygian Dominant (1 b2 3 4 5 b6 b7) — HOLLOW WIND mountain pass */
    { "PHRYG DOM", "PHRDM", (1u<<0)|(1u<<1)|(1u<<4)|(1u<<5)|(1u<<7)|(1u<<8)|(1u<<10),  {0,1,4,5,7,8,10}, 7, 0 },
    /* 6: Major Pentatonic (1 2 3 5 6) — innocent sparkling music-box shimmer */
    { "MAJ PENT ", "MJPEN", (1u<<0)|(1u<<2)|(1u<<4)|(1u<<7)|(1u<<9),                   {0,2,4,7,9,0,0},  5, 1 },
    /* 7: Hirajoshi (1 2 b3 5 b6) — wistful misty coastal chimes */
    { "HIRAJOSHI", "HIRAJ", (1u<<0)|(1u<<2)|(1u<<3)|(1u<<7)|(1u<<8),                   {0,2,3,7,8,0,0},  5, 0 },
    /* 8: Phrygian (1 b2 b3 4 5 b6 b7) — ancient foreboding stone shadow */
    { "PHRYGIAN ", "PHRYG", (1u<<0)|(1u<<1)|(1u<<3)|(1u<<5)|(1u<<7)|(1u<<8)|(1u<<10),  {0,1,3,5,7,8,10}, 7, 0 },
};

static const char *const NOTE_NAMES[12] = {
    "C ", "Db", "D ", "Eb", "E ", "F ", "Gb", "G ", "Ab", "A ", "Bb", "B "
};

static const char *const DIRECTOR_PHASES[4] = {
    "WISTFUL", "GRIEF  ", "FADING ", "ENDINGS"
};

/* ---- 12 Curated Realms (ABYSSAL SEA & HOLLOW WIND kept intact; 10 nostalgic-grief dark ambient worlds!) ---- */
typedef struct {
    const char *name;
    const char *lore;          /* short evocative subtitle */
    uint32_t    seed;
    uint8_t     scale;
    uint8_t     root;          /* 0..11 (C..B) */
    uint8_t     bpm;           /* 40..58 glacial grieving ambient pulse */
    uint8_t     theme;         /* default THEME_* */
    uint8_t     engines[4];    /* DRONE, SHADE, BELLS, ATMOS engines (0..5) */
    uint8_t     levels[4];     /* default layer levels */
    uint8_t     cutoffs[4];    /* default layer cutoffs */
    uint8_t     density;       /* 0..100 overall event density */
    uint8_t     deja_vu;       /* 0..100 pattern lock */
    uint8_t     verb_size;
    uint8_t     shimmer;
    uint8_t     dly_fb;
    uint8_t     drive;
} dark_realm_t;

static const dark_realm_t DARK_REALMS[REALM_COUNT] = {
    /* Name            Lore                       Seed     Sc Rt BPM  Theme            Engs       DRON SHAD BELL ATMO   Cutoffs        Dns Dja Vrb Shm Dly Drv */
    { "CLOCKWORK  ", "FADED CHIMES AT DAWN  ",  41729u, 1,  2, 46, THEME_LANTERN,   {2,1,2,0}, { 70, 106, 110, 44}, {38,44, 72,42}, 42, 82, 118, 52, 72, 14 },
    { "STAR TOWER ", "LONELY GLASS WALTZ    ", 108442u, 3,  6, 44, THEME_GHOSTMIST, {0,3,1,4}, { 72, 108, 108, 46}, {38,46, 76,42}, 40, 78, 122, 62, 74, 12 },
    { "WISTFUL SNG", "MEMORY OF WARMER DAYS ", 319004u, 1,  9, 44, THEME_LANTERN,   {4,0,5,3}, { 72, 110, 110, 48}, {38,44, 72,42}, 38, 80, 118, 48, 72, 14 },
    { "ABYSSAL SEA", "BENEATH BLACK TIDES   ", 502817u, 1,  9, 44, THEME_GHOSTMIST, {0,3,1,5}, { 88, 106, 104, 60}, {38,52, 74,44}, 46, 62, 120, 64, 78, 16 },
    { "SPRING MIST", "TEARS IN STILL WATER  ", 664120u, 7,  4, 46, THEME_MOSSRUIN,  {0,0,1,1}, { 68, 106, 110, 50}, {38,44, 74,44}, 42, 82, 120, 58, 74, 12 },
    { "AUTUMN MILL", "LAST SUN ON GOLDEN ASH", 227905u, 3,  2, 46, THEME_LANTERN,   {5,4,3,0}, { 70, 108, 108, 48}, {38,46, 70,42}, 42, 78, 116, 44, 70, 16 },
    { "HOLLOW WIND", "CURSED MOUNTAIN PASS  ", 774312u, 5,  0, 56, THEME_LANTERN,   {4,0,1,0}, { 74, 108, 112, 64}, {46,60, 84,56}, 50, 54, 116, 58, 74, 18 },
    { "OLD CARNVAL", "EMPTY TWILIGHT WALTZ  ",  93518u, 1,  7, 48, THEME_BLOODMOON, {2,2,2,4}, { 70, 106, 110, 52}, {38,44, 72,44}, 44, 80, 118, 46, 74, 18 },
    { "LANTERN INN", "DYING HEARTH AT DUSK  ", 881203u, 3, 11, 44, THEME_LANTERN,   {0,4,5,3}, { 72, 108, 110, 52}, {38,44, 70,42}, 40, 78, 118, 44, 70, 16 },
    { "MOSSY GROVE", "QUIET WOODLAND VIGIL  ", 440911u, 1,  5, 46, THEME_MOSSRUIN,  {5,0,3,1}, { 70, 106, 110, 52}, {40,46, 72,44}, 44, 76, 116, 48, 70, 16 },
    { "MISTY SHORE", "DISTANT OCEAN CHIMES  ", 159607u, 7,  4, 42, THEME_GHOSTMIST, {0,3,0,1}, { 72, 108, 108, 54}, {38,44, 72,44}, 38, 74, 122, 58, 76, 14 },
    { "LAST BELLS ", "THE KNIGHT'S FAREWELL ", 992041u, 8,  2, 38, THEME_BLOODMOON, {2,0,2,0}, { 74, 110, 110, 52}, {36,42, 68,40}, 36, 86, 124, 54, 78, 14 },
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
    uint8_t  hold_latch;             /* 1 = note/drone hold latch */

    /* Customizable Generative Controls (0..100) */
    uint8_t  density;                /* event trigger probability */
    uint8_t  deja_vu;                /* 0 = infinite wander, 100 = locked motif */
    uint8_t  drift;                  /* harmonic / octave wander amount */
    uint8_t  evolve;                 /* Director long-form arc depth (0..100) */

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

    /* Runtime Clock & Harmonic Arc */
    uint32_t sample_acc;
    uint32_t step_samples;
    uint32_t tick_count;
    uint32_t rng;                    /* live stepping PRNG seeded from seed */
    uint8_t  chord_slot;             /* 0..3 progression index */
    uint8_t  director_phase;         /* 0..3 (WISTFUL/GRIEF/FADING/ENDINGS) */
    uint8_t  cur_chord_root;         /* current harmonic root MIDI */
    uint8_t  gen_prev_shade[3];
    uint8_t  gen_shade_gate;
    uint8_t  gen_prev_bell;
    uint8_t  gen_bell_gate;
    uint32_t held_keys;              /* live physical key mask */
    uint32_t latched_keys;           /* keys held via LFO latch */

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

/* Gently darkens Major 3rds/6ths/7ths during Day 3 & The Final Hour so bittersweet melodies dissolve in grief! */
static uint8_t gen_apply_melancholy_semitone(uint8_t scale, uint8_t root, uint8_t midi, uint8_t phase)
{
    const ambient_scale_t *sc = &AMBIENT_SCALES[scale % SCALE_COUNT];
    if (!sc->bright_family || phase < 4u) return midi;
    uint32_t pc = ((uint32_t)midi + 12u - (uint32_t)(root % 12u)) % 12u;
    /* Phase 4 (Dawn 3): lower major 6th & 7th for nostalgic modal ache;
     * Phase 5-6 (Dusk 3 & Final Hour): also lower major 3rd -> minor 3rd (grieving minor close!) */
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

/* Build a haunting, somber 3-note voicing in the cello/choir register (never bright/poppy!) */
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
    /* Intimate grieving close voicing: Root, close 3rd (b3 ache), and hollow 5th */
    out[0] = snapped;
    out[1] = (uint8_t)clamp_i32((int32_t)snapped + s2, 24, 96);
    out[2] = (uint8_t)clamp_i32((int32_t)snapped + s3, 24, 96);
}

static void gen_update_tempo(gen_engine_t *g)
{
    /* Spacious ambient pulse — slows gradually from Dawn 1 (104%) down to hushed Final Hour (72%)! */
    static const uint8_t PHASE_BPM_PCT[CYCLE_PHASE_COUNT] = { 104, 100, 96, 91, 86, 80, 72 };
    uint32_t base_bpm = g->bpm < 32u ? 32u : (g->bpm > 130u ? 130u : g->bpm);
    uint32_t eff_bpm = (base_bpm * PHASE_BPM_PCT[g->cycle_phase % CYCLE_PHASE_COUNT]) / 100u;
    if (eff_bpm < 24u) eff_bpm = 24u;
    if (eff_bpm > 136u) eff_bpm = 136u;
    /* Spacious ambient beat (~50 s/beat * 60 = ~1.0-1.6 s per tick — zero rushed techno grid!) */
    g->step_samples = (NOCT_SAMPLE_RATE * 54u) / eff_bpm;
}

/* ---- Deterministic Seed World Builder (Music + Procedural Landscape!) ---- */
static void gen_rebuild_from_seed(gen_engine_t *g, uint32_t new_seed)
{
    g->seed = new_seed % 1000000u;
    g->rng  = gen_hash(g->seed, 0x11u) | 1u;

    /* 4 Coprime / Unequal Polyrhythmic Loop Lengths so layers phase organically */
    static const uint8_t L_DRONE[4] = { 12, 14, 15, 16 };
    static const uint8_t L_SHADE[4] = {  9, 11, 13, 15 };
    static const uint8_t L_BELLS[4] = {  7, 10, 11, 13 };
    static const uint8_t L_ATMOS[4] = { 11, 13, 14, 16 };
    uint32_t h0 = gen_hash(g->seed, 1u);
    g->loop_len[LAY_DRONE] = L_DRONE[h0 & 3u];
    g->loop_len[LAY_SHADE] = L_SHADE[(h0 >> 2) & 3u];
    g->loop_len[LAY_BELLS] = L_BELLS[(h0 >> 4) & 3u];
    g->loop_len[LAY_ATMOS] = L_ATMOS[(h0 >> 6) & 3u];

    /* Seeded 16-step generative gate masks (sparse, contemplative, never rushed!) */
    uint32_t i, l;
    for (l = 0; l < LAY_COUNT; l++) {
        uint16_t m = 1u; /* Beat 0 always anchored! */
        uint32_t hl = gen_hash(g->seed, 10u + l);
        uint32_t thresh = (l == LAY_DRONE) ? 3u :
                          ((l == LAY_SHADE) ? 5u :
                          ((l == LAY_BELLS) ? 6u : 4u));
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

    /* Seeded Shift-Register Melodic Memory (tender stepwise & sighing descending motifs) */
    uint8_t sc_cnt = AMBIENT_SCALES[g->scale % SCALE_COUNT].count;
    uint32_t deg = 0;
    for (i = 0; i < MAX_LOOP_STEPS; i++) {
        uint32_t hr = gen_hash(g->seed, 40u + i);
        if (i == 0u) {
            deg = 0;
        } else {
            int32_t step = (int32_t)(hr % 5u) - 2; /* -2..+2 stepwise sighing melody */
            int32_t nd = (int32_t)deg + step;
            if (nd < 0) nd += (int32_t)sc_cnt;
            deg = (uint32_t)(nd % (int32_t)sc_cnt);
        }
        g->turing_deg[i] = (uint8_t)deg;
        g->turing_oct[i] = ((hr >> 8) & 7u) == 0u ? 1 : (((hr >> 12) & 7u) == 0u ? -1 : 0);
    }

    /* Seeded Procedural Landscape Geometry (Moon X/Y is owned by 7-Phase Cycle!) */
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
    /* Keep the Knight's standing cliff ridge (left-center x~6..11) clear & dramatic */
    g->mtn_mid[7] = 28; g->mtn_mid[8] = 31; g->mtn_mid[9] = 30; g->mtn_mid[10] = 24;

    g->chord_slot     = 0;
    g->director_phase = 0;
    g->cur_chord_root = (uint8_t)(36u + (g->root % 12u));
    gen_update_tempo(g);
}

/* Load one of the 12 curated Realms into both gen_engine & synth (never resets 7-Phase cycle!) */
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
    g->drift   = 38;
    g->evolve  = 58;

    static const uint8_t CLEAN_TIMBRE[LAY_COUNT] = { 30, 38, 34, 36 };
    static const uint8_t AMBIENT_ATK[LAY_COUNT]  = { 104, 108,  10, 72 };
    static const uint8_t AMBIENT_DEC[LAY_COUNT]  = { 118, 120, 112, 92 };
    for (l = 0; l < LAY_COUNT; l++) {
        s->lay[l].engine = rm->engines[l];
        s->lay[l].level  = rm->levels[l];
        s->lay[l].cutoff = rm->cutoffs[l];
        s->lay[l].timbre = CLEAN_TIMBRE[l];
        s->lay[l].attack = AMBIENT_ATK[l];
        s->lay[l].decay  = AMBIENT_DEC[l];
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
    g->sample_acc = g->step_samples; /* Bloom immediately! */

    /* Bloom the realm immediately with silky DRONE foundation AND somber cello-register SHADE cloud */
    synth_release_owner(s, VOICE_OWNER_GEN);
    synth_note_on_ex(s, LAY_DRONE, (uint8_t)(48u + g->root), 96, VOICE_OWNER_GEN);
    {
        uint8_t tri[3];
        uint32_t c;
        gen_build_dark_voicing(g->scale, g->root, (uint8_t)(48u + g->root), tri);
        for (c = 0; c < 3u; c++) {
            uint8_t n = gen_apply_melancholy_semitone(g->scale, g->root, tri[c], g->cycle_phase);
            g->gen_prev_shade[c] = n;
            synth_note_on_ex(s, LAY_SHADE, n, (uint8_t)(82u + c * 4u), VOICE_OWNER_GEN);
        }
        g->gen_shade_gate = 7u;
    }
}

/* Roll a fresh 6-digit seed while keeping user's chosen sound engines & current 7-Phase position */
static uint32_t gen_roll_seed(gen_engine_t *g, synth_t *s, uint32_t entropy_ms)
{
    uint32_t ns = gen_hash(g->seed ^ entropy_ms, g->tick_count + 73u) % 1000000u;
    if (ns == g->seed) ns = (ns + 13719u) % 1000000u;
    g->root = (uint8_t)(gen_hash(ns, 301u) % 12u);
    gen_rebuild_from_seed(g, ns);
    if (g->playing) {
        synth_note_on_ex(s, LAY_DRONE, (uint8_t)(36u + g->root), 100, VOICE_OWNER_GEN);
    }
    return ns;
}

/* Elastic Anchor-Bounded Mutate: gently shifts 1-2 gates & memory notes without losing the world */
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

/* Seamless Musical Rebirth: Final Hour shimmer tail melts directly into Dawn of the First Day!
 * Reverb & delay tails are intentionally PRESERVED so the golden wash carries the dawn chord! */
static void gen_on_dawn_rebirth(gen_engine_t *g, synth_t *s)
{
    g->cycle_phase          = 0u;
    g->culmination          = 0u;
    g->culm_toll_stage      = 0u;
    g->chord_slot           = 0u;
    g->director_phase       = 0u;
    s->culmination_shimmer  = 0u;
    s->moon_wow             = 6u;
    s->evolve_dark          = -2;
    s->evolve_space         = 12; /* lingers softly while the final shimmer decays */
    gen_update_tempo(g);

    if (!g->playing) return;

    /* Softly release Final Hour dark voices and bloom a tender Day 1 chord + solitary Dawn chime */
    synth_release_owner(s, VOICE_OWNER_GEN);
    uint8_t tonic = (uint8_t)(48u + (g->root % 12u));
    g->cur_chord_root = tonic;
    if (!s->lay[LAY_DRONE].mute) {
        synth_note_on_ex(s, LAY_DRONE, tonic, 92u, VOICE_OWNER_GEN);
    }
    if (!s->lay[LAY_SHADE].mute) {
        uint8_t tri[3];
        uint32_t c;
        gen_build_dark_voicing(g->scale, g->root, tonic, tri);
        for (c = 0; c < 3u; c++) {
            g->gen_prev_shade[c] = tri[c];
            synth_note_on_ex(s, LAY_SHADE, tri[c], (uint8_t)(80u + c * 4u), VOICE_OWNER_GEN);
        }
        g->gen_shade_gate = 8u;
    }
    if (!s->lay[LAY_BELLS].mute) {
        /* Single haunting morning bell (fifth above octave) ringing through the lifting golden haze */
        uint8_t dawn_bell = (uint8_t)clamp_i32(60 + (int32_t)(g->root % 12u) + 7, 48, 88);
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

    /* 7-Phase Escalating Nostalgic Grief Arc:
     * Dawn 1 (0): hushed aching nostalgia -> Dusk 3 (5): deep sorrow -> Final Hour (6): solemn farewell! */
    uint8_t ph = g->cycle_phase % CYCLE_PHASE_COUNT;
    static const int8_t  PHASE_DARK[CYCLE_PHASE_COUNT]  = {  -4,  -8, -12, -16, -21, -26, -32 };
    static const int8_t  PHASE_SPACE[CYCLE_PHASE_COUNT] = {   4,   8,  12,  16,  20,  25,  32 };
    static const uint8_t PHASE_WOW[CYCLE_PHASE_COUNT]   = {   6,  10,  14,  20,  26,  32,  40 };

    int32_t ev_dark = PHASE_DARK[ph];
    int32_t ev_spc  = PHASE_SPACE[ph];
    if (g->evolve > 0u) {
        uint32_t arc_ph = (g->tick_count << 24); /* glacial breathing sine arc */
        int32_t sw = dsp_sin(arc_ph); /* -32767..32767 */
        int32_t ev = (int32_t)g->evolve;
        ev_dark += (mul_q15(sw, ev * 48)) >> 8;
        ev_spc  += (mul_q15(-sw, ev * 36)) >> 8;
    }

    /* Final Moment Culmination Crescendo: opens darkness into blinding golden shimmer before Dawn 1! */
    int32_t culm = (ph == 6u) ? (int32_t)g->culmination : 0;
    if (culm > 0) {
        ev_dark += (culm * 42) >> 7; /* melts smoothly from -32 darkness up to +10 sunrise clarity */
        ev_spc  += (culm * 16) >> 7; /* swells cathedral tail into enveloping golden radiance */
    }
    s->evolve_dark         = (int8_t)clamp_i32(ev_dark, -46, 18);
    s->evolve_space        = (int8_t)clamp_i32(ev_spc,  -16, 44);
    s->moon_wow            = (uint8_t)clamp_i32((int32_t)PHASE_WOW[ph] - ((culm * 28) >> 7), 4, 40);
    s->culmination_shimmer = (uint8_t)culm;
    g->director_phase      = (uint8_t)(ph < 2u ? 0u : (ph < 4u ? 1u : (ph < 6u ? 2u : 3u)));

    /* Nostalgic Grief Harmonic Progressions (always rooted in minor sorrow with fleeting warm memory!):
     * Dawn/Dusk 1: i -> bVI -> bIII -> v  (sadness carrying a tender flicker of warm memory!)
     * Dawn/Dusk 2: i -> bVI -> iv -> v    (the warm memory fades into heavier grief)
     * Dawn/Dusk 3: i -> iv  -> bVI -> v   (deep lament)
     * Final Hour : i -> bVI -> i -> v     (motionless hushed farewell pedal!) */
    static const int8_t PROG_DAY1[4]  = { 0, 5, 2, 4 };
    static const int8_t PROG_DAY2[4]  = { 0, 5, 3, 4 };
    static const int8_t PROG_DARK[4]  = { 0, 3, 5, 4 };
    static const int8_t PROG_FINAL[4] = { 0, 5, 0, 4 };
    const int8_t *prog = (ph >= 6u) ? PROG_FINAL :
                         ((ph >= 4u) ? PROG_DARK : (ph < 2u ? PROG_DAY1 : PROG_DAY2));

    /* During the peak culmination (culm > 72), hold pure radiant tonic serenity instead of busy notes */
    if (culm > 72) {
        if (!s->lay[LAY_SHADE].mute && g->gen_shade_gate == 0u) {
            uint8_t tri[3];
            uint32_t c;
            gen_build_dark_voicing(g->scale, g->root, (uint8_t)(48u + (g->root % 12u)), tri);
            for (c = 0; c < 3u; c++) {
                g->gen_prev_shade[c] = tri[c];
                synth_note_on_ex(s, LAY_SHADE, tri[c], 84u, VOICE_OWNER_GEN);
            }
            g->gen_shade_gate = 6u;
        }
        return;
    }

    /* 1. DRONE Loop: glacial harmonic gravity shifts */
    {
        uint8_t st = g->loop_step[LAY_DRONE];
        if ((g->gate_mask[LAY_DRONE] & (1u << st)) && !s->lay[LAY_DRONE].mute) {
            g->rng = gen_hash(g->rng, g->tick_count + 1u);
            if ((g->rng % 100u) < (uint32_t)(28u + (g->drift >> 1))) {
                g->chord_slot = (uint8_t)((g->chord_slot + 1u) & 3u);
            }
            uint8_t dnote = gen_degree_to_midi(g->scale, g->root, 4u, prog[g->chord_slot]);
            dnote = gen_apply_melancholy_semitone(g->scale, g->root, dnote, ph);
            if (dnote > 54u) dnote -= 12u;
            g->cur_chord_root = dnote;
            synth_note_on_ex(s, LAY_DRONE, dnote, (ph >= 6u) ? 88u : 96u, VOICE_OWNER_GEN);
        }
    }

    /* 2. SHADE Loop: 3-voice somber cello/choir pad swells in the warm mid-low register */
    {
        uint8_t st = g->loop_step[LAY_SHADE];
        if ((g->gate_mask[LAY_SHADE] & (1u << st)) && !s->lay[LAY_SHADE].mute) {
            g->rng = gen_hash(g->rng, g->tick_count + 2u);
            if (st == 0u || (g->rng % 100u) < (uint32_t)(g->density + 20u)) {
                uint8_t base = gen_degree_to_midi(g->scale, g->root, 4u, prog[g->chord_slot]);
                if (base > 57u) base -= 12u; /* keep SHADE in mournful mid-low cello register (MIDI 46..57)! */
                uint8_t tri[3];
                gen_build_dark_voicing(g->scale, g->root, base, tri);
                uint32_t c;
                uint8_t vel_base = (ph >= 6u) ? 76u : 82u;
                for (c = 0; c < 3u; c++) {
                    if (g->gen_prev_shade[c])
                        synth_note_off_ex(s, LAY_SHADE, g->gen_prev_shade[c], VOICE_OWNER_GEN);
                    uint8_t n = gen_apply_melancholy_semitone(g->scale, g->root, tri[c], ph);
                    g->gen_prev_shade[c] = n;
                    synth_note_on_ex(s, LAY_SHADE, n, (uint8_t)(vel_base + c * 5u), VOICE_OWNER_GEN);
                }
                g->gen_shade_gate = 7u + (uint8_t)(g->rng & 3u); /* long overlapping breath */
            }
        }
    }

    /* 3. BELLS Loop: Sparse, lingering music-box / harp farewell notes (never busy!) */
    {
        uint8_t st = g->loop_step[LAY_BELLS];
        if ((g->gate_mask[LAY_BELLS] & (1u << st)) && !s->lay[LAY_BELLS].mute) {
            g->rng = gen_hash(g->rng, g->tick_count + 3u);
            /* Natural spacious thinning toward The Final Hour so each lone chime hangs in silence */
            int32_t bell_prob = (int32_t)g->density + 16 - (int32_t)ph * 4;
            if (bell_prob < 24) bell_prob = 24;
            if (st == 0u || (g->rng % 100u) < (uint32_t)bell_prob) {
                uint8_t sc_cnt = AMBIENT_SCALES[g->scale % SCALE_COUNT].count;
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
                if (ph >= 5u && oct > 4 && (st & 1u) == 1u) oct--;
                uint8_t bnote = gen_degree_to_midi(g->scale, g->root, (uint8_t)oct, g->turing_deg[st]);
                bnote = gen_apply_melancholy_semitone(g->scale, g->root, bnote, ph);
                if (g->gen_prev_bell) synth_note_off_ex(s, LAY_BELLS, g->gen_prev_bell, VOICE_OWNER_GEN);
                g->gen_prev_bell = bnote;
                g->gen_bell_gate = (ph >= 4u) ? 5u : 4u;
                uint8_t bvel = (ph >= 6u) ? (uint8_t)(72u + (g->rng & 19u)) : (uint8_t)(82u + (g->rng & 25u));
                synth_note_on_ex(s, LAY_BELLS, bnote, bvel, VOICE_OWNER_GEN);
            }
        }
    }

    /* 4. ATMOS Loop: occasional distant abyssal sonar / cold gust punctuation */
    {
        uint8_t st = g->loop_step[LAY_ATMOS];
        if ((g->gate_mask[LAY_ATMOS] & (1u << st)) && !s->lay[LAY_ATMOS].mute) {
            g->rng = gen_hash(g->rng, g->tick_count + 4u);
            if ((g->rng % 100u) < 38u) {
                s->atmos.sonar_ph   = 0;
                s->atmos.sonar_env  = 20000;
                s->atmos.drop_env_l = 15000;
            }
        }
    }

    /* Advance all 4 Unequal Coprime Loops AFTER evaluating the current step */
    uint32_t l;
    for (l = 0; l < LAY_COUNT; l++) {
        uint8_t len = g->loop_len[l] < 3u ? 3u : (g->loop_len[l] > MAX_LOOP_STEPS ? MAX_LOOP_STEPS : g->loop_len[l]);
        g->loop_step[l] = (uint8_t)((g->loop_step[l] + 1u) % len);
    }
}
