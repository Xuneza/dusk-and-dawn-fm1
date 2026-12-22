/* SPDX-License-Identifier: MPL-2.0
 * Dusk & Dawn — Bare-Metal WebAssembly Bridge (by Xuneza)
 *
 * Compiles the exact unchanged M-VAVE FM-1 C firmware (firmware/app_core.h)
 * directly to wasm32 with zero libc / Emscripten overhead:
 *   - Real 24-engine fixed-point DSP @ 44,118 Hz -> stereo float32 audio
 *   - Real 240x240 RGB565 framebuffer -> RGBA8888 canvas pixels
 *   - Real 14 buttons, 7 encoders, MASTER pot, 27 LED-lit keys, Web-MIDI in
 *   - Simulated 1 MiB NOR flash (dual-bank 0xFC000..0xFDFFF persisted in localStorage)
 */
#define NOCTURNE_HOST 1
#include <stdint.h>
#include <stddef.h>

/* Freestanding memcpy / memset / memcmp for -nostdlib wasm32 builds */
void *memcpy(void *dst, const void *src, size_t n)
{
    uint8_t *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;
    for (size_t i = 0; i < n; i++) d[i] = s[i];
    return dst;
}

void *memset(void *dst, int c, size_t n)
{
    uint8_t *d = (uint8_t *)dst;
    for (size_t i = 0; i < n; i++) d[i] = (uint8_t)c;
    return dst;
}

/* ---- Simulated 1 MiB SPI NOR Flash (UC25HQ80 0xB36014) ---- */
static uint8_t sim_flash[0x100000];
static uint8_t sim_leds[41];
static uint8_t sim_flash_dirty = 0;

static int plat_flash_ok(void) { return 1; }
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
    sim_flash_dirty = 1;
    return 0;
}
static int plat_flash_write(uint32_t off, const void *src, uint32_t n)
{
    if (off + n > sizeof(sim_flash)) return -1;
    const uint8_t *s = (const uint8_t *)src;
    for (uint32_t i = 0; i < n; i++) sim_flash[off + i] &= s[i];
    sim_flash_dirty = 1;
    return 0;
}
static void plat_midi_send(uint8_t status, uint8_t d1, uint8_t d2) { (void)status; (void)d1; (void)d2; }
static void plat_audio_pause(int pause) { (void)pause; }
static void plat_audio_lock(void) {}
static void plat_audio_unlock(void) {}
static void plat_led_clear_all(void) { memset(sim_leds, 0, sizeof(sim_leds)); }
static void plat_led_set(uint32_t id, uint8_t level) { if (id < 41u) sim_leds[id] = level; }

#include "../../firmware/app_core.h"

/* Output buffers read directly from JS via WebAssembly.Memory views */
#define WASM_MAX_AUDIO_FRAMES 2048u
static int32_t wasm_q23_blk[NOCT_AUDIO_HALF_WORDS];
static float   wasm_audio_l[WASM_MAX_AUDIO_FRAMES];
static float   wasm_audio_r[WASM_MAX_AUDIO_FRAMES];
static uint8_t wasm_fb_rgba[UI_W * UI_H * 4u];

#define WASM_EXPORT __attribute__((visibility("default")))

WASM_EXPORT void wasm_clear_flash(void)
{
    memset(sim_flash, 0xFF, sizeof(sim_flash));
    sim_flash_dirty = 0;
}

WASM_EXPORT void wasm_init(void)
{
    app_init(FL_JEDEC_UC25HQ80, 1u);
    g_ui.usb_connected = 1u;
    sim_flash_dirty = 0;
}

WASM_EXPORT void wasm_step_input(uint32_t btn_pressed, uint32_t btn_held, uint32_t keys_now,
                                 int32_t e0, int32_t e1, int32_t e2, int32_t e3,
                                 int32_t e4, int32_t e5, int32_t e6,
                                 int32_t master_adc, uint32_t now_ms)
{
    int32_t enc[ENC_COUNT] = { e0, e1, e2, e3, e4, e5, e6 };
    app_handle_input(btn_pressed, btn_held, keys_now, enc, master_adc, now_ms);
    app_update_leds(now_ms);
}

WASM_EXPORT void wasm_midi_in(uint32_t status, uint32_t d1, uint32_t d2)
{
    app_on_midi_in((uint8_t)status, (uint8_t)d1, (uint8_t)d2);
}

WASM_EXPORT uint32_t wasm_render_audio(uint32_t frames)
{
    if (frames > WASM_MAX_AUDIO_FRAMES) frames = WASM_MAX_AUDIO_FRAMES;
    uint32_t done = 0u;
    const float inv_q23 = 1.0f / 8388608.0f;
    while (done < frames) {
        uint32_t chunk = frames - done;
        if (chunk > NOCT_AUDIO_FRAMES) chunk = NOCT_AUDIO_FRAMES;
        app_audio_render(wasm_q23_blk, chunk);
        for (uint32_t i = 0; i < chunk; i++) {
            wasm_audio_l[done + i] = (float)wasm_q23_blk[i * 2u]      * inv_q23;
            wasm_audio_r[done + i] = (float)wasm_q23_blk[i * 2u + 1u] * inv_q23;
        }
        done += chunk;
    }
    return done;
}

WASM_EXPORT void wasm_render_frame(uint32_t now_ms)
{
    ui_render_frame(&g_synth, &g_gen, &g_ui, now_ms);
    uint32_t total = UI_W * UI_H;
    for (uint32_t i = 0; i < total; i++) {
        uint16_t c = ui_fb[i];
        uint32_t r = ((uint32_t)(c >> 11) & 0x1Fu);
        uint32_t g = ((uint32_t)(c >> 5)  & 0x3Fu);
        uint32_t b = ((uint32_t)c         & 0x1Fu);
        uint32_t o = i << 2;
        wasm_fb_rgba[o]      = (uint8_t)((r << 3) | (r >> 2));
        wasm_fb_rgba[o + 1u] = (uint8_t)((g << 2) | (g >> 4));
        wasm_fb_rgba[o + 2u] = (uint8_t)((b << 3) | (b >> 2));
        wasm_fb_rgba[o + 3u] = 255u;
    }
}

WASM_EXPORT uint8_t  *wasm_fb_rgba_ptr(void) { return wasm_fb_rgba; }
WASM_EXPORT float    *wasm_audio_l_ptr(void) { return wasm_audio_l; }
WASM_EXPORT float    *wasm_audio_r_ptr(void) { return wasm_audio_r; }
WASM_EXPORT uint8_t  *wasm_leds_ptr(void)    { return sim_leds; }
WASM_EXPORT uint8_t  *wasm_store_ptr(void)   { return sim_flash + STORE_BANK0_OFF; }
WASM_EXPORT uint32_t  wasm_store_size(void)  { return 0x2000u; } /* both 4K banks */
WASM_EXPORT void wasm_set_time_speed(uint32_t spd, uint32_t now_ms)
{
    app_set_time_speed((uint8_t)spd, now_ms, 1u);
}

WASM_EXPORT uint32_t wasm_get_time_speed(void)
{
    return (uint32_t)g_ui.time_speed;
}

WASM_EXPORT uint32_t  wasm_take_dirty(void)
{
    uint32_t d = sim_flash_dirty;
    sim_flash_dirty = 0;
    return d;
}
