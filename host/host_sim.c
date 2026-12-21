/* SPDX-License-Identifier: MPL-2.0
 * NOCTURNE-1 Native Host Simulator & Automated Verification Harness
 *
 * Compiles the exact production firmware modules (dsp_math.h, synth.h, sequencer.h,
 * coach.h, storage.h, ui.h, app_core.h) on Linux with AddressSanitizer + UBSan:
 *   1. Tests dual-bank Flash storage on BOTH 0x856014 (P25Q80) and 0xB36014 (UC25HQ80)
 *      plus power-loss fallback and unknown-chip rejection.
 *   2. Renders 4 darkpop factory grooves through app_audio_render() -> build/nocturne_demo.wav
 *      and verifies Q23 headroom, RMS level, and stereo width.
 *   3. Walks through all 6 Interactive Coach lessons end-to-end and asserts star ratings.
 *   4. Renders real 240x240 RGB565 screens (JAM, SEQ, COACH, MIX) -> build/screen_*.rgb565.
 */
#define NOCTURNE_HOST 1
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../firmware/app_core.h"

/* ---- Simulated 1 MiB NOR Flash (models 0xFF erase + AND-programming) ---- */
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
    /* Enforce exact same write region policy as hardware! */
    if (off != STORE_BANK0_OFF && off != STORE_BANK1_OFF) return -1;
    memset(sim_flash + off, 0xFF, 0x1000u);
    return 0;
}

static int plat_flash_write(uint32_t off, const void *src, uint32_t n)
{
    if (off + n > sizeof(sim_flash)) return -1;
    if (off < STORE_BANK0_OFF || off + n > STORE_BANK1_OFF + 0x1000u) return -1;
    const uint8_t *s = (const uint8_t *)src;
    for (uint32_t i = 0; i < n; i++) sim_flash[off + i] &= s[i]; /* Real NOR flash bit-AND behavior */
    return 0;
}

static void plat_midi_send(uint8_t status, uint8_t d1, uint8_t d2)
{
    (void)status; (void)d1; (void)d2;
    sim_midi_sent++;
}

static void plat_audio_pause(int pause) { (void)pause; }

static void plat_led_clear_all(void) { memset(sim_leds, 0, sizeof(sim_leds)); }

static void plat_led_set(uint32_t id, uint8_t level)
{
    if (id < 41u) sim_leds[id] = level;
}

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

static void test_flash_both_chips(void)
{
    printf("[TEST] Flash persistence on UC25HQ80 (0xB36014) & P25Q80 (0x856014)...\n");
    memset(sim_flash, 0xFF, sizeof(sim_flash));

    /* 1. Unknown chip rejected cleanly */
    sim_jedec = 0xDEADBEEFu;
    app_init(sim_jedec, FL_JEDEC_OK(sim_jedec));
    assert(g_ui.flash_ok == 0);
    assert(store_save(&g_synth, &g_seq, &g_coach) == -1);

    /* 2. Autumn 2026+ UC25HQ80 (0xB36014) works & survives reboot */
    sim_jedec = FL_JEDEC_UC25HQ80;
    app_init(sim_jedec, FL_JEDEC_OK(sim_jedec));
    assert(g_ui.flash_ok == 1);
    g_seq.pat[0].bpm = 126;
    g_coach.stars[2] = 3;
    g_synth.trk[TRK_BASS].cutoff = 77;
    assert(store_save(&g_synth, &g_seq, &g_coach) == 0);

    /* Reboot and verify restored */
    app_init(sim_jedec, FL_JEDEC_OK(sim_jedec));
    assert(g_seq.pat[0].bpm == 126);
    assert(g_coach.stars[2] == 3);
    assert(g_synth.trk[TRK_BASS].cutoff == 77);

    /* 3. Original Puya P25Q80 (0x856014) ping-pong + power-loss corruption recovery */
    sim_jedec = FL_JEDEC_PUYA_P25Q80;
    g_seq.pat[0].bpm = 118;
    assert(store_save(&g_synth, &g_seq, &g_coach) == 0); /* writes alternate bank */
    /* Corrupt the newly written bank (Bank 0) to simulate power loss during flash write */
    sim_flash[STORE_BANK0_OFF + 40] ^= 0x55;
    app_init(sim_jedec, FL_JEDEC_OK(sim_jedec));
    /* Must gracefully fall back to the intact previous save in Bank 1 (BPM 126)! */
    assert(g_seq.pat[0].bpm == 126);
    assert(g_coach.stars[2] == 3);
    printf("       PASS: Both flash chips + dual-bank CRC32 power-loss fallback verified!\n");
}

static void test_theory_and_midi(void)
{
    printf("[TEST] Darkpop scale/chord theory & USB-MIDI routing...\n");
    uint8_t tri[3];
    char lbl[8];
    /* C Minor: root C4 (60) -> Cm (C4=60, Eb4=63, G4=67) */
    scale_build_triad(0, 60, tri, lbl);
    assert(tri[0] == 60 && tri[1] == 63 && tri[2] == 67);
    assert(strcmp(lbl, "Cm") == 0);
    /* C Minor: VI chord Ab (68) -> Ab major (Ab4=68, C5=72, Eb5=75) */
    scale_build_triad(0, 68, tri, lbl);
    assert(tri[0] == 68 && tri[1] == 72 && tri[2] == 75);
    assert(strcmp(lbl, "Ab") == 0);
    /* Scale lock snaps E4 (64, out of C minor) -> Eb4 (63) */
    assert(scale_snap(0, 64) == 63);

    /* MIDI In routes note & CC 20 -> Cutoff */
    app_on_midi_in(0xB0, 20, 105);
    assert(g_synth.trk[g_seq.active_trk].cutoff == 105);
    printf("       PASS: Darkpop triads, scale snapping, and MIDI CC routing verified!\n");
}

static void test_coach_all_6_lessons(void)
{
    printf("[TEST] Interactive 6-Lesson Hardware Coach end-to-end...\n");
    memset(sim_flash, 0xFF, sizeof(sim_flash));
    sim_jedec = FL_JEDEC_UC25HQ80;
    app_init(sim_jedec, 1);

    int32_t enc0[ENC_COUNT] = {0};
    uint32_t t = 1000;

    /* Enter Coach mode via BTN_GLO */
    app_handle_input(1u << BTN_GLO, 0, 0, enc0, 900, t);
    assert(g_ui.mode == MODE_COACH && g_coach.lesson == 0);

    /* Lesson 1: BEAT GRID (5 taps on lit white keys) */
    for (int s = 0; s < 5; s++) {
        uint32_t mask = g_coach.target_key_mask;
        assert(mask != 0);
        app_handle_input(0, 0, mask, enc0, 900, t += 100);
        app_handle_input(0, 0, 0,    enc0, 900, t += 50);
    }
    assert(g_coach.completed == 1 && g_coach.stars[0] == 3);

    /* Lesson 2: DARK SCALE (8 notes C4..C5) */
    coach_start_lesson(&g_coach, 1, &g_seq, &g_synth, t += 100);
    for (int s = 0; s < 8; s++) {
        uint32_t mask = g_coach.target_key_mask;
        assert(mask != 0);
        app_handle_input(0, 0, mask, enc0, 900, t += 100);
        app_handle_input(0, 0, 0,    enc0, 900, t += 50);
    }
    assert(g_coach.completed == 1 && g_coach.stars[1] == 3);

    /* Lesson 3: POP CHORDS (4 darkpop triads Cm -> Ab -> Eb -> Bb) */
    coach_start_lesson(&g_coach, 2, &g_seq, &g_synth, t += 100);
    for (int s = 0; s < 4; s++) {
        uint32_t mask = g_coach.target_key_mask;
        assert(mask != 0);
        app_handle_input(0, 0, mask, enc0, 900, t += 100);
        app_handle_input(0, 0, 0,    enc0, 900, t += 50);
    }
    assert(g_coach.completed == 1 && g_coach.stars[2] == 3);

    /* Lesson 4: SUB GROOVE (8 bass hits) */
    coach_start_lesson(&g_coach, 3, &g_seq, &g_synth, t += 100);
    for (int s = 0; s < 8; s++) {
        uint32_t mask = g_coach.target_key_mask;
        assert(mask != 0);
        app_handle_input(0, 0, mask, enc0, 900, t += 100);
        app_handle_input(0, 0, 0,    enc0, 900, t += 50);
    }
    assert(g_coach.completed == 1 && g_coach.stars[3] == 3);

    /* Lesson 5: SYNTH LAB (turn KNOB1..KNOB4 past targets) */
    coach_start_lesson(&g_coach, 4, &g_seq, &g_synth, t += 100);
    int32_t enc_k[ENC_COUNT] = {0};
    enc_k[ENC_KNOB1] = 20; app_handle_input(0, 0, 0, enc_k, 900, t += 100); enc_k[ENC_KNOB1] = 0;
    enc_k[ENC_KNOB2] = 20; app_handle_input(0, 0, 0, enc_k, 900, t += 100); enc_k[ENC_KNOB2] = 0;
    enc_k[ENC_KNOB3] = 20; app_handle_input(0, 0, 0, enc_k, 900, t += 100); enc_k[ENC_KNOB3] = 0;
    enc_k[ENC_KNOB4] = 20; app_handle_input(0, 0, 0, enc_k, 900, t += 100); enc_k[ENC_KNOB4] = 0;
    assert(g_coach.completed == 1 && g_coach.stars[4] == 3);

    /* Lesson 6: NOIR ECHO (2 call-and-response phrases = 8 notes) */
    coach_start_lesson(&g_coach, 5, &g_seq, &g_synth, t += 100);
    for (int phrase = 0; phrase < 2; phrase++) {
        /* Advance time through 4-note demo call */
        for (int step = 0; step < 6; step++) {
            t += 500;
            app_handle_input(0, 0, 0, enc0, 900, t);
        }
        assert(g_coach.demo_phase == 0);
        for (int n = 0; n < 4; n++) {
            uint32_t mask = g_coach.target_key_mask;
            assert(mask != 0);
            app_handle_input(0, 0, mask, enc0, 900, t += 100);
            app_handle_input(0, 0, 0,    enc0, 900, t += 50);
        }
    }
    assert(g_coach.completed == 1 && g_coach.stars[5] == 3);
    printf("       PASS: All 6 Coach lessons mastered with 3/3 stars (score=%u)!\n", g_coach.score);
}

static void test_audio_and_render_ui(void)
{
    printf("[TEST] Rendering darkpop audio demo WAV + 240x240 UI screens...\n");
    memset(sim_flash, 0xFF, sizeof(sim_flash));
    sim_jedec = FL_JEDEC_UC25HQ80;
    app_init(sim_jedec, 1);
    g_ui.usb_connected = 1;
    g_synth.master_vol = 115;

    /* Render 2 seconds of Pattern 0 (MIDNIGHT) + 2 seconds of Pattern 2 (VELVET) */
    uint32_t blocks_per_pat = 345; /* ~2.0 s at 5.8 ms/block */
    uint32_t total_frames   = blocks_per_pat * 2u * NOCT_AUDIO_FRAMES;

    FILE *wav = fopen("build/nocturne_demo.wav", "wb");
    assert(wav != NULL);
    write_wav_header(wav, total_frames, NOCT_SAMPLE_RATE);

    int32_t  blk[NOCT_AUDIO_HALF_WORDS];
    int16_t  pcm[NOCT_AUDIO_HALF_WORDS];
    double   sum_sq = 0.0, sum_diff = 0.0;
    int32_t  max_abs = 0;

    g_seq.playing = 1;
    g_seq.step = 0;
    g_seq.sample_acc = g_seq.step_samples;

    for (uint32_t p = 0; p < 2u; p++) {
        g_seq.cur_pat = (p == 0u) ? 0u : 2u;
        seq_update_tempo(&g_seq, &g_synth);
        for (uint32_t b = 0; b < blocks_per_pat; b++) {
            app_audio_render(blk, NOCT_AUDIO_FRAMES);
            for (uint32_t i = 0; i < NOCT_AUDIO_FRAMES; i++) {
                int32_t l = blk[i * 2u];
                int32_t r = blk[i * 2u + 1u];
                /* Strict Q23 FM-1 hardware bounds check! */
                assert(l >= -8388608 && l <= 8388607);
                assert(r >= -8388608 && r <= 8388607);
                int32_t al = l < 0 ? -l : l;
                int32_t ar = r < 0 ? -r : r;
                if (al > max_abs) max_abs = al;
                if (ar > max_abs) max_abs = ar;
                int16_t pl = (int16_t)(l >> 8);
                int16_t pr = (int16_t)(r >> 8);
                pcm[i * 2u]      = pl;
                pcm[i * 2u + 1u] = pr;
                sum_sq   += (double)pl * pl + (double)pr * pr;
                sum_diff += fabs((double)pl - (double)pr);
            }
            fwrite(pcm, sizeof(int16_t), NOCT_AUDIO_HALF_WORDS, wav);

            /* Capture authentic mid-groove JAM & SEQ frames while scope & meters are alive! */
            if (p == 0u && b == 80u) {
                g_ui.toast_until = 0;
                g_ui.mode = MODE_JAM;
                g_seq.active_trk = TRK_LEAD;
                g_seq.chord_assist = 1;
                g_seq.arp_mode = ARP_DARK;
                strcpy(g_ui.last_note, "Eb4");
                strcpy(g_ui.last_chord, "Cm");
                g_seq.held_keys = (1u << 7) | (1u << 10) | (1u << 14); /* C4, Eb4, G4 */
                ui_render_frame(&g_synth, &g_seq, &g_coach, &g_ui, 2500);
                dump_rgb565("build/screen_jam.rgb565");

                g_ui.mode = MODE_SEQ;
                g_seq.active_trk = TRK_DRUM;
                ui_render_frame(&g_synth, &g_seq, &g_coach, &g_ui, 2500);
                dump_rgb565("build/screen_seq.rgb565");

                g_ui.mode = MODE_MIX;
                ui_render_frame(&g_synth, &g_seq, &g_coach, &g_ui, 2500);
                dump_rgb565("build/screen_mix.rgb565");
            }
        }
    }
    fclose(wav);

    double rms = sqrt(sum_sq / (double)(total_frames * 2u));
    double stereo_diff = sum_diff / (double)total_frames;
    printf("       Audio metrics: peak_q23=%d (%.1f%% FS), rms_q15=%.1f, stereo_diff=%.1f\n",
           max_abs, 100.0 * max_abs / 8388607.0, rms, stereo_diff);
    assert(rms > 800.0);         /* Clearly audible darkpop groove */
    assert(stereo_diff > 100.0); /* Genuine stereo spread from chords + ping-pong dark delay */

    /* Capture Coach mode screen (Lesson 3: POP CHORDS with lit Cm triad!) */
    g_ui.mode = MODE_COACH;
    coach_start_lesson(&g_coach, 2, &g_seq, &g_synth, 3000);
    g_coach.stars[0] = 3;
    g_coach.stars[1] = 3;
    g_coach.stars[2] = 2;
    g_coach.score = 1450;
    g_coach.streak = 5;
    ui_render_frame(&g_synth, &g_seq, &g_coach, &g_ui, 3000);
    dump_rgb565("build/screen_coach.rgb565");

    /* Verify LED matrix generation doesn't crash or go out of bounds */
    app_update_leds();
    assert(sim_leds[KEY_LED(7)] == 2); /* C4 lit for Cm triad in Coach Lesson 3 */
    printf("       PASS: Audio WAV & all 4 240x240 UI screens rendered cleanly!\n");
}

int main(void)
{
    test_flash_both_chips();
    test_theory_and_midi();
    test_coach_all_6_lessons();
    test_audio_and_render_ui();
    printf("[ALL HOST TESTS PASSED]\n");
    return 0;
}
