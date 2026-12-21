# NOCTURNE-1 Code Walkthrough & Architecture Guide

This document explains **how NOCTURNE-1 works from silicon up to sound and pixels**—how it boots on the M-VAVE FM-1's JieLi AC791N (`pi32v2`) microcontroller using `hugelton/felucca-bsp`, why specific hardware safeguards exist (including the newer **UC25HQ80** flash chip and the **AC79 64-bit multiply silicon erratum**), how the darkpop audio engine synthesizes 4 tracks + stereo delay in fixed-point math, how the 16-step sequencer and 6-lesson Coach work, and how the `.fwsc` update package is built and verified for The Firmware Hub.

---

## 1. Big-Picture Architecture

NOCTURNE-1 is written in portable freestanding C with a **clean two-layer architecture**:

```text
┌─────────────────────────────────────────────────────────────────────────┐
│                     PORTABLE APPLICATION CORE                           │
│  app_core.h   — Buttons, Encoders, 27 Keys, MIDI I/O, 41-LED State      │
│  synth.h      — 4-Track Darkpop DSP + Stereo Ping-Pong Dark Tape Delay  │
│  dsp_math.h   — CPU.md-safe Fixed-Point Math, Sine/MIDI/SVF Tables      │
│  sequencer.h  — 16-Step Sequencer, 5 Darkpop Scales, Chords, Arp        │
│  coach.h      — 6-Lesson Interactive Hardware Teacher & Scoring         │
│  storage.h    — Dual-Bank CRC32 Flash Save Engine                       │
│  ui.h         — 240x240 RGB565 Canvas Renderer (JAM/SEQ/COACH/MIX/OTA)  │
└───────────────┬─────────────────────────────────────────┬───────────────┘
                │                                         │
                ▼                                         ▼
┌───────────────────────────────┐         ┌───────────────────────────────┐
│   TARGET HARDWARE ENTRY       │         │   NATIVE HOST SIMULATOR       │
│   firmware/nocturne.c         │         │   host/host_sim.c             │
│   + bsp/ (hugelton/felucca-bsp│         │   Compiled with Linux clang   │
│   Compiled with JieLi pi32v2  │         │   -fsanitize=address,undefined│
│   -> nocturne-1.0.0.fwsc      │         │   -> WAV demo + 240x240 PNGs  │
└───────────────────────────────┘         └───────────────────────────────┘
```

Because every synth, sequencer, coach, storage, and UI module lives in clean headers with a tiny 5-function platform abstraction (`plat_flash_*`, `plat_midi_send`, `plat_audio_pause`, `plat_led_*`), **the exact same C code** that runs bare-metal on the FM-1 also runs on Linux under AddressSanitizer and UndefinedBehaviorSanitizer (`tests/run_tests.sh`).

---

## 2. Memory Map & Linker Script (`firmware/app.ld`)

The M-VAVE FM-1's JieLi AC791N chip executes code straight from external 1 MiB SPI NOR flash via **XIP (Execute-In-Place)** cache, while holding variables, stacks, DMA buffers, and flash routines in on-chip SRAM (`0x01C00000..0x01C7FFFF`, 512 KB total):

| Region | Address Range | Size | What Lives Here |
| --- | --- | --- | --- |
| **XIP** | `0x02000120..0x0208E0DC` | 568 KB | Executable code (`.text`) + `const` lookup tables (`.rodata`: sine table, MIDI pitch table, 5×7 font, presets). Costs **0 bytes of RAM**. |
| **RAMTEXT** | `0x01C00000..0x01C06000` | 24 KB | `.ram_text`: the SPI flash driver (`fl_*_ram`). Copied from XIP into RAM at boot because XIP must be switched off while erasing/programming flash. |
| **RAM** | `0x01C08000..0x01C20000` | 96 KB | `.data` and `.bss`: `g_synth`, `g_seq`, `g_coach`, `g_ui`, `audio_dma[1024]`, USB rings, and `g_store_buf`. (~14 KB used.) |
| **POOL** | `0x01C20000..0x01C74000` | 336 KB | `.pool` (zeroed at boot): our 240×240 RGB565 framebuffer (`ui_fb`, 115,200 B) + Stereo Ping-Pong Delay buffers (`synth_dly_l`/`r`, 65,536 B). (~181 KB used.) |
| **GUARD0 / USTACK** | `0x01C74000..0x01C7A000` | 24 KB | 256-byte hardware write-trap guard band + main-loop stack. |
| **GUARD1 / SSTACK** | `0x01C7A000..0x01C7C000` | 8 KB | 256-byte hardware write-trap guard band + interrupt stack. |
| **NOINIT** | `0x01C7C000..0x01C7FD50` | ~15 KB | Survives warm resets: holds `fm1_crash` fault record and `boot_guard` boot-loop detector. |
| **RESERVED** | `0x01C7FD50..0x01C7FFFF` | 688 B | Boot parameters, mailbox, and IRQ vector table. Write-locked via `fm1_guard_lock_top()` after IRQs are attached. |

---

## 3. Boot Sequence, Hardware Safety & New Flash Chip Support (`firmware/nocturne.c`)

When you switch on the M-VAVE FM-1:

1. **Assembly Startup (`bsp/chip/crt0.S`)**: The JieLi SPL decrypts the XIP slot and jumps to `_start` at `0x02000120`. `crt0.S` saves boot state, disables interrupts (`cli`), sets user and supervisor stack pointers (`sp`, `ssp`), and calls `fm1_cstart()`.
2. **Watchdog & Boot-Loop Protection (`fm1_cstart`)**:
   - Arms the ~8-second hardware watchdog (`fm1_wdt_arm(0x0D)`).
   - Increments `boot_guard.failed` inside `.noinit` (marked `volatile` per `felucca-bsp#17` so the compiler cannot optimize away the magic check). If a firmware crashes twice before staying alive for 2 seconds, it automatically drops into ROM `UBOOT` so the FM-1 is never soft-bricked.
   - Zeroes `.bss` and `.pool`, copies `.data` and `.ram_text` into SRAM, and arms the hardware stack, guard-band, bus-error, and PC-limit traps (`fm1_guard_enable`).
3. **Old & New Flash Chip Detection (`0x856014` and `0xB36014`)**:
   - FM-1 units sold since autumn 2026 ship with a **UC25HQ80** flash chip (JEDEC ID `0xB36014`) instead of the original **Puya P25Q80** (`0x856014`). Both are 1 MiB with identical SPI NOR commands, but older firmwares hard-coded only `0x856014`, causing saves to stay in RAM and OTA updates to be refused.
   - In `nocturne_config.h`:
     ```c
     #define FL_JEDEC_PUYA_P25Q80  0x856014u
     #define FL_JEDEC_UC25HQ80     0xB36014u
     #define FL_JEDEC_OK(id)       ((id) == FL_JEDEC_PUYA_P25Q80 || (id) == FL_JEDEC_UC25HQ80)
     ```
   - `app_main()` reads `g_flash_jedec = fl_jedec()` once at boot, sets `g_flash_ok = FL_JEDEC_OK(g_flash_jedec)`, and defines `#define OTA_FLASH_ID() g_flash_jedec` before `#include "ota.c"`.
   - As a result, when The Firmware Hub connects over USB-MIDI and sends handshake `cmd 0x11`, `ota.c` replies with our unique identity (`FM-1_7390100`) AND packs the detected 24-bit JEDEC ID into **bytes 24–26** of the reply—and our top UI header visibly displays `P25Q` or `UC25`.
4. **Safe Rescue & OTA Switching**:
   - Holding **`OCT−`** at power-on enters `run_rescue_mode()` (no audio, pure USB-MIDI OTA listener).
   - Holding **`OCT−` + `OCT+`** for 3 seconds (or receiving the SysEx UBOOT soft-key) cleanly stops audio, unlocks top RAM, detaches USB, and enters ROM UBOOT.
   - During normal operation, `ota_service()` constantly answers USB-MIDI identity queries and `ota_session()` stages any new firmware's update loader into `0xE0000..0xE4FFF`, verifies its CRC16, writes the `UPDATA_PARM` record, and resets so players can always leave NOCTURNE-1 and install another firmware or stock V15/V16.

---

## 4. Interrupt Architecture (Real-Time Timing)

NOCTURNE-1 runs two deterministic hardware interrupts on CPU0 while the main loop handles UI rendering, encoders, LEDs, MIDI, and flash saves:

1. **`fm1_timer5_irq` (10 kHz / every 100 µs, priority 4)**:
   - Calls `fm1_input_tick()` to advance one column of the 11-column × 6-row 74HC595 key/encoder/LED scan matrix (full panel refresh ~909 Hz with asymmetric press/release debouncing and 3-level LED PWM: lit, dim glow, and breathing).
   - Advances the millisecond clock `fm1_ms` from TIMER4's 24 MHz crystal counter.
   - Every 5th tick (2 kHz), calls `usb_poll()` to service USB-MIDI packets, OTA SysEx frames, and UAC1 isochronous audio streaming.
2. **`fm1_alnk0_irq` (~172.3 Hz / every 5.803 ms, priority 3 — higher priority than main loop)**:
   - Triggered by the ALNK0 I2S DMA controller whenever one 256-frame stereo half-buffer (`512 int32_t` words) becomes free.
   - Calls `fm1_audio_init_checked()` at boot to validate the buffer lies inside ordinary SRAM `[0x01C00000, 0x01C7FD50)` and verify the stock audio PLL (`24 MHz / 544 = 44,117.647 Hz`).
   - Inside the ISR:
     ```c
     uac_render_start();                     // Prepare USB audio capture ring
     app_audio_render(buf, NOCT_AUDIO_FRAMES); // Advance sequencer + render 256 stereo frames
     uac_tap(buf, NOCT_AUDIO_FRAMES);        // Tap stereo output to USB Audio (44.1 kHz UAC1)
     fm1_audio_ack_half();                   // Memory barrier (csync) + clear DMA IRQ flag
     ```
   - Never touches SPI flash or the LCD inside the ISR!

---

## 5. Fixed-Point DSP Math & AC79 CPU Erratum Safety (`firmware/dsp_math.h`)

### Why `noinline` 64-bit Multiplies Matter (`bsp/docs/CPU.md`)
Hardware testing on the FM-1's AC79 (`pi32v2` @ 360 MHz) revealed a subtle silicon erratum: when the compiler inlines `32×32 → 64`-bit multiply instructions (`rN_rM = rA * rB (s)`) adjacent to 16-bit halfword memory loads (`h[...]`), a register can occasionally flip a single bit and crash the chip.

NOCTURNE-1 eliminates this completely:
- Every 64-bit multiply is isolated in explicit `__attribute__((noinline))` functions (`mul_q15`, `mul_q16`, `mul_q24`, `mul_q31`). Because the function immediately shifts and returns the product before returning to the caller, no 16-bit load ever pipelines next to a 64-bit multiply.
- `tools/build_pkg.py` automatically disassembles `nocturne.elf` on every build and **fails the build** if any `rN_rM = rA * rB` instruction appears within ±6 instructions of a 16-bit `h[...]` load, or if any slow soft-`double` or 64-bit division runtime helper is linked!

### Concert-Pitch Exact Tables
Because the FM-1's physical I2S clock is `24,000,000 / 544 = 44,117.6470588 Hz` (roughly +400 ppm above nominal 44,100 Hz), all 128 MIDI phase increments in `DSP_MIDI_INC[128]` are precomputed for exact `44,117.647 Hz`:
$$\text{inc}(n) = \left\lfloor \frac{440 \cdot 2^{(n-69)/12} \cdot 2^{32}}{24000000 / 544} \right\rfloor$$
Each oscillator simply accumulates `phase += inc` in a `uint32_t` (wrapping naturally at $2^{32}$ with zero branching or division) and indexes the 257-entry quarter-wave sine table `DSP_SIN_QTR[]` with linear interpolation.

---

## 6. Darkpop 4-Track Sound Engine (`firmware/synth.h`)

Each audio block computes block-rate decay and filter-damping constants once, then runs a tight 256-sample loop across 4 musical darkpop tracks and a stereo FX bus:

1. **DRUM (4 simultaneous voices)**:
   - **Kick**: Sub-tuned sine (`~46 Hz`) modulated by a fast exponential pitch-drop envelope + crisp attack click transient, pushed through `soft_clip_q15()` for thick 808/909 darkpop weight.
   - **Gated Snare**: Pitched body oscillator + high-passed PRNG noise (`dsp_svf_hp`) shaped with a two-stage "gated 80s reverb" decay tail.
   - **Hat**: Two detuned square phases combined via bitwise XOR (`ph ^ ph2`) mixed with white noise and sharply high-passed.
   - **Dark Perc**: 2-operator FM rimshot/tom whose modulation index decays quickly for woody metallic pops.
2. **BASS (Mono Reese / Sub-Saw with Glide)**:
   - Exponentially slews `cur_inc` toward `tgt_inc` for smooth darkpop portamento slides.
   - Combines two slightly detuned sawtooth oscillators (`ph1`, `ph2`) with a `-1 octave` pure sine sub-oscillator (`sub_ph`), saturates softly, and passes through a **2× oversampled 2-pole Chamberlin State Variable Filter (`dsp_svf_lp`)** with a dedicated punchy filter envelope.
3. **CHRD (3-Voice Polyphonic Velvet Pad / Pluck / Keys)**:
   - Each voice runs a 2-operator FM pair (carrier + integer-ratio modulator scaled by `fm_reso` and filter envelope) blended with a detuned warm triangle oscillator.
   - Voices 0, 1, and 2 are spread across Left, Center, and Right for instant widescreen stereo lushness.
4. **LEAD (2-Voice Noir FM Lead + Vibrato LFO)**:
   - Shared ~5.2 Hz global sine LFO gently modulates oscillator pitch increment for expressive shimmer, feeding a 2-op FM + saw blend into an oversampled resonant LP SVF.
5. **Stereo Ping-Pong Dark Tape Delay & Master Glue**:
   - Uses two 16,384-sample (`int16_t`) circular buffers in `.pool` SRAM (`synth_dly_l`, `synth_dly_r`).
   - Delay length auto-syncs to BPM (`1/8 dotted` default, `1/8`, or `1/4`), with the right channel offset to `3/4` of the left delay time for wide stereo ping-pong bounce.
   - A 1-pole low-pass filter inside the cross-coupled feedback path rolls off harsh highs on every repeat so echoes melt into a darkpop haze.
   - Finally, master tape drive (`soft_clip_q15`), smoothed MASTER pot gain, and **Q23 conversion (`mix << 7`)** produce clean signed 24-bit samples (`-8388608..8388607`) with ~6 dB of headroom so the FM-1 headphone amp never clips.

---

## 7. 16-Step Sequencer, Music Theory & Arpeggiator (`firmware/sequencer.h`)

- **Why 16 Steps Fit the FM-1 Perfectly**: The FM-1's 27-key keyboard (`F3..G5`) contains **exactly 16 white keys** (`WHITE_KEY_IDX[16]`) and 11 black keys. In `MODE_SEQ`, those 16 physical white keys become tactile step buttons with built-in LEDs!
- **Sample-Accurate Clock**: `seq_tick_audio()` runs inside the audio render callback (not the jittery main loop!), counting exact frames against `step_samples = (44118 * 15) / bpm` with optional darkpop swing (`0..35%` shifting odd 16th steps).
- **Darkpop Scales & One-Finger Triad Engine**:
  - 5 curated darkpop scales (`C Minor`, `A Minor`, `D Dorian`, `F Harmonic Minor`, `E Phrygian`) encoded as 12-bit pitch-class masks plus 7-degree interval arrays.
  - `scale_snap()` enforces Scale Lock so beginners can jam expressively without hitting clashing notes.
  - `scale_build_triad()` takes any root note, finds its scale degree, stacks the diatonic 3rd and 5th (`deg+2`, `deg+4` mod 7), and derives the exact chord name (`Cm`, `Ab`, `Eb`, `Bb`, `Ddim`) displayed live on screen—driving both One-Finger Chord Assist and the sequencer's Chord track!

---

## 8. Interactive 6-Lesson Hardware Coach (`firmware/coach.h`)

The Coach turns the FM-1 into a hands-on musical mentor by coupling `coach.h` directly to the 41-LED matrix (`app_update_leds`) and the 240×240 screen (`ui_draw_coach`):

- Every lesson sets up an appropriate musical backing track (e.g., muting bass so you play live bass over drums & velvet chords in Lesson 4, or clearing kick/snare so you build the beat on the 16-step grid in Lesson 1).
- `target_key_mask` is a 27-bit bitmask of the exact physical key(s) the user should press next; `app_update_leds()` lights those physical keys at full brightness while gently glowing the rest of the darkpop scale (`dim`), and `ui_draw_keyboard()` highlights them in bright amber on screen.
- Lesson 5 (`SYNTH LAB`) sets `target_knob` (`1..4`), highlighting each bottom knob HUD card in amber while `coach_tick()` watches `cutoff`, `fm_reso`, `decay`, and `delay_send` cross their sound-design milestones so the player hears each parameter transform the groove in real time.
- Lesson 6 (`NOIR ECHO`) alternates `demo_phase = 1` (playing a 4-note darkpop hook while flashing each key LED) and `demo_phase = 0` (listening for the player to echo the motif back).
- Completing a lesson awards **1 to 3 stars** based on streak accuracy and saves them persistently to Flash via `storage.h`.

---

## 9. Dual-Bank Power-Loss-Safe Flash Storage (`firmware/storage.h`)

SPI NOR flash wears out after ~100,000 erases per sector and must be erased in whole 4 KiB blocks (`0xFF`) before programming bits from `1 → 0`. If power fails mid-erase, a single-sector save would be lost.

NOCTURNE-1 solves this with a **dual-bank ping-pong journal** in `0xFC000` (Bank 0) and `0xFD000` (Bank 1):
1. Every `nocturne_save_t` (~720 bytes) carries `magic = "NCT1"`, `version = 1`, a monotonic `seq_num`, and an **IEEE CRC32** over all payload fields (patterns, presets, FX, and Coach stars).
2. On `store_save()`:
   - `plat_audio_pause(1)` cleanly halts ALNK0 DMA so the ~50 ms interrupt-masked sector erase causes zero audio buffer repeats or pops.
   - Writes to the **alternate** bank (`g_store_bank ^ 1`), leaving the previous good save untouched during erase/program.
   - Reads the written sector back from flash and verifies its CRC32 before updating `g_store_seq`.
   - `plat_audio_pause(0)` restarts audio cleanly.
3. On boot (`store_load()`): validates both banks and loads whichever valid bank has the higher `seq_num`. If the newer bank was interrupted by power loss, its CRC fails and NOCTURNE-1 seamlessly falls back to the previous intact bank!

---

## 10. 240×240 Darkpop UI & Physical 41-LED Matrix (`firmware/ui.h`, `firmware/app_core.h`)

- **Zero-Flicker Framebuffer**: `ui_fb[240 * 240]` lives in `.pool` SRAM (115.2 KB). Every ~33 ms (30 FPS), `ui_render_frame()` composes the full screen in RAM (header bar, mode stage, live oscilloscope waveform, stereo VU meters, 27-key visual keyboard, 4-knob HUD, floating status toasts) and blasts it over SPI1 DMA via `fm1_lcd_blit()`.
- **Multi-Level Physical LEDs**: `fm1_input.h` supports three hardware LED layers multiplexed inside the 10 kHz scan ISR:
  - `fm1_led` (full brightness): active steps, playhead, held keys, Coach target keys.
  - `fm1_led_dim` (~1/30 brightness glow): in-scale keys and 4/4 beat markers (steps 1, 5, 9, 13).
  - `fm1_led_breath` (smooth ~1.1 s breathing wave): root notes in JAM mode, `REC` when live-recording, `GLO` in Coach mode.

---

## 11. Build Pipeline, Packaging & Automated Verification (`tools/`, `tests/`)

Running `sh tests/run_tests.sh` executes a 4-stage verification pipeline:

1. **Host ASan + UBSan Test Suite (`host/host_sim.c`)**:
   - Exercises real NOR flash simulation (including bit-AND programming and simulated mid-write corruption) across `0xB36014`, `0x856014`, and an unknown chip `0xDEADBEEF`.
   - Renders 4 seconds of live darkpop patterns through `app_audio_render()` to `build/nocturne_demo.wav`, asserting every sample stays strictly within FM-1 Q23 bounds (`-8388608..8388607`), RMS is audible, and stereo channels differ.
   - Automates all 6 Coach lessons end-to-end and verifies 3/3 star completion.
   - Captures all 4 live UI screens (`JAM`, `SEQ`, `COACH`, `MIX`) as real 240×240 PNGs and exports `docs/card.png`.
2. **RAM Update Loader Build (`tools/build_pkg.py` -> `build/loader/ota.bin`)**:
   - Compiles `bsp/loader/loader.c` linked at `0x01C0A800`, verifies 100% of sections and branches reside in RAM, compresses it in 4 KiB LZ4 blocks (`tools/lz4blk.py`), round-trip decompresses every block to confirm bit-exact integrity, and wraps it with JLFS CRC16 headers.
3. **Target Firmware Build & ELF Audits (`build/nocturne.bin` -> `build/nocturne-1.0.0.fwsc`)**:
   - Compiles `firmware/nocturne.c` with JieLi's `pi32v2` clang (`-Os -ffunction-sections`).
   - Audits the ELF for: (a) zero soft-double or 64-bit division symbols, (b) zero XIP calls/branches in `.ram_text`, (c) zero `CPU.md` 64-bit multiplies near 16-bit loads, (d) both `0x856014` and `0xB36014` constants present in `nocturne.bin`.
   - Calls `bsp/tools/fm1pkg.py` with the SHA-256 verified AC79 SDK to produce the final SFC-encrypted, `.fwsc`-marked update package (`FM-1_7390100`).
4. **Firmware Hub Compliance Validator (`tools/verify_fmhub.py`)**:
   - Checks `LICENSE`, `NOTICE`, `LICENSES/Apache-2.0.txt`, `fmhub.json` field limits & contrast brightness, square `docs/card.png` dimensions & size, zero unlicensed audio files, valid `.fwsc` identity & `FELUCCA-LOADER-1` marker, and both flash chip IDs.
