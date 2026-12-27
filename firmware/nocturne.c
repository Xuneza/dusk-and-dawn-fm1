/* SPDX-License-Identifier: MPL-2.0
 * Dusk & Dawn v1.0.0 — Purely Generative Melancholic Seed Synth for the M-VAVE FM-1
 * By Xuneza — built on hugelton/felucca-bsp (MPL-2.0).
 *
 * Hardware contracts fulfilled:
 *   - Supports BOTH 1 MiB NOR flash chips: Puya P25Q80 (0x856014) and UC25HQ80 (0xB36014)
 *   - Reports detected flash JEDEC ID in USB OTA handshake (cmd 0x11, bytes 24..26)
 *   - Unique Firmware Hub identity: FM-1_7390100 (USB port name: "FM-1 Dusk & Dawn")
 *   - Full OTA update entry (ota.c) so players can always switch to another firmware or V15/V16
 *   - Boot-loop rescue guard (.noinit) + OCT- held at power-on safe rescue + OCT-&OCT+ 3s UBOOT
 *   - Checked stereo Q23 ALNK0 audio DMA (fm1_audio_init_checked) @ 24 MHz / 544 (~44117.647 Hz)
 *   - IRQ-safe voice locking (plat_audio_lock/unlock) eliminating stuck notes
 *   - Class-compliant 44.1 kHz USB Stereo Audio Capture (UAC1) + USB-MIDI In/Out
 *   - CPU.md erratum compliant (no inline 64-bit multiplies, no soft-double, no 64-bit div)
 */
#include <stdint.h>
#include "nocturne_config.h"

/* ---- felucca-bsp compile-time configuration ---- */
#define FELUCCA_ID               DUSKDAWN_ID
#define FELUCCA_USB_PRODUCT      "FM-1 Dusk & Dawn"
#define FELUCCA_USB_MANUFACTURER "Xuneza"
#define FELUCCA_OTA              1
#define FELUCCA_CDC              0
#define FELUCCA_UAC              1
#define FELUCCA_UAC_48K          0
#define HALF_FRAMES              NOCT_AUDIO_FRAMES
#define RING_PUBLISH()           __asm__ volatile("" ::: "memory")

/* Strict flash write policy: ONLY OTA staging + Dusk & Dawn dual-bank store */
#define FM1_FLASH_WRITE_REGIONS(X) \
    X(0x000E0000u, 0x000E5000u)    \
    X(0x000FC000u, 0x000FE000u)

/* ---- Include felucca-bsp chip & board drivers ---- */
#include "fm1_time.h"
#include "fm1_sys.h"
#include "fm1_irq.h"
#include "fm1_guard.h"
#include "fm1_timer.h"
#include "fm1_input.h"
#include "fm1_adc.h"
#include "fm1_lcd.h"
#include "fm1_audio.h"
#include "fm1_jack.h"
#include "fm1_flash.h"
#include "libc.c"
#include "usb.c"

/* Cached flash JEDEC ID read once at boot, reported to Firmware Hub in cmd 0x11 bytes 24..26 */
static uint32_t g_flash_jedec;
static uint8_t  g_flash_ok;
#define OTA_FLASH_ID() g_flash_jedec

/* ---- Linker symbols (firmware/app.ld) ---- */
extern uint32_t _data_start[], _data_end[], _data_load[];
extern uint32_t _bss_start[],  _bss_end[];
extern uint32_t _pool_start[], _pool_end[];
extern uint32_t _rt_start[],   _rt_end[], _rt_load[];

/* Assembly ISR trampolines (bsp/chip/fm1_isr.S) */
extern void isr_timer5(void);
extern void isr_alnk0(void);

/* Boot-loop rescue guard in .noinit (volatile per felucca-bsp#17) */
static volatile struct {
    uint32_t magic;
    uint32_t pending;
    uint32_t failed;
} boot_guard __attribute__((section(".noinit")));

/* Double-buffered ALNK0 stereo Q23 DMA buffer (2 * 512 int32_t = 4 KiB in ordinary SRAM) */
static int32_t audio_dma[2u * NOCT_AUDIO_HALF_WORDS] __attribute__((aligned(4)));
static volatile uint8_t audio_running = 0;

static void ota_draw_progress(uint32_t step, int32_t code);

#include "ota.c"

/* ---- ota.c platform hooks ---- */
static uint32_t ota_now_ms(void) { return fm1_ms; }
static void ota_idle(void)       { fm1_wdt_feed(); }
static int  ota_in_area(uint32_t off, uint32_t n) { return FL_IN(off, n, OTA_AREA, OTA_AREA + OTA_AREA_LEN); }
static int  ota_erase(uint32_t off)
{
    uint32_t took;
    if (!ota_in_area(off, 0x1000u) || (off & 0xFFFu)) return -8;
    return fl_erase4k(off, &took);
}
static int ota_prog(uint32_t off, const void *p, uint32_t n)
{
    if (!ota_in_area(off, n)) return -8;
    return fl_write(off, p, n);
}
static int ota_fread(uint32_t off, void *p, uint32_t n)
{
    return fl_read(off, p, n);
}
static void ota_show(uint32_t step, int32_t code)
{
    ota_draw_progress(step, code);
}
static void ota_commit(const uint8_t *parm)
{
    boot_guard.pending = 0;
    boot_guard.failed  = 0;
    fm1_irq_off();
    if (audio_running) {
        fm1_audio_stop();
        audio_running = 0;
    }
    fm1_guard_unlock_top();
    usb_detach();
    fm1_delay_ms(30);
    fm1_enter_update(parm);
}

/* ---- Include Dusk & Dawn portable application modules ---- */
#include "app_core.h"

static void ota_draw_progress(uint32_t step, int32_t code)
{
    ui_render_ota(step, code);
    (void)fm1_lcd_blit(0, 0, UI_W, UI_H, ui_fb, UI_W * UI_H);
}

/* ---- Platform hooks required by storage.h and app_core.h ---- */
static int plat_flash_ok(void) { return g_flash_ok != 0u; }
static int plat_flash_read(uint32_t off, void *dst, uint32_t n) { return fl_read(off, dst, n); }
static int plat_flash_erase4k(uint32_t off)
{
    uint32_t took;
    fm1_wdt_feed();
    int rc = fl_erase4k(off, &took);
    fm1_wdt_feed();
    return rc;
}
static int plat_flash_write(uint32_t off, const void *src, uint32_t n)
{
    fm1_wdt_feed();
    int rc = fl_write(off, src, n);
    fm1_wdt_feed();
    return rc;
}

static void plat_midi_send(uint8_t status, uint8_t d1, uint8_t d2)
{
    uint32_t cin = (status >> 4) & 0x0Fu;
    uint32_t pkt = cin | ((uint32_t)status << 8) | ((uint32_t)d1 << 16) | ((uint32_t)d2 << 24);
    midi_out_event(pkt);
}

static void plat_audio_lock(void)   { fm1_irq_off(); }
static void plat_audio_unlock(void) { fm1_irq_on(); }

static void plat_audio_pause(int pause)
{
    fm1_irq_off();
    if (pause) {
        if (audio_running) {
            uint32_t i;
            fm1_audio_stop();
            for (i = 0; i < 2u * NOCT_AUDIO_HALF_WORDS; i++) audio_dma[i] = 0;
            audio_running = 0;
        }
    } else {
        if (!audio_running) {
            /* Unlock top RAM guard briefly because fm1_audio_init_checked calls fm1_irq_attach()
             * which writes to the vector table at 0x01C7FD50..0x01C7FFFF! */
            fm1_guard_unlock_top();
            int rc = fm1_audio_init_checked(audio_dma, 2u * NOCT_AUDIO_HALF_WORDS,
                                            NOCT_AUDIO_HALF_WORDS, FM1_AUDIO_RATE, isr_alnk0, 3);
            fm1_guard_lock_top();
            audio_running = (rc == FM1_AUDIO_OK) ? 1u : 0u;
        }
    }
    fm1_irq_on();
}

static void plat_led_clear_all(void)
{
    uint32_t c;
    for (c = 0; c < FM1_NCOL; c++) {
        fm1_led[c]        = 0;
        fm1_led_dim[c]    = 0;
        fm1_led_breath[c] = 0;
    }
}

static void plat_led_set(uint32_t id, uint8_t level)
{
    uint32_t p, r;
    for (p = 0; p < FM1_NCOL; p++) {
        for (r = 1; r < 5u; r++) {
            if (FM1_KEYMAP[r][p] == (int8_t)id) {
                uint8_t bit = (uint8_t)(1u << r);
                if (level == 2u)      fm1_led[p]        |= bit;
                else if (level == 1u) fm1_led_dim[p]    |= bit;
                else if (level == 3u) fm1_led_breath[p] |= bit;
                return;
            }
        }
    }
}

/* ---- Hardware Fault Handler ---- */
static void fm1_fault(const fm1_crash_t *c)
{
    (void)c;
    fm1_lcd_fill_rect(0, 0, UI_W, UI_H, COL_ROSE);
    fm1_delay_ms(1200);
    fm1_reboot();
}

/* ---- Interrupt Service Routines ---- */
void fm1_timer5_irq(void)
{
    static uint32_t sub, last, acc;
    uint32_t t = fm1_ticks();
    fm1_timer5_ack();
    fm1_input_tick();
    acc += t - last;
    last = t;
    while (acc >= 1000u * FM1_TICKS_PER_US) {
        acc -= 1000u * FM1_TICKS_PER_US;
        fm1_ms++;
    }
    if (++sub == 5u) {
        sub = 0;
        usb_poll();
    }
}

void fm1_alnk0_irq(void)
{
    uint8_t p = fm1_audio_pending();
    fm1_audio_ack_aux(p);
    if (p & FM1_AUDIO_HALF) {
        uint32_t half = fm1_audio_free_half();
        int32_t *buf  = audio_dma + half * NOCT_AUDIO_HALF_WORDS;
        uac_render_start();
        app_audio_render(buf, NOCT_AUDIO_FRAMES);
        uac_tap(buf, NOCT_AUDIO_FRAMES);
        fm1_audio_ack_half();
    }
}

/* ---- Safe USB Rescue Mode (hold OCT- at power-on) ---- */
static void run_rescue_mode(void)
{
    ui_clear(COL_BG);
    ui_box(12, 48, 216, 144, COL_PANEL, COL_AMBER);
    ui_text(22, 66, "DUSK & DAWN RESCUE", COL_AMBER, 1);
    ui_text(30, 88, "USB-MIDI OTA READY", COL_CYAN, 1);
    ui_text(26, 108, "INSTALL ANY FIRMWARE", COL_TEXT, 1);
    ui_text(26, 124, "FROM FIRMWARE HUB", COL_TEXT, 1);
    ui_text(30, 152, "ID: " DUSKDAWN_ID, COL_DIM, 1);
    (void)fm1_lcd_blit(0, 0, UI_W, UI_H, ui_fb, UI_W * UI_H);

    for (;;) {
        fm1_wdt_feed();
        usb_retry(fm1_ms);
        if (usb.uboot_req) {
            usb_detach();
            fm1_delay_ms(30);
            fm1_guard_unlock_top();
            fm1_enter_uboot();
        }
        ota_service();
        if (usb.ota_req) {
            usb.ota_req = 0;
            if (g_flash_ok) ota_session();
        }
    }
}

/* ---- Main Firmware Loop ---- */
static void app_main(void)
{
    uint32_t boots_ok = 0, last_draw = 0, last_adc = 0, uboot_hold_start = 0;
    int32_t  master_adc = 800;

    g_flash_jedec = fl_jedec();
    g_flash_ok    = FL_JEDEC_OK(g_flash_jedec) ? 1u : 0u;
    if (g_flash_ok) {
        ota_boot_cleanup();
    }

    fm1_lcd_init();
    fm1_input_init();
    fm1_adc_init();
    usb_start();

    fm1_input_scan();
    fm1_input_scan();
    int rescue_boot = (fm1_in.buttons & (1u << BTN_OCT_DOWN)) != 0u;

    int audio_rc = FM1_AUDIO_OK;
    if (!rescue_boot) {
        app_init(g_flash_jedec, g_flash_ok);
        audio_rc = fm1_audio_init_checked(audio_dma, 2u * NOCT_AUDIO_HALF_WORDS,
                                          NOCT_AUDIO_HALF_WORDS, FM1_AUDIO_RATE, isr_alnk0, 3);
        audio_running = (audio_rc == FM1_AUDIO_OK) ? 1u : 0u;
        if (!audio_running) {
            ui_toast("AUDIO INIT ERR!", COL_ROSE, 0, 4000);
        }
    }

    fm1_timer5_start(isr_timer5, 4);
    fm1_guard_lock_top();
    fm1_irq_enable_all();

    fm1_irq_off();
    fm1_lcd_backlight(1);
    fm1_irq_on();

    if (rescue_boot) {
        boot_guard.pending = 0;
        boot_guard.failed  = 0;
        run_rescue_mode();
    }

    g_ui.splash_start_ms = fm1_ms;
    fm1_led_anim_start(1);

    for (;;) {
        uint32_t now = fm1_ms;
        fm1_wdt_feed();
        usb_retry(now);
        g_ui.usb_connected = usb.config ? 1u : 0u;

        if (!boots_ok && now > 2000u) {
            boots_ok = 1;
            boot_guard.pending = 0;
            boot_guard.failed  = 0;
        }

        if (usb.uboot_req) {
            fm1_irq_off();
            if (audio_running) { fm1_audio_stop(); audio_running = 0; }
            fm1_guard_unlock_top();
            usb_detach();
            fm1_delay_ms(30);
            fm1_enter_uboot();
        }
        if ((fm1_in.buttons & ((1u << BTN_OCT_DOWN) | (1u << BTN_OCT_UP))) ==
            ((1u << BTN_OCT_DOWN) | (1u << BTN_OCT_UP))) {
            if (!uboot_hold_start) uboot_hold_start = now;
            else if (now - uboot_hold_start >= 3000u) {
                fm1_irq_off();
                if (audio_running) { fm1_audio_stop(); audio_running = 0; }
                fm1_guard_unlock_top();
                usb_detach();
                fm1_delay_ms(30);
                fm1_enter_uboot();
            }
        } else {
            uboot_hold_start = 0;
        }

        ota_service();
        if (usb.ota_req) {
            usb.ota_req = 0;
            if (g_flash_ok) {
                plat_audio_pause(1);
                ota_session();
                plat_audio_pause(0);
            }
        }

        if (midi_in_overflow) {
            mi_r = mi_w;
            midi_in_overflow = 0;
            plat_audio_lock();
            synth_all_notes_off(&g_synth);
            plat_audio_unlock();
        }
        while (mi_r != mi_w) {
            uint32_t pkt = midi_in_q[mi_r % MQ];
            mi_r++;
            uint8_t st = (uint8_t)((pkt >> 8) & 0xFFu);
            uint8_t d1 = (uint8_t)((pkt >> 16) & 0xFFu);
            uint8_t d2 = (uint8_t)((pkt >> 24) & 0xFFu);
            app_on_midi_in(st, d1, d2);
        }

        if (now - last_adc >= 25u) {
            static uint32_t batt_div = 0;
            static int32_t  batt_ema = 0;
            last_adc = now;
            int32_t v = fm1_adc_read(FM1_ADC_MASTER);
            if (v >= 0) master_adc = v;
            if ((batt_div++ & 31u) == 0u) {
                int32_t bv = fm1_adc_read(FM1_ADC_BATT);
                if (bv > 100) {
                    if (batt_ema == 0) batt_ema = bv << 4;
                    else batt_ema = batt_ema - (batt_ema >> 3) + (bv << 1);
                    app_set_battery(batt_ema >> 4);
                }
            }
        }

        uint32_t released = 0;
        uint32_t pressed  = fm1_input_edges(&released);
        int32_t  enc[ENC_COUNT];
        uint32_t i;
        for (i = 0; i < ENC_COUNT; i++) enc[i] = fm1_enc_take(i);

        app_handle_input(pressed, fm1_in.buttons, fm1_in.notes, enc, master_adc, now);

        if (!fm1_led_anim_on()) {
            app_update_leds(now);
        }

        if (now - last_draw >= 33u) {
            last_draw = now;
            ui_render_frame(&g_synth, &g_gen, &g_ui, now);
            (void)fm1_lcd_blit(0, 0, UI_W, UI_H, ui_fb, UI_W * UI_H);
        }
    }
}

void fm1_cstart(void)
{
    uint32_t *s, *d;
    fm1_time_init();
    fm1_wdt_arm(0x0D);

    if (boot_guard.magic != 0x444E4432u || boot_guard.pending > 1u || boot_guard.failed > 1u) {
        boot_guard.magic   = 0x444E4432u;
        boot_guard.pending = 0;
        boot_guard.failed  = 0;
    }
    if (boot_guard.pending) boot_guard.failed++;
    boot_guard.pending = 1;
    if (boot_guard.failed >= 2u) {
        boot_guard.failed  = 0;
        boot_guard.pending = 0;
        fm1_enter_uboot();
    }

    fm1_irq_init();

    for (d = _bss_start;  d < _bss_end;  d++) *d = 0;
    for (d = _pool_start; d < _pool_end; d++) *d = 0;
    for (s = _data_load, d = _data_start; d < _data_end; s++, d++) *d = *s;
    for (s = _rt_load,   d = _rt_start;   d < _rt_end;   s++, d++) *d = *s;

    fm1_guard_enable(FM1_GUARD_STACK | FM1_GUARD_WRITE | FM1_GUARD_BUS | FM1_GUARD_PC);

    app_main();
    for (;;) {}
}
