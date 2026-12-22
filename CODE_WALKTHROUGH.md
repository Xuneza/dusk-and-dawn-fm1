# Dusk & Dawn (`v2.2.0`) — Code Walkthrough & Architecture Guide

This document explains **how Dusk & Dawn v2.2.0 works from silicon up to sound and pixels**—how it boots on the M-VAVE FM-1's JieLi AC791N (`pi32v2`) microcontroller using `hugelton/felucca-bsp`, why specific hardware safeguards exist (including both **Puya P25Q80 `0x856014`** and **UC25HQ80 `0xB36014`** flash chips and the **AC79 64-bit multiply silicon erratum**), how the **24 original procedural synth engines + polished Modulated 4-Line Hadamard Shimmer Cathedral Reverb** work in pure fixed-point math, how the **Seed DNA & Key-Seeded Generative Brain, Global Instrument Frequency controls, controllable Time Speed & 7-phase Dawn-to-Final-Hour Countdown Elegy with seamless Dawn rebirth** drive both sound and pixels, how the exact same C codebase runs in the browser via WebAssembly, and how the `.fwsc` package is signed and verified for The Firmware Hub.

---

## 1. Big-Picture Architecture

Dusk & Dawn is written in portable freestanding C with a **clean three-target architecture**:

```text
┌─────────────────────────────────────────────────────────────────────────┐
│                     PORTABLE APPLICATION CORE                           │
│  app_core.h   — Key-Seeded Input, 2-Page GLO Freq Knobs, 7-Phase Cycle  │
│  synth.h      — 24 Original DSP Engines + Pitch Sigh + Mod Cathedral FX │
│  dsp_math.h   — CPU.md-safe Fixed-Point Math, Sine/MIDI/SVF LP/HP/BP    │
│  gen_engine.h — Seed DNA, 12 Bittersweet Worlds, Final Hour Elegy       │
│  storage.h    — Dual-Bank CRC32 Flash Save Engine (DND4 / v4)           │
│  ui.h         — Cracked Moon, Clock Tower, 4-Stage Hooded Knight & UI   │
└──────────┬──────────────────────────┬──────────────────────────┬────────┘
           ▼                          ▼                          ▼
┌─────────────────────┐  ┌─────────────────────────┐  ┌───────────────────────┐
│  HARDWARE TARGET    │  │  BROWSER WASM PLAYER    │  │  NATIVE HOST TESTS    │
│  firmware/nocturne.c│  │  web/wasm/wasm_bridge.c │  │  host/host_sim.c      │
│  JieLi pi32v2 clang │  │  clang --target=wasm32  │  │  gcc/clang ASan+UBSan │
│  -> .fwsc package   │  │  -> dusk_and_dawn.wasm  │  │  -> WAV + 14 PNGs     │
└─────────────────────┘  └─────────────────────────┘  └───────────────────────┘
```

---

## 2. Memory Map & SRAM Budget (`firmware/app.ld`)

The JieLi AC791N executes code straight from 1 MiB SPI NOR flash via **XIP**, while holding active state, audio DMA, framebuffer, and large delay/reverb tanks inside its 512 KB on-chip SRAM:

| Region | Address Range | Used / Total | What Lives Here |
| --- | --- | --- | --- |
| **XIP** | `0x02000120..0x0208E0DC` | ~69 KB / 568 KB (12%) | Executable code + `const` lookup tables (sine, MIDI pitch, 5×7 font, 12 Worlds & motifs, 9 scales, 4 themes). Costs **0 bytes of RAM**. |
| **RAMTEXT** | `0x01C00000..0x01C06000` | ~2.7 KB / 24 KB | `.ram_text`: SPI flash driver (`fl_*_ram`) executed from RAM while XIP is paused during flash writes. |
| **RAM** | `0x01C08000..0x01C20000` | ~12.9 KB / 96 KB | `.data` + `.bss`: `g_synth`, `g_gen`, `g_ui`, `g_ui_anim`, `audio_dma[1024]`, USB rings, and `g_store_buf`. |
| **POOL** | `0x01C20000..0x01C74000` | ~246 KB / 336 KB | `.pool`: 240×240 RGB565 framebuffer (`ui_fb`, 115.2 KB) + Stereo Tape Echo (`synth_dly_l`/`r`, 65.5 KB) + 4-Line Cathedral Shimmer Reverb (`synth_verb[4][8192]`, 65.5 KB). Leaves ~90 KB free. |
| **STACKS & GUARDS** | `0x01C74000..0x01C7FD50` | 32 KB + guards | Hardware write-trap guard bands, user/IRQ stacks, and `.noinit` boot-loop detector (`boot_guard`). |

---

## 3. Boot Sequence, Both Flash Chips & Interrupt Safety (`firmware/nocturne.c`)

- **Dual Flash Chip Support (`0x856014` & `0xB36014`)**: `app_main()` reads `g_flash_jedec = fl_jedec()`, validates `FL_JEDEC_OK(g_flash_jedec)`, displays `UC25` or `P25Q` in the top header, and exposes `#define OTA_FLASH_ID() g_flash_jedec` so USB-MIDI handshake `cmd 0x11` reports identity **`FM-1_7390220`** plus the 24-bit JEDEC ID in bytes 24–26.
- **Real-Time Interrupt Separation**:
  - `fm1_timer5_irq` (10 kHz, priority 4) scans the 41-LED / key / encoder matrix and polls USB at 2 kHz.
  - `fm1_alnk0_irq` (~172.3 Hz, priority 3) renders 256 stereo Q23 frames (`app_audio_render()`) into I2S DMA + UAC1 USB Audio capture.
  - Main loop runs lower priority, handling inputs, LEDs, flash saves, and 30 FPS framebuffer blits (`fm1_lcd_blit()`).
- **Purely Generative Zero-Stuck-Note Guarantee**: Physical keys and incoming USB-MIDI Note-On messages feed `gen_inject_key_seed()` under `plat_audio_lock()` instead of gating live voices, eliminating stuck-note hazards altogether while keeping generative voice ownership (`VOICE_OWNER_GEN`) deterministic and clean.

---

## 4. 24 Original Procedural DSP Engines & Polished FX Rack (`firmware/synth.h`, `firmware/dsp_math.h`)

All 24 sound engines are synthesized from scratch in pure fixed-point math (zero external audio samples, zero floating point), with all 64-bit multiplies isolated inside `__attribute__((noinline))` helpers (`mul_q15`..`mul_q31`) to guarantee immunity to the AC79 64-bit multiply erratum (`bsp/docs/CPU.md`), audited automatically on every build. Voices carry escalating **`grief_level`** (`0..127`) for release pitch sigh, fragile dying-pulse tremolo, micro-warble, and Seed DNA timbral offsets (`seed_cut_off`, `seed_timb_off`, `seed_det_off`).

1. **`DRONE` (6 Mourning Foundation Engines)**: `MOURN SUB`, `WORN ORGAN`, `GRIEF BOW` (bowed contrabass w/ rosin air), `HOLLOW CHR`, `TOLL PEDAL`, and `FADE BRASS`. Clamped to a musical speaker-safe floor (`D2..G#3`) with a ~35 Hz sub-sonic blocker.
2. **`SHADE` (3-Voice Bittersweet Harmony)**: `HEAL HYMN`, `WEEP STRNG`, `ASH CHOIR`, `REED LAMNT`, `GLASS VEIL`, and `LAST BREAT` panned Left / Center / Right with gentle downward pitch sigh on release.
3. **`BELLS` (3-Voice Lullaby & Elegy Leads)**: `LULL BOX` (winding music box), `CLAY FLUTE` (breathy ceramic vessel flute), `FELT PIANO`, `TIN HARP`, `TOLL BELL` (2.43× minor-third bronze partial + hum tone), and `TEAR CHIME`.
4. **`ATMOS` (6 Physical-Model Environments — Preserved Intact, 0 Samples)**: `COLD WIND`, `BLACK RAIN`, `DEEP RMBL`, `DYING FIRE`, `TAPE HISS`, and `VOID PULSE`, scaled smoothly by `atmos_activity` (`lay_freq[LAY_ATMOS]`).
5. **Polished Dual-Stage Spatial FX Rack**:
   - **Stage 1 — Smooth Linearly Interpolated Stereo Tape Echo (`64 KB`)**: Zipper-free smoothed delay length (`dly_len_smooth`), Q4 fractional linearly interpolated analog pitch Wow/Flutter, warm analog LP rolloff, and bass-cleaning feedback HP filter (`dly_hp_l/r`).
   - **Stage 2 — Modulated 4-Line Hadamard Shimmer Cathedral Reverb (`64 KB`)**: Four mutually prime delay lines (`2903`, `4111`, `5479`, `7213` samples) modulated by a slow 0.39 Hz quadrature chorus LFO (`verb_mod_ph`), diffused via the unitary Householder matrix $H v = \frac{1}{2}\sum v - v_j$, paired with a triangle-crossfaded velvet LP octave-up **Shimmer** (`shim_lp`) and **Infinite Freeze**.
   - **Stage 3 — Master Tilt Filter & Tape Glue**: Center-neutral LP/HP master filter, `soft_clip_q15` tape drive, smoothed `MASTER` volume, and signed Q23 scaling (`mix * 128`).

---

## 5. Seed DNA, Key-Seeded Input, Global Frequency Controls & Final Hour Elegy (`firmware/gen_engine.h`)

- **Full Seed DNA (`gen_rebuild_from_seed`)**: Uses 32-bit `gen_hash(seed, salt)` (zero 64-bit multiplies) to deterministically derive tempo offset (`seed_bpm_off`), harmonic progression archetype (`seed_prog_idx` 0..5), meter (`seed_meter`: 3/4, 6/8, 4/4, 5/4), voicing style (`seed_voicing`), octave register lean (`seed_reg_bias`), per-layer timbral offsets (`seed_cut_off`/`timb_off`/`det_off`), meter-aware coprime loops (`loop_len[4]`, `gate_mask[4]`), lullaby pitch memory (`turing_deg[]`, `turing_oct[]`), and landscape silhouettes.
- **12 Bittersweet Healing-Lullaby Worlds**: `HEAL LULLBY`, `MASKED GRIF`, `CLOCK VIGIL`, `CLAY ELEGY`, `RAIN REQUIM`, `SNOW LULLBY`, `SUNK CHORUS`, `EMBER VIGIL`, `WALTZ ASHES`, `CANYON HYMN`, `MOSS CRADLE`, and `PALE DAWN` — each with its own signature 8-step motif contour, meter, harmonic family, and default per-layer frequencies.
- **27-Key & USB-MIDI Seed Input (`gen_inject_key_seed`)**: Hashes each pressed pitch and melodic interval into a new deterministic seed, blends and stamps the note + a tender sighing neighbor into the motif ring buffer (`turing_deg[]`), and pulls harmonic root gravity when low-register keys (`F3–E4`) are pressed.
- **Global Instrument Frequency Controls (`lay_freq[LAY_COUNT]`)**: Directly mapped to `KNOB 1–4` on `GLO` Page 1 (`DRON F`, `SHAD F`, `BELL F`, `ATMO F`, `0–100%`) and USB-MIDI `CC 24–27`; dialing any instrument to `0%` cleanly silences its generative triggers (and fades `ATMOS` via `atmos_activity`).
- **7-Phase Escalation & Final Hour Countdown Elegy (`ph == 6`)**: Progresses from hopeful Day 1 lullabies through Day 2 cracks and Day 3 minor-darkened grief (`gen_apply_melancholy_semitone`, decelerating `105% → 68%` tempo, rising `grief_level 12 → 124`), transforming in `THE FINAL HOUR` into a dedicated Countdown Elegy mode (relentless low pendulum ostinato, sinking fatalistic chords, weeping high lament melody, and distant clockwork heartbeat) before two midnight tolls and `gen_on_dawn_rebirth()` melt seamlessly back into **`DAWN OF THE FIRST DAY`**.

---

## 6. Cracked Weeping Moon, Distant Clock Tower, 4-Stage Hooded Knight & WebAssembly (`firmware/ui.h`, `web/wasm/wasm_bridge.c`)

- **Unique 7-Phase Moon (`ui_draw_ominous_moon`)**: Anchored strictly at `mx = 134` across world/seed switches with 7 altitude/size steps (`r = 10..33 px`, `y = 39..71`), tilted orbital crescent ring, glowing fracture veins, and falling ember tears.
- **Distant Clock Tower (`ui_draw_clock_tower`)**: Rises at `x = 198` with a glowing golden dial whose live moving hand sweeps clockwise from sunrise (6:00) on `DAWN 1` to midnight (12:00) at `THE FINAL HOUR`, emitting pulsing golden chime rings during culmination.
- **4-Stage Battle-Worn Hooded Knight (`ui_draw_hooded_knight`)**: Tall vigilant knight (Day 1) → hunched knight leaning on planted sword (Day 2) → wounded kneeling knight (Day 3) → collapsed knight beside upright sword & guttering lantern (`THE FINAL HOUR`), seamlessly restored on `DAWN 1` rebirth.
- **Zero-Drift Browser Emulator**: `web/wasm/wasm_bridge.c` compiles unmodified `firmware/app_core.h` to bare-metal `wasm32` (`dusk_and_dawn.wasm`) via `clang --target=wasm32 -O2 -nostdlib`, streaming live 44.1 kHz stereo audio and blitting the real 240×240 framebuffer onto HTML5 `<canvas>`.

---

## 7. Dual-Bank Power-Loss-Safe Flash Storage (`firmware/storage.h`)

Saves the complete customized world (`dusk_save_t`, magic `DND4`, version 4, IEEE CRC32 — including `lay_freq[4]` and `motif_lock`) in ping-pong sectors `0xFC000` / `0xFD000` while pausing ALNK0 DMA cleanly so flash erases cause zero audio clicks and mid-write power loss automatically falls back to the previous intact bank.
