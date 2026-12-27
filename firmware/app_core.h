/* SPDX-License-Identifier: MPL-2.0
 * Dusk & Dawn v1.0.0 — Portable Application Core ("The Hero Is Lost")
 *
 * Full-customization melancholic generative seed synth controller for M-VAVE FM-1:
 *   - First-boot Dark Forest intro animation with preset dark notes (skippable & disableable in GLO)
 *   - Purely generative: 27 keys & USB-MIDI notes gently morph the live World Seed & motif memory
 *   - Tight 2-page Ambient Generation control (SEQ), 3-page FX Rack (FX), 3-page Global + Settings (GLO)
 *   - Save Menu (SAVE) with dual-bank flash commit + 6-slot auto-archived Past-Dawn Worlds
 *   - Hold GLO -> Reset from Day 1 with a new random seed; Tap SEL -> Cycle Time Pacing without pausing
 */
#pragma once
#include <stdint.h>
#include "nocturne_config.h"
#include "synth.h"
#include "gen_engine.h"
#include "storage.h"
#include "ui.h"

/* Platform hooks implemented in nocturne.c (hardware) and host_sim.c (host tests) */
static void plat_midi_send(uint8_t status, uint8_t d1, uint8_t d2);
static void plat_audio_pause(int pause);
static void plat_audio_lock(void);
static void plat_audio_unlock(void);
static void plat_led_clear_all(void);
static void plat_led_set(uint32_t id, uint8_t level); /* 0=off, 1=dim, 2=lit, 3=breath */

static uint32_t app_prev_keys = 0;
static uint32_t app_prev_btn_held = 0;

/* Battery ADC converter (FM-1 PB1 divider: ~505 empty 3.25V .. ~650 full 4.20V) */
static void app_set_battery(int32_t batt_adc)
{
    if (batt_adc <= 0) return;
    int32_t pct = ((batt_adc - 505) * 100) / 145;
    if (pct < 0) pct = 0;
    if (pct > 100) pct = 100;
    g_ui.batt_pct   = (uint8_t)pct;
    g_ui.batt_valid = 1u;
}

static void app_format_seed_toast(const char *prefix, uint32_t seed, uint16_t col, uint32_t now_ms)
{
    char msg[30];
    uint32_t k = 0, j = 0;
    while (prefix[j] && k < 18u) msg[k++] = prefix[j++];
    msg[k++] = '#';
    uint32_t v = seed % 1000000u;
    char d[6];
    int32_t p;
    for (p = 5; p >= 0; p--) { d[p] = (char)('0' + (v % 10u)); v /= 10u; }
    for (p = 0; p < 6 && k + 1u < sizeof(msg); p++) msg[k++] = d[p];
    msg[k] = '\0';
    ui_toast(msg, col, now_ms, 1400);
}

/* Feed a pitch from the 27-key panel or USB-MIDI gently into the living World Seed & motif memory */
static void app_feed_seed_key(uint8_t raw_midi, uint32_t now_ms)
{
    uint32_t ts = now_ms ? now_ms : 1u;
    plat_audio_lock();
    uint32_t ns = gen_inject_key_seed(&g_gen, &g_synth, raw_midi);
    plat_audio_unlock();
    gen_format_note(g_gen.last_input_midi, g_ui.last_note);
    g_ui.seed_flash_ms = ts;
    app_format_seed_toast("SEED ", ns, COL_AMBER, now_ms);
}

static const char *const CYCLE_TOASTS[CYCLE_PHASE_COUNT] = {
    "DAWN OF THE FIRST DAY",
    "NOON OF THE FIRST DAY",
    "DUSK OF THE FIRST DAY",
    "DAWN OF THE SECOND DAY",
    "NOON OF THE SECOND DAY",
    "DUSK OF THE SECOND DAY",
    "DAWN OF THE FINAL DAY",
    "NOON OF THE FINAL DAY",
    "DUSK OF THE FINAL DAY",
    "THE FINAL HOUR"
};

static const uint16_t CYCLE_TOAST_COLS[CYCLE_PHASE_COUNT] = {
    COL_AMBER,   /* 0: Dawn 1 (Fields) */
    COL_CYAN,    /* 1: Noon 1 (Fields -> Swamp) */
    COL_PEACH,   /* 2: Dusk 1 (Swamp) */
    COL_AMBER,   /* 3: Dawn 2 (Swamp) */
    COL_CYAN,    /* 4: Noon 2 (Swamp -> Volcano) */
    COL_VIOLET,  /* 5: Dusk 2 (Volcano) */
    COL_PEACH,   /* 6: Dawn 3 (Volcano) */
    COL_ROSE,    /* 7: Noon 3 (Volcano -> Graveyard) */
    COL_ROSE,    /* 8: Dusk 3 (Graveyard Prayer) */
    COL_ROSE     /* 9: The Final Hour (Graveyard) */
};

static const char *const TIME_SPEED_TOASTS[TIME_SPEED_COUNT] = {
    "TIME: FROZEN",
    "TIME: SLOW (4M/PH)",
    "TIME: NORMAL (2M/PH)",
    "TIME: SWIFT (40S/PH)",
    "TIME: HASTE (10S/PH)"
};

/* Speed multipliers in half-units: 0x, 0.5x, 1x, 3x, 12x */
static const uint32_t TIME_SPEED_MUL_HALF[TIME_SPEED_COUNT] = { 0u, 1u, 2u, 6u, 24u };

/* Awaken Dawn of the First Day (starts generative drone after Splash or Intro!) */
static void app_enter_world_dawn1(uint32_t now_ms)
{
    uint32_t ts = now_ms ? now_ms : 1u;
    g_ui.intro_played     = 1u;
    g_ui.moon_time_ms     = 0u;
    g_ui.last_tick_ms     = now_ms;
    g_ui.prev_cycle_phase = 0u;
    g_ui.culmination      = 0u;
    g_ui.rebirth_flash_ms = ts;

    plat_audio_lock();
    g_gen.intro_hold      = 0u;
    g_gen.cycle_phase     = 0u;
    g_gen.culmination     = 0u;
    g_gen.sample_acc      = g_gen.step_samples;
    gen_update_tempo(&g_gen);
    if (g_gen.playing && g_gen.lay_freq[LAY_DRONE] > 0u) {
        synth_note_on_ex(&g_synth, LAY_DRONE, (uint8_t)(48u + (g_gen.root % 12u)), 90u, VOICE_OWNER_GEN);
    }
    plat_audio_unlock();

    ui_set_mode(MODE_WORLD, now_ms);
    ui_toast(CYCLE_TOASTS[0], CYCLE_TOAST_COLS[0], now_ms, 1700);
}

static void app_init(uint32_t flash_jedec, uint8_t flash_ok)
{
    uint32_t i;
    synth_init(&g_synth);
    store_archive_clear();
    for (i = 0; i < sizeof(g_ui); i++) ((uint8_t *)&g_ui)[i] = 0;
    app_prev_keys     = 0;
    app_prev_btn_held = 0;

    g_ui.mode            = MODE_SPLASH;
    g_ui.custom_page     = 0u;
    g_ui.theme           = THEME_LANTERN;
    g_ui.led_mode        = LED_LANTERN;
    g_ui.auto_play       = 1u;
    g_ui.intro_disabled  = 0u;
    g_ui.intro_played    = 0u;
    g_ui.time_speed      = 2u; /* NORMAL (2 min per phase) */
    g_ui.batt_pct        = 100u;
    g_ui.batt_valid      = 0u;
    g_ui.moon_time_ms    = 0u;
    g_ui.last_tick_ms    = 0u;
    g_ui.flash_jedec     = flash_jedec;
    g_ui.flash_ok        = flash_ok;
    g_ui.splash_start_ms = 0;
    ui_anim_reset();

    /* Hold generative drone quiet during Splash & Dark Forest Intro */
    g_gen.intro_hold = 1u;
    gen_init(&g_gen, &g_synth, &g_ui.theme);
    g_gen.intro_hold = 1u;

    if (flash_ok) {
        (void)store_load(&g_synth, &g_gen, &g_ui.theme, &g_ui.led_mode,
                         &g_ui.auto_play, &g_ui.intro_disabled, &g_ui.time_speed);
    }
}

/* Called from ALNK0 audio ISR (256 stereo frames @ 44,117.647 Hz) */
static void app_audio_render(int32_t *out_q23, uint32_t frames)
{
    gen_tick_audio(&g_gen, &g_synth, frames);
    synth_render(&g_synth, out_q23, frames);
}

/* Incoming USB-MIDI handler: Note-On gently morphs World Seed (no live play); CCs sculpt sound & freq */
static void app_on_midi_in(uint8_t status, uint8_t d1, uint8_t d2)
{
    uint8_t type = status & 0xF0u;
    if (type == 0x90u && d2 > 0u) {
        uint8_t m = d1 < 24u ? 24u : (d1 > 108u ? 108u : d1);
        app_feed_seed_key(m, g_ui.last_tick_ms ? g_ui.last_tick_ms : 1u);
    } else if (type == 0xB0u) {
        if (d1 == 123u) {
            plat_audio_lock();
            synth_all_notes_off(&g_synth);
            plat_audio_unlock();
            return;
        }
        layer_params_t *lp = &g_synth.lay[g_gen.active_layer % LAY_COUNT];
        if (d1 == 20u || d1 == 74u) lp->cutoff = d2;
        if (d1 == 21u || d1 == 71u) lp->timbre = d2;
        if (d1 == 22u || d1 == 91u) g_synth.fx.verb_mix = d2;
        if (d1 == 23u)              g_gen.density = (uint8_t)((d2 * 100u) / 127u);
        if (d1 >= 24u && d1 <= 27u) {
            uint8_t li = (uint8_t)(d1 - 24u);
            g_gen.lay_freq[li] = (uint8_t)((d2 * 100u) / 127u);
            if (li == LAY_ATMOS) g_synth.atmos_activity = g_gen.lay_freq[LAY_ATMOS];
        }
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
    int32_t ns = ((int32_t)g_gen.scale + delta) % (int32_t)SCALE_COUNT;
    if (ns < 0) ns += (int32_t)SCALE_COUNT;
    g_gen.scale = (uint8_t)ns;
    g_ui.scale_flash_until = now_ms + 1400u;
    char msg[28];
    uint32_t k = 0, j = 0;
    const char *rn = NOTE_NAMES[g_gen.root % 12u];
    msg[k++] = rn[0];
    if (rn[1] != ' ') msg[k++] = rn[1];
    msg[k++] = ' ';
    const char *sn = AMBIENT_SCALES[g_gen.scale].name;
    while (sn[j] && k + 1u < sizeof(msg)) msg[k++] = sn[j++];
    msg[k] = '\0';
    ui_toast(msg, COL_CYAN, now_ms, 1400);
}

static void app_set_time_speed(uint8_t new_spd, uint32_t now_ms, uint8_t show_toast)
{
    if (new_spd >= TIME_SPEED_COUNT) new_spd = TIME_SPEED_COUNT - 1u;
    g_ui.time_speed   = new_spd;
    g_ui.last_tick_ms = now_ms;
    if (show_toast) {
        ui_toast(TIME_SPEED_TOASTS[new_spd], new_spd == 0u ? COL_CYAN : COL_AMBER, now_ms, 1200);
    }
}

static void app_sync_cycle_phase(uint32_t now_ms, uint8_t force_toast)
{
    uint32_t ts = now_ms ? now_ms : 1u;
    uint8_t  prev_ph = g_gen.cycle_phase;

    /* Advance speed-controlled virtual cycle clock smoothly without jumping on speed change */
    if (g_ui.last_tick_ms > 0u && now_ms > g_ui.last_tick_ms) {
        uint32_t dt = now_ms - g_ui.last_tick_ms;
        if (dt > 5000u) dt = 5000u;
        uint32_t adv = (dt * TIME_SPEED_MUL_HALF[g_ui.time_speed % TIME_SPEED_COUNT]) / 2u;
        g_ui.moon_time_ms += adv;
    }
    g_ui.last_tick_ms = now_ms;

    /* Detect natural cycle wrap from THE FINAL HOUR -> DAWN OF THE FIRST DAY! */
    uint8_t wrapped_to_dawn = 0u;
    if (g_ui.moon_time_ms >= CYCLE_TOTAL_MS) {
        g_ui.moon_time_ms %= CYCLE_TOTAL_MS;
        if (prev_ph == (CYCLE_PHASE_COUNT - 1u)) wrapped_to_dawn = 1u;
    }

    uint8_t ph = (uint8_t)(g_ui.moon_time_ms / CYCLE_PHASE_MS);
    if (ph >= CYCLE_PHASE_COUNT) ph = CYCLE_PHASE_COUNT - 1u;

    /* Compute Final Moment Culmination (0..127 during final ~12% of THE FINAL HOUR) */
    uint8_t culm = 0u;
    if (ph == (CYCLE_PHASE_COUNT - 1u)) {
        uint32_t in_ph = g_ui.moon_time_ms % CYCLE_PHASE_MS;
        const uint32_t culm_start = (CYCLE_PHASE_MS * 88u) / 100u;
        if (in_ph >= culm_start) {
            uint32_t c = ((in_ph - culm_start) * 127u) / (CYCLE_PHASE_MS - culm_start);
            if (c > 127u) c = 127u;
            culm = (uint8_t)c;
        }
    }
    g_ui.culmination = culm;

    if (wrapped_to_dawn || (prev_ph == (CYCLE_PHASE_COUNT - 1u) && ph == 0u)) {
        /* 1. Auto-archive the outgoing seed & motif sequence into the Save menu! */
        store_archive_push(&g_synth, &g_gen);
        /* 2. Force a fresh seed swap + seamless white-gold sunrise dissolve! */
        g_ui.rebirth_flash_ms = ts;
        plat_audio_lock();
        gen_on_dawn_rebirth(&g_gen, &g_synth);
        plat_audio_unlock();
        g_ui.prev_cycle_phase = 0u;
        app_format_seed_toast("DAWN 1 ", g_gen.seed, COL_AMBER, now_ms);
        return;
    }

    if (ph != g_gen.cycle_phase) {
        plat_audio_lock();
        g_gen.cycle_phase     = ph;
        g_gen.culmination     = culm;
        g_gen.culm_toll_stage = 0u;
        g_gen.final_ost_step  = 0u;
        g_gen.director_phase  = (uint8_t)(ph < 3u ? 0u : (ph < 6u ? 1u : (ph < 9u ? 2u : 3u)));
        if (ph < (CYCLE_PHASE_COUNT - 1u)) g_synth.culmination_shimmer = 0u;
        gen_update_tempo(&g_gen);
        plat_audio_unlock();
    } else {
        plat_audio_lock();
        g_gen.culmination = culm;
        g_synth.culmination_shimmer = culm;
        if (ph == (CYCLE_PHASE_COUNT - 1u) && g_gen.playing && !g_synth.lay[LAY_BELLS].mute && g_gen.lay_freq[LAY_BELLS] > 0u) {
            if (culm >= 36u && g_gen.culm_toll_stage == 0u) {
                g_gen.culm_toll_stage = 1u;
                synth_note_on_ex(&g_synth, LAY_BELLS, (uint8_t)(60u + (g_gen.root % 12u)), 100u, VOICE_OWNER_GEN);
            } else if (culm >= 84u && g_gen.culm_toll_stage == 1u) {
                g_gen.culm_toll_stage = 2u;
                synth_note_on_ex(&g_synth, LAY_BELLS, (uint8_t)(67u + (g_gen.root % 12u)), 108u, VOICE_OWNER_GEN);
            }
        }
        plat_audio_unlock();
    }

    if (force_toast || (ph != g_ui.prev_cycle_phase && g_ui.mode == MODE_WORLD)) {
        g_ui.prev_cycle_phase = ph;
        ui_toast(CYCLE_TOASTS[ph], CYCLE_TOAST_COLS[ph], now_ms, 1700);
    } else {
        g_ui.prev_cycle_phase = ph;
    }
}

/* Preset dark melancholic intro sequence (NOT generated — plays only during first-boot dark forest intro!) */
static void app_tick_intro_audio(uint32_t el)
{
    static const uint16_t INTRO_T[6]    = {  300u, 1050u, 1800u, 2550u, 3300u, 4050u };
    static const uint8_t  INTRO_NOTE[6] = {   69u,   67u,   65u,   64u,   60u,   57u }; /* A4 G4 F4 E4 C4 A3 */
    static const uint8_t  INTRO_VEL[6]  = {   86u,   80u,   76u,   72u,   66u,   62u };
    while (g_ui.intro_note_stage < 6u && el >= INTRO_T[g_ui.intro_note_stage]) {
        uint8_t st = g_ui.intro_note_stage++;
        plat_audio_lock();
        synth_note_on_ex(&g_synth, LAY_BELLS, INTRO_NOTE[st], INTRO_VEL[st], VOICE_OWNER_GEN);
        plat_audio_unlock();
    }
}

static void app_handle_input(uint32_t btn_pressed, uint32_t btn_held,
                             uint32_t keys_now, const int32_t enc_delta[ENC_COUNT],
                             int32_t master_adc, uint32_t now_ms)
{
    uint32_t i;
    uint32_t ts = now_ms ? now_ms : 1u;
    uint32_t btn_released = app_prev_btn_held & ~btn_held;
    app_prev_btn_held = btn_held;

    /* 1. MASTER pot -> smooth output volume */
    if (master_adc >= 0) {
        int32_t v = (master_adc * 127) / 1023;
        if (v < 0) v = 0;
        if (v > 127) v = 127;
        g_synth.master_vol = (uint8_t)v;
    }

    /* ---- MODE_SPLASH: 1.4 s Dark Forest Loading Screen -> MODE_INTRO (or WORLD if disabled) ---- */
    if (g_ui.mode == MODE_SPLASH) {
        if ((now_ms - g_ui.splash_start_ms) >= 1400u || btn_pressed || keys_now) {
            if (!g_ui.intro_disabled && !g_ui.intro_played && !btn_pressed && !keys_now) {
                g_ui.intro_start_ms   = now_ms;
                g_ui.intro_note_stage = 0u;
                g_gen.intro_hold      = 1u;
                ui_set_mode(MODE_INTRO, now_ms);
            } else {
                app_enter_world_dawn1(now_ms);
            }
        }
        app_prev_keys   = keys_now;
        g_gen.held_keys = keys_now;
        return;
    }

    /* ---- MODE_INTRO: First-Boot Dark Forest Limp & Collapse -> Dawn 1 ---- */
    if (g_ui.mode == MODE_INTRO) {
        uint32_t el = now_ms - g_ui.intro_start_ms;
        app_tick_intro_audio(el);
        if (el >= INTRO_DURATION_MS || btn_pressed || keys_now) {
            app_enter_world_dawn1(now_ms);
        }
        app_prev_keys   = keys_now;
        g_gen.held_keys = keys_now;
        return;
    }

    /* Keep 10-phase Dawn/Noon/Dusk/Final Hour cycle synced continuously */
    app_sync_cycle_phase(now_ms, 0u);

    /* ---- 2. Printed Panel Buttons ---- */
    if (btn_pressed & (1u << BTN_HOME)) {
        if (g_ui.mode == MODE_WORLD) {
            g_synth.fx.freeze      = 0;
            g_synth.fx.perf_flags  = 0;
            plat_audio_lock();
            synth_all_notes_off(&g_synth);
            if (g_gen.playing && g_gen.lay_freq[LAY_DRONE] > 0u) {
                synth_note_on_ex(&g_synth, LAY_DRONE, (uint8_t)(48u + g_gen.root), 90, VOICE_OWNER_GEN);
            }
            plat_audio_unlock();
            ui_toast("VOICES RESET", COL_CYAN, now_ms, 900);
        } else {
            g_synth.fx.perf_flags = 0;
            ui_set_mode(MODE_WORLD, now_ms);
        }
    }

    if (btn_pressed & (1u << BTN_SEQ)) {
        g_synth.fx.perf_flags = 0;
        if (g_ui.mode == MODE_GEN) g_ui.gen_page ^= 1u;
        else ui_set_mode(MODE_GEN, now_ms);
    }

    if (btn_pressed & (1u << BTN_ENV)) {
        g_synth.fx.perf_flags = 0;
        if (g_ui.mode == MODE_SOUND) g_ui.sound_page ^= 1u;
        else ui_set_mode(MODE_SOUND, now_ms);
    }

    if (btn_pressed & (1u << BTN_FX)) {
        if (g_ui.mode == MODE_FX) g_ui.fx_page = (uint8_t)((g_ui.fx_page + 1u) % 3u);
        else ui_set_mode(MODE_FX, now_ms);
    }

    /* GLO: Hold >= 650 ms -> Reset cleanly from Dawn 1 with a brand-new random seed!
     * Short tap (on release) -> Open/cycle Global pages (0=FREQ, 1=MIX/VIBE, 2=SETTINGS)! */
    if (btn_pressed & (1u << BTN_GLO)) {
        g_ui.glo_hold_ms    = ts;
        g_ui.glo_hold_fired = 0u;
    }
    if ((btn_held & (1u << BTN_GLO)) && g_ui.glo_hold_ms > 0u && !g_ui.glo_hold_fired) {
        if ((now_ms - g_ui.glo_hold_ms) >= 650u) {
            g_ui.glo_hold_fired = 1u;
            g_synth.fx.freeze     = 0;
            g_synth.fx.perf_flags = 0;
            store_archive_push(&g_synth, &g_gen);
            plat_audio_lock();
            uint32_t ns = gen_roll_seed(&g_gen, &g_synth, now_ms ^ 0xA5A5u);
            g_gen.cycle_phase     = 0u;
            g_gen.culmination     = 0u;
            g_gen.culm_toll_stage = 0u;
            g_gen.director_phase  = 0u;
            gen_update_tempo(&g_gen);
            plat_audio_unlock();
            g_ui.moon_time_ms     = 0u;
            g_ui.last_tick_ms     = now_ms;
            g_ui.prev_cycle_phase = 0u;
            g_ui.culmination      = 0u;
            g_ui.rebirth_flash_ms = ts;
            g_ui.seed_flash_ms    = ts;
            ui_set_mode(MODE_WORLD, now_ms);
            app_format_seed_toast("NEW DAY1 ", ns, COL_AMBER, now_ms);
        }
    }
    if (btn_released & (1u << BTN_GLO)) {
        if (!g_ui.glo_hold_fired) {
            g_synth.fx.perf_flags = 0;
            if (g_ui.mode == MODE_CUSTOM) {
                g_ui.custom_page = (uint8_t)((g_ui.custom_page + 1u) % 3u);
            } else {
                g_ui.custom_page = 0u;
                ui_set_mode(MODE_CUSTOM, now_ms);
            }
        }
        g_ui.glo_hold_ms    = 0u;
        g_ui.glo_hold_fired = 0u;
    }

    /* SAVE: First press opens Save/Archive menu; pressing SAVE again commits to flash safely! */
    if (btn_pressed & (1u << BTN_SAVE)) {
        if (g_ui.mode != MODE_SAVE) {
            g_synth.fx.perf_flags = 0;
            ui_set_mode(MODE_SAVE, now_ms);
        } else {
            if (!g_ui.flash_ok) {
                ui_toast("NO FLASH (RAM ONLY)", COL_ROSE, now_ms, 1400);
            } else {
                plat_audio_pause(1);
                int rc = store_save(&g_synth, &g_gen, g_ui.theme, g_ui.led_mode,
                                    g_ui.auto_play, g_ui.intro_disabled, g_ui.time_speed);
                plat_audio_pause(0);
                if (rc == 0) ui_toast("WORLD SAVED TO FLASH!", COL_GREEN, now_ms, 1400);
                else         ui_toast("FLASH SAVE ERROR", COL_ROSE, now_ms, 1400);
            }
        }
    }

    if (btn_pressed & (1u << BTN_PLAY)) {
        plat_audio_lock();
        g_gen.playing ^= 1u;
        if (g_gen.playing) {
            g_gen.sample_acc = g_gen.step_samples;
            if (g_gen.lay_freq[LAY_DRONE] > 0u) {
                synth_note_on_ex(&g_synth, LAY_DRONE, (uint8_t)(48u + g_gen.root), 90, VOICE_OWNER_GEN);
            }
        } else {
            gen_stop_voices(&g_gen, &g_synth);
        }
        plat_audio_unlock();
        ui_toast(g_gen.playing ? "WORLD AWAKENS" : "WORLD PAUSED",
                 g_gen.playing ? COL_GREEN : COL_DIM, now_ms, 1000);
    }

    if (btn_pressed & (1u << BTN_ARP)) {
        if (btn_held & (1u << BTN_SEL)) {
            plat_audio_lock();
            const dark_realm_t *rm = &DARK_REALMS[g_gen.realm % REALM_COUNT];
            g_gen.scale = rm->scale;
            g_gen.root  = rm->root;
            gen_rebuild_from_seed(&g_gen, rm->seed);
            gen_sync_synth_dna(&g_gen, &g_synth);
            plat_audio_unlock();
            g_ui.seed_flash_ms = ts;
            app_format_seed_toast("WORLD ", rm->seed, COL_CYAN, now_ms);
        } else {
            plat_audio_lock();
            uint32_t ns = gen_roll_seed(&g_gen, &g_synth, now_ms);
            plat_audio_unlock();
            g_ui.seed_flash_ms = ts;
            app_format_seed_toast("NEW SEED ", ns, COL_AMBER, now_ms);
        }
    }

    if (btn_pressed & (1u << BTN_REC)) {
        if (btn_held & (1u << BTN_EDIT)) {
            g_synth.fx.freeze ^= 1u;
            ui_toast(g_synth.fx.freeze ? "CATHEDRAL FREEZE ON" : "FREEZE RELEASED", COL_CYAN, now_ms, 1100);
        } else {
            plat_audio_lock();
            gen_mutate(&g_gen);
            plat_audio_unlock();
            g_ui.seed_flash_ms = ts;
            ui_toast("PHRASE MUTATED", COL_MAGENTA, now_ms, 1000);
        }
    }

    if (btn_pressed & (1u << BTN_LFO)) {
        g_gen.motif_lock ^= 1u;
        ui_toast(g_gen.motif_lock ? "MOTIF LOCK: ON" : "MOTIF LOCK: OFF",
                 g_gen.motif_lock ? COL_AMBER : COL_DIM, now_ms, 1100);
    }

    /* Tapping SEL cycles Time Pacing smoothly WITHOUT pausing the currently playing phase! */
    if (btn_pressed & (1u << BTN_SEL)) {
        app_set_time_speed((uint8_t)((g_ui.time_speed + 1u) % TIME_SPEED_COUNT), now_ms, 1u);
    }

    if (btn_pressed & (1u << BTN_EDIT)) {
        if (g_ui.mode == MODE_GEN) {
            g_ui.gen_page ^= 1u;
        } else if (g_ui.mode == MODE_SOUND) {
            g_ui.sound_page ^= 1u;
        } else if (g_ui.mode == MODE_FX) {
            g_ui.fx_page = (uint8_t)((g_ui.fx_page + 1u) % 3u);
        } else if (g_ui.mode == MODE_CUSTOM) {
            g_ui.custom_page = (uint8_t)((g_ui.custom_page + 1u) % 3u);
        } else if (g_ui.mode == MODE_SAVE) {
            plat_audio_lock();
            int rc = store_archive_load(g_ui.save_sel, &g_synth, &g_gen, &g_ui.theme);
            plat_audio_unlock();
            if (rc == 0) {
                g_ui.seed_flash_ms = ts;
                app_format_seed_toast("LOADED ", g_gen.seed, COL_CYAN, now_ms);
            } else {
                ui_toast("SLOT EMPTY", COL_DIM, now_ms, 900);
            }
        } else if (g_ui.mode == MODE_WORLD && (btn_held & (1u << BTN_SEL))) {
            uint8_t next_ph = (uint8_t)((g_gen.cycle_phase + 1u) % CYCLE_PHASE_COUNT);
            g_ui.moon_time_ms = (uint32_t)next_ph * CYCLE_PHASE_MS;
            g_ui.last_tick_ms = now_ms;
            app_sync_cycle_phase(now_ms, 1u);
        } else {
            app_cycle_scale(1, now_ms);
        }
    }

    if (btn_pressed & (1u << BTN_OCT_DOWN)) {
        if ((g_ui.mode == MODE_WORLD || g_ui.mode == MODE_CUSTOM) && (btn_held & (1u << BTN_SEL))) {
            if (g_ui.time_speed > 0u) app_set_time_speed((uint8_t)(g_ui.time_speed - 1u), now_ms, 1u);
            else app_set_time_speed(0u, now_ms, 1u);
        } else if (g_ui.mode == MODE_SAVE) {
            g_ui.save_sel = (uint8_t)((g_ui.save_sel + SAVE_ARCHIVE_COUNT - 1u) % SAVE_ARCHIVE_COUNT);
        } else if (g_ui.mode == MODE_SOUND) {
            if (g_synth.lay[g_gen.active_layer].octave > -2) g_synth.lay[g_gen.active_layer].octave--;
        } else {
            if (g_gen.octave_shift > -2) g_gen.octave_shift--;
            ui_toast("SEED OCT DOWN", COL_DIM, now_ms, 700);
        }
    }
    if (btn_pressed & (1u << BTN_OCT_UP)) {
        if ((g_ui.mode == MODE_WORLD || g_ui.mode == MODE_CUSTOM) && (btn_held & (1u << BTN_SEL))) {
            if (g_ui.time_speed + 1u < TIME_SPEED_COUNT) app_set_time_speed((uint8_t)(g_ui.time_speed + 1u), now_ms, 1u);
            else app_set_time_speed((uint8_t)(TIME_SPEED_COUNT - 1u), now_ms, 1u);
        } else if (g_ui.mode == MODE_SAVE) {
            g_ui.save_sel = (uint8_t)((g_ui.save_sel + 1u) % SAVE_ARCHIVE_COUNT);
        } else if (g_ui.mode == MODE_SOUND) {
            if (g_synth.lay[g_gen.active_layer].octave < 2) g_synth.lay[g_gen.active_layer].octave++;
        } else {
            if (g_gen.octave_shift < 2) g_gen.octave_shift++;
            ui_toast("SEED OCT UP", COL_DIM, now_ms, 700);
        }
    }

    /* ---- 3. Printed Rotary Knobs (SELECT, ALGORITHM, PRESETS, KNOB 1..4) ---- */
    if (enc_delta[ENC_SELECT]) {
        if (g_ui.mode == MODE_SAVE) {
            int32_t ns = ((int32_t)g_ui.save_sel + enc_delta[ENC_SELECT]) % (int32_t)SAVE_ARCHIVE_COUNT;
            if (ns < 0) ns += (int32_t)SAVE_ARCHIVE_COUNT;
            g_ui.save_sel = (uint8_t)ns;
        } else {
            int32_t nl = ((int32_t)g_gen.active_layer + enc_delta[ENC_SELECT]) % (int32_t)LAY_COUNT;
            if (nl < 0) nl += (int32_t)LAY_COUNT;
            g_gen.active_layer = (uint8_t)nl;
        }
    }

    if (enc_delta[ENC_PRESETS]) {
        if (g_ui.mode == MODE_SOUND) {
            uint8_t lay = g_gen.active_layer % LAY_COUNT;
            int32_t ne = ((int32_t)g_synth.lay[lay].engine + enc_delta[ENC_PRESETS]) % (int32_t)ENGINES_PER_LAYER;
            if (ne < 0) ne += (int32_t)ENGINES_PER_LAYER;
            g_synth.lay[lay].engine = (uint8_t)ne;
            ui_toast(ENGINE_NAMES[lay][ne], LAYER_COLS[lay], now_ms, 1000);
        } else {
            int32_t nr = ((int32_t)g_gen.realm + enc_delta[ENC_PRESETS]) % (int32_t)REALM_COUNT;
            if (nr < 0) nr += (int32_t)REALM_COUNT;
            plat_audio_lock();
            gen_apply_realm(&g_gen, &g_synth, (uint8_t)nr, &g_ui.theme);
            plat_audio_unlock();
            g_ui.seed_flash_ms = ts;
            ui_toast(DARK_REALMS[nr].name, UI_THEMES[g_ui.theme].lantern, now_ms, 1300);
        }
    }

    if (enc_delta[ENC_ALGORITHM]) {
        if (btn_held & (1u << BTN_EDIT)) {
            app_cycle_scale(enc_delta[ENC_ALGORITHM], now_ms);
        } else if (g_ui.mode == MODE_GEN) {
            int32_t ns = ((int32_t)g_gen.seed + enc_delta[ENC_ALGORITHM]) % 1000000;
            if (ns < 0) ns += 1000000;
            plat_audio_lock();
            gen_rebuild_from_seed(&g_gen, (uint32_t)ns);
            gen_sync_synth_dna(&g_gen, &g_synth);
            plat_audio_unlock();
            g_ui.seed_flash_ms = ts;
        } else {
            app_clamp_add(&g_gen.bpm, enc_delta[ENC_ALGORITHM] * 2, 32, 84);
            gen_update_tempo(&g_gen);
        }
    }

    /* Context-Sensitive KNOB 1..4 Sculpting */
    layer_params_t *lp = &g_synth.lay[g_gen.active_layer % LAY_COUNT];
    if (g_ui.mode == MODE_WORLD) {
        if (enc_delta[ENC_KNOB1]) { app_clamp_add(&lp->cutoff, enc_delta[ENC_KNOB1] * 4, 0, 127);          g_ui.knob_anim_ms[0] = ts; }
        if (enc_delta[ENC_KNOB2]) { app_clamp_add(&lp->timbre, enc_delta[ENC_KNOB2] * 4, 0, 127);          g_ui.knob_anim_ms[1] = ts; }
        if (enc_delta[ENC_KNOB3]) { app_clamp_add(&g_synth.fx.verb_mix, enc_delta[ENC_KNOB3] * 4, 0, 127); g_ui.knob_anim_ms[2] = ts; }
        if (enc_delta[ENC_KNOB4]) { app_clamp_add(&g_gen.density, enc_delta[ENC_KNOB4] * 3, 0, 100);       g_ui.knob_anim_ms[3] = ts; }
    } else if (g_ui.mode == MODE_GEN) {
        if (g_ui.gen_page == 0u) {
            if (enc_delta[ENC_KNOB1]) { app_clamp_add(&g_gen.density, enc_delta[ENC_KNOB1] * 3, 0, 100); g_ui.knob_anim_ms[0] = ts; }
            if (enc_delta[ENC_KNOB2]) { app_clamp_add(&g_gen.deja_vu, enc_delta[ENC_KNOB2] * 4, 0, 100); g_ui.knob_anim_ms[1] = ts; }
            if (enc_delta[ENC_KNOB3]) { app_clamp_add(&g_gen.drift,   enc_delta[ENC_KNOB3] * 4, 0, 100); g_ui.knob_anim_ms[2] = ts; }
            if (enc_delta[ENC_KNOB4]) { app_clamp_add(&g_gen.pace,    enc_delta[ENC_KNOB4] * 4, 0, 100); g_ui.knob_anim_ms[3] = ts; }
        } else {
            if (enc_delta[ENC_KNOB1]) { app_clamp_add(&g_gen.sustain_hold, enc_delta[ENC_KNOB1] * 4, 0, 100); g_ui.knob_anim_ms[0] = ts; }
            if (enc_delta[ENC_KNOB2]) { app_clamp_add(&g_gen.spread,       enc_delta[ENC_KNOB2] * 4, 0, 100); g_ui.knob_anim_ms[1] = ts; }
            if (enc_delta[ENC_KNOB3]) { app_clamp_add(&g_gen.ghost,        enc_delta[ENC_KNOB3] * 4, 0, 100); g_ui.knob_anim_ms[2] = ts; }
            if (enc_delta[ENC_KNOB4]) { app_clamp_add(&g_gen.evolve,       enc_delta[ENC_KNOB4] * 4, 0, 100); g_ui.knob_anim_ms[3] = ts; }
        }
    } else if (g_ui.mode == MODE_SOUND) {
        if (g_ui.sound_page == 0u) {
            if (enc_delta[ENC_KNOB1]) { app_clamp_add(&lp->cutoff,  enc_delta[ENC_KNOB1] * 4, 0, 127); g_ui.knob_anim_ms[0] = ts; }
            if (enc_delta[ENC_KNOB2]) { app_clamp_add(&lp->timbre,  enc_delta[ENC_KNOB2] * 4, 0, 127); g_ui.knob_anim_ms[1] = ts; }
            if (enc_delta[ENC_KNOB3]) { app_clamp_add(&lp->detune,  enc_delta[ENC_KNOB3] * 4, 0, 127); g_ui.knob_anim_ms[2] = ts; }
            if (enc_delta[ENC_KNOB4]) { app_clamp_add(&lp->fx_send, enc_delta[ENC_KNOB4] * 4, 0, 127); g_ui.knob_anim_ms[3] = ts; }
        } else {
            if (enc_delta[ENC_KNOB1]) { app_clamp_add(&lp->attack,    enc_delta[ENC_KNOB1] * 4, 0, 127); g_ui.knob_anim_ms[0] = ts; }
            if (enc_delta[ENC_KNOB2]) { app_clamp_add(&lp->decay,     enc_delta[ENC_KNOB2] * 4, 0, 127); g_ui.knob_anim_ms[1] = ts; }
            if (enc_delta[ENC_KNOB3]) { app_clamp_add(&lp->lfo_depth, enc_delta[ENC_KNOB3] * 4, 0, 127); g_ui.knob_anim_ms[2] = ts; }
            if (enc_delta[ENC_KNOB4]) { app_clamp_add(&lp->lfo_rate,  enc_delta[ENC_KNOB4] * 4, 0, 127); g_ui.knob_anim_ms[3] = ts; }
        }
    } else if (g_ui.mode == MODE_FX) {
        if (g_ui.fx_page == 0u) {
            if (enc_delta[ENC_KNOB1]) { app_clamp_add(&g_synth.fx.verb_size,    enc_delta[ENC_KNOB1] * 4, 0, 127); g_ui.knob_anim_ms[0] = ts; }
            if (enc_delta[ENC_KNOB2]) { app_clamp_add(&g_synth.fx.verb_shimmer, enc_delta[ENC_KNOB2] * 4, 0, 127); g_ui.knob_anim_ms[1] = ts; }
            if (enc_delta[ENC_KNOB3]) { app_clamp_add(&g_synth.fx.verb_damp,    enc_delta[ENC_KNOB3] * 4, 0, 127); g_ui.knob_anim_ms[2] = ts; }
            if (enc_delta[ENC_KNOB4]) { app_clamp_add(&g_synth.fx.verb_mix,     enc_delta[ENC_KNOB4] * 4, 0, 127); g_ui.knob_anim_ms[3] = ts; }
        } else if (g_ui.fx_page == 1u) {
            if (enc_delta[ENC_KNOB1]) { app_clamp_add(&g_synth.fx.dly_time,   enc_delta[ENC_KNOB1] * 4, 0, 127); g_ui.knob_anim_ms[0] = ts; }
            if (enc_delta[ENC_KNOB2]) { app_clamp_add(&g_synth.fx.dly_fb,     enc_delta[ENC_KNOB2] * 4, 0, 122); g_ui.knob_anim_ms[1] = ts; }
            if (enc_delta[ENC_KNOB3]) { app_clamp_add(&g_synth.fx.tape_wow,   enc_delta[ENC_KNOB3] * 4, 0, 127); g_ui.knob_anim_ms[2] = ts; }
            if (enc_delta[ENC_KNOB4]) { app_clamp_add(&g_synth.fx.tape_drive, enc_delta[ENC_KNOB4] * 4, 0, 127); g_ui.knob_anim_ms[3] = ts; }
        } else {
            if (enc_delta[ENC_KNOB1]) { app_clamp_add(&g_synth.fx.master_filt,  enc_delta[ENC_KNOB1] * 4, 0, 127); g_ui.knob_anim_ms[0] = ts; }
            if (enc_delta[ENC_KNOB2]) { app_clamp_add(&g_synth.fx.stereo_width, enc_delta[ENC_KNOB2] * 4, 0, 127); g_ui.knob_anim_ms[1] = ts; }
            if (enc_delta[ENC_KNOB3]) { app_clamp_add(&g_synth.fx.tape_dust,    enc_delta[ENC_KNOB3] * 4, 0, 127); g_ui.knob_anim_ms[2] = ts; }
            if (enc_delta[ENC_KNOB4]) { app_clamp_add(&g_synth.fx.tail_duck,    enc_delta[ENC_KNOB4] * 4, 0, 127); g_ui.knob_anim_ms[3] = ts; }
        }
    } else if (g_ui.mode == MODE_SAVE) {
        if (enc_delta[ENC_KNOB1]) {
            int32_t ns = ((int32_t)g_ui.save_sel + (enc_delta[ENC_KNOB1] > 0 ? 1 : -1)) % (int32_t)SAVE_ARCHIVE_COUNT;
            if (ns < 0) ns += (int32_t)SAVE_ARCHIVE_COUNT;
            g_ui.save_sel = (uint8_t)ns;
            g_ui.knob_anim_ms[0] = ts;
        }
    } else {
        /* MODE_CUSTOM (GLO): 0=FREQ, 1=MIX/VIBE, 2=SETTINGS */
        if (g_ui.custom_page == 0u) {
            if (enc_delta[ENC_KNOB1]) { app_clamp_add(&g_gen.lay_freq[LAY_DRONE], enc_delta[ENC_KNOB1] * 4, 0, 100); g_ui.knob_anim_ms[0] = ts; }
            if (enc_delta[ENC_KNOB2]) { app_clamp_add(&g_gen.lay_freq[LAY_SHADE], enc_delta[ENC_KNOB2] * 4, 0, 100); g_ui.knob_anim_ms[1] = ts; }
            if (enc_delta[ENC_KNOB3]) { app_clamp_add(&g_gen.lay_freq[LAY_BELLS], enc_delta[ENC_KNOB3] * 4, 0, 100); g_ui.knob_anim_ms[2] = ts; }
            if (enc_delta[ENC_KNOB4]) {
                app_clamp_add(&g_gen.lay_freq[LAY_ATMOS], enc_delta[ENC_KNOB4] * 4, 0, 100);
                g_synth.atmos_activity = g_gen.lay_freq[LAY_ATMOS];
                g_ui.knob_anim_ms[3] = ts;
            }
        } else if (g_ui.custom_page == 1u) {
            if (enc_delta[ENC_KNOB1]) { app_clamp_add(&lp->level, enc_delta[ENC_KNOB1] * 4, 0, 127); g_ui.knob_anim_ms[0] = ts; }
            if (enc_delta[ENC_KNOB2]) {
                int32_t nt = ((int32_t)g_ui.theme + (enc_delta[ENC_KNOB2] > 0 ? 1 : -1)) % (int32_t)THEME_COUNT;
                if (nt < 0) nt += (int32_t)THEME_COUNT;
                g_ui.theme = (uint8_t)nt;
                g_ui.knob_anim_ms[1] = ts;
                ui_toast(UI_THEMES[g_ui.theme].name, UI_THEMES[g_ui.theme].lantern, now_ms, 900);
            }
            if (enc_delta[ENC_KNOB3]) {
                int32_t nl = ((int32_t)g_ui.led_mode + (enc_delta[ENC_KNOB3] > 0 ? 1 : -1)) % (int32_t)LED_COUNT;
                if (nl < 0) nl += (int32_t)LED_COUNT;
                g_ui.led_mode = (uint8_t)nl;
                g_ui.knob_anim_ms[2] = ts;
            }
            if (enc_delta[ENC_KNOB4]) {
                int32_t nr = ((int32_t)g_gen.root + (enc_delta[ENC_KNOB4] > 0 ? 1 : -1)) % 12;
                if (nr < 0) nr += 12;
                g_gen.root = (uint8_t)nr;
                g_ui.scale_flash_until = now_ms + 1100u;
                g_ui.knob_anim_ms[3] = ts;
                if (g_gen.playing && g_gen.lay_freq[LAY_DRONE] > 0u) {
                    plat_audio_lock();
                    synth_note_on_ex(&g_synth, LAY_DRONE, (uint8_t)(48u + g_gen.root), 90, VOICE_OWNER_GEN);
                    plat_audio_unlock();
                }
            }
        } else {
            /* Page 2: SETTINGS (KNOB 1: Boot Intro ON/OFF, KNOB 2: Auto-Play, KNOB 3: Snap, KNOB 4: Time) */
            if (enc_delta[ENC_KNOB1]) {
                g_ui.intro_disabled = (enc_delta[ENC_KNOB1] < 0) ? 1u : 0u;
                g_ui.knob_anim_ms[0] = ts;
                ui_toast(g_ui.intro_disabled ? "BOOT INTRO: OFF" : "BOOT INTRO: ON",
                         g_ui.intro_disabled ? COL_ROSE : COL_GREEN, now_ms, 1000);
            }
            if (enc_delta[ENC_KNOB2]) {
                g_ui.auto_play = (enc_delta[ENC_KNOB2] > 0) ? 1u : 0u;
                g_ui.knob_anim_ms[1] = ts;
            }
            if (enc_delta[ENC_KNOB3]) {
                g_gen.scale_lock = (enc_delta[ENC_KNOB3] > 0) ? 1u : 0u;
                g_ui.knob_anim_ms[2] = ts;
            }
            if (enc_delta[ENC_KNOB4]) {
                int32_t ns = (int32_t)g_ui.time_speed + (enc_delta[ENC_KNOB4] > 0 ? 1 : -1);
                if (ns < 0) ns = 0;
                if (ns >= (int32_t)TIME_SPEED_COUNT) ns = (int32_t)TIME_SPEED_COUNT - 1;
                app_set_time_speed((uint8_t)ns, now_ms, 1u);
                g_ui.knob_anim_ms[3] = ts;
            }
        }
    }

    /* ---- 4. 27 Physical Keyboard Keys ---- */
    uint32_t k_down = keys_now & ~app_prev_keys;
    app_prev_keys   = keys_now;
    g_gen.held_keys = keys_now;

    /* Momentary FX releases on MODE_FX */
    if (g_ui.mode == MODE_FX && !g_ui.pfx_latch_mode) {
        uint8_t pf = 0;
        for (i = 0; i < 4u; i++) {
            if (keys_now & (1u << WHITE_KEY_IDX[i])) pf |= (uint8_t)(1u << i);
        }
        g_synth.fx.perf_flags = pf;
    }

    for (i = 0; i < KEY_COUNT; i++) {
        if (!(k_down & (1u << i))) continue;

        if (g_ui.mode == MODE_GEN) {
            int8_t st = KEY_TO_STEP[i];
            if (st == 0) {
                g_gen.motif_lock ^= 1u;
                ui_toast(g_gen.motif_lock ? "MOTIF LOCK: ON" : "MOTIF LOCK: OFF", COL_AMBER, now_ms, 900);
            } else if (st == 1) {
                g_gen.scale_lock ^= 1u;
                ui_toast(g_gen.scale_lock ? "SEED SNAP: SCALE" : "SEED SNAP: FREE", COL_VIOLET, now_ms, 900);
            } else if (st == 2) {
                g_synth.fx.freeze ^= 1u;
                ui_toast(g_synth.fx.freeze ? "FREEZE: ON" : "FREEZE: OFF", COL_CYAN, now_ms, 900);
            } else if (st == 3) {
                plat_audio_lock();
                uint32_t ns = gen_roll_seed(&g_gen, &g_synth, now_ms);
                plat_audio_unlock();
                g_ui.seed_flash_ms = ts;
                app_format_seed_toast("NEW SEED ", ns, COL_AMBER, now_ms);
            }
            continue;
        }

        if (g_ui.mode == MODE_FX) {
            int8_t st = KEY_TO_STEP[i];
            if (st >= 0 && st < 4) {
                if (g_ui.pfx_latch_mode) g_synth.fx.perf_flags ^= (uint8_t)(1u << st);
            } else if (st == 4) {
                g_ui.pfx_latch_mode ^= 1u;
                if (!g_ui.pfx_latch_mode) g_synth.fx.perf_flags = 0;
                ui_toast(g_ui.pfx_latch_mode ? "FX PADS: LATCH" : "FX PADS: HOLD", COL_CYAN, now_ms, 900);
            }
            continue;
        }

        if (g_ui.mode == MODE_SAVE) {
            int8_t st = KEY_TO_STEP[i];
            if (st >= 0 && (uint8_t)st < SAVE_ARCHIVE_COUNT) {
                g_ui.save_sel = (uint8_t)st;
                plat_audio_lock();
                int rc = store_archive_load(g_ui.save_sel, &g_synth, &g_gen, &g_ui.theme);
                plat_audio_unlock();
                if (rc == 0) {
                    g_ui.seed_flash_ms = ts;
                    app_format_seed_toast("LOADED ", g_gen.seed, COL_CYAN, now_ms);
                } else {
                    ui_toast("SLOT EMPTY", COL_DIM, now_ms, 900);
                }
            }
            continue;
        }

        if (g_ui.mode == MODE_CUSTOM) {
            int8_t st = KEY_TO_STEP[i];
            if (g_ui.custom_page == 2u) {
                if (st == 0) {
                    g_ui.intro_disabled ^= 1u;
                    ui_toast(g_ui.intro_disabled ? "BOOT INTRO: OFF" : "BOOT INTRO: ON",
                             g_ui.intro_disabled ? COL_ROSE : COL_GREEN, now_ms, 1000);
                } else if (st == 1) {
                    g_ui.auto_play ^= 1u;
                    ui_toast(g_ui.auto_play ? "AUTO-PLAY: ON" : "AUTO-PLAY: OFF", COL_AMBER, now_ms, 900);
                } else if (st == 2) {
                    g_gen.scale_lock ^= 1u;
                    ui_toast(g_gen.scale_lock ? "SEED SNAP: SCALE" : "SEED SNAP: FREE", COL_VIOLET, now_ms, 900);
                } else if (st == 3) {
                    app_set_time_speed((uint8_t)((g_ui.time_speed + 1u) % TIME_SPEED_COUNT), now_ms, 1u);
                }
            } else {
                if (st >= 0 && st < 4) {
                    g_synth.lay[st].mute ^= 1u;
                } else if (st >= 4 && st < 8) {
                    uint32_t sol = (uint32_t)(st - 4);
                    uint32_t j;
                    for (j = 0; j < LAY_COUNT; j++) g_synth.lay[j].mute = (j == sol) ? 0u : 1u;
                    ui_toast("SOLO LAYER", LAYER_COLS[sol], now_ms, 800);
                }
            }
            continue;
        }

        /* MODE_WORLD & MODE_SOUND: 27 Keys gently morph the living World Seed & Motif */
        int32_t raw_m = KEY_MIDI_BASE + (int32_t)i + (int32_t)g_gen.octave_shift * 12;
        if (raw_m < 24) raw_m = 24;
        if (raw_m > 108) raw_m = 108;
        app_feed_seed_key((uint8_t)raw_m, now_ms);
    }
}

/* ---- 41 Hardware LEDs — Clear 1-to-1 Mapping Across Every Page ---- */
static void app_update_leds(uint32_t now_ms)
{
    uint32_t i;
    plat_led_clear_all();
    if (g_ui.mode == MODE_SPLASH || g_ui.mode == MODE_INTRO || g_ui.led_mode == LED_STEALTH) return;

    uint8_t dim_lv = 1u;
    uint8_t lit_lv = (g_ui.led_mode == LED_NIGHT) ? 1u : 2u;

    /* Function buttons: active page bright, secondary dim */
    plat_led_set(BTN_HOME, g_ui.mode == MODE_WORLD  ? lit_lv : dim_lv);
    plat_led_set(BTN_SEQ,  g_ui.mode == MODE_GEN    ? lit_lv : 0u);
    plat_led_set(BTN_ENV,  g_ui.mode == MODE_SOUND  ? lit_lv : 0u);
    plat_led_set(BTN_FX,   g_ui.mode == MODE_FX     ? lit_lv : 0u);
    plat_led_set(BTN_GLO,  g_ui.mode == MODE_CUSTOM ? lit_lv : 0u);
    plat_led_set(BTN_SAVE, g_ui.mode == MODE_SAVE   ? 3u     : 0u);
    plat_led_set(BTN_PLAY, g_gen.playing ? 3u : dim_lv);
    plat_led_set(BTN_LFO,  g_gen.motif_lock ? lit_lv : 0u);
    plat_led_set(BTN_SEL,  g_ui.time_speed == 0u ? lit_lv : dim_lv);

    /* Scale swap flash illuminates scale notes clearly */
    if ((int32_t)(g_ui.scale_flash_until - now_ms) > 0 && (g_ui.mode == MODE_WORLD || g_ui.mode == MODE_SOUND)) {
        for (i = 0; i < KEY_COUNT; i++) {
            uint8_t midi = (uint8_t)(KEY_MIDI_BASE + i);
            if (gen_scale_is_root(g_gen.scale, g_gen.root, midi))       plat_led_set(KEY_LED(i), 2);
            else if (gen_scale_contains(g_gen.scale, g_gen.root, midi)) plat_led_set(KEY_LED(i), 1);
        }
        return;
    }

    if (g_ui.mode == MODE_GEN) {
        /* 4 White Keys match the 4 on-screen toggles: 1:LOCK, 2:SNAP, 3:FRZ, 4:SEED */
        plat_led_set(KEY_LED(WHITE_KEY_IDX[0]), g_gen.motif_lock ? lit_lv : dim_lv);
        plat_led_set(KEY_LED(WHITE_KEY_IDX[1]), g_gen.scale_lock ? lit_lv : dim_lv);
        plat_led_set(KEY_LED(WHITE_KEY_IDX[2]), g_synth.fx.freeze ? lit_lv : dim_lv);
        plat_led_set(KEY_LED(WHITE_KEY_IDX[3]), dim_lv);
    } else if (g_ui.mode == MODE_FX) {
        for (i = 0; i < 4u; i++) {
            uint8_t on = ((g_synth.fx.perf_flags & (1u << i)) != 0u) || (i == 0u && g_synth.fx.freeze);
            plat_led_set(KEY_LED(WHITE_KEY_IDX[i]), on ? lit_lv : dim_lv);
        }
        plat_led_set(KEY_LED(WHITE_KEY_IDX[4]), g_ui.pfx_latch_mode ? lit_lv : dim_lv);
    } else if (g_ui.mode == MODE_SAVE) {
        /* Keys 1..6 illuminate occupied past-dawn archive slots (selected slot breathes!) */
        for (i = 0; i < SAVE_ARCHIVE_COUNT; i++) {
            const save_archive_t *a = &g_archive[store_archive_slot_idx((uint8_t)i)];
            if (i == g_ui.save_sel) plat_led_set(KEY_LED(WHITE_KEY_IDX[i]), 3u);
            else if (a->valid)      plat_led_set(KEY_LED(WHITE_KEY_IDX[i]), lit_lv);
        }
    } else if (g_ui.mode == MODE_CUSTOM) {
        if (g_ui.custom_page == 2u) {
            /* Settings page: Keys 1..4 show ON/OFF status of INTRO, AUTO, SNAP, TIME */
            plat_led_set(KEY_LED(WHITE_KEY_IDX[0]), g_ui.intro_disabled ? 0u : lit_lv);
            plat_led_set(KEY_LED(WHITE_KEY_IDX[1]), g_ui.auto_play ? lit_lv : 0u);
            plat_led_set(KEY_LED(WHITE_KEY_IDX[2]), g_gen.scale_lock ? lit_lv : 0u);
            plat_led_set(KEY_LED(WHITE_KEY_IDX[3]), g_ui.time_speed == 0u ? dim_lv : lit_lv);
        } else {
            /* Freq / Mix pages: Keys 1..4 = Layer active/mute; Keys 5..8 = Solo indicator */
            uint32_t unmuted_cnt = 0;
            for (i = 0; i < LAY_COUNT; i++) if (!g_synth.lay[i].mute) unmuted_cnt++;
            for (i = 0; i < LAY_COUNT; i++) {
                uint8_t active = (!g_synth.lay[i].mute && g_gen.lay_freq[i] > 0u) ? 1u : 0u;
                plat_led_set(KEY_LED(WHITE_KEY_IDX[i]), active ? lit_lv : 0u);
                uint8_t is_solo = (unmuted_cnt == 1u && !g_synth.lay[i].mute) ? 1u : 0u;
                plat_led_set(KEY_LED(WHITE_KEY_IDX[4u + i]), is_solo ? lit_lv : dim_lv);
            }
        }
    } else if (g_ui.led_mode == LED_THEORY) {
        for (i = 0; i < KEY_COUNT; i++) {
            uint8_t midi = (uint8_t)(KEY_MIDI_BASE + i);
            if (g_gen.held_keys & (1u << i))                            plat_led_set(KEY_LED(i), 2);
            else if (gen_scale_is_root(g_gen.scale, g_gen.root, midi))  plat_led_set(KEY_LED(i), 3);
            else if (gen_scale_contains(g_gen.scale, g_gen.root, midi)) plat_led_set(KEY_LED(i), 1);
        }
    } else {
        /* LED_LANTERN / LED_NIGHT: living ambient glow synced to seed input & roots */
        uint32_t wave = (now_ms >> 7) % KEY_COUNT;
        for (i = 0; i < KEY_COUNT; i++) {
            uint8_t midi = (uint8_t)(KEY_MIDI_BASE + i);
            if (g_gen.held_keys & (1u << i))                           plat_led_set(KEY_LED(i), 2);
            else if (gen_scale_is_root(g_gen.scale, g_gen.root, midi)) plat_led_set(KEY_LED(i), 3);
            else if (i == wave && g_gen.playing)                       plat_led_set(KEY_LED(i), 1);
        }
    }
}
