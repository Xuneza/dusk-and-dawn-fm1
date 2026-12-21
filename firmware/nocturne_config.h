/* SPDX-License-Identifier: MPL-2.0
 * Dusk & Dawn: Darkpop Groovebox & Music Theory Synth for the M-VAVE FM-1
 * By Xuneza — built on hugelton/felucca-bsp.
 *
 * Hardware identities, flash chip contracts, panel control indices, and memory macros.
 */
#pragma once
#include <stdint.h>

/* ---- Firmware Identity (The Firmware Hub unique FM-1_ ID) ---- */
#ifndef DUSKDAWN_ID
#define DUSKDAWN_ID "FM-1_7390120"
#endif
#ifndef DUSKDAWN_VER
#define DUSKDAWN_VER "1.2.0"
#endif
#define DUSKDAWN_NAME "Dusk & Dawn"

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

/* The 16 white keys of the FM-1 keyboard (F3..G5) map 1-to-1 to Steps 1..16 in SEQ mode */
static const uint8_t WHITE_KEY_IDX[16] = {
    0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26
};

/* Reverse lookup: key index 0..26 -> step 0..15, or -1 if black key */
static const int8_t KEY_TO_STEP[27] = {
    0, -1, 1, -1, 2, -1, 3,
    4, -1, 5, -1, 6,
    7, -1, 8, -1, 9, -1, 10,
    11, -1, 12, -1, 13,
    14, -1, 15
};

/* First 4 black keys (F#3, G#3, A#3, C#4) act as Drum Lane selectors in SEQ mode */
static const uint8_t BLACK_KEY_LANE[4] = { 1, 3, 5, 8 };

/* ---- Application Tracks, Experience Levels & Modes ---- */
enum {
    TRK_DRUM  = 0,
    TRK_BASS  = 1,
    TRK_CHORD = 2,
    TRK_LEAD  = 3,
    TRK_COUNT = 4
};

enum {
    EXP_BEGINNER = 0, /* Patch-type + music-theory LED key guidance (never locks keys!) */
    EXP_ADVANCED = 1  /* Clean full-control workflow with scale-swap LED highlights */
};

enum {
    MODE_SPLASH  = 0, /* Animated Dusk & Dawn sunrise-to-twilight boot screen */
    MODE_WELCOME = 1, /* Beginner vs Advanced selector at boot */
    MODE_JAM     = 2, /* Playable keyboard + patch-aware LED guide + scope */
    MODE_SEQ     = 3, /* 16-step sequencer mapped to the 16 white keys */
    MODE_TUTOR   = 4, /* Basic 3-step Sequencer & Darkpop Tutorial + Beginner/Adv toggle */
    MODE_MIX     = 5, /* Track mixer, mutes, stereo dark delay & tape drive */
    MODE_COUNT   = 6
};

/* Patch musical role categories (drives Beginner music-theory LED guidance!) */
enum {
    CAT_DRUM  = 0,
    CAT_SUB   = 1,
    CAT_BASS  = 2,
    CAT_PAD   = 3,
    CAT_SYNTH = 4,
    CAT_PLUCK = 5,
    CAT_LEAD  = 6
};
