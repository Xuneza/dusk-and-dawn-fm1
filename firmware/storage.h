/* SPDX-License-Identifier: MPL-2.0
 * Dusk & Dawn v1.0.0 — Dual-Bank Power-Loss-Safe Flash Storage (Magic DND5 / v5)
 *
 * Persists full customized World Seed, Realm, Scale, Root, all 4 Layers (24 engines,
 * cutoff/timbre/env/LFO/send/level/oct/mute), per-layer Global Instrument Frequencies,
 * tight Ambient Generation controls, full 3-page FX rack, Visual Atmosphere Theme,
 * LED Preset, Boot Intro toggle, Time Pacing, and 6 Auto-Archived Past-Dawn Worlds
 * across flash sectors 0xFC000 / 0xFD000 (supports both P25Q80 & UC25HQ80).
 */
#pragma once
#include <stdint.h>
#include "nocturne_config.h"
#include "synth.h"
#include "gen_engine.h"

#define STORE_BANK0_OFF  0xFC000u
#define STORE_BANK1_OFF  0xFD000u
#define STORE_MAGIC      0x35444E44u /* "DND5" */
#define STORE_VERSION    5u

/* Platform flash hooks provided by nocturne.c (target) or host_sim.c (host test) */
static int plat_flash_ok(void);
static int plat_flash_read(uint32_t off, void *dst, uint32_t n);
static int plat_flash_erase4k(uint32_t off);
static int plat_flash_write(uint32_t off, const void *src, uint32_t n);

typedef struct {
    uint32_t seed;
    uint8_t  valid;
    uint8_t  realm;
    uint8_t  scale;
    uint8_t  root;
    uint8_t  bpm;
    uint8_t  lay_engine[LAY_COUNT];
    uint8_t  turing_deg[MAX_LOOP_STEPS];
    int8_t   turing_oct[MAX_LOOP_STEPS];
    uint8_t  pad[3];
} save_archive_t;

typedef struct {
    uint32_t magic;
    uint32_t version;
    uint32_t seq_num;

    /* World & Generative State */
    uint32_t seed;
    uint8_t  realm;
    uint8_t  scale;
    uint8_t  root;
    uint8_t  bpm;
    uint8_t  density;
    uint8_t  deja_vu;
    uint8_t  drift;
    uint8_t  evolve;
    uint8_t  pace;
    uint8_t  sustain_hold;
    uint8_t  spread;
    uint8_t  ghost;
    uint8_t  scale_lock;
    uint8_t  motif_lock;
    uint8_t  auto_play;
    uint8_t  theme;
    uint8_t  led_mode;
    uint8_t  intro_disabled;
    uint8_t  time_speed;
    uint8_t  archive_head;

    uint8_t  lay_freq[LAY_COUNT];
    uint8_t  loop_len[LAY_COUNT];
    uint16_t gate_mask[LAY_COUNT];
    uint8_t  turing_deg[MAX_LOOP_STEPS];
    int8_t   turing_oct[MAX_LOOP_STEPS];

    /* Sound Engine & Master FX Rack */
    layer_params_t lay[LAY_COUNT];
    fx_params_t    fx;

    /* Auto-Archived Past-Dawn Worlds (newest at (archive_head + N - 1) % N) */
    save_archive_t archive[SAVE_ARCHIVE_COUNT];

    uint32_t crc32;
} dusk_save_t;

static uint32_t       g_store_seq  = 0;
static uint8_t        g_store_bank = 0;
static dusk_save_t    g_store_buf;
static dusk_save_t    g_store_tmp;
static save_archive_t g_archive[SAVE_ARCHIVE_COUNT];
static uint8_t        g_archive_head = 0;

static void store_archive_clear(void)
{
    uint32_t i;
    for (i = 0; i < sizeof(g_archive); i++) ((uint8_t *)g_archive)[i] = 0;
    g_archive_head = 0;
}

static uint8_t store_archive_count(void)
{
    uint8_t n = 0;
    uint32_t i;
    for (i = 0; i < SAVE_ARCHIVE_COUNT; i++) {
        if (g_archive[i].valid) n++;
    }
    return n;
}

/* Return index into g_archive[] for display slot 0..SAVE_ARCHIVE_COUNT-1 (0 = most recent) */
static uint8_t store_archive_slot_idx(uint8_t disp_slot)
{
    int32_t idx = (int32_t)g_archive_head - 1 - (int32_t)(disp_slot % SAVE_ARCHIVE_COUNT);
    while (idx < 0) idx += (int32_t)SAVE_ARCHIVE_COUNT;
    return (uint8_t)(idx % (int32_t)SAVE_ARCHIVE_COUNT);
}

/* Snapshot current world + motif sequence into the Save Archive ring buffer */
static void store_archive_push(const synth_t *sy, const gen_engine_t *g)
{
    save_archive_t *a = &g_archive[g_archive_head % SAVE_ARCHIVE_COUNT];
    uint32_t i;
    a->valid = 1u;
    a->seed  = g->seed;
    a->realm = g->realm % REALM_COUNT;
    a->scale = g->scale % SCALE_COUNT;
    a->root  = g->root % 12u;
    a->bpm   = g->bpm;
    for (i = 0; i < LAY_COUNT; i++) a->lay_engine[i] = sy->lay[i].engine % ENGINES_PER_LAYER;
    for (i = 0; i < MAX_LOOP_STEPS; i++) {
        a->turing_deg[i] = g->turing_deg[i];
        a->turing_oct[i] = g->turing_oct[i];
    }
    g_archive_head = (uint8_t)((g_archive_head + 1u) % SAVE_ARCHIVE_COUNT);
}

/* Recall an archived past-dawn world by display slot (0 = newest) */
static int store_archive_load(uint8_t disp_slot, synth_t *sy, gen_engine_t *g, uint8_t *out_theme)
{
    const save_archive_t *a = &g_archive[store_archive_slot_idx(disp_slot)];
    if (!a->valid) return -1;
    uint32_t i;
    gen_apply_realm(g, sy, a->realm % REALM_COUNT, out_theme);
    g->scale = a->scale % SCALE_COUNT;
    g->root  = a->root % 12u;
    g->bpm   = a->bpm < 32u ? 46u : (a->bpm > 84u ? 84u : a->bpm);
    gen_rebuild_from_seed(g, a->seed);
    uint8_t sc_cnt = AMBIENT_SCALES[g->scale].count;
    for (i = 0; i < LAY_COUNT; i++) {
        sy->lay[i].engine = a->lay_engine[i] % ENGINES_PER_LAYER;
    }
    for (i = 0; i < MAX_LOOP_STEPS; i++) {
        g->turing_deg[i] = a->turing_deg[i] % sc_cnt;
        g->turing_oct[i] = a->turing_oct[i] < -1 ? -1 : (a->turing_oct[i] > 1 ? 1 : a->turing_oct[i]);
    }
    gen_sync_synth_dna(g, sy);
    gen_update_tempo(g);
    return 0;
}

static uint32_t store_crc32(const void *data, uint32_t len)
{
    const uint8_t *p = (const uint8_t *)data;
    uint32_t crc = 0xFFFFFFFFu, i, b;
    for (i = 0; i < len; i++) {
        crc ^= (uint32_t)p[i];
        for (b = 0; b < 8u; b++) {
            uint32_t mask = (uint32_t)-(int32_t)(crc & 1u);
            crc = (crc >> 1) ^ (0xEDB88320u & mask);
        }
    }
    return ~crc;
}

static int store_valid(const dusk_save_t *st)
{
    if (st->magic != STORE_MAGIC || st->version != STORE_VERSION) return 0;
    uint32_t expected = store_crc32(st, (uint32_t)(sizeof(*st) - sizeof(st->crc32)));
    return (expected == st->crc32);
}

static int store_load(synth_t *sy, gen_engine_t *g, uint8_t *out_theme,
                      uint8_t *out_led_mode, uint8_t *out_auto_play,
                      uint8_t *out_intro_disabled, uint8_t *out_time_speed)
{
    if (!plat_flash_ok()) return -1;
    int v0 = (plat_flash_read(STORE_BANK0_OFF, &g_store_buf, (uint32_t)sizeof(g_store_buf)) == 0) && store_valid(&g_store_buf);
    int v1 = (plat_flash_read(STORE_BANK1_OFF, &g_store_tmp, (uint32_t)sizeof(g_store_tmp)) == 0) && store_valid(&g_store_tmp);
    if (!v0 && !v1) return -2;

    const dusk_save_t *best;
    if (v0 && v1) {
        if (g_store_tmp.seq_num > g_store_buf.seq_num) { best = &g_store_tmp; g_store_bank = 1; }
        else                                           { best = &g_store_buf; g_store_bank = 0; }
    } else if (v1) {
        best = &g_store_tmp; g_store_bank = 1;
    } else {
        best = &g_store_buf; g_store_bank = 0;
    }

    g_store_seq = best->seq_num;

    /* Rebuild landscape & Seed DNA from saved seed first, then restore custom edits on top! */
    g->realm        = best->realm % REALM_COUNT;
    g->scale        = best->scale % SCALE_COUNT;
    g->root         = best->root % 12u;
    g->bpm          = best->bpm < 32u ? 46u : (best->bpm > 84u ? 84u : best->bpm);
    g->density      = best->density > 100u ? 100u : best->density;
    g->deja_vu      = best->deja_vu > 100u ? 100u : best->deja_vu;
    g->drift        = best->drift   > 100u ? 100u : best->drift;
    g->evolve       = best->evolve  > 100u ? 100u : best->evolve;
    g->pace         = best->pace    > 100u ? 100u : best->pace;
    g->sustain_hold = best->sustain_hold > 100u ? 100u : best->sustain_hold;
    g->spread       = best->spread  > 100u ? 100u : best->spread;
    g->ghost        = best->ghost   > 100u ? 100u : best->ghost;
    g->scale_lock   = best->scale_lock ? 1u : 0u;
    g->motif_lock   = best->motif_lock ? 1u : 0u;
    gen_rebuild_from_seed(g, best->seed);

    uint32_t i;
    for (i = 0; i < LAY_COUNT; i++) {
        g->lay_freq[i]  = best->lay_freq[i] > 100u ? 100u : best->lay_freq[i];
        g->loop_len[i]  = best->loop_len[i] < 3u ? 7u : (best->loop_len[i] > MAX_LOOP_STEPS ? MAX_LOOP_STEPS : best->loop_len[i]);
        g->gate_mask[i] = best->gate_mask[i];
        sy->lay[i]      = best->lay[i];
        sy->lay[i].engine %= ENGINES_PER_LAYER;
    }
    for (i = 0; i < MAX_LOOP_STEPS; i++) {
        g->turing_deg[i] = best->turing_deg[i] % AMBIENT_SCALES[g->scale].count;
        g->turing_oct[i] = best->turing_oct[i] < -1 ? -1 : (best->turing_oct[i] > 1 ? 1 : best->turing_oct[i]);
    }
    sy->fx = best->fx;
    sy->fx.perf_flags = 0; /* Never boot stuck in momentary perf FX */
    gen_sync_synth_dna(g, sy);

    /* Restore auto-archived past-dawn worlds */
    g_archive_head = best->archive_head % SAVE_ARCHIVE_COUNT;
    for (i = 0; i < SAVE_ARCHIVE_COUNT; i++) g_archive[i] = best->archive[i];

    if (out_theme)          *out_theme          = best->theme % THEME_COUNT;
    if (out_led_mode)       *out_led_mode       = best->led_mode % LED_COUNT;
    if (out_auto_play)      *out_auto_play      = best->auto_play ? 1u : 0u;
    if (out_intro_disabled) *out_intro_disabled = best->intro_disabled ? 1u : 0u;
    if (out_time_speed)     *out_time_speed     = best->time_speed % TIME_SPEED_COUNT;
    g->playing = best->auto_play ? 1u : 0u;
    return 0;
}

static int store_save(const synth_t *sy, const gen_engine_t *g, uint8_t theme,
                      uint8_t led_mode, uint8_t auto_play,
                      uint8_t intro_disabled, uint8_t time_speed)
{
    if (!plat_flash_ok()) return -1;
    uint32_t i;
    for (i = 0; i < sizeof(g_store_buf); i++) ((uint8_t *)&g_store_buf)[i] = 0;

    g_store_buf.magic          = STORE_MAGIC;
    g_store_buf.version        = STORE_VERSION;
    g_store_buf.seq_num        = g_store_seq + 1u;
    g_store_buf.seed           = g->seed;
    g_store_buf.realm          = g->realm;
    g_store_buf.scale          = g->scale;
    g_store_buf.root           = g->root;
    g_store_buf.bpm            = g->bpm;
    g_store_buf.density        = g->density;
    g_store_buf.deja_vu        = g->deja_vu;
    g_store_buf.drift          = g->drift;
    g_store_buf.evolve         = g->evolve;
    g_store_buf.pace           = g->pace;
    g_store_buf.sustain_hold   = g->sustain_hold;
    g_store_buf.spread         = g->spread;
    g_store_buf.ghost          = g->ghost;
    g_store_buf.scale_lock     = g->scale_lock;
    g_store_buf.motif_lock     = g->motif_lock;
    g_store_buf.auto_play      = auto_play;
    g_store_buf.theme          = theme;
    g_store_buf.led_mode       = led_mode;
    g_store_buf.intro_disabled = intro_disabled ? 1u : 0u;
    g_store_buf.time_speed     = time_speed % TIME_SPEED_COUNT;
    g_store_buf.archive_head   = g_archive_head % SAVE_ARCHIVE_COUNT;

    for (i = 0; i < LAY_COUNT; i++) {
        g_store_buf.lay_freq[i]  = g->lay_freq[i];
        g_store_buf.loop_len[i]  = g->loop_len[i];
        g_store_buf.gate_mask[i] = g->gate_mask[i];
        g_store_buf.lay[i]       = sy->lay[i];
    }
    for (i = 0; i < MAX_LOOP_STEPS; i++) {
        g_store_buf.turing_deg[i] = g->turing_deg[i];
        g_store_buf.turing_oct[i] = g->turing_oct[i];
    }
    for (i = 0; i < SAVE_ARCHIVE_COUNT; i++) g_store_buf.archive[i] = g_archive[i];

    g_store_buf.fx            = sy->fx;
    g_store_buf.fx.perf_flags = 0;
    g_store_buf.crc32         = store_crc32(&g_store_buf, (uint32_t)(sizeof(g_store_buf) - sizeof(g_store_buf.crc32)));

    uint8_t  next_bank = g_store_bank ^ 1u;
    uint32_t off       = next_bank ? STORE_BANK1_OFF : STORE_BANK0_OFF;

    if (plat_flash_erase4k(off) != 0) return -2;
    if (plat_flash_write(off, &g_store_buf, (uint32_t)sizeof(g_store_buf)) != 0) return -3;
    if (plat_flash_read(off, &g_store_tmp, (uint32_t)sizeof(g_store_tmp)) != 0) return -4;
    if (!store_valid(&g_store_tmp) || g_store_tmp.seq_num != g_store_buf.seq_num) return -5;

    g_store_seq  = g_store_buf.seq_num;
    g_store_bank = next_bank;
    return 0;
}
