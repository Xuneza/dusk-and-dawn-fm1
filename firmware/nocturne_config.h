/* SPDX-License-Identifier: MPL-2.0
 * Dusk & Dawn v0.5.0 — "The Hero Is Lost"
 * Seed-Based Melancholic Generative Synthesizer for the M-VAVE FM-1
 * By Xuneza — built on hugelton/felucca-bsp.
 *
 * Hardware identities, flash chip contracts, panel control indices, and memory macros.
 */
#pragma once
#include <stdint.h>

/* ---- Firmware Identity (The Firmware Hub unique FM-1_ ID) ---- */
#ifndef DUSKDAWN_ID
#define DUSKDAWN_ID "FM-1_7390050"
#endif
#ifndef DUSKDAWN_VER
#define DUSKDAWN_VER "0.5.0"
#endif
#define DUSKDAWN_NAME "Dusk & Dawn"

/* ---- 7-Phase Escalating Cycle (Dawn 1 -> Dusk 3 -> The Final Hour; 2 min/phase @ 1x) ---- */
#define CYCLE_PHASE_COUNT 7u
#define CYCLE_PHASE_MS    120000u
#define CYCLE_TOTAL_MS    (CYCLE_PHASE_COUNT * CYCLE_PHASE_MS)
#define TIME_SPEED_COUNT  5u  /* 0=FROZEN, 1=SLOW, 2=NORMAL, 3=SWIFT, 4=HASTE */

/* ---- Flash Chip Compatibility (Old Puya P25Q80 + Autumn 2026+ UC25HQ80) ----
 * Both chips are 1 MiB (0x100000 bytes) with identical SPI NOR command sets.
 * Keeping both 32-bit JEDEC constants explicit satisfies Firmware Hub & FM1Kit
 * static chip-support verification and enables saving & OTA on newer FM-1 units. */
#define FL_JEDEC_PUYA_P25Q80  0x856014u
#define FL_JEDEC_UC25HQ80     0xB36014u
#define FL_JEDEC_OK(id)       ((id) == FL_JEDEC_PUYA_P25Q80 || (id) == FL_JEDEC_UC25HQ80)

/* ---- Audio Constants (FM-1 ALNK0 hardware contract: 24 MHz / 544 = 44117.647 Hz) ---- */
#define NOCT_AUDIO_FRAMES     256u
#define NOCT_AUDIO_HALF_WORDS (NOCT_AUDIO_FRAMES * 2u) /* 512 int32_t words per DMA half */
#define NOCT_SAMPLE_RATE      44118u                   /* Physical FM-1 ALNK0 rate */

/* ---- Pool Section Attribute (places large buffers in 336 KB POOL SRAM on target) ---- */
#ifdef NOCTURNE_HOST
#define NOCT_POOL
#define NOCT_NOINLINE
#else
#define NOCT_POOL     __attribute__((section(".pool")))
#define NOCT_NOINLINE __attribute__((noinline))
#endif

/* ---- M-VAVE FM-1 Panel Hardware Mapping (verified against felucca-bsp boards/fm1/fm1_input.h) ----
 * Printed Buttons: OCT-, OCT+, FX, SEL, ENV, LFO, EDIT, GLO, HOME, SAVE, ARP, SEQ, PLAY, REC
 * Printed Knobs  : SELECT, ALGORITHM, KNOB 1..4, PRESETS, MASTER (pot) */
enum {
    BTN_OCT_DOWN = 0,
    BTN_OCT_UP   = 1,
    BTN_FX       = 2,
    BTN_SEL      = 3,
    BTN_ENV      = 4,
    BTN_LFO      = 5,
    BTN_EDIT     = 6,
    BTN_GLO      = 7,
    BTN_HOME     = 8,
    BTN_SAVE     = 9,
    BTN_ARP      = 10,
    BTN_SEQ      = 11,
    BTN_PLAY     = 12,
    BTN_REC      = 13,
    BTN_COUNT    = 14
};

enum {
    ENC_SELECT    = 0,
    ENC_ALGORITHM = 1,
    ENC_KNOB1     = 2,
    ENC_KNOB2     = 3,
    ENC_KNOB3     = 4,
    ENC_KNOB4     = 5,
    ENC_PRESETS   = 6,
    ENC_COUNT     = 7
};

#define KEY_COUNT        27u  /* Keys 0..26 = F3 (MIDI 53) .. G5 (MIDI 79) */
#define KEY_MIDI_BASE    53   /* F3 */
#define KEY_LED(k)       (14u + (uint32_t)(k))

/* The 16 white keys of the FM-1 keyboard (F3..G5) */
static const uint8_t WHITE_KEY_IDX[16] = {
    0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26
};

/* Reverse lookup: key index 0..26 -> white index 0..15, or -1 if black key */
static const int8_t KEY_TO_STEP[27] = {
    0, -1, 1, -1, 2, -1, 3,
    4, -1, 5, -1, 6,
    7, -1, 8, -1, 9, -1, 10,
    11, -1, 12, -1, 13,
    14, -1, 15
};

/* ---- 4 Mixable Procedural Ambient Soundscape Layers ---- */
enum {
    LAY_DRONE = 0, /* Mourn Sub, Worn Organ, Grief Bow, Hollow Choir, Toll Pedal, Fade Brass */
    LAY_SHADE = 1, /* 3-Voice Polyphonic Heal Hymn, Weep Strings, Ash Choir, Reed Lament, Glass Veil, Last Breath */
    LAY_BELLS = 2, /* 3-Voice Polyphonic Lull Box, Clay Flute, Felt Piano, Bowed Glas, Cath Toll, Weep Lute */
    LAY_ATMOS = 3, /* Real-time Procedural World Environment: Wind, Rain, Rumble, Fire, Tape, Sonar */
    LAY_COUNT = 4
};

#define ENGINES_PER_LAYER 6u
#define REALM_COUNT       12u
#define SCALE_COUNT       9u
#define MAX_LOOP_STEPS    16u

/* ---- Customizable UI Screens ---- */
enum {
    MODE_SPLASH = 0, /* Animated Dusk & Dawn lantern-in-the-mist opening */
    MODE_WORLD  = 1, /* HOME: Living procedural landscape + 7-Phase Cycle + Seed Input + Macro Sculpting */
    MODE_SEED   = 2, /* SEQ:  Seed Lab, Pattern Memory Lock, Scale, Coprime Loop Lengths, Step Gates */
    MODE_SOUND  = 3, /* ENV:  Deep 2-page per-layer Voice Designer (24 DSP engines + Env/LFO) */
    MODE_FX     = 4, /* FX:   2-page Abyssal FX Rack (Cathedral Shimmer Reverb + Tape Echo + Freeze) */
    MODE_CUSTOM = 5, /* GLO:  2-page Global Instrument Frequency, 4-Stem Mixer, Themes, LEDs & Time */
    MODE_COUNT  = 6
};

/* ---- 4 Selectable Visual Atmosphere Themes ---- */
enum {
    THEME_LANTERN   = 0, /* Twilight indigo + warm golden hero lantern + pale moon */
    THEME_BLOODMOON = 1, /* Obsidian + crimson eclipse + rising ash embers */
    THEME_GHOSTMIST = 2, /* Deep glacial teal + spectral cyan fog + phantom wisps */
    THEME_MOSSRUIN  = 3, /* Sunken emerald ruins + amber fireflies + ancient slate */
    THEME_COUNT     = 4
};

/* ---- 4 Selectable Physical LED Presets ---- */
enum {
    LED_LANTERN = 0, /* Living breathing glow synced to active voices & lantern pulse */
    LED_THEORY  = 1, /* Music-theory scale & root guide across all 27 keys */
    LED_NIGHT   = 2, /* Subtle dim ambient glow for dark studio sessions */
    LED_STEALTH = 3, /* All LEDs off for pitch-black immersion */
    LED_COUNT   = 4
};

/* ---- Momentary / Latchable Performance FX Flags ---- */
enum {
    PFX_FREEZE  = (1u << 0), /* Infinite cathedral reverb & tape echo smear freeze */
    PFX_DEEPLP  = (1u << 1), /* Submerged dark underwater low-pass veil */
    PFX_SHIMMER = (1u << 2), /* Boost ghostly octave/fifth shimmer surge */
    PFX_DROP    = (1u << 3)  /* Tape slowdown / dark pitch sag */
};
