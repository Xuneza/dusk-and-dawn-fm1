/* SPDX-License-Identifier: MPL-2.0
 * Dusk & Dawn — Portable Application Core
 *
 * Key v1.1.0 Improvements:
 *   - Animated boot splash -> Beginner vs Advanced selector (OCT-/OCT+/SELECT + SEL/PLAY)
 *   - Zero stuck notes: IRQ-locked audio note updates, per-key track+note ownership table,
 *     proper SEQ preview note-off, and guaranteed live-voice release whenever all keys are up
 *   - 100% accurate printed M-VAVE FM-1 button & knob mapping (zero "ENC" button references)
 *   - Patch-role + Scale-aware Beginner LED guide (never locks keys unless LFO Scale Lock is ON)
 *   - Scale swap flashes the scale's active keys clearly across all 27 physical LEDs
 *   - 40 curated darkpop patches (10 per track) browsed smoothly via PRESETS knob or ENV button
 */
#pragma once
#include <stdint.h>
#include "nocturne_config.h"
#include "synth.h"
#include "sequencer.h"
#include "coach.h"
#include "storage.h"
#include "ui.h"

/* Platform hooks implemented in nocturne.c (hardware) and host_sim.c (host tests) */
static void plat_midi_send(uint8_t status, uint8_t d1, uint8_t d2);
static void plat_audio_pause(int pause);
static void plat_audio_lock(void);   /* short IRQ disable around voice writes (prevents ISR race!) */
static void plat_audio_unlock(void);
static void plat_led_clear_all(void);
static void plat_led_set(uint32_t id, uint8_t level); /* 0=off, 1=dim, 2=lit, 3=breath */

/* Per-physical-key sounding note tracker (fixes ALL stuck-note bugs on track/octave/mode change!) */
static uint32_t app_prev_keys = 0;
static uint8_t  app_key_active[KEY_COUNT];
static uint8_t  app_key_trk[KEY_COUNT];
static uint8_t  app_key_midi[KEY_COUNT];
static uint8_t  app_key_triad[KEY_COUNT][3];
static uint8_t  app_key_is_chord[KEY_COUNT];

static void app_release_key(uint32_t i)
{
    if (i >= KEY_COUNT || !app_key_active[i]) return;
    plat_audio_lock();
    if (app_key_is_chord[i]) {
        uint32_t c;
        for (c = 0; c < 3u; c++) {
            synth_note_off_ex(&g_synth, TRK_CHORD, app_key_triad[i][c], VOICE_OWNER_LIVE);
            plat_midi_send((uint8_t)(0x80u + TRK_CHORD), app_key_triad[i][c], 0);
        }
        app_key_is_chord[i] = 0;
    } else if (app_key_midi[i]) {
        synth_note_off_ex(&g_synth, app_key_trk[i], app_key_midi[i], VOICE_OWNER_LIVE);
        plat_midi_send((uint8_t)(0x80u + app_key_trk[i]), app_key_midi[i], 0);
        app_key_midi[i] = 0;
    }
    plat_audio_unlock();
    app_key_active[i] = 0;
}

static void app_release_all_live_keys(void)
{
    uint32_t i;
    for (i = 0; i < KEY_COUNT; i++) app_release_key(i);
    plat_audio_lock();
    synth_release_owner(&g_synth, VOICE_OWNER_LIVE);
    plat_audio_unlock();
    g_ui.guide_chord_mask = 0;
}

static void app_init(uint32_t flash_jedec, uint8_t flash_ok)
{
    uint32_t i;
    synth_init(&g_synth);
    seq_init(&g_seq, &g_synth);
    tutor_init(&g_tutor);
    for (i = 0; i < sizeof(g_ui); i++) ((uint8_t *)&g_ui)[i] = 0;
    for (i = 0; i < KEY_COUNT; i++) {
        app_key_active[i]   = 0;
        app_key_trk[i]      = 0;
        app_key_midi[i]     = 0;
        app_key_is_chord[i] = 0;
    }
    app_prev_keys = 0;

    g_ui.mode            = MODE_SPLASH; /* Boot with Dusk & Dawn animation -> Beginner/Advanced picker */
    g_ui.experience      = EXP_BEGINNER;
    g_ui.welcome_choice  = EXP_BEGINNER;
    g_ui.drum_lane       = DRUM_KICK;
    g_ui.flash_jedec     = flash_jedec;
    g_ui.flash_ok        = flash_ok;
    g_ui.splash_start_ms = 0;
    ui_anim_reset();

    if (flash_ok) {
        uint8_t saved_exp = EXP_BEGINNER;
        if (store_load(&g_synth, &g_seq, &g_tutor, &saved_exp) == 0) {
            g_ui.experience     = saved_exp;
            g_ui.welcome_choice = saved_exp;
        }
    }
}

/* Called from ALNK0 audio ISR (256 stereo frames @ 44117.647 Hz) */
static void app_audio_render(int32_t *out_q23, uint32_t frames)
{
    seq_tick_audio(&g_seq, &g_synth, frames);
    synth_render(&g_synth, out_q23, frames);
}

/* Handle incoming USB-MIDI note & CC messages */
static void app_on_midi_in(uint8_t status, uint8_t d1, uint8_t d2)
{
    uint8_t type = status & 0xF0u;
    uint8_t ch   = status & 0x0Fu;
    uint8_t trk  = (ch < TRK_COUNT) ? ch : g_seq.active_trk;
    if (type == 0x90u && d2 > 0u) {
        uint8_t note = g_seq.scale_lock && trk != TRK_DRUM
                       ? scale_snap(g_seq.pat[g_seq.cur_pat].scale, d1)
                       : d1;
        plat_audio_lock();
        synth_note_on_ex(&g_synth, trk, note, d2, VOICE_OWNER_MIDI);
        plat_audio_unlock();
        format_note_name(note, g_ui.last_note);
    } else if (type == 0x80u || (type == 0x90u && d2 == 0u)) {
        plat_audio_lock();
        synth_note_off_ex(&g_synth, trk, d1, VOICE_OWNER_MIDI);
        if (g_seq.scale_lock && trk != TRK_DRUM)
            synth_note_off_ex(&g_synth, trk, scale_snap(g_seq.pat[g_seq.cur_pat].scale, d1), VOICE_OWNER_MIDI);
        plat_audio_unlock();
    } else if (type == 0xB0u) {
        if (d1 == 123u) {
            plat_audio_lock();
            synth_all_notes_off(&g_synth);
            plat_audio_unlock();
            return;
        }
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

static void app_cycle_scale(int32_t delta, uint32_t now_ms)
{
    pattern_t *pt = &g_seq.pat[g_seq.cur_pat];
    int32_t ns = ((int32_t)pt->scale + delta) % (int32_t)SCALE_COUNT;
    if (ns < 0) ns += (int32_t)SCALE_COUNT;
    pt->scale = (uint8_t)ns;
    g_ui.scale_flash_until = now_ms + 1300u; /* Lights every note of the new scale brightly! */
    /* Show scale name + its notes (e.g. "C MINOR: C D Eb F G Ab Bb") */
    char msg[30];
    uint32_t k = 0, j = 0;
    const char *nm = DARK_SCALES[pt->scale].short_name;
    const char *nt = DARK_SCALES[pt->scale].notes_hint;
    while (nm[j] && k < 5u) msg[k++] = nm[j++];
    msg[k++] = ':';
    j = 0;
    while (nt[j] && k + 1u < sizeof(msg)) msg[k++] = nt[j++];
    msg[k] = '\0';
    ui_toast(msg, COL_CYAN, now_ms, 1500);
}

static void app_change_preset(int32_t delta, uint32_t now_ms)
{
    uint8_t t = g_seq.active_trk;
    int32_t np = ((int32_t)g_synth.trk[t].preset + delta) % (int32_t)PRESETS_PER_TRACK;
    if (np < 0) np += (int32_t)PRESETS_PER_TRACK;
    synth_apply_preset(&g_synth, t, (uint8_t)np);
    g_ui.patch_anim_ms = now_ms ? now_ms : 1u;
    const darkpop_preset_t *pr = synth_cur_preset(&g_synth, t);
    char msg[26];
    uint32_t k = 0, j = 0;
    msg[k++] = '[';
    const char *tag = CAT_TAGS[pr->cat % 7u];
    while (tag[j] && k < 6u) msg[k++] = tag[j++];
    msg[k++] = ']';
    msg[k++] = ' ';
    j = 0;
    while (pr->name[j] && k + 1u < sizeof(msg)) msg[k++] = pr->name[j++];
    msg[k] = '\0';
    ui_toast(msg, TRACK_COLS[t], now_ms, 1100);
}

/* Map physical key index 0..26 to Drum Lane when finger-drumming in JAM mode */
static uint8_t app_drum_zone_for_key(uint32_t k)
{
    if (k < 7u)  return DRUM_KICK;  /* F3..B3 */
    if (k < 12u) return DRUM_SNARE; /* C4..E4 */
    if (k < 19u) return DRUM_HAT;   /* F4..B4 */
    return DRUM_PERC;               /* C5..G5 */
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

    /* ---- MODE_SPLASH: Animated Dusk & Dawn intro (1.4 s, any button/key skips) ---- */
    if (g_ui.mode == MODE_SPLASH) {
        if ((now_ms - g_ui.splash_start_ms) >= 1400u || btn_pressed || keys_now) {
            ui_set_mode(MODE_WELCOME, now_ms);
        }
        app_prev_keys = keys_now;
        g_seq.held_keys = keys_now;
        return;
    }

    /* ---- MODE_WELCOME: Beginner vs Advanced Selector at Boot ---- */
    if (g_ui.mode == MODE_WELCOME) {
        if ((btn_pressed & (1u << BTN_OCT_DOWN)) || enc_delta[ENC_SELECT] < 0) {
            g_ui.welcome_choice = EXP_BEGINNER;
        }
        if ((btn_pressed & (1u << BTN_OCT_UP)) || enc_delta[ENC_SELECT] > 0) {
            g_ui.welcome_choice = EXP_ADVANCED;
        }
        if (btn_pressed & ((1u << BTN_SEL) | (1u << BTN_PLAY) | (1u << BTN_HOME))) {
            g_ui.experience = g_ui.welcome_choice;
            ui_set_mode(MODE_JAM, now_ms);
            g_seq.scale_lock = 0; /* Always start free-play — never lock beginners out! */
            ui_toast(g_ui.experience == EXP_BEGINNER ? "BEGINNER: THEORY LEDS ON" : "ADVANCED MODE READY",
                     g_ui.experience == EXP_BEGINNER ? COL_AMBER : COL_CYAN, now_ms, 1500);
        }
        app_prev_keys = keys_now;
        g_seq.held_keys = keys_now;
        return;
    }

    /* ---- 2. Normal Buttons (rising edges) ---- */
    if (btn_pressed & (1u << BTN_PLAY)) {
        plat_audio_lock();
        g_seq.playing ^= 1u;
        if (g_seq.playing) {
            g_seq.step = 0;
            g_seq.sample_acc = g_seq.step_samples;
        } else {
            g_seq.recording = 0;
            seq_stop_voices(&g_seq, &g_synth);
        }
        plat_audio_unlock();
    }
    if (btn_pressed & (1u << BTN_REC)) {
        if (g_ui.mode == MODE_SEQ) {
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
                plat_audio_lock();
                g_seq.playing = 1;
                g_seq.step = 0;
                g_seq.sample_acc = g_seq.step_samples;
                plat_audio_unlock();
            }
            ui_toast(g_seq.recording ? "LIVE REC ON" : "LIVE REC OFF", COL_ROSE, now_ms, 900);
        }
    }
    if (btn_pressed & (1u << BTN_HOME)) {
        if (g_ui.mode == MODE_JAM) {
            /* Pressing HOME while already in JAM = instant ALL NOTES OFF panic safety! */
            app_release_all_live_keys();
            plat_audio_lock();
            synth_all_notes_off(&g_synth);
            plat_audio_unlock();
            ui_toast("ALL NOTES OFF", COL_CYAN, now_ms, 700);
        } else {
            if (g_ui.mode == MODE_TUTOR) {
                for (i = 0; i < TRK_COUNT; i++) g_synth.trk[i].mute = 0;
            }
            app_release_all_live_keys();
            ui_set_mode(MODE_JAM, now_ms);
        }
    }
    if (btn_pressed & (1u << BTN_SEQ)) {
        if (g_ui.mode == MODE_TUTOR) {
            for (i = 0; i < TRK_COUNT; i++) g_synth.trk[i].mute = 0;
        }
        app_release_all_live_keys();
        ui_set_mode(MODE_SEQ, now_ms);
    }
    if (btn_pressed & (1u << BTN_GLO)) {
        app_release_all_live_keys();
        ui_set_mode(MODE_TUTOR, now_ms);
        tutor_start_lesson(&g_tutor, g_tutor.lesson, &g_seq, &g_synth, now_ms);
    }
    if (btn_pressed & (1u << BTN_FX)) {
        app_release_all_live_keys();
        ui_set_mode((g_ui.mode == MODE_MIX) ? MODE_JAM : MODE_MIX, now_ms);
    }
    if (btn_pressed & (1u << BTN_SEL)) {
        if (g_ui.mode == MODE_TUTOR) {
            /* SEL button advances tutorial step (matches "SEL:NEXT" hint!) */
            tutor_start_lesson(&g_tutor, (uint8_t)(g_tutor.lesson + 1u), &g_seq, &g_synth, now_ms);
        } else {
            app_release_all_live_keys();
            g_seq.active_trk = (uint8_t)((g_seq.active_trk + 1u) % TRK_COUNT);
            g_ui.last_note[0] = '\0';
        }
    }
    if (btn_pressed & (1u << BTN_ENV)) {
        /* ENV button cycles through the 10 patches on the active track */
        app_change_preset(1, now_ms);
    }
    if (btn_pressed & (1u << BTN_LFO)) {
        g_seq.scale_lock ^= 1u;
        ui_toast(g_seq.scale_lock ? "SCALE LOCK: ON" : "SCALE LOCK: FREE PLAY", COL_VIOLET, now_ms, 1000);
    }
    if (btn_pressed & (1u << BTN_ARP)) {
        app_release_all_live_keys();
        if (g_seq.active_trk == TRK_CHORD) {
            g_seq.chord_assist ^= 1u;
            ui_toast(g_seq.chord_assist ? "1-FINGER CHORDS ON" : "1-FINGER CHORDS OFF", COL_MAGENTA, now_ms, 1100);
        } else {
            g_seq.arp_mode = (uint8_t)((g_seq.arp_mode + 1u) % ARP_COUNT);
            ui_toast(g_seq.arp_mode ? "DARK ARP ENABLED" : "ARP OFF", COL_CYAN, now_ms, 1000);
        }
    }
    if (btn_pressed & (1u << BTN_EDIT)) {
        if (g_ui.mode == MODE_TUTOR) {
            /* EDIT inside GLO/TUTOR toggles Beginner <-> Advanced anytime! */
            g_ui.experience ^= 1u;
            ui_toast(g_ui.experience == EXP_BEGINNER ? "MODE: BEGINNER" : "MODE: ADVANCED",
                     g_ui.experience == EXP_BEGINNER ? COL_AMBER : COL_CYAN, now_ms, 1100);
        } else if (g_ui.mode == MODE_SEQ && g_seq.active_trk == TRK_DRUM) {
            g_ui.drum_lane = (uint8_t)((g_ui.drum_lane + 1u) % DRUM_LANES);
        } else if (g_ui.mode == MODE_MIX) {
            g_synth.delay_div = (uint8_t)((g_synth.delay_div + 1u) % 3u);
            seq_update_tempo(&g_seq, &g_synth);
            ui_toast(g_synth.delay_div == 0 ? "DELAY 1/8 DOTTED" :
                     (g_synth.delay_div == 1 ? "DELAY 1/8 STRAIGHT" : "DELAY 1/4"), COL_CYAN, now_ms, 1000);
        } else {
            /* In JAM (or melodic SEQ): EDIT swaps the 7 Dusk & Dawn scales & lights their keys! */
            app_cycle_scale(1, now_ms);
        }
    }
    if (btn_pressed & (1u << BTN_OCT_DOWN)) {
        app_release_all_live_keys();
        if (g_seq.octave_shift > -2) g_seq.octave_shift--;
        ui_toast("OCTAVE DOWN", COL_DIM, now_ms, 700);
    }
    if (btn_pressed & (1u << BTN_OCT_UP)) {
        app_release_all_live_keys();
        if (g_seq.octave_shift < 2) g_seq.octave_shift++;
        ui_toast("OCTAVE UP", COL_DIM, now_ms, 700);
    }
    if (btn_pressed & (1u << BTN_SAVE)) {
        if (!g_ui.flash_ok) {
            ui_toast("NO FLASH (RAM ONLY)", COL_ROSE, now_ms, 1400);
        } else {
            plat_audio_pause(1);
            int rc = store_save(&g_synth, &g_seq, &g_tutor, g_ui.experience);
            plat_audio_pause(0);
            if (rc == 0) ui_toast("SAVED TO FLASH!", COL_GREEN, now_ms, 1400);
            else         ui_toast("FLASH SAVE ERROR", COL_ROSE, now_ms, 1400);
        }
    }

    /* ---- 3. Encoders (SELECT, ALGORITHM, PRESETS, KNOB 1..4) ---- */
    if (enc_delta[ENC_SELECT]) {
        int32_t d = enc_delta[ENC_SELECT];
        if (g_ui.mode == MODE_TUTOR) {
            int32_t nl = ((int32_t)g_tutor.lesson + d) % (int32_t)TUTOR_LESSONS;
            if (nl < 0) nl += (int32_t)TUTOR_LESSONS;
            tutor_start_lesson(&g_tutor, (uint8_t)nl, &g_seq, &g_synth, now_ms);
        } else {
            app_release_all_live_keys();
            int32_t nt = ((int32_t)g_seq.active_trk + d) % (int32_t)TRK_COUNT;
            if (nt < 0) nt += (int32_t)TRK_COUNT;
            g_seq.active_trk = (uint8_t)nt;
            g_ui.last_note[0] = '\0';
        }
    }
    if (enc_delta[ENC_ALGORITHM]) {
        if (btn_held & (1u << BTN_LFO)) {
            app_cycle_scale(enc_delta[ENC_ALGORITHM], now_ms);
        } else {
            app_clamp_add(&pt->bpm, enc_delta[ENC_ALGORITHM] * 2, 70, 165);
            seq_update_tempo(&g_seq, &g_synth);
        }
    }
    if (enc_delta[ENC_PRESETS]) {
        if (g_ui.mode == MODE_SEQ || (btn_held & (1u << BTN_SEQ))) {
            /* In SEQ mode (or holding SEQ): PRESETS knob switches the 4 darkpop groove patterns */
            int32_t np = ((int32_t)g_seq.cur_pat + enc_delta[ENC_PRESETS]) % (int32_t)PATTERN_COUNT;
            if (np < 0) np += (int32_t)PATTERN_COUNT;
            g_seq.cur_pat = (uint8_t)np;
            seq_update_tempo(&g_seq, &g_synth);
            g_ui.patch_anim_ms     = now_ms ? now_ms : 1u;
            g_ui.scale_flash_until = now_ms + 1000u;
            ui_toast(g_seq.pat[g_seq.cur_pat].name, COL_MAGENTA, now_ms, 1100);
        } else {
            /* In JAM / TUTOR / MIX: PRESETS knob browses all 10 curated patches on active track! */
            app_change_preset(enc_delta[ENC_PRESETS], now_ms);
        }
    }

    uint32_t kts = now_ms ? now_ms : 1u;
    if (g_ui.mode == MODE_MIX) {
        if (enc_delta[ENC_KNOB1]) { app_clamp_add(&g_synth.trk[g_seq.active_trk].level, enc_delta[ENC_KNOB1] * 4, 0, 127); g_ui.knob_anim_ms[0] = kts; }
        if (enc_delta[ENC_KNOB2]) { app_clamp_add(&g_synth.delay_fb, enc_delta[ENC_KNOB2] * 4, 0, 115);                    g_ui.knob_anim_ms[1] = kts; }
        if (enc_delta[ENC_KNOB3]) { app_clamp_add(&g_synth.tape_drive, enc_delta[ENC_KNOB3] * 4, 0, 127);                  g_ui.knob_anim_ms[2] = kts; }
        if (enc_delta[ENC_KNOB4]) { app_clamp_add(&g_seq.swing, enc_delta[ENC_KNOB4] * 2, 0, 35);                          g_ui.knob_anim_ms[3] = kts; }
    } else {
        track_params_t *tp = &g_synth.trk[g_seq.active_trk];
        if (enc_delta[ENC_KNOB1]) { app_clamp_add(&tp->cutoff,     enc_delta[ENC_KNOB1] * 4, 0, 127); g_ui.knob_anim_ms[0] = kts; }
        if (enc_delta[ENC_KNOB2]) { app_clamp_add(&tp->fm_reso,    enc_delta[ENC_KNOB2] * 4, 0, 127); g_ui.knob_anim_ms[1] = kts; }
        if (enc_delta[ENC_KNOB3]) { app_clamp_add(&tp->decay,      enc_delta[ENC_KNOB3] * 4, 0, 127); g_ui.knob_anim_ms[2] = kts; }
        if (enc_delta[ENC_KNOB4]) { app_clamp_add(&tp->delay_send, enc_delta[ENC_KNOB4] * 4, 0, 127); g_ui.knob_anim_ms[3] = kts; }
    }

    /* ---- 4. Note Keys (27 physical keys — 100% stuck-note proof!) ---- */
    uint32_t k_down = keys_now & ~app_prev_keys;
    uint32_t k_up   = app_prev_keys & ~keys_now;
    app_prev_keys   = keys_now;
    g_seq.held_keys = keys_now;

    /* Process releases FIRST so voice slots free cleanly before new presses */
    for (i = 0; i < KEY_COUNT; i++) {
        if (k_up & (1u << i)) app_release_key(i);
    }

    /* Process presses */
    for (i = 0; i < KEY_COUNT; i++) {
        if (!(k_down & (1u << i))) continue;

        if (g_ui.mode == MODE_MIX) {
            int8_t st = KEY_TO_STEP[i];
            if (st >= 0 && st < (int8_t)TRK_COUNT) g_synth.trk[st].mute ^= 1u;
            continue;
        }

        if (g_ui.mode == MODE_SEQ) {
            int8_t st = KEY_TO_STEP[i];
            if (st >= 0) {
                uint8_t t = g_seq.active_trk;
                g_ui.step_flash_ms  = now_ms ? now_ms : 1u;
                g_ui.step_flash_idx = (uint8_t)st;
                if (t == TRK_DRUM) {
                    uint8_t *cell = &pt->drum[g_ui.drum_lane][st];
                    *cell = (*cell == 0u) ? 120u : 0u;
                    if (*cell) {
                        plat_audio_lock();
                        synth_trig_drum(&g_synth, g_ui.drum_lane, 120);
                        plat_audio_unlock();
                    }
                } else if (t == TRK_BASS) {
                    if (pt->bass_note[st]) { pt->bass_note[st] = 0; pt->bass_vel[st] = 0; }
                    else {
                        uint8_t root = (uint8_t)(36u + DARK_SCALES[pt->scale].root_pc);
                        pt->bass_note[st] = root;
                        pt->bass_vel[st]  = 112;
                        /* Store in app_key_* so releasing the white key ALWAYS stops the preview! */
                        app_key_active[i] = 1; app_key_trk[i] = TRK_BASS; app_key_midi[i] = root; app_key_is_chord[i] = 0;
                        plat_audio_lock();
                        synth_note_on_ex(&g_synth, TRK_BASS, root, 112, VOICE_OWNER_LIVE);
                        plat_audio_unlock();
                    }
                } else if (t == TRK_CHORD) {
                    if (pt->chord_note[st]) { pt->chord_note[st] = 0; pt->chord_vel[st] = 0; }
                    else {
                        uint8_t root = (uint8_t)(60u + DARK_SCALES[pt->scale].root_pc);
                        pt->chord_note[st] = root;
                        pt->chord_vel[st]  = 96;
                        uint8_t tri[3];
                        scale_build_triad(pt->scale, root, tri, g_ui.last_chord);
                        app_key_active[i] = 1; app_key_trk[i] = TRK_CHORD; app_key_is_chord[i] = 1;
                        plat_audio_lock();
                        uint32_t c;
                        for (c = 0; c < 3u; c++) {
                            app_key_triad[i][c] = tri[c];
                            synth_note_on_ex(&g_synth, TRK_CHORD, tri[c], 96, VOICE_OWNER_LIVE);
                        }
                        plat_audio_unlock();
                    }
                } else {
                    if (pt->lead_note[st]) { pt->lead_note[st] = 0; pt->lead_vel[st] = 0; }
                    else {
                        const dark_scale_t *ds = &DARK_SCALES[pt->scale];
                        uint8_t note = (uint8_t)(60u + ds->root_pc + ds->intervals[st % ds->count]);
                        pt->lead_note[st] = note;
                        pt->lead_vel[st]  = 96;
                        app_key_active[i] = 1; app_key_trk[i] = TRK_LEAD; app_key_midi[i] = note; app_key_is_chord[i] = 0;
                        plat_audio_lock();
                        synth_note_on_ex(&g_synth, TRK_LEAD, note, 96, VOICE_OWNER_LIVE);
                        plat_audio_unlock();
                    }
                }
            } else if (g_seq.active_trk == TRK_DRUM) {
                uint32_t b;
                for (b = 0; b < 4u; b++) {
                    if (BLACK_KEY_LANE[b] == (uint8_t)i) {
                        g_ui.drum_lane = (uint8_t)b;
                        plat_audio_lock();
                        synth_trig_drum(&g_synth, (uint8_t)b, 118);
                        plat_audio_unlock();
                    }
                }
            }
            continue;
        }

        /* MODE_JAM or MODE_TUTOR: Playable keyboard! */
        if (g_ui.mode == MODE_TUTOR && g_tutor.lesson == 0u) {
            plat_audio_lock();
            tutor_on_key(&g_tutor, (uint8_t)i, &g_seq, &g_synth, now_ms);
            plat_audio_unlock();
            continue;
        }

        int32_t raw_m = KEY_MIDI_BASE + (int32_t)i + (int32_t)g_seq.octave_shift * 12;
        if (raw_m < 24) raw_m = 24;
        if (raw_m > 108) raw_m = 108;
        uint8_t note = (g_seq.scale_lock && g_seq.active_trk != TRK_DRUM)
                       ? scale_snap(pt->scale, (uint8_t)raw_m)
                       : (uint8_t)raw_m;

        format_note_name(note, g_ui.last_note);

        if (g_seq.active_trk == TRK_DRUM) {
            uint8_t lane = app_drum_zone_for_key(i);
            plat_audio_lock();
            synth_trig_drum(&g_synth, lane, 120);
            plat_audio_unlock();
            if (g_seq.recording && g_seq.playing) pt->drum[lane][g_seq.step] = 120;
        } else if (g_seq.active_trk == TRK_CHORD && g_seq.chord_assist) {
            uint8_t tri[3];
            scale_build_triad(pt->scale, note, tri, g_ui.last_chord);
            app_key_active[i]   = 1;
            app_key_trk[i]      = TRK_CHORD;
            app_key_is_chord[i] = 1;
            plat_audio_lock();
            uint32_t c;
            for (c = 0; c < 3u; c++) {
                app_key_triad[i][c] = tri[c];
                synth_note_on_ex(&g_synth, TRK_CHORD, tri[c], 102, VOICE_OWNER_LIVE);
                plat_midi_send((uint8_t)(0x90u + TRK_CHORD), tri[c], 102);
            }
            plat_audio_unlock();
            if (g_seq.recording && g_seq.playing) {
                pt->chord_note[g_seq.step] = tri[0];
                pt->chord_vel[g_seq.step]  = 100;
            }
        } else {
            /* Free-play note (even in Beginner mode — never forces chords or locks notes!) */
            g_ui.last_chord[0] = '\0';
            /* On CHORD track in Beginner mode, softly show companion triad keys to teach shapes! */
            if (g_ui.experience == EXP_BEGINNER && g_seq.active_trk == TRK_CHORD && scale_contains(pt->scale, note)) {
                uint8_t tri[3];
                scale_build_triad(pt->scale, note, tri, g_ui.last_chord);
                uint32_t mask = 0, c;
                for (c = 1; c < 3u; c++) {
                    int32_t ki = (int32_t)tri[c] - KEY_MIDI_BASE - (int32_t)g_seq.octave_shift * 12;
                    if (ki >= 0 && ki < (int32_t)KEY_COUNT) mask |= 1u << (uint32_t)ki;
                }
                g_ui.guide_chord_mask = mask;
            }
            if (g_seq.arp_mode == ARP_OFF || g_seq.active_trk != TRK_LEAD) {
                app_key_active[i]   = 1;
                app_key_trk[i]      = g_seq.active_trk;
                app_key_midi[i]     = note;
                app_key_is_chord[i] = 0;
                plat_audio_lock();
                synth_note_on_ex(&g_synth, g_seq.active_trk, note, 110, VOICE_OWNER_LIVE);
                plat_audio_unlock();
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

        if (g_ui.mode == MODE_TUTOR) {
            tutor_on_key(&g_tutor, (uint8_t)i, &g_seq, &g_synth, now_ms);
        }
    }

    /* Ironclad anti-stuck-note safety net: if ZERO physical keys are held, ensure ZERO live voices stay gated! */
    if (keys_now == 0u) {
        g_ui.guide_chord_mask = 0;
        plat_audio_lock();
        synth_release_owner(&g_synth, VOICE_OWNER_LIVE);
        plat_audio_unlock();
    }

    if (g_ui.mode == MODE_TUTOR) {
        tutor_tick(&g_tutor, &g_seq, &g_synth, now_ms);
    }
}

/* Update all 41 hardware LEDs (14 buttons + 27 note keys) */
static void app_update_leds(uint32_t now_ms)
{
    uint32_t i;
    const pattern_t *pt = &g_seq.pat[g_seq.cur_pat];
    plat_led_clear_all();

    if (g_ui.mode == MODE_SPLASH) return;

    if (g_ui.mode == MODE_WELCOME) {
        /* Light OCT-, OCT+, SEL, PLAY so the choice buttons glow invitingly! */
        plat_led_set(BTN_OCT_DOWN, g_ui.welcome_choice == EXP_BEGINNER ? 2 : 1);
        plat_led_set(BTN_OCT_UP,   g_ui.welcome_choice == EXP_ADVANCED ? 2 : 1);
        plat_led_set(BTN_SEL,      3);
        plat_led_set(BTN_PLAY,     3);
        return;
    }

    /* Mode & transport button LEDs */
    plat_led_set(BTN_HOME, g_ui.mode == MODE_JAM   ? 2 : 1);
    plat_led_set(BTN_SEQ,  g_ui.mode == MODE_SEQ   ? 2 : 1);
    plat_led_set(BTN_GLO,  g_ui.mode == MODE_TUTOR ? 3 : 1);
    plat_led_set(BTN_FX,   g_ui.mode == MODE_MIX   ? 2 : 0);
    plat_led_set(BTN_PLAY, g_seq.playing ? 2 : 1);
    plat_led_set(BTN_REC,  g_seq.recording ? 3 : 0);
    plat_led_set(BTN_LFO,  g_seq.scale_lock ? 2 : 0);
    plat_led_set(BTN_ARP,  (g_seq.arp_mode || g_seq.chord_assist) ? 2 : 0);

    /* When swapping scales (in EITHER Beginner or Advanced!), light the new scale cleanly! */
    if ((int32_t)(g_ui.scale_flash_until - now_ms) > 0 && g_ui.mode != MODE_SEQ) {
        for (i = 0; i < KEY_COUNT; i++) {
            uint8_t midi = (uint8_t)(KEY_MIDI_BASE + i);
            if (scale_is_root(pt->scale, midi))       plat_led_set(KEY_LED(i), 2);
            else if (scale_contains(pt->scale, midi)) plat_led_set(KEY_LED(i), 1);
        }
        return;
    }

    if (g_ui.mode == MODE_TUTOR) {
        for (i = 0; i < KEY_COUNT; i++) {
            if (g_tutor.target_key_mask & (1u << i))      plat_led_set(KEY_LED(i), 2);
            else if (g_seq.held_keys & (1u << i))         plat_led_set(KEY_LED(i), 2);
            else if (scale_contains(pt->scale, (uint8_t)(KEY_MIDI_BASE + i))) plat_led_set(KEY_LED(i), 1);
        }
    } else if (g_ui.mode == MODE_SEQ) {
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
            else if ((i & 3u) == 0u)              plat_led_set(KEY_LED(k), 1);
        }
        if (t == TRK_DRUM) {
            plat_led_set(KEY_LED(BLACK_KEY_LANE[g_ui.drum_lane % DRUM_LANES]), 2);
        }
    } else if (g_ui.mode == MODE_MIX) {
        for (i = 0; i < TRK_COUNT; i++) {
            plat_led_set(KEY_LED(WHITE_KEY_IDX[i]), g_synth.trk[i].mute ? 0 : 2);
        }
    } else {
        /* MODE_JAM: Patch-Type + Music-Theory LED Guide! */
        const darkpop_preset_t *pr = synth_cur_preset(&g_synth, g_seq.active_trk);
        uint8_t is_beg = (g_ui.experience == EXP_BEGINNER) ? 1u : 0u;
        for (i = 0; i < KEY_COUNT; i++) {
            uint8_t midi = (uint8_t)(KEY_MIDI_BASE + i);
            if (g_seq.held_keys & (1u << i)) {
                plat_led_set(KEY_LED(i), 2);
            } else if (g_ui.guide_chord_mask & (1u << i)) {
                plat_led_set(KEY_LED(i), 2); /* Companion triad tones light bright when holding chord root! */
            } else {
                uint8_t lv = theory_key_led_level(pt->scale, pr->cat, midi, is_beg);
                if (lv) plat_led_set(KEY_LED(i), lv);
            }
        }
    }
}
