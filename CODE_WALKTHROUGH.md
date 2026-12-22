# Dusk & Dawn (`v2.1.1`) — Code Walkthrough & Architecture Guide

This document explains **how Dusk & Dawn v2.1.1 works from silicon up to sound and pixels**—how it boots on the M-VAVE FM-1's JieLi AC791N (`pi32v2`) microcontroller using `hugelton/felucca-bsp`, why specific hardware safeguards exist (including both **Puya P25Q80 `0x856014`** and **UC25HQ80 `0xB36014`** flash chips and the **AC79 64-bit multiply silicon erratum**), how the **24 original procedural synth engines + polished Modulated 4-Line Hadamard Shimmer Cathedral Reverb** work in pure fixed-point math, how the **6-digit deterministic World Seed brain, controllable Time Speed & 7-phase Dawn-to-Final-Hour arc with seamless Dawn rebirth** drive both sound and pixels, how the exact same C codebase runs in the browser via WebAssembly, and how the `.fwsc` package is signed and verified for The Firmware Hub.

---

## 1. Big-Picture Architecture

Dusk & Dawn is written in portable freestanding C with a **clean three-target architecture**:

```text
┌─────────────────────────────────────────────────────────────────────────┐
│                     PORTABLE APPLICATION CORE                           │
│  app_core.h   — Full Customization Panel, 7-Phase Time Control, Rebirth │
│  synth.h      — 24 Original DSP Engines + Interpolated Echo & Mod Verb  │
│  dsp_math.h   — CPU.md-safe Fixed-Point Math, Sine/MIDI/SVF LP/HP/BP    │
│  gen_engine.h — 6-Digit Seed PRNG, 12 Realms, 9 Scales, Dawn Rebirth    │
│  storage.h    — Dual-Bank CRC32 Flash Save Engine (DND3 / v3)           │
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
| **XIP** | `0x02000120..0x0208E0DC` | ~63 KB / 568 KB (11%) | Executable code + `const` lookup tables (sine, MIDI pitch, 5×7 font, 12 Realms, 9 scales, 4 themes). Costs **0 bytes of RAM**. |
| **RAMTEXT** | `0x01C00000..0x01C06000` | ~2.7 KB / 24 KB | `.ram_text`: SPI flash driver (`fl_*_ram`) executed from RAM while XIP is paused during flash writes. |
| **RAM** | `0x01C08000..0x01C20000` | ~13.3 KB / 96 KB | `.data` + `.bss`: `g_synth`, `g_gen`, `g_ui`, `g_ui_anim`, `audio_dma[1024]`, USB rings, per-key ownership table, and `g_store_buf`. |
| **POOL** | `0x01C20000..0x01C74000` | ~246 KB / 336 KB | `.pool`: 240×240 RGB565 framebuffer (`ui_fb`, 115.2 KB) + Stereo Tape Echo (`synth_dly_l`/`r`, 65.5 KB) + 4-Line Cathedral Shimmer Reverb (`synth_verb[4][8192]`, 65.5 KB). Leaves ~90 KB free. |
| **STACKS & GUARDS** | `0x01C74000..0x01C7FD50` | 32 KB + guards | Hardware write-trap guard bands, user/IRQ stacks, and `.noinit` boot-loop detector (`boot_guard`). |

---

## 3. Boot Sequence, Both Flash Chips & Interrupt Safety (`firmware/nocturne.c`)

- **Dual Flash Chip Support (`0x856014` & `0xB36014`)**: `app_main()` reads `g_flash_jedec = fl_jedec()`, validates `FL_JEDEC_OK(g_flash_jedec)`, displays `UC25` or `P25Q` in the top header, and exposes `#define OTA_FLASH_ID() g_flash_jedec` so USB-MIDI handshake `cmd 0x11` reports identity **`FM-1_7390211`** plus the 24-bit JEDEC ID in bytes 24–26.
- **Real-Time Interrupt Separation**:
  - `fm1_timer5_irq` (10 kHz, priority 4) scans the 41-LED / key / encoder matrix and polls USB at 2 kHz.
  - `fm1_alnk0_irq` (~172.3 Hz, priority 3) renders 256 stereo Q23 frames (`app_audio_render()`) into I2S DMA + UAC1 USB Audio capture.
  - Main loop runs lower priority, handling inputs, LEDs, flash saves, and 30 FPS framebuffer blits (`fm1_lcd_blit()`).
- **Zero-Stuck-Note Voice Ownership**: Every voice carries an owner (`VOICE_OWNER_GEN`, `VOICE_OWNER_LIVE`, `VOICE_OWNER_MIDI`), all main-loop triggers/releases execute inside brief IRQ locks (`plat_audio_lock()` / `plat_audio_unlock()`), and `app_key_*[27]` tracks exact layer/note/chord ownership so switching layers, shifting octaves, or releasing keys can never leave a hanging note.

---

## 4. 24 Original Procedural DSP Engines & Polished FX Rack (`firmware/synth.h`, `firmware/dsp_math.h`)

All 24 sound engines are synthesized from scratch in pure fixed-point math (zero external audio samples, zero floating point), with all 64-bit multiplies isolated inside `__attribute__((noinline))` helpers (`mul_q15`..`mul_q31`) to guarantee immunity to the AC79 64-bit multiply erratum (`bsp/docs/CPU.md`), audited automatically on every build.

1. **`DRONE` (6 Foundation Engines)**: `ABYSS SUB`, `REESE FOG`, `CATHEDRAL`, `BOWED IRON`, `VOID CHOIR`, and `HOLLOW HRN`. Clamped to a musical speaker-safe floor (`D2..G#3`) with a ~35 Hz sub-sonic blocker, gliding glacially between harmonic roots with a continuous breathing LFO (`drone_lfo_q15`, which also drives the Knight's lantern).
2. **`SHADE` (3-Voice Stereo Pad / Choir)**: `GHOST VOX`, `DUSK PAD`, `CRYPT ORG`, `GLASS FOG`, `CELLO MIST`, and `ASH BRASS` panned Left / Center / Right.
3. **`BELLS` (3-Voice Chimes / Harp / Music Box / Tines)**: `RUIN BELL`, `GLASS HARP`, `MUSIC BOX`, `CRYPT PLK`, `IRON GONG`, and `WARM TINES`. Spikes `bell_flash` so floating embers flare brighter on screen whenever a chime rings out.
4. **`ATMOS` (6 Physical-Model Environments — 0 Samples)**: `COLD WIND`, `BLACK RAIN`, `DEEP RMBL`, `DYING FIRE`, `TAPE HISS`, and `VOID PULSE`.
5. **Polished Dual-Stage Spatial FX Rack**:
   - **Stage 1 — Smooth Linearly Interpolated Stereo Tape Echo (`64 KB`)**: Zipper-free smoothed delay length (`dly_len_smooth`), Q4 fractional linearly interpolated analog pitch Wow/Flutter (`wow_ph` + escalating `moon_wow`), warm analog LP rolloff, and a bass-cleaning HP filter inside the feedback path (`dly_hp_l/r`) to eliminate mud buildup.
   - **Stage 2 — Modulated 4-Line Hadamard Shimmer Cathedral Reverb (`64 KB`)**: Four mutually prime delay lines (`2903`, `4111`, `5479`, `7213` samples) modulated by a slow 0.39 Hz quadrature chorus LFO (`verb_mod_ph`, linearly interpolated) that dissolves metallic comb ringing into silky cathedral air, diffused via the unitary Householder matrix $H v = \frac{1}{2}\sum v - v_j$, paired with a triangle-crossfaded velvet LP octave-up **Shimmer** (`shim_lp`) and **Infinite Freeze** (`verb_fb_q15 = 32480`).
   - **Stage 3 — Master Tilt Filter & Tape Glue**: Center-neutral LP/HP master filter (`PFX_DEEPLP` dives instantly to underwater LP), `soft_clip_q15` tape drive, smoothed `MASTER` volume, and signed Q23 scaling (`mix * 128`).

---

## 5. Deterministic 6-Digit Seed Brain, Nostalgic Grief Arc & Seamless Dawn Rebirth (`firmware/gen_engine.h`)

- **32-Bit Deterministic Hash (`gen_hash(seed, salt)`)**: Zero 64-bit multiplies; deterministically derives 4 unequal coprime polyrhythmic loop lengths (`loop_len[4]`), editable 16-bit step gates (`gate_mask[4]`), a 16-slot shift-register pitch memory (`turing_deg[]`, `turing_oct[]`), and the seeded mountain/ruin silhouettes (`mtn_far[32]`, `mtn_mid[32]`, `ruin_x/style`).
- **12 Original Realms**: Pairs `ABYSSAL SEA` (`NAT MINOR`) and `HOLLOW WIND` (`PHRYG DOM`) with 10 spacious grieving-ambient realms (`CLOCKWORK`, `STAR TOWER`, `WISTFUL SNG`, `SPRING MIST`, `AUTUMN MILL`, `OLD CARNVAL`, `LANTERN INN`, `MOSSY GROVE`, `MISTY SHORE`, `LAST BELLS`) tuned at glacial tempos (`40–54 BPM`) with slow swells and lingering tails.
- **7-Phase Musical Escalation (`cycle_phase = 0..6`) & Seamless Dawn Rebirth**: Driven by a speed-controlled virtual clock (`moon_time_ms`, 2 min/phase default; 5 speeds from `FROZEN` 0× up to `HASTE` 12×), tempos decelerate (`104%` → `72%`), harmonies move from fragile nostalgic `I–iii–vi–IV` toward motionless `i–bVI–i–v` grief, and bright major intervals soften on Day 3 & The Final Hour (leaving `ABYSSAL SEA` & `HOLLOW WIND` untouched). During the final ~12% of `THE FINAL HOUR`, two solemn Clock Tower midnight tolls sound into a swelling golden-white shimmer crescendo, and at the exact cycle wrap `gen_on_dawn_rebirth()` preserves the ringing cathedral reverb buffers so the radiant tail carries the fresh opening chord of **`DAWN OF THE FIRST DAY`**.

---

## 6. Cracked Weeping Moon, Distant Clock Tower, 4-Stage Hooded Knight & WebAssembly (`firmware/ui.h`, `web/wasm/wasm_bridge.c`)

- **Unique 7-Phase Moon (`ui_draw_ominous_moon`)**: Anchored strictly at `mx = 134` across preset switches with 7 distinct altitude/size steps (`r = 10..33 px`, `y = 39..71`), a ghostly tilted orbital crescent ring, jagged fracture veins that ignite crimson-amber on Day 3 & The Final Hour, and falling ember tears.
- **Distant Clock Tower (`ui_draw_clock_tower`)**: Rises at `x = 198` on the far horizon with a glowing golden dial whose live moving clock hand sweeps clockwise from sunrise (6:00) on `DAWN 1` to midnight (12:00) at `THE FINAL HOUR`, emitting pulsing golden chime rings during culmination.
- **4-Stage Battle-Worn Hooded Knight (`ui_draw_hooded_knight`)**: Visually reflects the toll of the 3-day vigil — tall vigilant knight with steel pauldron & back-sword (Day 1) → hunched weary knight leaning on planted sword (Day 2) → wounded kneeling knight with crimson scar glint (Day 3) → collapsed knight beside upright sword & guttering ground lantern (`THE FINAL HOUR`), seamlessly restored when the white-gold culmination dissolves back into `DAWN 1`.
- **Zero-Drift Browser Emulator**: `web/wasm/wasm_bridge.c` compiles unmodified `firmware/app_core.h` to bare-metal `wasm32` (`dusk_and_dawn.wasm`) via `clang --target=wasm32 -O2 -nostdlib`, streaming live 44.1 kHz stereo audio through Web Audio and blitting the real 240×240 framebuffer onto HTML5 `<canvas>` with Time Speed control, all 14 buttons, 7 encoders, 27 LED-lit keys, computer keyboard, and Web-MIDI input.

---

## 7. Dual-Bank Power-Loss-Safe Flash Storage (`firmware/storage.h`)

Saves the complete customized world (`dusk_save_t`, magic `DND3`, version 3, IEEE CRC32) in ping-pong sectors `0xFC000` / `0xFD000` while pausing ALNK0 DMA cleanly so flash erases cause zero audio clicks and mid-write power loss automatically falls back to the previous intact bank.
