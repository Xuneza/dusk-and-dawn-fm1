/* SPDX-License-Identifier: MPL-2.0
 * Dusk & Dawn v2.0.0 — Native Linux Host Simulator & Automated Verification Harness
 *
 * Tests under ASan + UBSan:
 *   1. Dual-bank CRC32 Flash persistence on UC25HQ80 (0xB36014) & P25Q80 (0x856014) + power-loss fallback
 *   2. Seed determinism, Seed rolling, Elastic Mutate, and all 12 Dark Realms
 *   3. All 24 procedural DSP engines (6 per layer) + Cathedral Shimmer FREEZE stability (zero blow-up)
 *   4. Anti-stuck-note stress tests (layer switch, octave shift, 1-finger chords, Note Latch, HOME panic)
 *   5. Stereo WAV render + 6 animated 240x240 RGB565 screen captures (Splash, World, Seed, Sound, FX, Custom)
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
    *t += 1600;
    app_handle_input(0, 0, 0, enc0, 900, *t);
    assert(g_ui.mode == MODE_WORLD);
}

static void assert_no_live_gated(void)
{
    if (g_synth.drone.owner == VOICE_OWNER_LIVE) assert(g_synth.drone.gate == 0);
    for (int i = 0; i < 3; i++) {
        if (g_synth.shade[i].owner == VOICE_OWNER_LIVE) assert(g_synth.shade[i].gate == 0);
        if (g_synth.bells[i].owner == VOICE_OWNER_LIVE) assert(g_synth.bells[i].gate == 0);
    }
}

static void test_flash_both_chips(void)
{
    printf("[TEST] Flash persistence on UC25HQ80 (0xB36014) & P25Q80 (0x856014)...\n");
    memset(sim_flash, 0xFF, sizeof(sim_flash));
    sim_jedec = FL_JEDEC_UC25HQ80;
    app_init(sim_jedec, 1);

    /* Customize seed, theme, LED preset, FX, and save */
    gen_rebuild_from_seed(&g_gen, 666123u);
    g_ui.theme = THEME_BLOODMOON;
    g_ui.led_mode = LED_THEORY;
    g_synth.fx.verb_shimmer = 99;
    g_synth.lay[LAY_DRONE].engine = 4; /* VOID CHOIR */
    assert(store_save(&g_synth, &g_gen, g_ui.theme, g_ui.led_mode, g_ui.auto_play) == 0);

    /* Second save toggles to alternate bank */
    g_gen.bpm = 47;
    assert(store_save(&g_synth, &g_gen, g_ui.theme, g_ui.led_mode, g_ui.auto_play) == 0);

    /* Corrupt latest bank -> verify power-loss CRC32 fallback to previous bank! */
    uint32_t bad_off = g_store_bank ? STORE_BANK1_OFF : STORE_BANK0_OFF;
    sim_flash[bad_off + 24] ^= 0xAA;

    app_init(sim_jedec, 1);
    assert(g_gen.seed == 666123u);
    assert(g_ui.theme == THEME_BLOODMOON);
    assert(g_ui.led_mode == LED_THEORY);
    assert(g_synth.fx.verb_shimmer == 99);
    assert(g_synth.lay[LAY_DRONE].engine == 4);

    /* Puya P25Q80 check */
    memset(sim_flash, 0xFF, sizeof(sim_flash));
    sim_jedec = FL_JEDEC_PUYA_P25Q80;
    app_init(sim_jedec, 1);
    gen_rebuild_from_seed(&g_gen, 77742u);
    assert(store_save(&g_synth, &g_gen, THEME_GHOSTMIST, LED_NIGHT, 1) == 0);
    app_init(sim_jedec, 1);
    assert(g_gen.seed == 77742u && g_ui.theme == THEME_GHOSTMIST && g_ui.led_mode == LED_NIGHT);

    /* Unknown chip must refuse flash writes gracefully */
    sim_jedec = 0xDEADBEEFu;
    app_init(sim_jedec, 0);
    assert(store_save(&g_synth, &g_gen, 0, 0, 1) < 0);
    printf("       PASS: Both flash chips + dual-bank CRC32 power-loss fallback verified!\n");
}

static void test_seed_determinism_and_realms(void)
{
    printf("[TEST] Seed determinism, 12 Realms, 24 DSP engines & Cathedral FREEZE stability...\n");
    memset(sim_flash, 0xFF, sizeof(sim_flash));
    sim_jedec = FL_JEDEC_UC25HQ80;
    app_init(sim_jedec, 1);

    /* Seed determinism check */
    gen_rebuild_from_seed(&g_gen, 41729u);
    uint8_t  saved_mtn[32];
    uint16_t saved_gates[LAY_COUNT];
    memcpy(saved_mtn, g_gen.mtn_far, sizeof(saved_mtn));
    memcpy(saved_gates, g_gen.gate_mask, sizeof(saved_gates));

    gen_rebuild_from_seed(&g_gen, 999111u);
    gen_rebuild_from_seed(&g_gen, 41729u);
    assert(memcmp(saved_mtn, g_gen.mtn_far, sizeof(saved_mtn)) == 0);
    assert(memcmp(saved_gates, g_gen.gate_mask, sizeof(saved_gates)) == 0);

    /* Test all 24 engines (6 per layer) produce clean bounded Q23 audio */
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

    /* Verify all 12 Realms have clean speaker-safe headroom & clear SHADE/BELLS presence! */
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
        printf("       Realm %2u (%s): DRON=%3u SHAD=%3u BELL=%3u ATMO=%3u | peak=%.1f%% FS\n",
               r, DARK_REALMS[r].name, max_d, max_s, max_b, max_a, 100.0 * rpk / 8388607.0);
        fflush(stdout);
        assert(rpk < 5800000); /* <69% FS clean headroom -> zero FM-1 speaker clipping! */
        assert(max_s >= 10 && max_b >= 10); /* SHADE & BELLS clearly heard alongside DRONE! */
    }

    /* Cathedral Shimmer FREEZE long-run stability check (220 blocks = ~1.3s at max shimmer + freeze!) */
    synth_init(&g_synth);
    gen_apply_realm(&g_gen, &g_synth, 1, &g_ui.theme); /* SUNKEN NAVE */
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
    printf("       PASS: Seed determinism, 12 balanced Realms, 24 DSP engines & FREEZE verified!\n");
}

static void test_no_stuck_notes(void)
{
    printf("[TEST] Anti-stuck-note & Note Hold Latch stress tests...\n");
    memset(sim_flash, 0xFF, sizeof(sim_flash));
    app_init(FL_JEDEC_UC25HQ80, 1);
    uint32_t t = 0;
    int32_t enc0[ENC_COUNT] = {0};
    enter_world_mode(&t);

    /* 1. Hold key on SHADE, switch layer with SEL, release -> must NOT stick! */
    g_gen.active_layer = LAY_SHADE;
    app_handle_input(0, 0, 1u << 7, enc0, 900, t += 30);
    app_handle_input(1u << BTN_SEL, 0, 1u << 7, enc0, 900, t += 30);
    app_handle_input(0, 0, 0, enc0, 900, t += 30);
    assert_no_live_gated();

    /* 2. Hold 1-finger dark chord, shift octave, release -> all 3 voices released! */
    g_gen.active_layer = LAY_SHADE;
    g_gen.chord_assist = 1;
    app_handle_input(0, 0, 1u << 9, enc0, 900, t += 30);
    app_handle_input(1u << BTN_OCT_UP, 0, 1u << 9, enc0, 900, t += 30);
    app_handle_input(0, 0, 0, enc0, 900, t += 30);
    assert_no_live_gated();

    /* 3. LFO Hold Latch ON -> key stays latched on release, LFO OFF clears it! */
    app_handle_input(1u << BTN_LFO, 0, 0, enc0, 900, t += 30);
    assert(g_gen.hold_latch == 1);
    app_handle_input(0, 0, 1u << 7, enc0, 900, t += 30);
    app_handle_input(0, 0, 0, enc0, 900, t += 30);
    assert(g_gen.latched_keys == (1u << 7));
    app_handle_input(1u << BTN_LFO, 0, 0, enc0, 900, t += 30);
    assert(g_gen.hold_latch == 0);
    assert_no_live_gated();

    /* 4. HOME panic resets voices & freeze cleanly */
    g_synth.fx.freeze = 1;
    app_handle_input(1u << BTN_HOME, 0, 0, enc0, 900, t += 30);
    assert(g_synth.fx.freeze == 0);
    assert_no_live_gated();
    printf("       PASS: Zero stuck notes across all stress scenarios!\n");
}

static void test_render_audio_and_screens(void)
{
    printf("[TEST] Rendering dark ambient WAV + 6 animated 240x240 UI screens...\n");
    memset(sim_flash, 0xFF, sizeof(sim_flash));
    sim_jedec = FL_JEDEC_UC25HQ80;
    app_init(sim_jedec, 1);
    g_ui.usb_connected = 1;
    g_synth.master_vol = 115;

    /* 1. Boot Splash (lantern igniting at 1150 ms) */
    g_ui.mode = MODE_SPLASH;
    g_ui.splash_start_ms = 0;
    ui_render_frame(&g_synth, &g_gen, &g_ui, 1150);
    dump_rgb565("build/screen_splash.rgb565");

    /* 2. Render 4.5s dark ambient WAV (LOST PATH + SUNKEN NAVE) & capture all 5 screens */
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
                /* Verify SEL+EDIT in WORLD steps through all 7 phases cleanly,
                 * verify Time Speed (FROZEN / HASTE), Final Moment Culmination -> Dawn 1 Rebirth,
                 * AND verify preset switching NEVER resets cycle_phase or moves the moon! */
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
                /* Switch preset -> cycle_phase must stay 1u & moon_x must remain fixed at 134! */
                gen_apply_realm(&g_gen, &g_synth, 3u, &g_ui.theme); /* ABYSSAL SEA */
                assert(g_gen.cycle_phase == 1u && g_gen.moon_x == 134u);
                gen_apply_realm(&g_gen, &g_synth, 6u, &g_ui.theme); /* HOLLOW WIND */
                assert(g_gen.cycle_phase == 1u && g_gen.moon_x == 134u);
                gen_apply_realm(&g_gen, &g_synth, 0u, &g_ui.theme); /* CLOCKWORK */
                assert(g_gen.cycle_phase == 1u && g_gen.moon_x == 134u);

                /* Verify Time Speed Control: SEL + OCT- -> SLOW -> FROZEN stops time! */
                app_handle_input(1u << BTN_OCT_DOWN, 1u << BTN_SEL, 0, enc0, 900, 1100u);
                assert(g_ui.time_speed == 1u);
                app_handle_input(1u << BTN_OCT_DOWN, 1u << BTN_SEL, 0, enc0, 900, 1200u);
                assert(g_ui.time_speed == 0u);
                uint32_t frozen_t = g_ui.moon_time_ms;
                app_handle_input(0, 0, 0, enc0, 900, 3200u);
                assert(g_ui.moon_time_ms == frozen_t);
                /* Accelerate to HASTE (12x) and verify Final Hour culmination -> seamless Dawn 1 rebirth! */
                app_set_time_speed(4u, 3200u, 0u);
                g_ui.moon_time_ms = 6u * CYCLE_PHASE_MS + 114000u; /* deep inside Final Hour culmination */
                g_gen.cycle_phase = 6u;
                app_sync_cycle_phase(3300u, 0u);
                assert(g_ui.culmination > 50u);
                /* Advance past CYCLE_TOTAL_MS -> wraps seamlessly into Dawn 1 with rebirth flash! */
                app_sync_cycle_phase(4500u, 0u);
                assert(g_gen.cycle_phase == 0u && g_ui.rebirth_flash_ms > 0u && g_ui.culmination == 0u);
                app_set_time_speed(2u, 4500u, 0u);

                /* Verify The Final Hour slows tempo solemnly and darkens bright major 3rd -> minor 3rd */
                g_gen.cycle_phase = 6u;
                gen_update_tempo(&g_gen);
                assert(g_gen.step_samples > dawn1_step);
                assert(gen_apply_melancholy_semitone(0u, 0u, 64u, 0u) == 64u); /* E4 bright on Dawn 1 */
                assert(gen_apply_melancholy_semitone(0u, 0u, 64u, 6u) == 63u); /* Eb4 grieving minor on Final Hour! */
                assert(gen_apply_melancholy_semitone(1u, 9u, 60u, 6u) == 60u); /* ABYSSAL SEA untouched */
                assert(gen_apply_melancholy_semitone(5u, 0u, 64u, 6u) == 64u); /* HOLLOW WIND untouched */

                /* Capture all 7 visible phases (Dawn 1 .. Dusk 3 .. The Final Hour) */
                g_ui.toast_until = 0u;
                g_ui.rebirth_flash_ms = 0u;
                g_ui.culmination = 0u;
                strcpy(g_ui.last_note, "E4");
                g_synth.bell_flash = 22000;
                for (uint32_t ph = 0u; ph < CYCLE_PHASE_COUNT; ph++) {
                    uint32_t pt = ph * CYCLE_PHASE_MS + 6000u;
                    g_ui.moon_time_ms = pt;
                    g_gen.cycle_phase = (uint8_t)ph;
                    ui_set_mode(MODE_WORLD, pt - 300u);
                    ui_render_frame(&g_synth, &g_gen, &g_ui, pt);
                    char path[64];
                    snprintf(path, sizeof(path), "build/screen_phase%u.rgb565", ph);
                    dump_rgb565(path);
                }

                /* Capture Final Moment Culmination glow right before Dawn 1 rebirth */
                g_gen.cycle_phase = 6u;
                g_ui.moon_time_ms = 6u * CYCLE_PHASE_MS + 114000u;
                g_ui.culmination  = 78u;
                ui_render_frame(&g_synth, &g_gen, &g_ui, 720400u);
                dump_rgb565("build/screen_culm.rgb565");

                /* Capture settled WORLD card on THE FINAL HOUR (cracked weeping Moon, Clock Tower, collapsed Knight!) */
                g_gen.cycle_phase = 6u;
                g_ui.moon_time_ms = 6u * CYCLE_PHASE_MS + 12000u;
                g_ui.culmination  = 0u;
                ui_set_mode(MODE_WORLD, 732000u);
                g_ui.knob_anim_ms[0] = 732040u;
                for (uint32_t ft = 732000u; ft <= 732300u; ft += 33u) {
                    ui_render_frame(&g_synth, &g_gen, &g_ui, ft);
                }
                g_ui.toast_until = 0u;
                ui_render_frame(&g_synth, &g_gen, &g_ui, 732400u);
                dump_rgb565("build/screen_world.rgb565");

                /* SEED LAB screen */
                ui_set_mode(MODE_SEED, 732420u);
                g_ui.step_flash_ms = 732440u;
                g_ui.step_flash_idx = 3;
                for (uint32_t ft = 732420u; ft <= 732660u; ft += 33u) {
                    ui_render_frame(&g_synth, &g_gen, &g_ui, ft);
                }
                dump_rgb565("build/screen_seed.rgb565");

                /* SOUND LAB screen (Page 2: ENV/LFO curve) */
                ui_set_mode(MODE_SOUND, 732680u);
                g_ui.sound_page = 1;
                for (uint32_t ft = 732680u; ft <= 732900u; ft += 33u) {
                    ui_render_frame(&g_synth, &g_gen, &g_ui, ft);
                }
                dump_rgb565("build/screen_sound.rgb565");

                /* FX RACK screen */
                ui_set_mode(MODE_FX, 732920u);
                g_ui.fx_page = 0;
                for (uint32_t ft = 732920u; ft <= 733140u; ft += 33u) {
                    ui_render_frame(&g_synth, &g_gen, &g_ui, ft);
                }
                dump_rgb565("build/screen_fx.rgb565");

                /* CUSTOMIZE & MIXER screen */
                ui_set_mode(MODE_CUSTOM, 733160u);
                for (uint32_t ft = 733160u; ft <= 733380u; ft += 33u) {
                    ui_render_frame(&g_synth, &g_gen, &g_ui, ft);
                }
                dump_rgb565("build/screen_custom.rgb565");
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
    printf("       PASS: Melancholic WAV, 7 phases (incl. Final Hour & rebirth) & all UI screens rendered!\n");
}

int main(void)
{
    test_flash_both_chips();
    test_seed_determinism_and_realms();
    test_no_stuck_notes();
    test_render_audio_and_screens();
    printf("[ALL DUSK & DAWN v2.1.0 HOST TESTS PASSED]\n");
    return 0;
}
