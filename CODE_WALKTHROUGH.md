# Dusk & Dawn (`v2.0.3` — *"The Hero Is Lost"*) — Code Walkthrough & Architecture Guide

This document explains **how Dusk & Dawn v2.0.3 works from silicon up to sound and pixels**—how it boots on the M-VAVE FM-1's JieLi AC791N (`pi32v2`) microcontroller using `hugelton/felucca-bsp`, why specific hardware safeguards exist (including both **Puya P25Q80 `0x856014`** and **UC25HQ80 `0xB36014`** flash chips and the **AC79 64-bit multiply silicon erratum**), how the **24-engine 4-layer ambient DSP + 4-line Hadamard Shimmer Cathedral Reverb** works in pure fixed-point math, how the **6-digit deterministic World Seed brain & 6-phase Dawn/Dusk musical melancholy arc** drive both sound and the **procedural "Lost Hero" animated landscape with its fixed-track looming smiling moon**, and how the `.fwsc` package is verified for The Firmware Hub.

---

## 1. Big-Picture Architecture

Dusk & Dawn is written in portable freestanding C with a **clean two-layer architecture**:

```text
┌─────────────────────────────────────────────────────────────────────────┐
│                     PORTABLE APPLICATION CORE                           │
│  app_core.h   — Full Customization Panel, 6-Phase Sync, 4 LED Modes     │
│  synth.h      — 24-Engine 4-Layer Ambient DSP + Tape Echo + Shimmer Verb│
│  dsp_math.h   — CPU.md-safe Fixed-Point Math, Sine/MIDI/SVF LP/HP/BP    │
│  gen_engine.h — 6-Digit Seed PRNG, 12 Realms, 9 Scales, Dawn/Dusk Arc   │
│  storage.h    — Dual-Bank CRC32 Flash Save Engine (DND3 / v3)           │
│  ui.h         — Procedural "Lost Hero" + 6-Phase Dawn/Dusk Moon + Menus │
└───────────────┬─────────────────────────────────────────┬───────────────┘
                │                                         │
                ▼                                         ▼
┌───────────────────────────────┐         ┌───────────────────────────────┐
│   TARGET HARDWARE ENTRY       │         │   NATIVE HOST SIMULATOR       │
│   firmware/nocturne.c         │         │   host/host_sim.c             │
│   + bsp/ (hugelton/felucca-bsp│         │   Compiled with gcc/clang     │
│   Compiled with JieLi pi32v2  │         │   -fsanitize=address,undefined│
│   -> dusk-and-dawn-2.0.3.fwsc │         │   -> WAV demo + 12 PNGs       │
└───────────────────────────────┘         └───────────────────────────────┘
```

---

## 2. Memory Map & SRAM Budget (`firmware/app.ld`)

The JieLi AC791N executes code straight from 1 MiB SPI NOR flash via **XIP**, while holding active state, audio DMA, framebuffer, and large delay/reverb tanks inside its 512 KB on-chip SRAM:

| Region | Address Range | Used / Total | What Lives Here |
| --- | --- | --- | --- |
| **XIP** | `0x02000120..0x0208E0DC` | ~59 KB / 568 KB (10%) | Executable code + `const` lookup tables (sine, MIDI pitch, 5×7 font, 12 Realms, 9 scales, 4 themes). Costs **0 bytes of RAM**. |
| **RAMTEXT** | `0x01C00000..0x01C06000` | ~2.7 KB / 24 KB | `.ram_text`: SPI flash driver (`fl_*_ram`) executed from RAM while XIP is paused during flash writes. |
| **RAM** | `0x01C08000..0x01C20000` | ~13.3 KB / 96 KB | `.data` + `.bss`: `g_synth`, `g_gen`, `g_ui`, `g_ui_anim`, `audio_dma[1024]`, USB rings, per-key ownership table, and `g_store_buf`. |
| **POOL** | `0x01C20000..0x01C74000` | ~246 KB / 336 KB | `.pool`: 240×240 RGB565 framebuffer (`ui_fb`, 115.2 KB) + Stereo Tape Echo (`synth_dly_l`/`r`, 65.5 KB) + 4-Line Cathedral Shimmer Reverb (`synth_verb[4][8192]`, 65.5 KB). Leaves ~90 KB free! |
| **STACKS & GUARDS** | `0x01C74000..0x01C7FD50` | 32 KB + guards | Hardware write-trap guard bands, user/IRQ stacks, and `.noinit` boot-loop detector (`boot_guard`). |

---

## 3. Boot Sequence, Both Flash Chips & Interrupt Safety (`firmware/nocturne.c`)

- **Dual Flash Chip Support (`0x856014` & `0xB36014`)**: `app_main()` reads `g_flash_jedec = fl_jedec()`, validates `FL_JEDEC_OK(g_flash_jedec)`, displays `UC25` or `P25Q` in the top header, and exposes `#define OTA_FLASH_ID() g_flash_jedec` so USB-MIDI handshake `cmd 0x11` reports identity **`FM-1_7390203`** plus the 24-bit JEDEC ID in bytes 24–26.
- **Real-Time Interrupt Separation**:
  - `fm1_timer5_irq` (10 kHz, priority 4) scans the 41-LED / key / encoder matrix and polls USB at 2 kHz.
  - `fm1_alnk0_irq` (~172.3 Hz, priority 3) renders 256 stereo Q23 frames (`app_audio_render()`) into I2S DMA + UAC1 USB Audio capture.
  - Main loop runs lower priority, handling inputs, LEDs, flash saves, and 30 FPS framebuffer blits (`fm1_lcd_blit()`).
- **Zero-Stuck-Note Voice Ownership**: Every voice carries an owner (`VOICE_OWNER_GEN`, `VOICE_OWNER_LIVE`, `VOICE_OWNER_MIDI`), all main-loop triggers/releases execute inside brief IRQ locks (`plat_audio_lock()` / `plat_audio_unlock()`), and `app_key_*[27]` tracks exact layer/note/chord ownership so switching layers, shifting octaves, or releasing keys can never leave a hanging note.

---

## 4. 24-Engine 4-Layer Ambient DSP & Cathedral Shimmer Reverb (`firmware/synth.h`, `firmware/dsp_math.h`)

All 64-bit multiplies live in `__attribute__((noinline))` helpers (`mul_q15`..`mul_q31`) to guarantee immunity to the AC79 64-bit multiply erratum (`bsp/docs/CPU.md`), audited automatically on every build.

1. **`DRONE` (6 Foundation Engines)**: `ABYSS SUB`, `REESE FOG`, `CATHEDRAL`, `BOWED IRON`, `VOID CHOIR`, and `HOLLOW HRN`. Clamped to a musical speaker-safe floor (`D2..G#3`) with a ~35 Hz sub-sonic blocker, gliding glacially between harmonic roots with a continuous breathing LFO (`drone_lfo_q15`, which also drives the Hero's lantern halo!).
2. **`SHADE` (3-Voice Stereo Pad / Choir)**: `GHOST VOX`, `DUSK PAD`, `CRYPT ORG`, `GLASS FOG`, `CELLO MIST`, and `ASH BRASS` panned Left / Center / Right.
3. **`BELLS` (3-Voice Music Box / Harp / Chimes / Rhodes)**: `RUIN BELL`, `GLASS HARP`, `MUSIC BOX`, `CRYPT PLK`, `IRON GONG`, and `WARM RHODE`. Spikes `bell_flash` so floating embers flare brighter on screen whenever a chime rings out!
4. **`ATMOS` (6 Physical-Model World Environments — 0 Samples)**: `COLD WIND`, `BLACK RAIN`, `DEEP RMBL`, `DYING FIRE`, `TAPE HISS`, and `VOID PULSE`.
5. **Dual-Stage Abyssal FX Rack**:
   - **Stage 1 — Stereo Modulated Tape Echo (`64 KB`)**: Cross-coupled ping-pong feedback with analog pitch Wow/Flutter (`wow_ph` + escalating `moon_wow`) and warm 1-pole LP darkening.
   - **Stage 2 — 4-Line Hadamard Shimmer Cathedral Reverb (`64 KB`)**: Four mutually prime delay lines (`2903`, `4111`, `5479`, `7213` samples) diffused via the strictly unitary Householder matrix $H v = \frac{1}{2}\sum v - v_j$, with per-line Darkness damping, a 2×-speed octave-up **Shimmer** tap, and **Infinite Freeze** (`verb_fb_q15 = 32480`).
   - **Stage 3 — Master Tilt Filter & Tape Glue**: Center-neutral LP/HP master filter (`PFX_DEEPLP` dives instantly to underwater LP), `soft_clip_q15` tape drive, smoothed `MASTER` volume, and signed Q23 scaling (`mix * 128`).

---

## 5. Deterministic 6-Digit Seed Brain & 6-Phase Escalating Melancholy Arc (`firmware/gen_engine.h`)

- **32-Bit Deterministic Hash (`gen_hash(seed, salt)`)**: Zero 64-bit multiplies; deterministically derives 4 unequal Brian-Eno coprime tape loop lengths (`loop_len[4]`), editable 16-bit step gates (`gate_mask[4]`), a 16-slot Turing-Machine pitch memory register (`turing_deg[]`, `turing_oct[]`), and the seeded mountain/ruin silhouettes (`mtn_far[32]`, `mtn_mid[32]`, `ruin_x/style`).
- **Bittersweet Majora-Style Realms + Preserved Favorites**: Retains `ABYSSAL SEA` (`NAT MINOR`) and `HOLLOW WIND` (`PHRYG DOM`) byte-for-byte while tuning the other 10 Realms (`CLOCKWORK`, `STAR TOWER`, `HEALING SNG`, `FAIRY FOUNT`, `AUTUMN MILL`, `OLD CARNVAL`, `LANTERN INN`, `DEKU GROVE`, `MISTY SHORE`, `FINAL HOURS`) around nostalgic cheery-yet-melancholy scales (`MAJOR`, `LYDIAN`, `DORIAN`, `MIXOLYDN`, `MAJ PENT`, `HIRAJOSHI`, `NAT MINOR`).
- **6-Phase Musical Escalation (`cycle_phase = 0..5`)**: Driven by the 45-second-per-phase Dawn/Dusk clock (`DAWN 1` → `DUSK 1` → `DAWN 2` → `DUSK 2` → `DAWN 3` → `DUSK 3`), tempos gradually slow (`+8%` → `-15%`), harmonic progressions shift from wistful `I–V–vi–IV` toward aching minor cadences, filter cutoff darkens (`+10` → `-22`), cathedral reverb & tape wow deepen, and `gen_apply_melancholy_semitone()` gently lowers major 3rds/6ths/7ths during Day 3 on bright-family scales without mutating `ABYSSAL SEA` or `HOLLOW WIND`.

---

## 6. Procedural "Lost Hero" Animated Display & 6-Phase Dawn/Dusk Moon (`firmware/ui.h`)

Rendered cleanly at 30 FPS in pure 32-bit integer arithmetic (`ui_blend565`, `ui_halo`, `ui_blend_rect`, `ui_star`, `ui_pulse16`, `ui_ease_out`):
- **4 Customizable Atmosphere Themes**: `LANTERN`, `BLOODMOON`, `GHOSTMIST`, and `MOSS RUIN`.
- **6-Phase Dawn/Dusk Looming Smiling Moon (`ui_draw_ominous_moon`)**: Anchored strictly at `mx = 134` (immune to preset/seed switching!) with 6 distinct visible altitude/size steps (`r = 11, 15, 19, 23, 28, 32 px`; `y = 41, 47, 53, 60, 67, 74`) and alternating Dawn sunrise vs Dusk twilight skies (`DAWN 1` → `DUSK 3`, steppable on demand via `SEL + EDIT` in `WORLD` with automatic transition banners). Features organic asymmetric lunar craters, heavy V-scowl brows, audio-reactive glowing eyes, clenched grin with segmented teeth, and a `±1 px` tremor during Final Dusk.
- **Seed-Driven Layered Landscape**: Alternating Dawn/Dusk sky gradient -> twinkling stars -> 6-Phase Looming Moon -> interpolated far mountain range -> seeded ancient ruin silhouette -> drifting translucent mist ribbons -> foreground cliff with the cloaked **Lost Hero** holding an **LFO-breathing golden lantern** -> moonlit water reflection + live audio oscilloscope -> 16 floating embers/fireflies/rain streaks.
- **Customizable Menus**: Smooth 150 ms horizontal slide-in transitions across `WORLD`, `SEED LAB`, `SOUND LAB` (2 pages), `FX RACK` (2 pages), and `CUSTOMIZE & MIXER`, tactile `KNOB 1..4` glow flashes, and slide-up toasts with remaining-time drain bars.

---

## 7. Dual-Bank Power-Loss-Safe Flash Storage (`firmware/storage.h`)

Saves the complete customized world (`dusk_save_t`, magic `DND3`, version 3, IEEE CRC32) in ping-pong sectors `0xFC000` / `0xFD000` while pausing ALNK0 DMA cleanly so flash erases cause zero audio clicks and mid-write power loss automatically falls back to the previous intact bank.
