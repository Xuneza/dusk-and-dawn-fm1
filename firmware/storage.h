/* SPDX-License-Identifier: MPL-2.0
 * NOCTURNE-1 Persistent Flash Storage (Dual-Bank Wear-Leveled + CRC32)
 *
 * Flash Map:
 *   0x000FC000 .. 0x000FCFFF  Bank 0 (4 KiB sector)
 *   0x000FD000 .. 0x000FDFFF  Bank 1 (4 KiB sector)
 *
 * Supports BOTH M-VAVE FM-1 1 MiB NOR flash chips:
 *   - Puya P25Q80  (JEDEC ID 0x856014) — original FM-1 units
 *   - UC25HQ80     (JEDEC ID 0xB36014) — autumn 2026+ FM-1 units
 *
 * Dual-bank ping-pong writes ensure power loss mid-erase or mid-program never
 * corrupts the previous saved state.
 */
#pragma once
#include <stdint.h>
#include "nocturne_config.h"
#include "synth.h"
#include "sequencer.h"
#include "coach.h"

#define STORE_BANK0_OFF 0x000FC000u
#define STORE_BANK1_OFF 0x000FD000u
#define STORE_MAGIC     0x3154434Eu /* "NCT1" */
#define STORE_VERSION   1u

typedef struct {
    uint32_t       magic;
    uint32_t       version;
    uint32_t       seq_num;
    uint32_t       crc32;
    uint8_t        cur_pat;
    uint8_t        scale_lock;
    uint8_t        chord_assist;
    uint8_t        swing;
    uint8_t        delay_fb;
    uint8_t        delay_div;
    uint8_t        tape_drive;
    uint8_t        reserved;
    uint8_t        coach_stars[COACH_LESSONS];
    track_params_t trk[TRK_COUNT];
    pattern_t      pat[PATTERN_COUNT];
} nocturne_save_t;

static uint32_t store_crc32(const uint8_t *data, uint32_t len)
{
    uint32_t crc = 0xFFFFFFFFu, i, b;
    for (i = 0; i < len; i++) {
        crc ^= data[i];
        for (b = 0; b < 8u; b++)
            crc = (crc & 1u) ? ((crc >> 1) ^ 0xEDB88320u) : (crc >> 1);
    }
    return ~crc;
}

static uint32_t store_compute_crc(const nocturne_save_t *sv)
{
    /* CRC covers everything after the 16-byte header (magic, version, seq_num, crc32) */
    const uint8_t *p = (const uint8_t *)sv;
    return store_crc32(p + 16u, (uint32_t)(sizeof(*sv) - 16u));
}

static int store_valid(const nocturne_save_t *sv)
{
    return sv->magic == STORE_MAGIC &&
           sv->version == STORE_VERSION &&
           sv->crc32 == store_compute_crc(sv);
}

/* Platform flash hooks supplied by nocturne.c (hardware) or host_sim.c (host tests) */
static int plat_flash_ok(void);
static int plat_flash_read(uint32_t off, void *dst, uint32_t n);
static int plat_flash_erase4k(uint32_t off);
static int plat_flash_write(uint32_t off, const void *src, uint32_t n);

static uint32_t g_store_seq  = 0;
static uint8_t  g_store_bank = 0;
static nocturne_save_t g_store_buf; /* kept in RAM (required by fm1_flash.h FL_RAM_OK!) */

static int store_load(synth_t *sy, sequencer_t *sq, coach_t *co)
{
    if (!plat_flash_ok()) return -1;

    nocturne_save_t *b0 = &g_store_buf;
    int v0 = 0, v1 = 0;
    uint32_t seq0 = 0, seq1 = 0;

    if (plat_flash_read(STORE_BANK0_OFF, b0, (uint32_t)sizeof(*b0)) == 0 && store_valid(b0)) {
        v0 = 1;
        seq0 = b0->seq_num;
    }
    if (plat_flash_read(STORE_BANK1_OFF, b0, (uint32_t)sizeof(*b0)) == 0 && store_valid(b0)) {
        v1 = 1;
        seq1 = b0->seq_num;
    }

    if (!v0 && !v1) return -2;

    uint32_t use_off = (v1 && (!v0 || seq1 >= seq0)) ? STORE_BANK1_OFF : STORE_BANK0_OFF;
    if (plat_flash_read(use_off, b0, (uint32_t)sizeof(*b0)) != 0 || !store_valid(b0))
        return -3;

    g_store_seq  = b0->seq_num;
    g_store_bank = (use_off == STORE_BANK1_OFF) ? 1u : 0u;

    uint32_t i;
    sq->cur_pat      = b0->cur_pat % PATTERN_COUNT;
    sq->scale_lock   = b0->scale_lock != 0u;
    sq->chord_assist = b0->chord_assist != 0u;
    sq->swing        = b0->swing <= 35u ? b0->swing : 12u;
    sy->delay_fb     = b0->delay_fb <= 127u ? b0->delay_fb : 68u;
    sy->delay_div    = b0->delay_div % 3u;
    sy->tape_drive   = b0->tape_drive <= 127u ? b0->tape_drive : 46u;
    for (i = 0; i < COACH_LESSONS; i++) co->stars[i] = b0->coach_stars[i] <= 3u ? b0->coach_stars[i] : 0u;
    for (i = 0; i < TRK_COUNT; i++)     sy->trk[i]   = b0->trk[i];
    for (i = 0; i < PATTERN_COUNT; i++) sq->pat[i]   = b0->pat[i];
    seq_update_tempo(sq, sy);
    return 0;
}

static int store_save(const synth_t *sy, const sequencer_t *sq, const coach_t *co)
{
    if (!plat_flash_ok()) return -1;

    nocturne_save_t *sv = &g_store_buf;
    uint32_t i;
    for (i = 0; i < sizeof(*sv); i++) ((uint8_t *)sv)[i] = 0;

    sv->magic        = STORE_MAGIC;
    sv->version      = STORE_VERSION;
    sv->seq_num      = g_store_seq + 1u;
    sv->cur_pat      = sq->cur_pat;
    sv->scale_lock   = sq->scale_lock;
    sv->chord_assist = sq->chord_assist;
    sv->swing        = sq->swing;
    sv->delay_fb     = sy->delay_fb;
    sv->delay_div    = sy->delay_div;
    sv->tape_drive   = sy->tape_drive;
    for (i = 0; i < COACH_LESSONS; i++) sv->coach_stars[i] = co->stars[i];
    for (i = 0; i < TRK_COUNT; i++)     sv->trk[i] = sy->trk[i];
    for (i = 0; i < PATTERN_COUNT; i++) sv->pat[i] = sq->pat[i];
    sv->crc32 = store_compute_crc(sv);

    /* Ping-pong to the alternate bank so the previous good save stays intact during erase */
    uint8_t  next_bank = g_store_bank ^ 1u;
    uint32_t dst_off   = next_bank ? STORE_BANK1_OFF : STORE_BANK0_OFF;

    if (plat_flash_erase4k(dst_off) != 0) return -2;
    if (plat_flash_write(dst_off, sv, (uint32_t)sizeof(*sv)) != 0) return -3;

    /* Read back and verify CRC32 to be 100% certain the flash chip committed cleanly */
    nocturne_save_t check;
    if (plat_flash_read(dst_off, &check, (uint32_t)sizeof(check)) != 0) return -4;
    if (!store_valid(&check) || check.seq_num != sv->seq_num) return -5;

    g_store_seq  = sv->seq_num;
    g_store_bank = next_bank;
    return 0;
}
