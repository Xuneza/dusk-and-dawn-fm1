/* SPDX-License-Identifier: MPL-2.0
 * Dusk & Dawn v0.6.1 — Native Linux Host Simulator & Automated Verification Harness
 *
 * Tests under ASan + UBSan:
 *   1. Dual-bank CRC32 Flash persistence (DND4/v4) on UC25HQ80 & P25Q80 + power-loss fallback
 *   2. Seed determinism, Seed DNA divergence, all 12 themed Worlds & all 24 DSP engines + FREEZE
 *   3. 27-key & USB-MIDI Seed Input (zero live voices ever gated), Motif Lock, and GLO KNOB 1..4
 *      Global Instrument Frequency controls (DRON/SHAD/BELL/ATMO)
 *   4. 7-Phase cycle, Time Speed, Final Hour Countdown Elegy, Culmination -> Dawn 1 Rebirth,
 *      WAV render + all 240x240 RGB565 screen captures
 */
#define NOCTURNE_HOST 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include <assert.h>

/* ---- Simulated 1 MiB SPI NOR Flash ---- */
static uint8_t  sim_flash[0x100000];
static uint32_t sim_jedec = 0xB36014u;
static uint8_t  sim_leds[41];
static int      sim_audio_paused = 0;

static int plat_flash_ok(void) { return (sim_jedec == 0x856014u || sim_jedec == 0xB36014u); }
static int plat_flash_read(uint32_t off, void *dst, uint32_t n)
{
    if (off + n > sizeof(sim_flash)) return -1;
    memcpy(dst, sim_flash + off, n);
    return 0;
}
static int plat_flash_erase4k(uint32_t off)
{
    if ((off & 0xFFFu) || off + 0x1000u > sizeof(sim_flash)) return -1;
    memset(sim_flash + off, 0xFF, 0x1000u);
    return 0;
}
static int plat_flash_write(uint32_t off, const void *src, uint32_t n)
{
    if (off + n > sizeof(sim_flash)) return -1;
    const uint8_t *s = (const uint8_t *)src;
    for (uint32_t i = 0; i < n; i++) sim_flash[off + i] &= s[i];
    return 0;
}
static void plat_midi_send(uint8_t status, uint8_t d1, uint8_t d2) { (void)status; (void)d1; (void)d2; }
static void plat_audio_pause(int pause) { sim_audio_paused = pause; }
static void plat_audio_lock(void) {}
static void plat_audio_unlock(void) {}
static void plat_led_clear_all(void) { memset(sim_leds, 0, sizeof(sim_leds)); }
static void plat_led_set(uint32_t id, uint8_t level) { if (id < 41u) sim_leds[id] = level; }

#include "../firmware/app_core.h"

static void write_wav_header(FILE *f, uint32_t num_frames, uint32_t rate)
{
    uint32_t data_bytes = num_frames * 4u;
    uint32_t chunk_size = 36u + data_bytes;
    uint16_t audio_fmt = 1, channels = 2, block_align = 4, bits = 16;
    uint32_t byte_rate = rate * 4u, sub1 = 16u;
    fwrite("RIFF", 1, 4, f); fwrite(&chunk_size, 4, 1, f); fwrite("WAVE", 1, 4, f);
    fwrite("fmt ", 1, 4, f); fwrite(&sub1, 4, 1, f); fwrite(&audio_fmt, 2, 1, f);
    fwrite(&channels, 2, 1, f); fwrite(&rate, 4, 1, f); fwrite(&byte_rate, 4, 1, f);
    fwrite(&block_align, 2, 1, f); fwrite(&bits, 2, 1, f);
    fwrite("data", 1, 4, f); fwrite(&data_bytes, 4, 1, f);
}

static void dump_rgb565(const char *path)
{
    FILE *f = fopen(path, "wb");
    assert(f != NULL);
    fwrite(ui_fb, sizeof(uint16_t), UI_W * UI_H, f);
    fclose(f);
}

static void enter_world_mode(uint32_t *t)
{
    int32_t enc0[ENC_COUNT] = {0};
    assert(g_ui.mode == MODE_SPLASH);
    *t += 1500;
    app_handle_input(0, 0, 0, enc0, 900, *t);
    if (g_ui.mode == MODE_INTRO) {
        *t += INTRO_DURATION_MS + 100u;
        app_handle_input(0, 0, 0, enc0, 900, *t);
    }
    assert(g_ui.mode == MODE_WORLD);
    assert(g_gen.intro_hold == 0u);
}

static void assert_no_live_or_midi_gated(void)
{
    if (g_synth.drone.owner == VOICE_OWNER_LIVE || g_synth.drone.owner == VOICE_OWNER_MIDI)
        assert(g_synth.drone.gate == 0);
    for (int i = 0; i < 3; i++) {
        if (g_synth.shade[i].owner == VOICE_OWNER_LIVE || g_synth.shade[i].owner == VOICE_OWNER_MIDI)
            assert(g_synth.shade[i].gate == 0);
        if (g_synth.bells[i].owner == VOICE_OWNER_LIVE || g_synth.bells[i].owner == VOICE_OWNER_MIDI)
            assert(g_synth.bells[i].gate == 0);
    }
}

static void test_flash_both_chips(void)
{
    printf("[TEST] Flash persistence (DND4/v4) on UC25HQ80 (0xB36014) & P25Q80 (0x856014)...\n");
    memset(sim_flash, 0xFF, sizeof(sim_flash));
    sim_jedec = FL_JEDEC_UC25HQ80;
    app_init(sim_jedec, 1);

    /* Customize seed, theme, LED preset, FX, engine, and Global Instrument Frequencies */
    gen_rebuild_from_seed(&g_gen, 666123u);
    g_ui.theme = THEME_BLOODMOON;
    g_ui.led_mode = LED_THEORY;
    g_synth.fx.verb_shimmer = 99;
    g_synth.lay[LAY_DRONE].engine = 4; /* TOLL PEDAL */
    g_gen.lay_freq[LAY_DRONE] = 64;
    g_gen.lay_freq[LAY_SHADE] = 88;
    g_gen.lay_freq[LAY_BELLS] = 42;
    g_gen.lay_freq[LAY_ATMOS] = 30;
    g_gen.motif_lock = 1;
    g_ui.intro_disabled = 1;
    assert(store_save(&g_synth, &g_gen, g_ui.theme, g_ui.led_mode, g_ui.auto_play, g_ui.intro_disabled, g_ui.time_speed) == 0);

    /* Second save toggles to alternate bank */
    g_gen.bpm = 47;
    assert(store_save(&g_synth, &g_gen, g_ui.theme, g_ui.led_mode, g_ui.auto_play, g_ui.intro_disabled, g_ui.time_speed) == 0);

    /* Corrupt latest bank -> verify power-loss CRC32 fallback to previous bank! */
    uint32_t bad_off = g_store_bank ? STORE_BANK1_OFF : STORE_BANK0_OFF;
    sim_flash[bad_off + 24] ^= 0xAA;

    app_init(sim_jedec, 1);
    assert(g_gen.seed == 666123u);
    assert(g_ui.theme == THEME_BLOODMOON);
    assert(g_ui.led_mode == LED_THEORY);
    assert(g_ui.intro_disabled == 1u);
    assert(g_synth.fx.verb_shimmer == 99);
    assert(g_synth.lay[LAY_DRONE].engine == 4);
    assert(g_gen.lay_freq[LAY_DRONE] == 64 && g_gen.lay_freq[LAY_SHADE] == 88);
    assert(g_gen.lay_freq[LAY_BELLS] == 42 && g_gen.lay_freq[LAY_ATMOS] == 30);
    assert(g_gen.motif_lock == 1);

    /* Puya P25Q80 check */
    memset(sim_flash, 0xFF, sizeof(sim_flash));
    sim_jedec = FL_JEDEC_PUYA_P25Q80;
    app_init(sim_jedec, 1);
    gen_rebuild_from_seed(&g_gen, 77742u);
    assert(store_save(&g_synth, &g_gen, THEME_GHOSTMIST, LED_NIGHT, 1, 0, 2) == 0);
    app_init(sim_jedec, 1);
    assert(g_gen.seed == 77742u && g_ui.theme == THEME_GHOSTMIST && g_ui.led_mode == LED_NIGHT);

    /* Unknown chip must refuse flash writes gracefully */
    sim_jedec = 0xDEADBEEFu;
    app_init(sim_jedec, 0);
    assert(store_save(&g_synth, &g_gen, 0, 0, 1, 0, 2) < 0);
    printf("       PASS: Both flash chips + dual-bank CRC32 power-loss fallback verified!\n");
}

static void test_seed_determinism_and_realms(void)
{
    printf("[TEST] Seed determinism, Seed DNA divergence, 12 Worlds, 24 DSP engines & FREEZE...\n");
    memset(sim_flash, 0xFF, sizeof(sim_flash));
    sim_jedec = FL_JEDEC_UC25HQ80;
    app_init(sim_jedec, 1);
    g_gen.intro_hold = 0u;

    /* Seed determinism check */
    gen_rebuild_from_seed(&g_gen, 41729u);
    uint8_t  saved_mtn[32];
    uint16_t saved_gates[LAY_COUNT];
    int8_t   saved_cut[LAY_COUNT];
    uint8_t  saved_deg[MAX_LOOP_STEPS];
    uint32_t saved_step = g_gen.step_samples;
    memcpy(saved_mtn, g_gen.mtn_far, sizeof(saved_mtn));
    memcpy(saved_gates, g_gen.gate_mask, sizeof(saved_gates));
    memcpy(saved_cut, g_gen.seed_cut_off, sizeof(saved_cut));
    memcpy(saved_deg, g_gen.turing_deg, sizeof(saved_deg));

    /* Verify two different seeds genuinely diverge in DNA, melody, timbre & tempo! */
    gen_rebuild_from_seed(&g_gen, 999111u);
    assert(memcmp(saved_gates, g_gen.gate_mask, sizeof(saved_gates)) != 0);
    assert(memcmp(saved_cut, g_gen.seed_cut_off, sizeof(saved_cut)) != 0);
    assert(memcmp(saved_deg, g_gen.turing_deg, sizeof(saved_deg)) != 0);
    assert(g_gen.step_samples != saved_step);

    /* Restoring original seed reproduces bit-exact state */
    gen_rebuild_from_seed(&g_gen, 41729u);
    assert(memcmp(saved_mtn, g_gen.mtn_far, sizeof(saved_mtn)) == 0);
    assert(memcmp(saved_gates, g_gen.gate_mask, sizeof(saved_gates)) == 0);
    assert(memcmp(saved_cut, g_gen.seed_cut_off, sizeof(saved_cut)) == 0);
    assert(memcmp(saved_deg, g_gen.turing_deg, sizeof(saved_deg)) == 0);
    assert(g_gen.step_samples == saved_step);

    /* Test all 24 engines (18 rebuilt DRON/SHAD/BELL + 6 original ATMO) produce bounded Q23 audio */
    int32_t blk[NOCT_AUDIO_HALF_WORDS];
    g_gen.playing = 0;
    g_synth.master_vol = 110;
    for (uint8_t lay = 0; lay < LAY_COUNT; lay++) {
        for (uint8_t e = 0; e < ENGINES_PER_LAYER; e++) {
            synth_init(&g_synth);
            for (uint8_t j = 0; j < LAY_COUNT; j++) g_synth.lay[j].mute = (j == lay) ? 0 : 1;
            g_synth.lay[lay].engine = e;
            g_synth.lay[lay].attack = 4;
            g_synth.lay[lay].level  = 115;
            synth_note_on(&g_synth, lay, 62, 110);
            int32_t pk = 0;
            for (int b = 0; b < 12; b++) {
                synth_render(&g_synth, blk, NOCT_AUDIO_FRAMES);
                for (uint32_t i = 0; i < NOCT_AUDIO_HALF_WORDS; i++) {
                    assert(blk[i] >= -8388608 && blk[i] <= 8388607);
                    int32_t a = blk[i] < 0 ? -blk[i] : blk[i];
                    if (a > pk) pk = a;
                }
            }
            assert(pk > 4000);
        }
    }

    /* Verify all 12 new themed Worlds have clean headroom & clear SHADE/BELLS presence! */
    for (uint8_t r = 0; r < REALM_COUNT; r++) {
        synth_init(&g_synth);
        gen_apply_realm(&g_gen, &g_synth, r, &g_ui.theme);
        g_gen.playing = 1;
        uint8_t max_d = 0, max_s = 0, max_b = 0, max_a = 0;
        int32_t rpk = 0;
        for (int b = 0; b < 320; b++) {
            app_audio_render(blk, NOCT_AUDIO_FRAMES);
            if (g_synth.lay_meter[LAY_DRONE] > max_d) max_d = g_synth.lay_meter[LAY_DRONE];
            if (g_synth.lay_meter[LAY_SHADE] > max_s) max_s = g_synth.lay_meter[LAY_SHADE];
            if (g_synth.lay_meter[LAY_BELLS] > max_b) max_b = g_synth.lay_meter[LAY_BELLS];
            if (g_synth.lay_meter[LAY_ATMOS] > max_a) max_a = g_synth.lay_meter[LAY_ATMOS];
            for (uint32_t i = 0; i < NOCT_AUDIO_HALF_WORDS; i++) {
                int32_t a = blk[i] < 0 ? -blk[i] : blk[i];
                if (a > rpk) rpk = a;
            }
        }
        printf("       World %2u (%s): DRON=%3u SHAD=%3u BELL=%3u ATMO=%3u | peak=%.1f%% FS\n",
               r, DARK_REALMS[r].name, max_d, max_s, max_b, max_a, 100.0 * rpk / 8388607.0);
        fflush(stdout);
        assert(rpk < 5800000); /* <69% FS clean headroom -> zero FM-1 speaker clipping! */
        assert(max_s >= 10 && max_b >= 10); /* SHADE & BELLS clearly heard alongside DRONE! */
    }

    /* Cathedral Shimmer FREEZE long-run stability check */
    synth_init(&g_synth);
    gen_apply_realm(&g_gen, &g_synth, 1, &g_ui.theme);
    g_synth.fx.verb_shimmer = 120;
    g_synth.fx.freeze = 1;
    synth_note_on(&g_synth, LAY_SHADE, 60, 110);
    synth_note_on(&g_synth, LAY_BELLS, 72, 110);
    for (int b = 0; b < 220; b++) {
        app_audio_render(blk, NOCT_AUDIO_FRAMES);
        for (uint32_t i = 0; i < NOCT_AUDIO_HALF_WORDS; i++) {
            assert(blk[i] >= -8388608 && blk[i] <= 8388607);
        }
    }
    printf("       PASS: Seed determinism, Seed DNA divergence, 12 Worlds, 24 engines & FREEZE verified!\n");
}

static void test_seed_input_and_glo_freq(void)
{
    printf("[TEST] 27-key & MIDI Seed Input (zero live notes) + GLO Instrument Frequency knobs...\n");
    memset(sim_flash, 0xFF, sizeof(sim_flash));
    app_init(FL_JEDEC_UC25HQ80, 1);
    uint32_t t = 0;
    int32_t enc0[ENC_COUNT] = {0};
    enter_world_mode(&t);

    /* 1. Pressing physical keys in WORLD reshapes the seed & motif WITHOUT gating any live voice! */
    uint32_t s0 = g_gen.seed;
    app_handle_input(0, 0, 1u << 7, enc0, 900, t += 30);
    assert(g_gen.seed != s0);
    assert_no_live_or_midi_gated();

    uint32_t s1 = g_gen.seed;
    app_handle_input(0, 0, 0, enc0, 900, t += 30);
    app_handle_input(0, 0, 1u << 14, enc0, 900, t += 30);
    assert(g_gen.seed != s1);
    assert_no_live_or_midi_gated();
    app_handle_input(0, 0, 0, enc0, 900, t += 30);

    /* 2. Incoming USB-MIDI Note-On feeds the seed (no live MIDI voices gated!) */
    uint32_t s2 = g_gen.seed;
    app_on_midi_in(0x90u, 69u, 100u);
    assert(g_gen.seed != s2);
    assert_no_live_or_midi_gated();

    /* 3. LFO toggles Motif Lock cleanly */
    assert(g_gen.motif_lock == 0);
    app_handle_input(1u << BTN_LFO, 0, 0, enc0, 900, t += 30);
    assert(g_gen.motif_lock == 1);
    app_handle_input(1u << BTN_LFO, 0, 0, enc0, 900, t += 30);
    assert(g_gen.motif_lock == 0);

    /* 4. GLO tap opens directly on Page 0: KNOB 1..4 adjust Global Instrument Frequency (DRON/SHAD/BELL/ATMO)! */
    app_handle_input(1u << BTN_GLO, 1u << BTN_GLO, 0, enc0, 900, t += 30);
    app_handle_input(0, 0, 0, enc0, 900, t += 30);
    assert(g_ui.mode == MODE_CUSTOM && g_ui.custom_page == 0u);
    int32_t enc_freq[ENC_COUNT] = { 0, 0, -25, -25, -25, -25, 0 }; /* dial all 4 frequencies to 0% */
    app_handle_input(0, 0, 0, enc_freq, 900, t += 30);
    assert(g_gen.lay_freq[LAY_DRONE] == 0u && g_gen.lay_freq[LAY_SHADE] == 0u);
    assert(g_gen.lay_freq[LAY_BELLS] == 0u && g_gen.lay_freq[LAY_ATMOS] == 0u);
    assert(g_synth.atmos_activity == 0u);

    /* Render after dialing BELL & ATMO frequency to 0% -> ATMO meter & new BELL triggers stay silent */
    int32_t blk[NOCT_AUDIO_HALF_WORDS];
    synth_all_notes_off(&g_synth);
    for (int b = 0; b < 40; b++) app_audio_render(blk, NOCT_AUDIO_FRAMES);
    assert(g_synth.lay_meter[LAY_ATMOS] == 0u);

    /* Dial frequencies back up via KNOB 1..4 */
    int32_t enc_up[ENC_COUNT] = { 0, 0, 20, 20, 20, 15, 0 };
    app_handle_input(0, 0, 0, enc_up, 900, t += 30);
    assert(g_gen.lay_freq[LAY_DRONE] == 80u && g_gen.lay_freq[LAY_ATMOS] == 60u);
    assert(g_synth.atmos_activity == 60u);

    /* Tapping GLO again switches to Page 1 (LEVEL / THEME / LEDS / ROOT) */
    app_handle_input(1u << BTN_GLO, 1u << BTN_GLO, 0, enc0, 900, t += 30);
    app_handle_input(0, 0, 0, enc0, 900, t += 30);
    assert(g_ui.mode == MODE_CUSTOM && g_ui.custom_page == 1u);

    /* 5. HOME panic resets voices & freeze cleanly */
    app_handle_input(1u << BTN_HOME, 0, 0, enc0, 900, t += 30);
    assert(g_ui.mode == MODE_WORLD);
    g_synth.fx.freeze = 1;
    app_handle_input(1u << BTN_HOME, 0, 0, enc0, 900, t += 30);
    assert(g_synth.fx.freeze == 0);
    assert_no_live_or_midi_gated();
    printf("       PASS: Seed Input, Motif Lock, GLO KNOB 1-4 Frequency controls & zero live notes verified!\n");
}

static void test_render_audio_and_screens(void)
{
    printf("[TEST] Rendering melancholic WAV + 7 phases (incl. Final Hour Elegy) + UI screens...\n");
    memset(sim_flash, 0xFF, sizeof(sim_flash));
    sim_jedec = FL_JEDEC_UC25HQ80;
    app_init(sim_jedec, 1);
    g_gen.intro_hold = 0u;
    g_ui.usb_connected = 1;
    g_synth.master_vol = 115;

    /* 1. Boot Splash (lantern igniting at 1150 ms) */
    g_ui.mode = MODE_SPLASH;
    g_ui.splash_start_ms = 0;
    ui_render_frame(&g_synth, &g_gen, &g_ui, 1150);
    dump_rgb565("build/screen_splash.rgb565");

    /* 2. Render 4.5s WAV (HEAL LULLBY + MASKED GRIF) & capture all screens */
    uint32_t blocks_per_realm = 390;
    uint32_t total_frames     = blocks_per_realm * 2u * NOCT_AUDIO_FRAMES;
    FILE *wav = fopen("build/dusk_and_dawn_demo.wav", "wb");
    assert(wav != NULL);
    write_wav_header(wav, total_frames, NOCT_SAMPLE_RATE);

    int32_t blk[NOCT_AUDIO_HALF_WORDS];
    int16_t pcm[NOCT_AUDIO_HALF_WORDS];
    double  sum_sq = 0.0, sum_diff = 0.0;
    int32_t max_abs = 0;

    for (uint32_t r = 0; r < 2u; r++) {
        gen_apply_realm(&g_gen, &g_synth, (r == 0u) ? 0u : 1u, &g_ui.theme);
        g_gen.playing = 1;
        g_gen.sample_acc = g_gen.step_samples;
        for (uint32_t b = 0; b < blocks_per_realm; b++) {
            app_audio_render(blk, NOCT_AUDIO_FRAMES);
            for (uint32_t i = 0; i < NOCT_AUDIO_FRAMES; i++) {
                int32_t l = blk[i * 2u], rr = blk[i * 2u + 1u];
                assert(l >= -8388608 && l <= 8388607);
                assert(rr >= -8388608 && rr <= 8388607);
                int32_t al = l < 0 ? -l : l, ar = rr < 0 ? -rr : rr;
                if (al > max_abs) max_abs = al;
                if (ar > max_abs) max_abs = ar;
                int16_t pl = (int16_t)(l >> 8), pr = (int16_t)(rr >> 8);
                pcm[i * 2u] = pl; pcm[i * 2u + 1u] = pr;
                sum_sq   += (double)pl * pl + (double)pr * pr;
                sum_diff += fabs((double)pl - (double)pr);
            }
            fwrite(pcm, sizeof(int16_t), NOCT_AUDIO_HALF_WORDS, wav);

            if (r == 0u && b == 140u) {
                int32_t enc0[ENC_COUNT] = {0};
                g_ui.mode = MODE_WORLD;
                g_ui.moon_time_ms = 0u;
                g_ui.last_tick_ms = 1000u;
                g_ui.time_speed = 2u; /* NORMAL */
                g_gen.cycle_phase = 0u;
                g_ui.prev_cycle_phase = 0u;
                gen_update_tempo(&g_gen);
                uint32_t dawn1_step = g_gen.step_samples;

                /* Step Dawn 1 -> Dusk 1 via SEL+EDIT */
                app_handle_input(1u << BTN_EDIT, 1u << BTN_SEL, 0, enc0, 900, 1000u);
                assert(g_gen.cycle_phase == 1u);
                /* Switch Worlds -> cycle_phase must stay 1u & moon_x must remain fixed at 134! */
                gen_apply_realm(&g_gen, &g_synth, 3u, &g_ui.theme); /* CLAY ELEGY */
                assert(g_gen.cycle_phase == 1u && g_gen.moon_x == 134u);
                gen_apply_realm(&g_gen, &g_synth, 6u, &g_ui.theme); /* SUNK CHORUS */
                assert(g_gen.cycle_phase == 1u && g_gen.moon_x == 134u);
                gen_apply_realm(&g_gen, &g_synth, 0u, &g_ui.theme); /* HEAL LULLBY */
                assert(g_gen.cycle_phase == 1u && g_gen.moon_x == 134u);

                /* Verify Time Speed Control: SEL + OCT- -> SLOW -> FROZEN stops time! */
                app_handle_input(1u << BTN_OCT_DOWN, 1u << BTN_SEL, 0, enc0, 900, 1100u);
                assert(g_ui.time_speed == 1u);
                app_handle_input(1u << BTN_OCT_DOWN, 1u << BTN_SEL, 0, enc0, 900, 1200u);
                assert(g_ui.time_speed == 0u);
                uint32_t frozen_t = g_ui.moon_time_ms;
                app_handle_input(0, 0, 0, enc0, 900, 3200u);
                assert(g_ui.moon_time_ms == frozen_t);

                /* Accelerate to HASTE (12x) and verify Final Hour Elegy + culmination -> Dawn 1 rebirth! */
                app_set_time_speed(4u, 3200u, 0u);
                g_ui.moon_time_ms = 9u * CYCLE_PHASE_MS + 10000u; /* inside Final Hour Countdown Elegy */
                g_gen.cycle_phase = 9u;
                g_gen.culmination = 0u;
                g_gen.sample_acc  = g_gen.step_samples;
                int32_t fh_blk[NOCT_AUDIO_HALF_WORDS];
                int32_t fh_pk = 0;
                for (int fb = 0; fb < 80; fb++) {
                    app_audio_render(fh_blk, NOCT_AUDIO_FRAMES);
                    for (uint32_t k = 0; k < NOCT_AUDIO_HALF_WORDS; k++) {
                        int32_t a = fh_blk[k] < 0 ? -fh_blk[k] : fh_blk[k];
                        if (a > fh_pk) fh_pk = a;
                    }
                }
                assert(fh_pk > 10000 && fh_pk < 5800000);
                assert(g_synth.grief_level >= 70u);

                g_ui.moon_time_ms = 9u * CYCLE_PHASE_MS + 114000u; /* deep inside Final Hour culmination */
                g_gen.cycle_phase = 9u;
                app_sync_cycle_phase(3300u, 0u);
                assert(g_ui.culmination > 50u);
                /* Advance past CYCLE_TOTAL_MS -> wraps seamlessly into Dawn 1 with rebirth flash! */
                app_sync_cycle_phase(4500u, 0u);
                assert(g_gen.cycle_phase == 0u && g_ui.rebirth_flash_ms > 0u && g_ui.culmination == 0u);
                app_set_time_speed(2u, 4500u, 0u);

                /* Verify The Final Hour slows tempo solemnly and darkens bright major 3rd -> minor 3rd */
                g_gen.cycle_phase = 9u;
                gen_update_tempo(&g_gen);
                assert(g_gen.step_samples > dawn1_step);
                assert(gen_apply_melancholy_semitone(0u, 0u, 64u, 0u) == 64u);
                assert(gen_apply_melancholy_semitone(0u, 0u, 64u, 9u) == 63u);
                assert(gen_apply_melancholy_semitone(1u, 9u, 60u, 9u) == 60u);
                assert(gen_apply_melancholy_semitone(5u, 0u, 64u, 9u) == 64u);

                /* Verify middle phases use Noon labels and background visibly rolls while walking! */
                assert(strcmp(CYCLE_TOASTS[1], "NOON OF THE FIRST DAY") == 0);
                assert(strcmp(CYCLE_TOASTS[4], "NOON OF THE SECOND DAY") == 0);
                assert(strcmp(CYCLE_TOASTS[7], "NOON OF THE FINAL DAY") == 0);
                {
                    uint32_t pt_a = 1u * CYCLE_PHASE_MS + 40000u;
                    uint32_t pt_b = pt_a + 700u;
                    g_ui.moon_time_ms = pt_a;
                    g_gen.cycle_phase = 1u;
                    ui_set_mode(MODE_WORLD, pt_a - 300u);
                    ui_render_frame(&g_synth, &g_gen, &g_ui, pt_a);
                    /* Snapshot meadow/road row y=148 (rolling foreground road) & y=139 (rolling fence/hills) */
                    uint16_t row_mid_a[UI_W], row_fg_a[UI_W];
                    memcpy(row_mid_a, &ui_fb[139u * UI_W], sizeof(row_mid_a));
                    memcpy(row_fg_a,  &ui_fb[148u * UI_W], sizeof(row_fg_a));
                    g_ui.moon_time_ms = pt_b;
                    ui_render_frame(&g_synth, &g_gen, &g_ui, pt_b);
                    uint32_t diff_mid = 0u, diff_fg = 0u;
                    for (uint32_t x = 0u; x < UI_W; x++) {
                        if (ui_fb[139u * UI_W + x] != row_mid_a[x]) diff_mid++;
                        if (ui_fb[148u * UI_W + x] != row_fg_a[x])  diff_fg++;
                    }
                    assert(diff_mid >= 12u && diff_fg >= 10u);
                    /* Dump a second Noon 1 frame 700ms later so visual inspection can confirm rolling motion! */
                    dump_rgb565("build/screen_noon1_b.rgb565");
                }

                /* Capture all 10 visible phases (Dawn/Noon/Dusk x3 + The Final Hour across all 4 Biomes!) */
                g_ui.toast_until = 0u;
                g_ui.rebirth_flash_ms = 0u;
                g_ui.culmination = 0u;
                strcpy(g_ui.last_note, "D4");
                g_synth.bell_flash = 22000;
                for (uint32_t ph = 0u; ph < CYCLE_PHASE_COUNT; ph++) {
                    /* Capture Noon walking phases mid-journey (55s) with rolling parallax background! */
                    uint32_t offset = (ph == 1u || ph == 4u || ph == 7u) ? 55000u : 6000u;
                    uint32_t pt = ph * CYCLE_PHASE_MS + offset;
                    g_ui.moon_time_ms = pt;
                    g_gen.cycle_phase = (uint8_t)ph;
                    ui_set_mode(MODE_WORLD, pt - 300u);
                    ui_render_frame(&g_synth, &g_gen, &g_ui, pt);
                    char path[64];
                    snprintf(path, sizeof(path), "build/screen_phase%u.rgb565", ph);
                    dump_rgb565(path);
                }

                /* Capture Final Moment Culmination glow right before Dawn 1 rebirth */
                g_gen.cycle_phase = 9u;
                g_ui.moon_time_ms = 9u * CYCLE_PHASE_MS + 114000u;
                g_ui.culmination  = 78u;
                ui_render_frame(&g_synth, &g_gen, &g_ui, 1080400u);
                dump_rgb565("build/screen_culm.rgb565");

                /* Capture settled WORLD card on DUSK 3 (Graveyard Prayer under Blood Rain & Weeping Moon!) */
                g_gen.cycle_phase = 8u;
                g_ui.moon_time_ms = 8u * CYCLE_PHASE_MS + 12000u;
                g_ui.culmination  = 0u;
                ui_set_mode(MODE_WORLD, 972000u);
                g_ui.knob_anim_ms[0] = 972040u;
                for (uint32_t ft = 972000u; ft <= 972300u; ft += 33u) {
                    ui_render_frame(&g_synth, &g_gen, &g_ui, ft);
                }
                g_ui.toast_until = 0u;
                ui_render_frame(&g_synth, &g_gen, &g_ui, 972400u);
                dump_rgb565("build/screen_world.rgb565");

                /* AMBIENT GEN screen (replaces old sequencer) */
                ui_set_mode(MODE_GEN, 972420u);
                g_ui.gen_page = 0u;
                for (uint32_t ft = 972420u; ft <= 972660u; ft += 33u) {
                    ui_render_frame(&g_synth, &g_gen, &g_ui, ft);
                }
                dump_rgb565("build/screen_seed.rgb565");

                /* SOUND LAB screen (Page 1: rebuilt 6-engine selector) */
                ui_set_mode(MODE_SOUND, 972680u);
                g_ui.sound_page = 0;
                for (uint32_t ft = 972680u; ft <= 972900u; ft += 33u) {
                    ui_render_frame(&g_synth, &g_gen, &g_ui, ft);
                }
                dump_rgb565("build/screen_sound.rgb565");

                /* FX RACK screen */
                ui_set_mode(MODE_FX, 972920u);
                g_ui.fx_page = 0;
                for (uint32_t ft = 972920u; ft <= 973140u; ft += 33u) {
                    ui_render_frame(&g_synth, &g_gen, &g_ui, ft);
                }
                dump_rgb565("build/screen_fx.rgb565");

                /* GLO screen (Page 1: Global Instrument Frequency KNOB 1-4) */
                ui_set_mode(MODE_CUSTOM, 973160u);
                g_ui.custom_page = 0u;
                for (uint32_t ft = 973160u; ft <= 973380u; ft += 33u) {
                    ui_render_frame(&g_synth, &g_gen, &g_ui, ft);
                }
                dump_rgb565("build/screen_custom.rgb565");

                /* SAVE & ARCHIVE screen */
                store_archive_push(&g_synth, &g_gen);
                ui_set_mode(MODE_SAVE, 973400u);
                for (uint32_t ft = 973400u; ft <= 973620u; ft += 33u) {
                    ui_render_frame(&g_synth, &g_gen, &g_ui, ft);
                }
                dump_rgb565("build/screen_save.rgb565");

                /* GIF frame captures: Final Hour (16 frames), Intro (16 frames), Noon Walk (12 frames) */
                g_ui.toast_until = 0u;
                g_ui.mode = MODE_WORLD;
                g_gen.cycle_phase = 9u;
                g_ui.moon_time_ms = 9u * CYCLE_PHASE_MS + 30000u;
                g_ui.culmination  = 0u;
                for (uint32_t gf = 0; gf < 16u; gf++) {
                    char fn[64];
                    ui_render_frame(&g_synth, &g_gen, &g_ui, 1000000u + gf * 110u);
                    snprintf(fn, sizeof(fn), "build/gif_final_%02u.rgb565", gf);
                    dump_rgb565(fn);
                }
                g_ui.mode = MODE_INTRO;
                g_ui.intro_start_ms = 0u;
                for (uint32_t gf = 0; gf < 16u; gf++) {
                    char fn[64];
                    ui_render_frame(&g_synth, &g_gen, &g_ui, gf * 360u);
                    snprintf(fn, sizeof(fn), "build/gif_intro_%02u.rgb565", gf);
                    dump_rgb565(fn);
                }
                g_ui.mode = MODE_WORLD;
                g_gen.cycle_phase = 1u;
                g_ui.moon_time_ms = 1u * CYCLE_PHASE_MS + 10000u;
                for (uint32_t gf = 0; gf < 12u; gf++) {
                    char fn[64];
                    ui_render_frame(&g_synth, &g_gen, &g_ui, 200000u + gf * 140u);
                    snprintf(fn, sizeof(fn), "build/gif_noon_%02u.rgb565", gf);
                    dump_rgb565(fn);
                }

                g_gen.cycle_phase = 0u;
                g_ui.moon_time_ms = 0u;
                g_ui.culmination  = 0u;
            }
        }
    }
    fclose(wav);

    double rms = sqrt(sum_sq / (double)(total_frames * 2u));
    double stereo_diff = sum_diff / (double)total_frames;
    printf("       Audio metrics: peak_q23=%d (%.1f%% FS), rms_q15=%.1f, stereo_diff=%.1f\n",
           max_abs, 100.0 * max_abs / 8388607.0, rms, stereo_diff);
    assert(rms > 400.0 && stereo_diff > 40.0);
    printf("       PASS: Melancholic WAV, 10 phases across 4 Biomes & all UI screens rendered!\n");
}

static void test_living_evolution_and_ambience(void)
{
    printf("[TEST] Living 4-Act Evolution, 10-Phase Story Arc & Dynamic ATMOS Weather Sweeps...\n");
    memset(sim_flash, 0xFF, sizeof(sim_flash));
    app_init(FL_JEDEC_UC25HQ80, 1);
    g_gen.intro_hold = 0u;
    gen_apply_realm(&g_gen, &g_synth, 0u, &g_ui.theme);
    g_gen.playing = 1;

    /* 1. Verify Day 1 vs Dusk 3 genuinely diverge in darkness, grief, ambience & mix! */
    int32_t blk[NOCT_AUDIO_HALF_WORDS];
    g_gen.cycle_phase = 1u; /* Day 1: bright, open, sunlit */
    g_gen.tick_count  = 0u;
    g_gen.sample_acc  = g_gen.step_samples;
    app_audio_render(blk, NOCT_AUDIO_FRAMES);
    int8_t  dark_d1   = g_synth.evolve_dark;
    uint8_t grief_d1  = g_synth.grief_level;
    uint8_t atmo_d1   = g_synth.atmos_intensity;
    uint8_t bgain_d1  = g_synth.evolve_gain[LAY_BELLS];
    uint8_t dgain_d1  = g_synth.evolve_gain[LAY_DRONE];

    g_gen.cycle_phase = 8u; /* Dusk 3: Graveyard Prayer */
    g_gen.sample_acc  = g_gen.step_samples;
    app_audio_render(blk, NOCT_AUDIO_FRAMES);
    int8_t  dark_d3   = g_synth.evolve_dark;
    uint8_t grief_d3  = g_synth.grief_level;
    uint8_t atmo_d3   = g_synth.atmos_intensity;
    uint8_t bgain_d3  = g_synth.evolve_gain[LAY_BELLS];
    uint8_t dgain_d3  = g_synth.evolve_gain[LAY_DRONE];

    assert(dark_d3 < dark_d1 - 15);
    assert(grief_d3 > grief_d1 + 45);
    assert(atmo_d3 > atmo_d1 + 35);
    assert(dgain_d3 > dgain_d1 + 15);
    assert(bgain_d3 < bgain_d1 - 10);

    /* 2. Verify within-phase 4-Act Evolution shifts arrangement gains & delay feedback across Acts 0..3! */
    g_gen.cycle_phase = 2u;
    uint8_t min_sg = 255, max_sg = 0;
    int8_t  min_fb = 127, max_fb = -127;
    for (uint32_t act = 0u; act < 4u; act++) {
        g_gen.tick_count = act * 16u + 1u;
        g_gen.sample_acc = g_gen.step_samples;
        app_audio_render(blk, NOCT_AUDIO_FRAMES);
        if (g_synth.evolve_gain[LAY_SHADE] < min_sg) min_sg = g_synth.evolve_gain[LAY_SHADE];
        if (g_synth.evolve_gain[LAY_SHADE] > max_sg) max_sg = g_synth.evolve_gain[LAY_SHADE];
        if (g_synth.evolve_dly_fb < min_fb) min_fb = g_synth.evolve_dly_fb;
        if (g_synth.evolve_dly_fb > max_fb) max_fb = g_synth.evolve_dly_fb;
    }
    assert(max_sg - min_sg >= 14);
    assert(max_fb - min_fb >= 8);

    /* 3. Verify ATMOS-only RMS genuinely swells & recedes over weather LFO cycle (not static noise!) */
    synth_init(&g_synth);
    g_gen.playing = 0;
    for (uint8_t j = 0; j < LAY_COUNT; j++) g_synth.lay[j].mute = (j == LAY_ATMOS) ? 0 : 1;
    g_synth.lay[LAY_ATMOS].engine = 0u; /* COLD WIND */
    g_synth.lay[LAY_ATMOS].level  = 100u;
    g_synth.atmos_activity        = 100u;
    g_synth.atmos_intensity       = 64u;
    double min_rms = 1e12, max_rms = 0.0;
    for (uint32_t seg = 0u; seg < 12u; seg++) {
        /* Advance weather LFOs by 1/12 of a full squall cycle each segment */
        g_synth.weather_ph1 = seg * (0xFFFFFFFFu / 12u);
        g_synth.weather_ph2 = seg * (0xFFFFFFFFu / 7u);
        double sq = 0.0;
        for (int b = 0; b < 24; b++) {
            synth_render(&g_synth, blk, NOCT_AUDIO_FRAMES);
            for (uint32_t i = 0; i < NOCT_AUDIO_HALF_WORDS; i++) {
                double s = (double)(blk[i] >> 8);
                sq += s * s;
            }
        }
        double r = sqrt(sq / (double)(24u * NOCT_AUDIO_HALF_WORDS));
        if (r < min_rms) min_rms = r;
        if (r > max_rms) max_rms = r;
    }
    printf("       ATMOS wind squall swell: min_rms=%.1f -> max_rms=%.1f (ratio=%.2fx)\n",
           min_rms, max_rms, max_rms / (min_rms + 1.0));
    assert(max_rms > min_rms * 1.40);
    printf("       PASS: 10-Phase arc, 4-Act arrangement swells & evolving ATMOS weather verified!\n");
}

static void test_harmonic_conductor_and_anti_jumble(void)
{
    printf("[TEST] Harmonic Conductor consonance, bell_cooldown spacing & BPM sweet-spot bounds...\n");
    memset(sim_flash, 0xFF, sizeof(sim_flash));
    app_init(FL_JEDEC_UC25HQ80, 1);
    g_gen.intro_hold = 0u;

    /* 1. Strong beats in all 7-note scales MUST resolve to chord tones {0, 2, 4, 6} rel to chord_deg */
    for (uint8_t sc = 0u; sc < SCALE_COUNT; sc++) {
        int32_t cnt = (int32_t)AMBIENT_SCALES[sc].count;
        for (int32_t cd = 0; cd < cnt; cd++) {
            for (int32_t cand = 0; cand < cnt; cand++) {
                int32_t h = gen_harmonize_lead_deg(sc, cd, cand, 1u);
                int32_t rel = (h - cd + cnt) % cnt;
                if (cnt == 7) {
                    assert(rel == 0 || rel == 2 || rel == 4 || rel == 6);
                } else {
                    assert(rel == 0 || rel == 2 || rel == 3);
                }
            }
        }
    }

    /* 2. Even at density=100, BELL F=100, gate_mask=0xFFFF, bell_cooldown prevents back-to-back jumbles! */
    gen_apply_realm(&g_gen, &g_synth, 0u, &g_ui.theme);
    g_gen.playing = 1;
    g_gen.density = 100;
    g_gen.lay_freq[LAY_BELLS] = 100;
    g_gen.gate_mask[LAY_BELLS] = 0xFFFFu;
    g_gen.bell_cooldown = 0;
    int32_t blk[NOCT_AUDIO_HALF_WORDS];
    int prev_triggered = 0;
    int total_bell_triggers = 0;
    for (uint32_t step = 0u; step < 32u; step++) {
        uint8_t prev_cd = g_gen.bell_cooldown;
        g_gen.sample_acc = g_gen.step_samples;
        app_audio_render(blk, NOCT_AUDIO_FRAMES);
        int triggered = (prev_cd == 0u && g_gen.bell_cooldown > 0u) ? 1 : 0;
        if (triggered) {
            assert(!prev_triggered); /* Never two consecutive ticks! */
            total_bell_triggers++;
        }
        prev_triggered = triggered;
    }
    assert(total_bell_triggers >= 6);

    /* 3. BPM adjustment clamps cleanly to 32..84 curated meditative sweet spot */
    uint32_t t = 0;
    enter_world_mode(&t);
    int32_t enc_hi[ENC_COUNT] = { 0, 50, 0, 0, 0, 0, 0 };
    app_handle_input(0, 0, 0, enc_hi, 900, t += 30);
    assert(g_gen.bpm == 84u);
    int32_t enc_lo[ENC_COUNT] = { 0, -50, 0, 0, 0, 0, 0 };
    app_handle_input(0, 0, 0, enc_lo, 900, t += 30);
    assert(g_gen.bpm == 32u);

    /* 4. Verify new Layer 2 voice names replaced all generic 1.0 bells */
    assert(strncmp(ENGINE_NAMES[LAY_BELLS][3], "BOWED GLAS", 10) == 0);
    assert(strncmp(ENGINE_NAMES[LAY_BELLS][4], "CATH TOLL ", 10) == 0);
    assert(strncmp(ENGINE_NAMES[LAY_BELLS][5], "WEEP LUTE ", 10) == 0);
    printf("       PASS: Harmonic Conductor, bell breath-spacing, BPM 32..84 & new Layer 2 voices verified!\n");
}

static void test_v10_features(void)
{
    printf("[TEST] v1.0.0 QA: Boot Intro, Battery, SEL Time Speed, GLO Hold Reset, Dawn Archive & Save Menu...\n");
    memset(sim_flash, 0xFF, sizeof(sim_flash));
    sim_jedec = FL_JEDEC_UC25HQ80;
    app_init(sim_jedec, 1);

    uint32_t t = 0;
    int32_t enc0[ENC_COUNT] = {0};

    /* 1. Splash -> Dark Forest Intro: generative drone held silent while preset intro notes play */
    assert(g_ui.mode == MODE_SPLASH && g_gen.intro_hold == 1u);
    t = 1500;
    app_handle_input(0, 0, 0, enc0, 900, t);
    assert(g_ui.mode == MODE_INTRO && g_gen.intro_hold == 1u);
    app_handle_input(0, 0, 0, enc0, 900, t + 1200u);
    assert(g_ui.intro_note_stage >= 2u); /* preset notes fired */
    app_handle_input(0, 0, 0, enc0, 900, t + INTRO_DURATION_MS + 50u);
    assert(g_ui.mode == MODE_WORLD && g_gen.intro_hold == 0u && g_ui.intro_played == 1u);
    t += INTRO_DURATION_MS + 100u;

    /* 2. Battery ADC scaling */
    app_set_battery(578);
    assert(g_ui.batt_valid == 1u && g_ui.batt_pct >= 45u && g_ui.batt_pct <= 55u);

    /* 3. Tapping SEL cycles time speed WITHOUT pausing or changing current phase */
    uint8_t sp0 = g_ui.time_speed;
    uint8_t ph0 = g_gen.cycle_phase;
    assert(g_gen.playing == 1u);
    app_handle_input(1u << BTN_SEL, 1u << BTN_SEL, 0, enc0, 900, t += 30);
    app_handle_input(0, 0, 0, enc0, 900, t += 30);
    assert(g_ui.time_speed == (uint8_t)((sp0 + 1u) % TIME_SPEED_COUNT));
    assert(g_gen.playing == 1u && g_gen.cycle_phase == ph0);

    /* 4. Natural Final Hour -> Dawn 1 rebirth archives previous seed & forces a brand-new seed swap */
    uint32_t old_seed = g_gen.seed;
    uint8_t  old_arch = store_archive_count();
    g_gen.cycle_phase = CYCLE_PHASE_COUNT - 1u;
    g_ui.moon_time_ms = CYCLE_TOTAL_MS - 100u;
    g_ui.time_speed   = 2u; /* NORMAL */
    g_ui.last_tick_ms = t;
    app_handle_input(0, 0, 0, enc0, 900, t += 500u);
    assert(g_gen.cycle_phase == 0u);
    assert(g_gen.seed != old_seed);
    assert(store_archive_count() == (uint8_t)(old_arch + 1u));
    assert(g_ui.mode == MODE_WORLD); /* NEVER replays intro on Final Hour rebirth! */

    /* 5. Holding GLO >= 650 ms resets to Day 1 with a new random seed */
    g_gen.cycle_phase = 5u;
    g_ui.moon_time_ms = 5u * CYCLE_PHASE_MS + 5000u;
    uint32_t pre_glo_seed = g_gen.seed;
    app_handle_input(1u << BTN_GLO, 1u << BTN_GLO, 0, enc0, 900, t += 30);
    app_handle_input(0, 1u << BTN_GLO, 0, enc0, 900, t += 700);
    app_handle_input(0, 0, 0, enc0, 900, t += 30);
    assert(g_gen.cycle_phase == 0u && g_ui.moon_time_ms < 100u && g_gen.seed != pre_glo_seed);

    /* 6. SAVE opens MODE_SAVE on 1st press, commits to flash on 2nd press, and loads archived seed */
    app_handle_input(1u << BTN_SAVE, 0, 0, enc0, 900, t += 30);
    assert(g_ui.mode == MODE_SAVE);
    app_handle_input(1u << BTN_SAVE, 0, 0, enc0, 900, t += 30);
    assert(strstr(g_ui.toast, "SAVED") != NULL);
    /* Recall slot 0 (most recently archived seed = pre_glo_seed) via EDIT */
    g_ui.save_sel = 0u;
    app_handle_input(1u << BTN_EDIT, 0, 0, enc0, 900, t += 30);
    assert(g_gen.seed == pre_glo_seed);

    /* 7. Permanent Boot Intro disable persisted in flash skips MODE_INTRO on next boot */
    g_ui.intro_disabled = 1u;
    assert(store_save(&g_synth, &g_gen, g_ui.theme, g_ui.led_mode, g_ui.auto_play, 1u, g_ui.time_speed) == 0);
    app_init(sim_jedec, 1);
    assert(g_ui.intro_disabled == 1u);
    app_handle_input(0, 0, 0, enc0, 900, 1600u);
    assert(g_ui.mode == MODE_WORLD); /* skipped MODE_INTRO! */

    printf("       PASS: Boot Intro, Battery, SEL Time Speed, GLO Hold Reset, Dawn Archive & Save Menu verified!\n");
}

int main(void)
{
    test_flash_both_chips();
    test_seed_determinism_and_realms();
    test_seed_input_and_glo_freq();
    test_living_evolution_and_ambience();
    test_harmonic_conductor_and_anti_jumble();
    test_v10_features();
    test_render_audio_and_screens();
    printf("[ALL DUSK & DAWN v1.0.0 HOST TESTS PASSED]\n");
    return 0;
}
