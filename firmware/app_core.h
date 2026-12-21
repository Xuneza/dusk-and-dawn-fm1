/* SPDX-License-Identifier: MPL-2.0
 * NOCTURNE-1 Application Core (Portable between Bare-Metal FM-1 Hardware & Host Simulator)
 *
 * Coordinates:
 *   - 14 Buttons, 7 Encoders, 27 Note Keys, and MASTER Pot
 *   - 4-Track Darkpop Synth + 16-Step Sequencer + 6-Lesson Interactive Coach
 *   - USB-MIDI In/Out (external keyboards & DAW sync)
 *   - 41-LED Physical Feedback Matrix (scale lighting, 16-step playhead, coach guidance)
 *   - Audio-safe Dual-Bank Flash Saving (Puya P25Q80 0x856014 & UC25HQ80 0xB36014)
 */
#pragma once
#include <stdint.h>
#include "nocturne_config.h"
#include "synth.h"
#include "sequencer.h"
#include "coach.h"
#include "storage.h"
#include "ui.h"

/* Optional platform hooks (implemented in nocturne.c on hardware, host_sim.c on host) */
static void plat_midi_send(uint8_t status, uint8_t d1, uint8_t d2);
static void plat_audio_pause(int pause);
static void plat_led_clear_all(void);
static void plat_led_set(uint32_t id, uint8_t level); /* 0=off, 1=dim, 2=lit, 3=breath */

static uint32_t app_prev_keys = 0;
static uint8_t  app_key_midi[KEY_COUNT]; /* tracks actual sounding MIDI note per physical key */
static uint8_t  app_key_triad[KEY_COUNT][3];
static uint8_t  app_key_is_chord[KEY_COUNT];

static void app_init(uint32_t flash_jedec, uint8_t flash_ok)
{
    uint32_t i;
    synth_init(&g_synth);
    seq_init(&g_seq, &g_synth);
    coach_init(&g_coach);
    for (i = 0; i < sizeof(g_ui); i++) ((uint8_t *)&g_ui)[i] = 0;
    for (i = 0; i < KEY_COUNT; i++) {
        app_key_midi[i] = 0;
        app_key_is_chord[i] = 0;
    }
    app_prev_keys = 0;

    g_ui.mode        = MODE_JAM;
    g_ui.drum_lane   = DRUM_KICK;
    g_ui.flash_jedec = flash_jedec;
    g_ui.flash_ok    = flash_ok;

    /* Load saved user patterns, track tweaks & Coach stars if present in Flash */
    if (flash_ok) {
        if (store_load(&g_synth, &g_seq, &g_coach) == 0) {
            ui_toast("LOADED FROM FLASH", COL_GREEN, 0, 1400);
        } else {
            ui_toast("NOCTURNE-1 READY", COL_MAGENTA, 0, 1400);
        }
    } else {
        ui_toast("RAM MODE (UNKNOWN FL)", COL_AMBER, 0, 2000);
    }
}

/* Called from ALNK0 audio ISR (256 stereo frames @ 44117.647 Hz) */
static void app_audio_render(int32_t *out_q23, uint32_t frames)
{
    seq_tick_audio(&g_seq, &g_synth, frames);
    synth_render(&g_synth, out_q23, frames);
}

/* Handle incoming USB-MIDI note messages */
static void app_on_midi_in(uint8_t status, uint8_t d1, uint8_t d2)
{
    uint8_t type = status & 0xF0u;
    uint8_t ch   = status & 0x0Fu;
    uint8_t trk  = (ch < TRK_COUNT) ? ch : g_seq.active_trk;
    if (type == 0x90u && d2 > 0u) {
        uint8_t note = g_seq.scale_lock && trk != TRK_DRUM
                       ? scale_snap(g_seq.pat[g_seq.cur_pat].scale, d1)
                       : d1;
        synth_note_on(&g_synth, trk, note, d2);
        format_note_name(note, g_ui.last_note);
    } else if (type == 0x80u || (type == 0x90u && d2 == 0u)) {
        synth_note_off(&g_synth, trk, d1);
    } else if (type == 0xB0u) {
        /* Standard FM-1 CC 20..23 -> Knobs 1..4 */
        track_params_t *tp = &g_synth.trk[g_seq.active_trk];
        if (d1 == 20u || d1 == 74u) tp->cutoff     = d2;
        if (d1 == 21u || d1 == 71u) tp->fm_reso    = d2;
        if (d1 == 22u || d1 == 72u) tp->decay      = d2;
        if (d1 == 23u || d1 == 91u) tp->delay_send = d2;
    }
}

static void app_clamp_add(uint8_t *val, int32_t delta, uint8_t lo, uint8_t hi)
{
    int32_t v = (int32_t)*val + delta;
    if (v < (int32_t)lo) v = (int32_t)lo;
    if (v > (int32_t)hi) v = (int32_t)hi;
    *val = (uint8_t)v;
}

/* Process buttons, encoders, keys, and MASTER pot from main loop */
static void app_handle_input(uint32_t btn_pressed, uint32_t btn_held,
                             uint32_t keys_now, const int32_t enc_delta[ENC_COUNT],
                             int32_t master_adc, uint32_t now_ms)
{
    uint32_t i;
    pattern_t *pt = &g_seq.pat[g_seq.cur_pat];

    /* 1. MASTER pot -> smooth 0..127 volume */
    if (master_adc >= 0) {
        int32_t v = (master_adc * 127) / 1023;
        if (v < 0) v = 0;
        if (v > 127) v = 127;
        g_synth.master_vol = (uint8_t)v;
    }

    /* 2. Buttons (rising edges) */
    if (btn_pressed & (1u << BTN_PLAY)) {
        g_seq.playing ^= 1u;
        if (g_seq.playing) {
            g_seq.step = 0;
            g_seq.sample_acc = g_seq.step_samples; /* trigger step 0 immediately! */
        } else {
            g_seq.recording = 0;
            seq_stop_voices(&g_seq, &g_synth);
        }
    }
    if (btn_pressed & (1u << BTN_REC)) {
        if (g_ui.mode == MODE_SEQ) {
            /* Clear active track in current pattern */
            uint8_t t = g_seq.active_trk;
            for (i = 0; i < SEQ_STEPS; i++) {
                if (t == TRK_DRUM)       pt->drum[g_ui.drum_lane][i] = 0;
                else if (t == TRK_BASS)  { pt->bass_note[i] = 0;  pt->bass_vel[i] = 0; }
                else if (t == TRK_CHORD) { pt->chord_note[i] = 0; pt->chord_vel[i] = 0; }
                else                     { pt->lead_note[i] = 0;  pt->lead_vel[i] = 0; }
            }
            ui_toast("CLEARED TRACK", COL_ROSE, now_ms, 1000);
        } else {
            g_seq.recording ^= 1u;
            if (g_seq.recording && !g_seq.playing) {
                g_seq.playing = 1;
                g_seq.step = 0;
                g_seq.sample_acc = g_seq.step_samples;
            }
            ui_toast(g_seq.recording ? "LIVE REC ON" : "LIVE REC OFF", COL_ROSE, now_ms, 900);
        }
    }
    if (btn_pressed & (1u << BTN_HOME)) {
        if (g_ui.mode == MODE_COACH) {
            /* Restore all tracks unmuted when leaving Coach */
            for (i = 0; i < TRK_COUNT; i++) g_synth.trk[i].mute = 0;
        }
        g_ui.mode = MODE_JAM;
    }
    if (btn_pressed & (1u << BTN_SEQ)) {
        if (g_ui.mode == MODE_COACH) {
            for (i = 0; i < TRK_COUNT; i++) g_synth.trk[i].mute = 0;
        }
        g_ui.mode = MODE_SEQ;
    }
    if (btn_pressed & (1u << BTN_GLO)) {
        g_ui.mode = MODE_COACH;
        coach_start_lesson(&g_coach, g_coach.lesson, &g_seq, &g_synth, now_ms);
    }
    if (btn_pressed & (1u << BTN_FX)) {
        g_ui.mode = (g_ui.mode == MODE_MIX) ? MODE_JAM : MODE_MIX;
    }
    if (btn_pressed & (1u << BTN_SEL)) {
        g_seq.active_trk = (uint8_t)((g_seq.active_trk + 1u) % TRK_COUNT);
    }
    if (btn_pressed & (1u << BTN_ENV)) {
        uint8_t t = g_seq.active_trk;
        uint8_t np = (uint8_t)((g_synth.trk[t].preset + 1u) & 3u);
        synth_apply_preset(&g_synth, t, np);
        ui_toast(TRACK_PRESETS[t][np].name, TRACK_COLS[t], now_ms, 1000);
    }
    if (btn_pressed & (1u << BTN_LFO)) {
        g_seq.scale_lock ^= 1u;
        ui_toast(g_seq.scale_lock ? "SCALE LOCK ON" : "SCALE LOCK OFF", COL_VIOLET, now_ms, 1000);
    }
    if (btn_pressed & (1u << BTN_ARP)) {
        if (g_seq.active_trk == TRK_CHORD) {
            g_seq.chord_assist ^= 1u;
            ui_toast(g_seq.chord_assist ? "1-FINGER CHORDS ON" : "1-FINGER CHORDS OFF", COL_MAGENTA, now_ms, 1100);
        } else {
            g_seq.arp_mode = (uint8_t)((g_seq.arp_mode + 1u) % ARP_COUNT);
            ui_toast(g_seq.arp_mode ? "DARK ARP ENABLED" : "ARP OFF", COL_CYAN, now_ms, 1000);
        }
    }
    if (btn_pressed & (1u << BTN_EDIT)) {
        if (g_seq.active_trk == TRK_DRUM) {
            g_ui.drum_lane = (uint8_t)((g_ui.drum_lane + 1u) % DRUM_LANES);
        } else {
            g_synth.delay_div = (uint8_t)((g_synth.delay_div + 1u) % 3u);
            seq_update_tempo(&g_seq, &g_synth);
            ui_toast(g_synth.delay_div == 0 ? "DELAY 1/8 DOTTED" :
                     (g_synth.delay_div == 1 ? "DELAY 1/8 STRAIGHT" : "DELAY 1/4"), COL_CYAN, now_ms, 1000);
        }
    }
    if (btn_pressed & (1u << BTN_OCT_DOWN)) {
        if (g_seq.octave_shift > -2) g_seq.octave_shift--;
        ui_toast("OCTAVE DOWN", COL_DIM, now_ms, 700);
    }
    if (btn_pressed & (1u << BTN_OCT_UP)) {
        if (g_seq.octave_shift < 2) g_seq.octave_shift++;
        ui_toast("OCTAVE UP", COL_DIM, now_ms, 700);
    }
    if (btn_pressed & (1u << BTN_SAVE)) {
        if (!g_ui.flash_ok) {
            ui_toast("NO FLASH (RAM ONLY)", COL_ROSE, now_ms, 1400);
        } else {
            /* Audio-safe flash save: briefly pause DMA so sector erase causes zero DMA glitches */
            plat_audio_pause(1);
            int rc = store_save(&g_synth, &g_seq, &g_coach);
            plat_audio_pause(0);
            if (rc == 0) ui_toast("SAVED TO FLASH!", COL_GREEN, now_ms, 1400);
            else         ui_toast("FLASH SAVE ERROR", COL_ROSE, now_ms, 1400);
        }
    }

    /* 3. Encoders */
    if (enc_delta[ENC_SELECT]) {
        int32_t d = enc_delta[ENC_SELECT];
        if (g_ui.mode == MODE_COACH) {
            int32_t nl = ((int32_t)g_coach.lesson + d) % (int32_t)COACH_LESSONS;
            if (nl < 0) nl += (int32_t)COACH_LESSONS;
            coach_start_lesson(&g_coach, (uint8_t)nl, &g_seq, &g_synth, now_ms);
        } else {
            int32_t nt = ((int32_t)g_seq.active_trk + d) % (int32_t)TRK_COUNT;
            if (nt < 0) nt += (int32_t)TRK_COUNT;
            g_seq.active_trk = (uint8_t)nt;
        }
    }
    if (enc_delta[ENC_ALGORITHM]) {
        if (btn_held & (1u << BTN_LFO)) {
            /* Hold LFO + turn ALGORITHM -> pick Darkpop Scale */
            int32_t ns = ((int32_t)pt->scale + enc_delta[ENC_ALGORITHM]) % (int32_t)SCALE_COUNT;
            if (ns < 0) ns += (int32_t)SCALE_COUNT;
            pt->scale = (uint8_t)ns;
            ui_toast(DARK_SCALES[pt->scale].name, COL_CYAN, now_ms, 1000);
        } else {
            app_clamp_add(&pt->bpm, enc_delta[ENC_ALGORITHM] * 2, 70, 165);
            seq_update_tempo(&g_seq, &g_synth);
        }
    }
    if (enc_delta[ENC_PRESETS]) {
        int32_t np = ((int32_t)g_seq.cur_pat + enc_delta[ENC_PRESETS]) % (int32_t)PATTERN_COUNT;
        if (np < 0) np += (int32_t)PATTERN_COUNT;
        g_seq.cur_pat = (uint8_t)np;
        seq_update_tempo(&g_seq, &g_synth);
        ui_toast(g_seq.pat[g_seq.cur_pat].name, COL_MAGENTA, now_ms, 1100);
    }

    /* Knobs 1..4: control active track sound (or Mixer/FX in MODE_MIX) */
    if (g_ui.mode == MODE_MIX) {
        if (enc_delta[ENC_KNOB1]) app_clamp_add(&g_synth.trk[g_seq.active_trk].level, enc_delta[ENC_KNOB1] * 4, 0, 127);
        if (enc_delta[ENC_KNOB2]) app_clamp_add(&g_synth.delay_fb, enc_delta[ENC_KNOB2] * 4, 0, 115);
        if (enc_delta[ENC_KNOB3]) app_clamp_add(&g_synth.tape_drive, enc_delta[ENC_KNOB3] * 4, 0, 127);
        if (enc_delta[ENC_KNOB4]) app_clamp_add(&g_seq.swing, enc_delta[ENC_KNOB4] * 2, 0, 35);
    } else {
        track_params_t *tp = &g_synth.trk[g_seq.active_trk];
        if (enc_delta[ENC_KNOB1]) app_clamp_add(&tp->cutoff,     enc_delta[ENC_KNOB1] * 4, 0, 127);
        if (enc_delta[ENC_KNOB2]) app_clamp_add(&tp->fm_reso,    enc_delta[ENC_KNOB2] * 4, 0, 127);
        if (enc_delta[ENC_KNOB3]) app_clamp_add(&tp->decay,      enc_delta[ENC_KNOB3] * 4, 0, 127);
        if (enc_delta[ENC_KNOB4]) app_clamp_add(&tp->delay_send, enc_delta[ENC_KNOB4] * 4, 0, 127);
    }

    /* 4. Note Keys (27 keys: press & release edges) */
    uint32_t k_down = keys_now & ~app_prev_keys;
    uint32_t k_up   = app_prev_keys & ~keys_now;
    app_prev_keys   = keys_now;
    g_seq.held_keys = keys_now;

    for (i = 0; i < KEY_COUNT; i++) {
        if (k_down & (1u << i)) {
            if (g_ui.mode == MODE_MIX) {
                /* First 4 white keys toggle Track Mutes! */
                int8_t st = KEY_TO_STEP[i];
                if (st >= 0 && st < (int8_t)TRK_COUNT) {
                    g_synth.trk[st].mute ^= 1u;
                }
            } else if (g_ui.mode == MODE_SEQ) {
                /* 16 white keys = toggle steps 0..15; first 4 black keys = pick drum lane! */
                int8_t st = KEY_TO_STEP[i];
                if (st >= 0) {
                    uint8_t t = g_seq.active_trk;
                    if (t == TRK_DRUM) {
                        uint8_t *cell = &pt->drum[g_ui.drum_lane][st];
                        *cell = (*cell == 0u) ? 120u : 0u;
                        if (*cell) synth_trig_drum(&g_synth, g_ui.drum_lane, 120);
                    } else if (t == TRK_BASS) {
                        if (pt->bass_note[st]) { pt->bass_note[st] = 0; pt->bass_vel[st] = 0; }
                        else {
                            uint8_t root = (uint8_t)(36u + DARK_SCALES[pt->scale].root_pc);
                            pt->bass_note[st] = root;
                            pt->bass_vel[st]  = 112;
                            synth_note_on(&g_synth, TRK_BASS, root, 112);
                        }
                    } else if (t == TRK_CHORD) {
                        if (pt->chord_note[st]) { pt->chord_note[st] = 0; pt->chord_vel[st] = 0; }
                        else {
                            uint8_t root = (uint8_t)(60u + DARK_SCALES[pt->scale].root_pc);
                            pt->chord_note[st] = root;
                            pt->chord_vel[st]  = 96;
                        }
                    } else {
                        if (pt->lead_note[st]) { pt->lead_note[st] = 0; pt->lead_vel[st] = 0; }
                        else {
                            uint8_t note = (uint8_t)(60u + DARK_SCALES[pt->scale].root_pc + DARK_SCALES[pt->scale].intervals[st % 7u]);
                            pt->lead_note[st] = note;
                            pt->lead_vel[st]  = 96;
                            synth_note_on(&g_synth, TRK_LEAD, note, 96);
                        }
                    }
                } else if (g_seq.active_trk == TRK_DRUM) {
                    uint32_t b;
                    for (b = 0; b < 4u; b++) {
                        if (BLACK_KEY_LANE[b] == (uint8_t)i) {
                            g_ui.drum_lane = (uint8_t)b;
                            synth_trig_drum(&g_synth, (uint8_t)b, 118);
                        }
                    }
                }
            } else {
                /* MODE_JAM or MODE_COACH: Playable musical keyboard! */
                if (g_ui.mode == MODE_COACH && g_coach.lesson == 0u) {
                    coach_on_key(&g_coach, (uint8_t)i, keys_now, &g_seq, &g_synth, now_ms);
                    continue;
                }
                int32_t raw_m = KEY_MIDI_BASE + (int32_t)i + (int32_t)g_seq.octave_shift * 12;
                if (raw_m < 24) raw_m = 24;
                if (raw_m > 108) raw_m = 108;
                uint8_t note = (g_seq.scale_lock && g_seq.active_trk != TRK_DRUM && g_ui.mode != MODE_COACH)
                               ? scale_snap(pt->scale, (uint8_t)raw_m)
                               : (uint8_t)raw_m;

                app_key_midi[i] = note;
                app_key_is_chord[i] = 0;
                format_note_name(note, g_ui.last_note);

                if (g_seq.active_trk == TRK_DRUM) {
                    uint8_t lane = (uint8_t)(i & 3u);
                    synth_trig_drum(&g_synth, lane, 120);
                    if (g_seq.recording && g_seq.playing)
                        pt->drum[lane][g_seq.step] = 120;
                } else if (g_seq.active_trk == TRK_CHORD && g_seq.chord_assist) {
                    uint8_t tri[3];
                    scale_build_triad(pt->scale, note, tri, g_ui.last_chord);
                    app_key_is_chord[i] = 1;
                    uint32_t c;
                    for (c = 0; c < 3u; c++) {
                        app_key_triad[i][c] = tri[c];
                        synth_note_on(&g_synth, TRK_CHORD, tri[c], 102);
                        plat_midi_send((uint8_t)(0x90u + TRK_CHORD), tri[c], 102);
                    }
                    if (g_seq.recording && g_seq.playing) {
                        pt->chord_note[g_seq.step] = tri[0];
                        pt->chord_vel[g_seq.step]  = 100;
                    }
                } else {
                    g_ui.last_chord[0] = '\0';
                    if (g_seq.arp_mode == ARP_OFF || g_seq.active_trk != TRK_LEAD) {
                        synth_note_on(&g_synth, g_seq.active_trk, note, 110);
                        plat_midi_send((uint8_t)(0x90u + g_seq.active_trk), note, 110);
                    }
                    if (g_seq.recording && g_seq.playing) {
                        if (g_seq.active_trk == TRK_BASS) {
                            pt->bass_note[g_seq.step] = note;
                            pt->bass_vel[g_seq.step]  = 112;
                        } else if (g_seq.active_trk == TRK_CHORD) {
                            pt->chord_note[g_seq.step] = note;
                            pt->chord_vel[g_seq.step]  = 96;
                        } else {
                            pt->lead_note[g_seq.step] = note;
                            pt->lead_vel[g_seq.step]  = 104;
                        }
                    }
                }
                if (g_ui.mode == MODE_COACH) {
                    coach_on_key(&g_coach, (uint8_t)i, keys_now, &g_seq, &g_synth, now_ms);
                }
            }
        }
        if (k_up & (1u << i)) {
            if (app_key_is_chord[i]) {
                uint32_t c;
                for (c = 0; c < 3u; c++) {
                    synth_note_off(&g_synth, TRK_CHORD, app_key_triad[i][c]);
                    plat_midi_send((uint8_t)(0x80u + TRK_CHORD), app_key_triad[i][c], 0);
                }
                app_key_is_chord[i] = 0;
            } else if (app_key_midi[i]) {
                synth_note_off(&g_synth, g_seq.active_trk, app_key_midi[i]);
                plat_midi_send((uint8_t)(0x80u + g_seq.active_trk), app_key_midi[i], 0);
                app_key_midi[i] = 0;
            }
        }
    }

    if (g_ui.mode == MODE_COACH) {
        coach_tick(&g_coach, &g_seq, &g_synth, now_ms);
    }
}

/* Update all 41 hardware LEDs (14 buttons + 27 note keys) */
static void app_update_leds(void)
{
    uint32_t i;
    const pattern_t *pt = &g_seq.pat[g_seq.cur_pat];
    plat_led_clear_all();

    /* Mode & transport button LEDs */
    plat_led_set(BTN_HOME, g_ui.mode == MODE_JAM   ? 2 : 1);
    plat_led_set(BTN_SEQ,  g_ui.mode == MODE_SEQ   ? 2 : 1);
    plat_led_set(BTN_GLO,  g_ui.mode == MODE_COACH ? 3 : 1);
    plat_led_set(BTN_FX,   g_ui.mode == MODE_MIX   ? 2 : 0);
    plat_led_set(BTN_PLAY, g_seq.playing ? 2 : 1);
    plat_led_set(BTN_REC,  g_seq.recording ? 3 : 0);
    plat_led_set(BTN_LFO,  g_seq.scale_lock ? 2 : 0);
    plat_led_set(BTN_ARP,  (g_seq.arp_mode || g_seq.chord_assist) ? 2 : 0);

    if (g_ui.mode == MODE_COACH) {
        /* Coach mode: light target key(s) brightly, scale softly */
        for (i = 0; i < KEY_COUNT; i++) {
            if (g_coach.target_key_mask & (1u << i))      plat_led_set(KEY_LED(i), 2);
            else if (g_seq.held_keys & (1u << i))         plat_led_set(KEY_LED(i), 2);
            else if (scale_contains(pt->scale, (uint8_t)(KEY_MIDI_BASE + i))) plat_led_set(KEY_LED(i), 1);
        }
    } else if (g_ui.mode == MODE_SEQ) {
        /* 16-Step Sequencer LEDs on the 16 white keys! */
        uint8_t t = g_seq.active_trk;
        for (i = 0; i < SEQ_STEPS; i++) {
            uint8_t k = WHITE_KEY_IDX[i];
            uint8_t on = 0;
            if (t == TRK_DRUM)       on = pt->drum[g_ui.drum_lane][i] > 0u;
            else if (t == TRK_BASS)  on = pt->bass_note[i] > 0u;
            else if (t == TRK_CHORD) on = pt->chord_note[i] > 0u;
            else                     on = pt->lead_note[i] > 0u;

            if (g_seq.playing && g_seq.step == i) plat_led_set(KEY_LED(k), 2);
            else if (on)                          plat_led_set(KEY_LED(k), 2);
            else if ((i & 3u) == 0u)              plat_led_set(KEY_LED(k), 1); /* beat markers 1,5,9,13 */
        }
        if (t == TRK_DRUM) {
            plat_led_set(KEY_LED(BLACK_KEY_LANE[g_ui.drum_lane % DRUM_LANES]), 2);
        }
    } else if (g_ui.mode == MODE_MIX) {
        for (i = 0; i < TRK_COUNT; i++) {
            plat_led_set(KEY_LED(WHITE_KEY_IDX[i]), g_synth.trk[i].mute ? 0 : 2);
        }
    } else {
        /* JAM Mode: darkpop scale-guided keyboard! Root notes breathe, scale notes glow, pressed = bright */
        for (i = 0; i < KEY_COUNT; i++) {
            uint8_t midi = (uint8_t)(KEY_MIDI_BASE + i);
            if (g_seq.held_keys & (1u << i))           plat_led_set(KEY_LED(i), 2);
            else if (scale_is_root(pt->scale, midi))   plat_led_set(KEY_LED(i), 3);
            else if (scale_contains(pt->scale, midi))  plat_led_set(KEY_LED(i), 1);
        }
    }
}
