# Dusk & Dawn (`v1.2.0`) — Code Walkthrough & Architecture Guide

This document explains **how Dusk & Dawn works from silicon up to sound and pixels**—how it boots on the M-VAVE FM-1's JieLi AC791N (`pi32v2`) microcontroller using `hugelton/felucca-bsp`, why specific hardware safeguards exist (including the newer **UC25HQ80** flash chip and the **AC79 64-bit multiply silicon erratum**), how the **40-patch darkpop DSP engine** synthesizes 4 tracks + stereo delay in fixed-point math, how the **anti-stuck-note IRQ & voice-ownership system** guarantees clean releases, how the **patch-aware music-theory LED engine**, **lightweight 30 FPS menu animations**, and **3-step sequencer tutorial** work, and how the `.fwsc` update package is built and verified for The Firmware Hub.

---

## 1. Big-Picture Architecture

Dusk & Dawn is written in portable freestanding C with a **clean two-layer architecture**:

```text
┌─────────────────────────────────────────────────────────────────────────┐
│                     PORTABLE APPLICATION CORE                           │
│  app_core.h   — Boot Flow, FM-1 Buttons/Knobs, Key Ownership, 41 LEDs   │
│  synth.h      — 40-Patch 4-Track Darkpop DSP + Stereo Dark Tape Delay   │
│  dsp_math.h   — CPU.md-safe Fixed-Point Math, Sine/MIDI/SVF Tables      │
│  sequencer.h  — 16-Step Sequencer, 7 Scales, Theory LED Engine, Arp     │
│  coach.h      — 3-Step Basic Sequencer & Darkpop Tutorial               │
│  storage.h    — Dual-Bank CRC32 Flash Save Engine (DND2 / v2)           │
│  ui.h         — 240x240 RGB565 Animated Renderer (SPLASH..MIX + Toasts) │
└───────────────┬─────────────────────────────────────────┬───────────────┘
                │                                         │
                ▼                                         ▼
┌───────────────────────────────┐         ┌───────────────────────────────┐
│   TARGET HARDWARE ENTRY       │         │   NATIVE HOST SIMULATOR       │
│   firmware/nocturne.c         │         │   host/host_sim.c             │
│   + bsp/ (hugelton/felucca-bsp│         │   Compiled with gcc/clang     │
│   Compiled with JieLi pi32v2  │         │   -fsanitize=address,undefined│
│   -> dusk-and-dawn-1.2.0.fwsc │         │   -> WAV demo + 240x240 PNGs  │
└───────────────────────────────┘         └───────────────────────────────┘
```

Because every synth, sequencer, tutorial, storage, and UI module lives in portable headers behind a tiny platform abstraction (`plat_flash_*`, `plat_midi_send`, `plat_audio_pause`, `plat_audio_lock`/`plat_audio_unlock`, `plat_led_*`), **the exact same C code** that runs bare-metal on the FM-1 also runs natively on Linux under AddressSanitizer and UndefinedBehaviorSanitizer (`tests/run_tests.sh`).

---

## 2. Memory Map & Linker Script (`firmware/app.ld`)

The M-VAVE FM-1's JieLi AC791N chip executes code straight from external 1 MiB SPI NOR flash via **XIP (Execute-In-Place)** cache, while holding variables, stacks, DMA buffers, and flash routines in on-chip SRAM (`0x01C00000..0x01C7FFFF`, 512 KB total):

| Region | Address Range | Size | What Lives Here |
| --- | --- | --- | --- |
| **XIP** | `0x02000120..0x0208E0DC` | 568 KB | Executable code (`.text`) + `const` lookup tables (`.rodata`: sine table, MIDI pitch table, 5×7 font, 40-patch table, 7-scale table). Costs **0 bytes of RAM** (~52 KB used, ~9%). |
| **RAMTEXT** | `0x01C00000..0x01C06000` | 24 KB | `.ram_text`: the SPI flash driver (`fl_*_ram`). Copied from XIP into RAM at boot because XIP must be switched off while erasing/programming flash. |
| **RAM** | `0x01C08000..0x01C20000` | 96 KB | `.data` and `.bss`: `g_synth`, `g_seq`, `g_tutor`, `g_ui`, `g_ui_anim`, `audio_dma[1024]`, USB rings, per-key ownership arrays, and `g_store_buf`. (~14.4 KB used.) |
| **POOL** | `0x01C20000..0x01C74000` | 336 KB | `.pool` (zeroed at boot): our 240×240 RGB565 framebuffer (`ui_fb`, 115,200 B) + Stereo Ping-Pong Delay buffers (`synth_dly_l`/`r`, 65,536 B). (~180.7 KB used.) |
| **GUARD0 / USTACK** | `0x01C74000..0x01C7A000` | 24 KB | 256-byte hardware write-trap guard band + main-loop stack. |
| **GUARD1 / SSTACK** | `0x01C7A000..0x01C7C000` | 8 KB | 256-byte hardware write-trap guard band + interrupt stack. |
| **NOINIT** | `0x01C7C000..0x01C7FD50` | ~15 KB | Survives warm resets: holds `fm1_crash` fault record and `boot_guard` boot-loop detector. |
| **RESERVED** | `0x01C7FD50..0x01C7FFFF` | 688 B | Boot parameters, mailbox, and IRQ vector table. Write-locked via `fm1_guard_lock_top()` after IRQs are attached. |

---

## 3. Boot Sequence, Startup Animation & New Flash Chip Support (`firmware/nocturne.c`, `firmware/app_core.h`)

When you switch on the M-VAVE FM-1:

1. **Assembly Startup (`bsp/chip/crt0.S`)**: The JieLi SPL decrypts the XIP slot and jumps to `_start` at `0x02000120`. `crt0.S` disables interrupts, initializes `sp` and `ssp`, and calls `fm1_cstart()`.
2. **Watchdog & Boot-Loop Protection (`fm1_cstart`)**:
   - Arms the ~8-second hardware watchdog (`fm1_wdt_arm(0x0D)`).
   - Increments `boot_guard.failed` inside `.noinit` (`volatile` per `felucca-bsp#17`). Two consecutive crashes before 2 seconds of uptime automatically drop to ROM `UBOOT` so the FM-1 is never soft-bricked.
   - Zeroes `.bss` and `.pool`, copies `.data` and `.ram_text` into SRAM, and arms the hardware stack, guard-band, bus-error, and PC-limit traps (`fm1_guard_enable`).
3. **Old & New Flash Chip Detection (`0x856014` and `0xB36014`)**:
   - FM-1 units built since autumn 2026 ship with a **UC25HQ80** flash chip (`0xB36014`) instead of the original **Puya P25Q80** (`0x856014`). Both are 1 MiB SPI NOR chips with identical commands, but older firmwares checked only `0x856014`.
   - In `nocturne_config.h`:
     ```c
     #define FL_JEDEC_PUYA_P25Q80  0x856014u
     #define FL_JEDEC_UC25HQ80     0xB36014u
     #define FL_JEDEC_OK(id)       ((id) == FL_JEDEC_PUYA_P25Q80 || (id) == FL_JEDEC_UC25HQ80)
     ```
   - `app_main()` calls `g_flash_jedec = fl_jedec()` once at boot, sets `g_flash_ok = FL_JEDEC_OK(g_flash_jedec)`, and defines `#define OTA_FLASH_ID() g_flash_jedec` for `ota.c`.
   - When The Firmware Hub or our Web-MIDI flasher queries `cmd 0x11`, `ota.c` replies with our unique identity **`FM-1_7390120`** and packs the detected 24-bit JEDEC ID into **bytes 24–26**.
4. **Boot Splash (`MODE_SPLASH`) -> Experience Picker (`MODE_WELCOME`)**:
   - `app_init()` loads any saved user data from Flash (including your previously selected Beginner/Advanced preference) and enters `MODE_SPLASH`.
   - For 1.4 seconds (skippable with any button or key), `ui_draw_splash()` renders an animated twilight-to-sunrise horizon with twinkling stars, a rising dawn sun with breathing aura, a forward-scrolling synthwave horizon grid, and a sweeping LED light wave across the 27 keys.
   - Automatically transitions to `MODE_WELCOME` (`ui_draw_welcome()`), prompting the user to select **BEGINNER** or **ADVANCED** using `OCT−`/`OCT+` or the `SELECT` knob (with a smoothly gliding selection rail and gently bobbing `>` cursor) and confirm with `SEL`, `PLAY`, or `HOME`.
5. **Safe Rescue & OTA Switching**:
   - Holding **`OCT−`** at power-on enters `run_rescue_mode()` (no audio, pure USB-MIDI OTA listener).
   - Holding **`OCT−` + `OCT+`** for 3 seconds cleanly enters ROM `UBOOT`.
   - During normal operation, `ota_service()` answers USB-MIDI identity queries and `ota_session()` stages any new firmware's RAM update loader into `0xE0000..0xE4FFF`, verifies CRC16, writes `UPDATA_PARM`, and resets so players can always leave Dusk & Dawn and return to stock V15/V16 or another community firmware.

---

## 4. Interrupt Architecture & Zero-Stuck-Note Design (`firmware/nocturne.c`, `firmware/app_core.h`, `firmware/synth.h`)

### Real-Time Hardware Interrupts
1. **`fm1_timer5_irq` (10 kHz / every 100 µs, priority 4)**:
   - Drives `fm1_input_tick()` to scan the 11-column × 6-row 74HC595 key/encoder/LED matrix (~909 Hz full refresh with asymmetric debouncing and 3-level LED PWM).
   - Advances `fm1_ms` from TIMER4's 24 MHz crystal clock and calls `usb_poll()` at 2 kHz.
2. **`fm1_alnk0_irq` (~172.3 Hz / every 5.803 ms, priority 3)**:
   - Fires whenever one 256-frame stereo I2S DMA half-buffer becomes free (`24 MHz / 544 = 44,117.647 Hz`).
   - Runs `uac_render_start()` -> `app_audio_render(buf, 256)` -> `uac_tap(buf, 256)` -> `fm1_audio_ack_half()`.

### How Dusk & Dawn Eliminates Stuck Notes Completely
In early real-hardware testing, held notes could stick when previewing steps in `SEQ`, switching tracks/octaves while holding a key, or when the main loop wrote to a voice struct concurrently with `fm1_alnk0_irq`. Dusk & Dawn eliminates every one of those failure modes with 5 coordinated layers:

1. **Short IRQ Critical Sections (`plat_audio_lock()` / `plat_audio_unlock()`)**:
   - On hardware (`nocturne.c`), these wrap `fm1_irq_off()` / `fm1_irq_on()` around every voice trigger or release in `app_core.h` (~1–2 µs), so `fm1_alnk0_irq` never observes a half-updated voice or overwrites a `gate = 0` release.
2. **Per-Physical-Key Ownership Table (`app_key_active[27]`, `app_key_trk[27]`, `app_key_midi[27]`, `app_key_triad[27][3]`)**:
   - Every time physical key `i` triggers a note (whether single-note in JAM, a 3-note One-Finger Chord, or a white-key preview in `SEQ`), we record the exact track and MIDI note(s) that key started.
   - When key `i` is released—even if the user changed tracks, shifted octaves, toggled Scale Lock, or switched modes in the meantime—`app_release_key(i)` releases the **exact** original track & MIDI note(s).
3. **Voice Owner Isolation (`VOICE_OWNER_SEQ`, `VOICE_OWNER_LIVE`, `VOICE_OWNER_MIDI`)**:
   - Each voice in `synth.h` tracks who owns it. Stopping the sequencer calls `seq_stop_voices()`, releasing only `VOICE_OWNER_SEQ` voices without cutting off live notes; releasing keyboard notes calls `synth_note_off_ex(..., VOICE_OWNER_LIVE)` without cutting off sequenced patterns.
4. **Automatic Zero-Keys-Held Guard**:
   - At the end of `app_handle_input()`, if `keys_now == 0` and no physical key is active, Dusk & Dawn calls `synth_release_owner(&g_synth, VOICE_OWNER_LIVE)` under IRQ lock so a missed scan edge can never leave a live voice hanging.
5. **Dedicated Sequencer Gates & Panic**:
   - Sequenced melodic notes track `seq_prev_bass`, `seq_prev_chord[3]`, and `seq_prev_lead` and explicitly send `VOICE_OWNER_SEQ` note-offs when their gate finishes (`bass_gate`, `chord_gate`, `lead_gate`).
   - Pressing **`HOME` while already in `JAM`** executes an immediate **All Notes Off** (`synth_all_notes_off`) safety panic.

---

## 5. Fixed-Point DSP Math & AC79 CPU Erratum Safety (`firmware/dsp_math.h`)

### Mitigating the AC79 64-bit Multiply Silicon Erratum (`bsp/docs/CPU.md`)
Hardware testing on the FM-1's AC79 (`pi32v2` @ 360 MHz) revealed a subtle CPU erratum: inlining `32×32 -> 64`-bit multiply instructions (`rN_rM = rA * rB (s)`) adjacent to 16-bit halfword loads (`h[...]`) can occasionally flip a register bit and crash.

- Every 64-bit multiply is isolated inside `__attribute__((noinline))` functions (`mul_q15`, `mul_q16`, `mul_q24`, `mul_q31`).
- `tools/build_pkg.py` disassembles `nocturne.elf` on every build and **aborts the build** if any 64-bit multiply instruction appears within ±6 instructions of a 16-bit load, or if any slow soft-`double` or 64-bit division runtime helper is linked.
- Final Q23 output scaling uses signed multiplication (`mix_l * 128`) rather than left-shifting negative integers (`<< 7`), keeping both the target DSP and Linux UBSan 100% clean.

### Concert-Pitch Exact Tables
All 128 MIDI phase increments in `DSP_MIDI_INC[128]` are precomputed for the FM-1's exact physical I2S rate (`24,000,000 / 544 = 44,117.647 Hz`):
$$\text{inc}(n) = \left\lfloor \frac{440 \cdot 2^{(n-69)/12} \cdot 2^{32}}{24000000 / 544} \right\rfloor$$

---

## 6. 40-Patch Darkpop 4-Track Sound Engine (`firmware/synth.h`)

Every track offers **10 curated procedural patches** (`PRESETS_PER_TRACK = 10`, 40 patches total), tagged by category (`CAT_DRUM`, `CAT_SUB`, `CAT_BASS`, `CAT_PAD`, `CAT_SYNTH`, `CAT_PLUCK`, `CAT_LEAD`) so both the UI and Beginner LED engine understand each patch's musical role:

1. **DRUM — 10 Procedural Kits (4 simultaneous voices: Kick, Snare, Hi-Hat, Perc)**:
   - Kits (`808 NOIR`, `GATED 84`, `TRAP HAT`, `VINYL SNAR`, `CYBER CRSH`, `SUB THUMP`, `NOIR CLAP`, `GOTH TOMS`, `DAWN POP`, `MINIMAL`) vary drum synthesis topology via `wave_mode` and `sub_mix`:
     - **Kick**: Sub-tuned sine (`~44–56 Hz`) with fast pitch-drop envelope, click transient, and soft-clip saturation (deeper sub boom on `808 NOIR`/`SUB THUMP`, punchier snap on `DAWN POP`).
     - **Snare / Clap**: Pitched drum body + high-passed PRNG noise shaped into either a two-stage **80s gated snare** (`GATED 84`), crisp vinyl snap (`VINYL SNAR`), or multi-burst clap (`NOIR CLAP`).
     - **Hi-Hat**: Metallic XOR square-ring cluster + crisp HP noise with kit-tuned sheen (`TRAP HAT` extended sizzle vs tight `MINIMAL` ticks).
     - **Perc / Tom**: 2-operator decaying FM rimshot, metallic pop, or deep goth tom (`GOTH TOMS`).
2. **BASS — 4 `[SUB]` + 6 `[BAS]` Patches (Mono with Portamento Glide)**:
   - `[SUB]` (`808 DEEP`, `VELVET SUB`, `DUSK SUB`, `HEARTBEAT`): Pure/warm sine sub-oscillator weight with smooth pitch glide and dark low-pass rounding.
   - `[BAS]` (`REESE SUB`, `DARK SAW`, `FM GROWL`, `ACID PLK`, `MOOG PLS`, `NOIR DONK`): Detuned dual-saw Reese oscillators, FM phase-modulation growl, pulse-width moog bite, or resonant acid plucks routed through a **2× oversampled 2-pole Chamberlin State Variable Filter (`dsp_svf_lp`)**.
3. **CHRD — 4 `[PAD]` + 3 `[SYN]` + 3 `[PLK]` Patches (3-Voice Stereo Spread)**:
   - `[PAD]` (`VELVET PAD`, `DUSK FOG`, `DAWN STR`, `CHOIR FX`): Slow-attack swelling pads and stereo-spread strings/choirs.
   - `[SYN]` (`NEON KEYS`, `NOIR BRASS`, `POLY SAW`): Punchy darkpop polysynths and brassy 2-op FM stabs.
   - `[PLK]` (`GLASS PLK`, `KALIMBA`, `RAIN DROP`): Zero-sustain percussive plucks (`sustain == 0` auto-decays naturally even if held!).
4. **LEAD — 4 `[LED]` + 3 `[SYN]` + 3 `[PLK]` Patches (2-Voice + Shared 5.2 Hz Vibrato LFO)**:
   - `[LED]` (`NOIR SAW`, `CYBER FM`, `GHOST VOX`, `DAWN SINE`), `[SYN]` (`RETRO SQ`, `HYPER ARP`, `ACID LEAD`), and `[PLK]` (`CRYSTAL BL`, `DARK HARP`, `NEON PLK`).
5. **Stereo Ping-Pong Dark Tape Delay & Master Glue**:
   - Dual 16,384-sample circular buffers in `.pool` SRAM (`synth_dly_l`, `synth_dly_r`), BPM-synced (`1/8D`, `1/8`, `1/4`) with a 1-pole LP filter inside the cross-coupled feedback loop and warm `soft_clip_q15` tape saturation.

---

## 7. 16-Step Sequencer & Patch-Aware Music-Theory LED Engine (`firmware/sequencer.h`, `firmware/app_core.h`)

- **16 Physical White Keys = 16 Steps**: In `MODE_SEQ`, the FM-1's 16 white keys (`WHITE_KEY_IDX[16]`) toggle steps 1–16 with live playhead LEDs and beat markers on steps 1, 5, 9, 13.
- **7 Dusk & Dawn Scales**: `C MINOR`, `A MINOR`, `D DORIAN`, `F HARMIN`, `E PHRYG`, `G MIN P5`, and `Eb MAJOR` — each storing a 12-bit pitch-class mask, scale-degree interval list, and human-readable note hint (e.g. `Cm:C D Eb F G Ab Bb`).
- **Free Play by Default (`scale_lock = 0`)**: Dusk & Dawn never traps beginners into a single rigid way of playing. Every key always speaks its true pitch unless you explicitly toggle `LFO` (Scale Lock).
- **Patch-Aware Beginner LED Guide (`theory_key_led_level()` in `sequencer.h`)**:
  - Rather than lighting every track identically, **Beginner** mode adapts the 27 key LEDs to what makes musical sense for the active patch category and scale:
    - **`[SUB]` / `[BAS]`**: Root notes breathe (`3`), strong darkpop bass anchors (5th and `b7`/`b6`) glow steadily (`2`), and remaining scale tones stay softly lit (`1`) — teaching basslines that lock to the track.
    - **`[PAD]` / `[SYN]`**: Root breathes (`3`), chord tones (3rd, 5th, 6th) light cleanly (`2`), and whenever you hold a key on `CHRD` (`g_ui.guide_chord_mask`), the diatonic triad's 3rd and 5th light up live so you can see and learn darkpop voicings across the keyboard!
    - **`[PLK]` / `[LED]`**: Root breathes (`3`), melodic darkpop color tones (`b3`, `4`, `5`, `b7`) light (`2`), and passing scale tones glow (`1`).
    - **`DRUM`**: Highlights the 4 finger-drumming zones (`F3..B3` Kick, `C4..E4` Snare, `F4..B4` Hi-Hat, `C5..G5` Perc).
  - **Scale Swap Flash**: Whenever you change scale (`EDIT` in JAM or `LFO + ALGORITHM`), `g_ui.scale_flash_until` illuminates every key belonging to the new scale brightly for 1.3 seconds (with root breathing) so you immediately see the scale's physical shape on the FM-1 keyboard.
  - **Advanced Mode**: Uses a subtle, distraction-free LED map (roots dim, held keys lit) while still flashing the full scale shape whenever you swap scales.

---

## 8. Lightweight 30 FPS Menu Animations (`firmware/ui.h`)

Because the main loop already blits the full 240×240 RGB565 framebuffer (`ui_fb`) over SPI1 DMA once every 33 ms (~30 FPS) at lower priority than `fm1_alnk0_irq`, menu motion adds **zero extra SPI bandwidth** and **zero audio latency** when kept in pure 32-bit integer arithmetic:

- **Fast Animation Primitives**:
  - `ui_blend565(a, b, t)`: 4-bit shift RGB565 color blending (zero division, zero float, zero 64-bit multiply).
  - `ui_pulse16(now_ms, shift)`: zero-division bitmask triangle breathing wave (`0..16`).
  - `ui_ease_out(now_ms, start_ms, dur_ms, max_px)`: quadratic ease-out offset returning `0` immediately once settled.
  - `ui_lerp_step(cur, tgt)`: 1-instruction exponential integer glide (`cur + (tgt - cur) / 2`) for rails and progress bars (`g_ui_anim`, ~24 bytes in `.bss`).
- **Per-Menu Polish**:
  - **Screen Transitions**: `ui_set_mode()` triggers a 150 ms horizontal slide-in (`±22 px` -> `0`) paired with a glowing accent sweep across the header divider (`y = 26`).
  - **Boot Splash & Welcome Picker**: Twinkling 5-pixel dusk stars (`ui_star`), breathing sun aura, scrolling synthwave horizon grid, gliding Beginner/Advanced accent rail, and gently bobbing `>` cursor.
  - **JAM / SEQ / TUTOR / MIX**: Peak-hold stereo VU caps, fading twilight playhead trail, patch-change shimmer sweep, tactile `KNOB 1..4` turn-flash borders, gliding `SEQ` track rail + step-toggle pop flash, live channel-activity fader shimmer + bouncing ping-pong delay pips, tutorial progress glide + completion sparkles, and slide-up toasts with a remaining-time drain bar.

---

## 9. Streamlined 3-Step Basic Sequencer Tutorial (`firmware/coach.h`)

Pressing **`GLO`** opens a concise 3-step hands-on walkthrough that uses **only real printed FM-1 labels**:
1. **`1:16-STEP BEAT`** — Toggles Kick/Snare on the 16 white keys (`SEQ` grid).
2. **`2:BASS & SCALE`** — Plays darkpop root/5th bass notes guided by the theory LEDs over the live beat.
3. **`3:SCULPT TONE`** — Turns `KNOB 1..4` (`CUTOFF`, `FM/RES`, `DECAY`, `DELAY`) to hear real-time sound design.

Step between lessons using the **`SEL`** button or **`SELECT`** knob, toggle **Beginner / Advanced** with **`EDIT`**, or press **`HOME`** to return to free JAM anytime.

---

## 10. Dual-Bank Power-Loss-Safe Flash Storage (`firmware/storage.h`)

Dusk & Dawn persists user data in a **dual-bank ping-pong journal** across `0xFC000` (Bank 0) and `0xFD000` (Bank 1):
1. `nocturne_save_t` carries `magic = "DND2"`, `version = 2`, a monotonic `seq_num`, `experience` (`EXP_BEGINNER`/`EXP_ADVANCED`), all 4 patterns, 40-patch preset indices, FX settings, tutorial stars, and an **IEEE CRC32**.
2. `store_save()` pauses ALNK0 DMA (`plat_audio_pause(1)`), erases and writes the **alternate** bank (`g_store_bank ^ 1`), reads it back to verify CRC32, and resumes audio cleanly.
3. `store_load()` checks both banks and loads whichever valid bank has the higher `seq_num`, seamlessly falling back to the prior intact save if power was lost mid-write.

---

## 11. Build Pipeline, Packaging & Automated Verification (`tools/`, `tests/`)

Running `sh tests/run_tests.sh` executes the full 4-stage pipeline:

1. **Host ASan + UBSan Test Suite (`host/host_sim.c`)**:
   - Exercises simulated NOR flash (including mid-write corruption fallback) across `0xB36014`, `0x856014`, and unknown chip `0xDEADBEEF`.
   - Runs **5 dedicated anti-stuck-note stress tests**: SEQ preview release, switching tracks while holding a key, shifting octaves while holding a key, switching modes while holding a chord, and stopping the sequencer cleanly.
   - Verifies all **40 darkpop patches** produce clean Q23 audio (`-8388608..8388607`), verifies scale-swap & Beginner theory LED masks, steps through the 3-step tutorial, exercises animated menu transitions & knob/step/toast frames across all screens, renders `build/dusk_and_dawn_demo.wav`, and captures 240×240 PNGs (`screen_splash.png`, `screen_welcome.png`, `screen_jam.png`, `screen_seq.png`, `screen_tutor.png`, `screen_mix.png`, plus `docs/card.png`).
2. **RAM Update Loader Build (`tools/build_pkg.py` -> `build/loader/ota.bin`)**:
   - Compiles `bsp/loader/loader.c` linked at `0x01C0A800`, verifies 100% RAM execution, compresses in 4 KiB LZ4 blocks (`tools/lz4blk.py`) with round-trip verification, and wraps with JLFS CRC16 headers.
3. **Target Firmware Build & ELF Audits (`build/nocturne.bin` -> `build/dusk-and-dawn-1.2.0.fwsc`)**:
   - Compiles `firmware/nocturne.c` with JieLi's `pi32v2` clang (`-Os -ffunction-sections`).
   - Audits `nocturne.elf` for zero soft-double/64-bit-div symbols, zero XIP branches in `.ram_text`, zero `CPU.md` 64-bit multiplies near 16-bit loads, and presence of both `0x856014` and `0xB36014`.
   - Packages `build/dusk-and-dawn-1.2.0.fwsc` (`FM-1_7390120`) with `bsp/tools/fm1pkg.py`.
4. **Firmware Hub Compliance Validator (`tools/verify_fmhub.py`)**:
   - Verifies `LICENSE`, `NOTICE`, `LICENSES/Apache-2.0.txt`, `fmhub.json`, square `docs/card.png`, zero external audio samples, valid `.fwsc` identity & `FELUCCA-LOADER-1` marker, and both flash chip IDs.
