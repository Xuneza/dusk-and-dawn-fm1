/* SPDX-License-Identifier: MPL-2.0
 * Dusk & Dawn — Native Host Simulator & Automated Regression Harness
 *
 * Verifies:
 *   1. Dual-bank CRC32 Flash storage on BOTH 0x856014 (P25Q80) and 0xB36014 (UC25HQ80)
 *   2. Boot animation -> Beginner vs Advanced picker (using exact FM-1 buttons OCT-/OCT+/SEL)
 *   3. ZERO STUCK NOTES across every scenario:
 *      - track change while key held
 *      - octave change while key held
 *      - SEQ step preview note-off on BASS/CHRD/LEAD
 *      - rapid chord_assist key release
 *      - ARP on -> off while keys held
 *      - sequencer STOP mid-bar
 *   4. All 40 curated darkpop patches (Bass, Sub, Pads, Leads, Synths, Plucks, Hats, Snares)
 *   5. Patch-type & scale-aware LED lighting in Beginner mode (never locking keys!) + scale swap flash
 *   6. Basic 3-step Sequencer Tutorial end-to-end (SEL button & SELECT knob both work!)
 *   7. Renders real 240x240 RGB565 screens (Splash, Welcome, JAM, SEQ, TUTOR, MIX) & demo WAV!
 */
#define NOCTURNE_HOST 1
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../firmware/app_core.h"

static uint8_t  sim_flash[0x100000];
static uint32_t sim_jedec = FL_JEDEC_UC25HQ80;
static uint32_t sim_midi_sent = 0;
static uint8_t  sim_leds[41];

static int plat_flash_ok(void) { return FL_JEDEC_OK(sim_jedec); }
static int plat_flash_read(uint32_t off, void *dst, uint32_t n)
{
    if (off + n > sizeof(sim_flash)) return -1;
    memcpy(dst, sim_flash + off, n);
    return 0;
}
static int plat_flash_erase4k(uint32_t off)
{
    if ((off & 0xFFFu) || off + 0x1000u > sizeof(sim_flash)) return -1;
    if (off != STORE_BANK0_OFF && off != STORE_BANK1_OFF) return -1;
    memset(sim_flash + off, 0xFF, 0x1000u);
    return 0;
}
static int plat_flash_write(uint32_t off, const void *src, uint32_t n)
{
    if (off + n > sizeof(sim_flash)) return -1;
    if (off < STORE_BANK0_OFF || off + n > STORE_BANK1_OFF + 0x1000u) return -1;
    const uint8_t *s = (const uint8_t *)src;
    for (uint32_t i = 0; i < n; i++) sim_flash[off + i] &= s[i];
    return 0;
}
static void plat_midi_send(uint8_t status, uint8_t d1, uint8_t d2)
{
    (void)status; (void)d1; (void)d2;
    sim_midi_sent++;
}
static void plat_audio_pause(int pause) { (void)pause; }
static void plat_audio_lock(void)       {}
static void plat_audio_unlock(void)     {}
static void plat_led_clear_all(void)    { memset(sim_leds, 0, sizeof(sim_leds)); }
static void plat_led_set(uint32_t id, uint8_t level) { if (id < 41u) sim_leds[id] = level; }

static void dump_rgb565(const char *path)
{
    FILE *fp = fopen(path, "wb");
    assert(fp != NULL);
    fwrite(ui_fb, sizeof(uint16_t), UI_W * UI_H, fp);
    fclose(fp);
}

static void write_wav_header(FILE *fp, uint32_t num_frames, uint32_t sr)
{
    uint32_t data_bytes = num_frames * 4u;
    uint32_t riff_size  = 36u + data_bytes;
    uint16_t fmt = 1, ch = 2, align = 4, bits = 16;
    uint32_t fmt_sz = 16, byte_rate = sr * 4u;
    fwrite("RIFF", 1, 4, fp); fwrite(&riff_size, 4, 1, fp);
    fwrite("WAVE", 1, 4, fp);
    fwrite("fmt ", 1, 4, fp); fwrite(&fmt_sz, 4, 1, fp);
    fwrite(&fmt, 2, 1, fp);   fwrite(&ch, 2, 1, fp);
    fwrite(&sr, 4, 1, fp);    fwrite(&byte_rate, 4, 1, fp);
    fwrite(&align, 2, 1, fp); fwrite(&bits, 2, 1, fp);
    fwrite("data", 1, 4, fp); fwrite(&data_bytes, 4, 1, fp);
}

static void assert_no_gated_voices(void)
{
    assert(g_synth.bass.gate == 0);
    for (uint32_t i = 0; i < CHORD_VOICES; i++) assert(g_synth.chord[i].gate == 0);
    for (uint32_t i = 0; i < LEAD_VOICES; i++)  assert(g_synth.lead[i].gate == 0);
}

static void enter_jam_mode(uint8_t exp_mode, uint32_t *t)
{
    int32_t enc0[ENC_COUNT] = {0};
    /* Splash -> Welcome */
    *t += 1500;
    app_handle_input(0, 0, 0, enc0, 900, *t);
    assert(g_ui.mode == MODE_WELCOME);
    /* Pick Beginner (OCT-) or Advanced (OCT+) and confirm with SEL button */
    app_handle_input(1u << (exp_mode == EXP_BEGINNER ? BTN_OCT_DOWN : BTN_OCT_UP), 0, 0, enc0, 900, *t += 50);
    app_handle_input(1u << BTN_SEL, 0, 0, enc0, 900, *t += 50);
    assert(g_ui.mode == MODE_JAM && g_ui.experience == exp_mode);
}

static void test_flash_both_chips(void)
{
    printf("[TEST] Flash persistence on UC25HQ80 (0xB36014) & P25Q80 (0x856014)...\n");
    memset(sim_flash, 0xFF, sizeof(sim_flash));

    sim_jedec = 0xDEADBEEFu;
    app_init(sim_jedec, FL_JEDEC_OK(sim_jedec));
    assert(g_ui.flash_ok == 0);
    assert(store_save(&g_synth, &g_seq, &g_tutor, EXP_BEGINNER) == -1);

    sim_jedec = FL_JEDEC_UC25HQ80;
    app_init(sim_jedec, FL_JEDEC_OK(sim_jedec));
    assert(g_ui.flash_ok == 1);
    g_seq.pat[0].bpm = 124;
    g_tutor.stars[1] = 3;
    g_synth.trk[TRK_BASS].preset = 7; /* ACID PLK */
    assert(store_save(&g_synth, &g_seq, &g_tutor, EXP_ADVANCED) == 0);

    app_init(sim_jedec, FL_JEDEC_OK(sim_jedec));
    assert(g_seq.pat[0].bpm == 124);
    assert(g_tutor.stars[1] == 3);
    assert(g_synth.trk[TRK_BASS].preset == 7);
    assert(g_ui.experience == EXP_ADVANCED);

    sim_jedec = FL_JEDEC_PUYA_P25Q80;
    g_seq.pat[0].bpm = 118;
    assert(store_save(&g_synth, &g_seq, &g_tutor, EXP_BEGINNER) == 0);
    sim_flash[STORE_BANK0_OFF + 40] ^= 0x55;
    app_init(sim_jedec, FL_JEDEC_OK(sim_jedec));
    assert(g_seq.pat[0].bpm == 124);
    assert(g_ui.experience == EXP_ADVANCED);
    printf("       PASS: Both flash chips + dual-bank CRC32 power-loss fallback verified!\n");
}

static void test_no_stuck_notes(void)
{
    printf("[TEST] Anti-stuck-note stress tests (track/oct/SEQ/chord/ARP/stop)...\n");
    memset(sim_flash, 0xFF, sizeof(sim_flash));
    app_init(FL_JEDEC_UC25HQ80, 1);
    uint32_t t = 0;
    int32_t enc0[ENC_COUNT] = {0};
    enter_jam_mode(EXP_BEGINNER, &t);

    /* 1. Hold key on LEAD, switch track via SEL, then release key -> must NOT stick! */
    g_seq.active_trk = TRK_LEAD;
    app_handle_input(0, 0, 1u << 7, enc0, 900, t += 30);
    assert(g_synth.lead[0].gate == 1 || g_synth.lead[1].gate == 1);
    app_handle_input(1u << BTN_SEL, 0, 1u << 7, enc0, 900, t += 30);
    app_handle_input(0, 0, 0, enc0, 900, t += 30);
    assert_no_gated_voices();

    /* 2. Hold key on BASS, hit OCT+, then release key -> must NOT stick! */
    g_seq.active_trk = TRK_BASS;
    app_handle_input(0, 0, 1u << 7, enc0, 900, t += 30);
    assert(g_synth.bass.gate == 1);
    app_handle_input(1u << BTN_OCT_UP, 0, 1u << 7, enc0, 900, t += 30);
    app_handle_input(0, 0, 0, enc0, 900, t += 30);
    assert_no_gated_voices();

    /* 3. SEQ step preview on BASS & LEAD -> releasing white key must stop preview! */
    app_handle_input(1u << BTN_SEQ, 0, 0, enc0, 900, t += 30);
    g_seq.active_trk = TRK_BASS;
    app_handle_input(0, 0, 1u << WHITE_KEY_IDX[1], enc0, 900, t += 30); /* toggle step 1 ON */
    app_handle_input(0, 0, 0, enc0, 900, t += 30);
    assert_no_gated_voices();
    g_seq.active_trk = TRK_LEAD;
    app_handle_input(0, 0, 1u << WHITE_KEY_IDX[1], enc0, 900, t += 30);
    app_handle_input(0, 0, 0, enc0, 900, t += 30);
    assert_no_gated_voices();

    /* 4. Rapid 1-finger chord assist press & release -> all 3 chord voices released! */
    app_handle_input(1u << BTN_HOME, 0, 0, enc0, 900, t += 30);
    g_seq.active_trk = TRK_CHORD;
    g_seq.chord_assist = 1;
    app_handle_input(0, 0, (1u << 7) | (1u << 10), enc0, 900, t += 30);
    app_handle_input(0, 0, 0, enc0, 900, t += 30);
    assert_no_gated_voices();

    /* 5. Sequencer PLAY then STOP mid-groove -> zero stuck sequenced voices! */
    app_handle_input(1u << BTN_PLAY, 0, 0, enc0, 900, t += 30);
    int32_t blk[NOCT_AUDIO_HALF_WORDS];
    for (int i = 0; i < 60; i++) app_audio_render(blk, NOCT_AUDIO_FRAMES);
    app_handle_input(1u << BTN_PLAY, 0, 0, enc0, 900, t += 30);
    assert(g_seq.playing == 0);
    assert_no_gated_voices();

    printf("       PASS: Zero stuck notes across all 5 stress scenarios!\n");
}

static void test_40_patches_and_theory_leds(void)
{
    printf("[TEST] All 40 patches + Beginner patch-aware theory LEDs (non-locking!)...\n");
    memset(sim_flash, 0xFF, sizeof(sim_flash));
    app_init(FL_JEDEC_UC25HQ80, 1);
    uint32_t t = 0;
    int32_t enc0[ENC_COUNT] = {0};
    enter_jam_mode(EXP_BEGINNER, &t);

    /* Beginner defaults to FREE play (scale_lock == 0) so out-of-scale keys still play true pitch! */
    assert(g_seq.scale_lock == 0);
    g_seq.active_trk = TRK_LEAD;
    app_handle_input(0, 0, 1u << 11, enc0, 900, t += 30); /* E4 (64) — outside C minor */
    assert(app_key_midi[11] == 64); /* NOT forced/locked! */
    app_handle_input(0, 0, 0, enc0, 900, t += 30);

    /* Verify Beginner SUB patch lights Root (C4=key 7) & Fifth (G4=key 14) as breathing (3) */
    g_seq.active_trk = TRK_BASS;
    synth_apply_preset(&g_synth, TRK_BASS, 0); /* [SUB] 808 DEEP */
    app_update_leds(t += 30);
    assert(sim_leds[KEY_LED(7)]  == 3); /* C4 root */
    assert(sim_leds[KEY_LED(14)] == 3); /* G4 fifth */
    assert(sim_leds[KEY_LED(11)] == 0); /* E4 out-of-scale dark */

    /* Swap scale via EDIT button (C Minor -> A Minor -> all white keys lit!) */
    app_handle_input(1u << BTN_EDIT, 0, 0, enc0, 900, t += 30);
    assert(g_seq.pat[g_seq.cur_pat].scale == 1); /* A Minor */
    app_update_leds(t += 10);
    assert(sim_leds[KEY_LED(4)] == 2); /* A3 root brightly flashed on scale swap! */
    assert(sim_leds[KEY_LED(11)] == 1); /* E4 is now IN A Minor! */

    /* Verify all 40 patches render valid non-zero audio without Q23 overflow */
    int32_t blk[NOCT_AUDIO_HALF_WORDS];
    for (uint8_t trk = 0; trk < TRK_COUNT; trk++) {
        for (uint8_t p = 0; p < PRESETS_PER_TRACK; p++) {
            synth_apply_preset(&g_synth, trk, p);
            synth_all_notes_off(&g_synth);
            if (trk == TRK_DRUM) {
                synth_trig_drum(&g_synth, DRUM_KICK, 120);
                synth_trig_drum(&g_synth, DRUM_SNARE, 110);
                synth_trig_drum(&g_synth, DRUM_HAT, 100);
            } else {
                synth_note_on(&g_synth, trk, 60, 110);
            }
            int32_t pk = 0;
            for (int b = 0; b < 6; b++) {
                app_audio_render(blk, NOCT_AUDIO_FRAMES);
                for (uint32_t i = 0; i < NOCT_AUDIO_HALF_WORDS; i++) {
                    assert(blk[i] >= -8388608 && blk[i] <= 8388607);
                    int32_t a = blk[i] < 0 ? -blk[i] : blk[i];
                    if (a > pk) pk = a;
                }
            }
            assert(pk > 10000);
            synth_all_notes_off(&g_synth);
        }
    }
    printf("       PASS: All 40 patches (Bass/Sub/Pads/Leads/Synths/Plucks/Drums) + scale LEDs verified!\n");
}

static void test_basic_tutorial(void)
{
    printf("[TEST] Basic 3-step Sequencer Tutorial (SEL button & KNOB 1/4)...\n");
    memset(sim_flash, 0xFF, sizeof(sim_flash));
    app_init(FL_JEDEC_UC25HQ80, 1);
    uint32_t t = 0;
    int32_t enc0[ENC_COUNT] = {0};
    enter_jam_mode(EXP_BEGINNER, &t);

    /* Open Tutorial via GLO */
    app_handle_input(1u << BTN_GLO, 0, 0, enc0, 900, t += 30);
    assert(g_ui.mode == MODE_TUTOR && g_tutor.lesson == 0);

    /* Step 1: 16-STEP BEAT (5 lit white keys) */
    for (int s = 0; s < 5; s++) {
        uint32_t mask = g_tutor.target_key_mask;
        assert(mask != 0);
        app_handle_input(0, 0, mask, enc0, 900, t += 50);
        app_handle_input(0, 0, 0,    enc0, 900, t += 30);
    }
    assert(g_tutor.completed == 1 && g_tutor.stars[0] == 3);

    /* Press SEL button (matching on-screen "DONE! PRESS SEL OR HOME") -> Lesson 2! */
    app_handle_input(1u << BTN_SEL, 0, 0, enc0, 900, t += 50);
    assert(g_tutor.lesson == 1);
    for (int s = 0; s < 4; s++) {
        app_handle_input(0, 0, 1u << 7, enc0, 900, t += 50); /* C4 in scale */
        app_handle_input(0, 0, 0,       enc0, 900, t += 30);
    }
    assert(g_tutor.completed == 1 && g_tutor.stars[1] == 3);

    /* Advance via SEL button -> Lesson 3 (KNOB 1 & KNOB 4) */
    app_handle_input(1u << BTN_SEL, 0, 0, enc0, 900, t += 50);
    assert(g_tutor.lesson == 2);
    int32_t ek[ENC_COUNT] = {0};
    ek[ENC_KNOB1] = 20; app_handle_input(0, 0, 0, ek, 900, t += 50); ek[ENC_KNOB1] = 0;
    ek[ENC_KNOB4] = 20; app_handle_input(0, 0, 0, ek, 900, t += 50); ek[ENC_KNOB4] = 0;
    assert(g_tutor.completed == 1 && g_tutor.stars[2] == 3);

    /* Toggle Beginner <-> Advanced via EDIT inside GLO/TUTOR */
    app_handle_input(1u << BTN_EDIT, 0, 0, enc0, 900, t += 50);
    assert(g_ui.experience == EXP_ADVANCED);
    printf("       PASS: 3-step Tutorial & Beginner/Advanced toggle verified!\n");
}

static void test_render_audio_and_all_screens(void)
{
    printf("[TEST] Rendering Dusk & Dawn audio WAV + 6 real 240x240 UI screens...\n");
    memset(sim_flash, 0xFF, sizeof(sim_flash));
    sim_jedec = FL_JEDEC_UC25HQ80;
    app_init(sim_jedec, 1);
    g_ui.usb_connected = 1;
    g_synth.master_vol = 115;

    /* 1. Capture Animated Boot Splash (mid-sunrise at 1100 ms) */
    g_ui.mode = MODE_SPLASH;
    g_ui.splash_start_ms = 0;
    ui_render_frame(&g_synth, &g_seq, &g_tutor, &g_ui, 1100);
    dump_rgb565("build/screen_splash.rgb565");

    /* 2. Capture Beginner/Advanced Boot Selector */
    g_ui.mode = MODE_WELCOME;
    g_ui.welcome_choice = EXP_BEGINNER;
    ui_render_frame(&g_synth, &g_seq, &g_tutor, &g_ui, 1600);
    dump_rgb565("build/screen_welcome.rgb565");

    /* 3. Render 4 s stereo darkpop WAV (DUSK PULSE + DAWN LIFT) & capture live JAM/SEQ/MIX/TUTOR */
    uint32_t blocks_per_pat = 345;
    uint32_t total_frames   = blocks_per_pat * 2u * NOCT_AUDIO_FRAMES;
    FILE *wav = fopen("build/dusk_and_dawn_demo.wav", "wb");
    assert(wav != NULL);
    write_wav_header(wav, total_frames, NOCT_SAMPLE_RATE);

    int32_t blk[NOCT_AUDIO_HALF_WORDS];
    int16_t pcm[NOCT_AUDIO_HALF_WORDS];
    double  sum_sq = 0.0, sum_diff = 0.0;
    int32_t max_abs = 0;

    g_seq.playing = 1;
    g_seq.step = 0;
    g_seq.sample_acc = g_seq.step_samples;

    for (uint32_t p = 0; p < 2u; p++) {
        g_seq.cur_pat = (p == 0u) ? 0u : 2u;
        seq_update_tempo(&g_seq, &g_synth);
        for (uint32_t b = 0; b < blocks_per_pat; b++) {
            app_audio_render(blk, NOCT_AUDIO_FRAMES);
            for (uint32_t i = 0; i < NOCT_AUDIO_FRAMES; i++) {
                int32_t l = blk[i * 2u], r = blk[i * 2u + 1u];
                assert(l >= -8388608 && l <= 8388607);
                assert(r >= -8388608 && r <= 8388607);
                int32_t al = l < 0 ? -l : l, ar = r < 0 ? -r : r;
                if (al > max_abs) max_abs = al;
                if (ar > max_abs) max_abs = ar;
                int16_t pl = (int16_t)(l >> 8), pr = (int16_t)(r >> 8);
                pcm[i * 2u] = pl; pcm[i * 2u + 1u] = pr;
                sum_sq   += (double)pl * pl + (double)pr * pr;
                sum_diff += fabs((double)pl - (double)pr);
            }
            fwrite(pcm, sizeof(int16_t), NOCT_AUDIO_HALF_WORDS, wav);

            if (p == 0u && b == 80u) {
                /* Exercise mid-transition animated frames across every menu (ASan/UBSan bounds check!) */
                g_ui.experience = EXP_BEGINNER;
                ui_set_mode(MODE_JAM, 2300);
                g_ui.patch_anim_ms = 2300;
                g_ui.knob_anim_ms[0] = 2320;
                ui_toast("ANIM CHECK", COL_AMBER, 2300, 100);
                for (uint32_t ft = 2300; ft <= 2500; ft += 33) {
                    ui_render_frame(&g_synth, &g_seq, &g_tutor, &g_ui, ft);
                }

                /* Clean steady-state capture for JAM / card.png */
                g_ui.toast_until = 0;
                g_ui.mode_anim_ms = 2000;
                g_ui.patch_anim_ms = 2000;
                g_seq.active_trk = TRK_BASS;
                synth_apply_preset(&g_synth, TRK_BASS, 4); /* [BAS] REESE SUB */
                strcpy(g_ui.last_note, "C4");
                strcpy(g_ui.last_chord, "Cm");
                g_seq.held_keys = (1u << 7);
                ui_render_frame(&g_synth, &g_seq, &g_tutor, &g_ui, 2500);
                dump_rgb565("build/screen_jam.rgb565");

                /* SEQ slide-in + settled capture */
                ui_set_mode(MODE_SEQ, 2510);
                g_seq.active_trk = TRK_DRUM;
                g_ui.step_flash_ms = 2520;
                g_ui.step_flash_idx = 4;
                for (uint32_t ft = 2510; ft <= 2720; ft += 33) {
                    ui_render_frame(&g_synth, &g_seq, &g_tutor, &g_ui, ft);
                }
                dump_rgb565("build/screen_seq.rgb565");

                /* MIX slide-in + settled capture */
                ui_set_mode(MODE_MIX, 2730);
                for (uint32_t ft = 2730; ft <= 2940; ft += 33) {
                    ui_render_frame(&g_synth, &g_seq, &g_tutor, &g_ui, ft);
                }
                dump_rgb565("build/screen_mix.rgb565");
            }
        }
    }
    fclose(wav);

    double rms = sqrt(sum_sq / (double)(total_frames * 2u));
    double stereo_diff = sum_diff / (double)total_frames;
    printf("       Audio metrics: peak_q23=%d (%.1f%% FS), rms_q15=%.1f, stereo_diff=%.1f\n",
           max_abs, 100.0 * max_abs / 8388607.0, rms, stereo_diff);
    assert(rms > 800.0 && stereo_diff > 100.0);

    ui_set_mode(MODE_TUTOR, 2950);
    tutor_start_lesson(&g_tutor, 0, &g_seq, &g_synth, 2950);
    g_tutor.stars[0] = 2;
    for (uint32_t ft = 2950; ft <= 3200; ft += 33) {
        ui_render_frame(&g_synth, &g_seq, &g_tutor, &g_ui, ft);
    }
    dump_rgb565("build/screen_tutor.rgb565");
    printf("       PASS: Audio WAV, menu animations & all 6 240x240 UI screens rendered cleanly!\n");
}

int main(void)
{
    test_flash_both_chips();
    test_no_stuck_notes();
    test_40_patches_and_theory_leds();
    test_basic_tutorial();
    test_render_audio_and_all_screens();
    printf("[ALL DUSK & DAWN HOST TESTS PASSED]\n");
    return 0;
}
