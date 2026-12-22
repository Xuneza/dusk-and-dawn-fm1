/* SPDX-License-Identifier: MPL-2.0
 * Dusk & Dawn v2.2.0 — Dual-Bank Power-Loss-Safe Flash Storage (Magic DND4 / v4)
 *
 * Persists full customized World Seed, Realm, Scale, Root, all 4 Layers (24 engines,
 * cutoff/timbre/env/LFO/send/level/oct/mute), per-layer Global Instrument Frequencies,
 * loop lengths & step gates, Turing register, full Cathedral Verb & Tape FX rack,
 * Visual Atmosphere Theme, and LED Preset across flash sectors 0xFC000 / 0xFD000
 * (supports both Puya P25Q80 0x856014 & UC25HQ80 0xB36014).
 */
#pragma once
#include <stdint.h>
#include "nocturne_config.h"
#include "synth.h"
#include "gen_engine.h"

#define STORE_BANK0_OFF  0xFC000u
#define STORE_BANK1_OFF  0xFD000u
#define STORE_MAGIC      0x34444E44u /* "DND4" */
#define STORE_VERSION    4u

/* Platform flash hooks provided by nocturne.c (target) or host_sim.c (host test) */
static int plat_flash_ok(void);
static int plat_flash_read(uint32_t off, void *dst, uint32_t n);
static int plat_flash_erase4k(uint32_t off);
static int plat_flash_write(uint32_t off, const void *src, uint32_t n);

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
    uint8_t  scale_lock;
    uint8_t  motif_lock;
    uint8_t  auto_play;
    uint8_t  theme;
    uint8_t  led_mode;
    uint8_t  reserved[3];

    uint8_t  lay_freq[LAY_COUNT];
    uint8_t  loop_len[LAY_COUNT];
    uint16_t gate_mask[LAY_COUNT];
    uint8_t  turing_deg[MAX_LOOP_STEPS];
    int8_t   turing_oct[MAX_LOOP_STEPS];

    /* Sound Engine & Master FX Rack */
    layer_params_t lay[LAY_COUNT];
    fx_params_t    fx;

    uint32_t crc32;
} dusk_save_t;

static uint32_t g_store_seq  = 0;
static uint8_t  g_store_bank = 0;
static dusk_save_t g_store_buf;
static dusk_save_t g_store_tmp;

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
                      uint8_t *out_led_mode, uint8_t *out_auto_play)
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
    g->realm      = best->realm % REALM_COUNT;
    g->scale      = best->scale % SCALE_COUNT;
    g->root       = best->root % 12u;
    g->bpm        = best->bpm < 32u ? 46u : (best->bpm > 130u ? 130u : best->bpm);
    g->density    = best->density > 100u ? 100u : best->density;
    g->deja_vu    = best->deja_vu > 100u ? 100u : best->deja_vu;
    g->drift      = best->drift   > 100u ? 100u : best->drift;
    g->evolve     = best->evolve  > 100u ? 100u : best->evolve;
    g->scale_lock = best->scale_lock ? 1u : 0u;
    g->motif_lock = best->motif_lock ? 1u : 0u;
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

    if (out_theme)     *out_theme     = best->theme % THEME_COUNT;
    if (out_led_mode)  *out_led_mode  = best->led_mode % LED_COUNT;
    if (out_auto_play) *out_auto_play = best->auto_play ? 1u : 0u;
    g->playing = best->auto_play ? 1u : 0u;
    if (g->playing && g->lay_freq[LAY_DRONE] > 0u) {
        synth_note_on_ex(sy, LAY_DRONE, (uint8_t)(48u + g->root), 94, VOICE_OWNER_GEN);
    }
    return 0;
}

static int store_save(const synth_t *sy, const gen_engine_t *g, uint8_t theme,
                      uint8_t led_mode, uint8_t auto_play)
{
    if (!plat_flash_ok()) return -1;
    uint32_t i;
    for (i = 0; i < sizeof(g_store_buf); i++) ((uint8_t *)&g_store_buf)[i] = 0;

    g_store_buf.magic      = STORE_MAGIC;
    g_store_buf.version    = STORE_VERSION;
    g_store_buf.seq_num    = g_store_seq + 1u;
    g_store_buf.seed       = g->seed;
    g_store_buf.realm      = g->realm;
    g_store_buf.scale      = g->scale;
    g_store_buf.root       = g->root;
    g_store_buf.bpm        = g->bpm;
    g_store_buf.density    = g->density;
    g_store_buf.deja_vu    = g->deja_vu;
    g_store_buf.drift      = g->drift;
    g_store_buf.evolve     = g->evolve;
    g_store_buf.scale_lock = g->scale_lock;
    g_store_buf.motif_lock = g->motif_lock;
    g_store_buf.auto_play  = auto_play;
    g_store_buf.theme      = theme;
    g_store_buf.led_mode   = led_mode;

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
