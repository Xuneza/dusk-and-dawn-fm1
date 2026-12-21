# Dusk & Dawn

**Darkpop 4-Track Groovebox, 16-Step Sequencer & Music-Theory Synth for the M-VAVE FM-1** (by **Xuneza**).

![Dusk & Dawn Screen Capture](docs/card.png)

> Unofficial community firmware built on [`hugelton/felucca-bsp`](https://github.com/hugelton/felucca-bsp) (MPL-2.0). Not affiliated with or endorsed by M-VAVE or JieLi. Install at your own risk — always back up existing projects/presets from your previous firmware first.

## What's New in v1.2.0 (`Dusk & Dawn`)

- **Lightweight Zero-Lag Menu Animations (30 FPS Pure 32-Bit Integer Math)**:
  - Smooth 150 ms ease-out slide-in screen transitions with a sweeping dusk-to-dawn accent bar under the header.
  - Boot splash upgraded with twinkling twilight stars, breathing sun aura, and scrolling synthwave horizon grid; Boot Experience Picker features a gliding selection rail and gently bobbing cursor.
  - **JAM**: Studio peak-hold VU meter caps, fading twilight playhead trail, patch-swap border shimmer, scale-swap keyboard glow, and tactile `KNOB 1..4` turn flashes.
  - **SEQ**: Smoothly gliding track selection rail, playhead column pip, and step-toggle pop flash.
  - **MIX / GLO**: Live channel-activity shimmer inside unmuted faders, bouncing stereo ping-pong delay pips, smoothly gliding tutorial progress bar, completion sparkles, and slide-up toast banners with a remaining-time drain bar.
- **Animated Boot Splash & Beginner / Advanced Setup**: Boots with a smooth sunrise-to-twilight `Dusk & Dawn` animation, then lets you choose **Beginner** (patch-aware music-theory LEDs across tracks) or **Advanced** (clean performance view). You can switch anytime via `GLO` -> `EDIT`.
- **Non-Locking Music-Theory LED Engine (7 Scales)**:
  - In **Beginner** mode, the 27 physical key LEDs light up according to **both the active scale and the active patch type** (`[SUB]`/`[BAS]` highlights root/5th/b7 anchors, `[PAD]`/`[SYN]` highlights chord tones & triad voicings when you hold a key, `[PLK]`/`[LED]` highlights expressive melodic scale notes, and `DRUM` shows Kick/Snare/Hat/Perc zones) — **without locking you into one way of playing** (Scale Lock defaults to **OFF / Free Play**; tap `LFO` only if you want hard scale snapping).
  - Swapping scales (`EDIT` in JAM or `LFO + ALGORITHM`) flashes every note of the new scale brightly across the 27 physical key LEDs and shows the exact scale note names on screen.
- **40 Curated Darkpop Patches (10 per Track — 100% Procedural Real-Time DSP @ 44.1 kHz)**:
  - **DRUM (10 Kits — kicks, snares, hi-hats & perc)**: `808 NOIR`, `GATED 84`, `TRAP HAT`, `VINYL SNAR`, `CYBER CRSH`, `SUB THUMP`, `NOIR CLAP`, `GOTH TOMS`, `DAWN POP`, `MINIMAL`.
  - **BASS (4 `[SUB]` + 6 `[BAS]`)**: `808 DEEP`, `VELVET SUB`, `DUSK SUB`, `HEARTBEAT`, `REESE SUB`, `DARK SAW`, `FM GROWL`, `ACID PLK`, `MOOG PLS`, `NOIR DONK`.
  - **CHRD (4 `[PAD]` + 3 `[SYN]` + 3 `[PLK]`)**: `VELVET PAD`, `DUSK FOG`, `DAWN STR`, `CHOIR FX`, `NEON KEYS`, `NOIR BRASS`, `POLY SAW`, `GLASS PLK`, `KALIMBA`, `RAIN DROP`.
  - **LEAD (4 `[LED]` + 3 `[SYN]` + 3 `[PLK]`)**: `NOIR SAW`, `CYBER FM`, `GHOST VOX`, `DAWN SINE`, `RETRO SQ`, `HYPER ARP`, `ACID LEAD`, `CRYSTAL BL`, `DARK HARP`, `NEON PLK`.
- **Stuck-Note Audio Fixes**: IRQ-locked voice state updates (`fm1_irq_off`/`fm1_irq_on`), per-physical-key track+MIDI ownership tracking, isolated `SEQ` vs `LIVE` vs `MIDI` voice owners, fixed `SEQ` preview note-off, automatic live-voice cleanup when all keys are released, and instant `HOME`-in-JAM **All Notes Off** panic.
- **100% Real FM-1 Printed Button Labels**: Every on-screen hint uses the exact buttons and knobs printed on the M-VAVE FM-1 (`SEL`, `SELECT`, `EDIT`, `HOME`, `PLAY`, `PRESETS`, `KNOB 1..4`) — zero nonexistent `ENC` labels.
- **Basic 3-Step Sequencer & Darkpop Tutorial (`GLO`)**: Hands-on quickstart (`1: 16-STEP BEAT`, `2: BASS & SCALE`, `3: SCULPT TONE`) using real FM-1 buttons (`SEL` or `SELECT` knob to step through).
- **Full New-Chip & Firmware Hub Hardware Compatibility**:
  - Supports **both** 1 MiB NOR flash chips: original **Puya P25Q80 (`0x856014`)** AND autumn 2026+ **UC25HQ80 (`0xB36014`)**.
  - Reports the detected flash JEDEC ID in the USB-MIDI `cmd 0x11` handshake reply (bytes 24–26) for The Firmware Hub.
  - Unique Firmware Hub identity: **`FM-1_7390120`** (`FM-1 Dusk & Dawn` USB-MIDI + class-compliant 44.1 kHz stereo USB Audio capture).
  - Bundles `felucca-bsp`'s RAM update loader (`ota.bin`) and full OTA entry so you can always update or return to stock V15/V16 over USB-MIDI.
  - Mitigates the AC79 (`pi32v2`) 64-bit multiply silicon erratum (`bsp/docs/CPU.md`) with automated disassembly auditing.

## Hardware Controls (Exact Printed FM-1 Panel)

| Printed Control | Function |
| --- | --- |
| **Boot Picker** | `OCT−` / `OCT+` or turn `SELECT` knob to choose **BEGINNER** or **ADVANCED**; press **`SEL`**, **`PLAY`**, or **`HOME`** to confirm |
| **HOME** | Switch to **JAM** play view; press **HOME again while in JAM** for instant **All Notes Off** panic |
| **SEQ** | Switch to **16-Step Sequencer** view (16 white keys = steps 1–16; first 4 black keys = Kick/Snare/Hat/Perc lanes) |
| **GLO** | Open the **3-Step Basic Sequencer Tutorial** (`SEL` button or `SELECT` knob steps lessons; `EDIT` toggles Beginner/Advanced) |
| **FX** | Toggle **MIX / FX** view (white keys 1–4 mute tracks; `KNOB 1..4` adjust Level, Delay FB, Tape Drive, Swing) |
| **PLAY** | Start / Stop 16-step sequencer |
| **REC** | Live-record notes into the sequencer (in JAM) or clear the active track/lane (in SEQ) |
| **SEL** | Cycle active track (`DRUM` -> `BASS` -> `CHRD` -> `LEAD`), or advance step in `GLO` Tutorial |
| **ENV** | Cycle through the **10 patches** on the active track |
| **LFO** | Toggle **Scale Lock** (defaults **OFF / Free Play**; turning ON snaps out-of-scale keys into the active scale) |
| **ARP** | Toggle **One-Finger Chords** (on `CHRD` track) or **Darkpop Arpeggiator** (`UP`, `DOWN`, `DARK` on melodic tracks) |
| **EDIT** | In JAM: swap the **7 Dusk & Dawn scales** & light their keys; in SEQ (DRUM): cycle drum lane; in MIX: cycle delay division (`1/8D`, `1/8`, `1/4`); in GLO: toggle Beginner/Advanced |
| **SAVE** | Save all 4 patterns, 40-patch picks, FX, Beginner/Advanced preference & tutorial stars to dual-bank CRC32 Flash (`0xFC000..0xFDFFF`) |
| **OCT− / OCT+** | Transpose keyboard octave (`−2..+2`). **Hold `OCT−` at power-on** for Safe USB Rescue; **hold `OCT−` + `OCT+` for 3s** for ROM UBOOT |
| **SELECT Knob** | Switch active track (JAM/SEQ/MIX), pick Beginner/Advanced at boot, or step lessons in GLO |
| **ALGORITHM Knob** | Adjust **BPM** (70–165 BPM), or hold `LFO` + turn `ALGORITHM` to browse all 7 scales |
| **PRESETS Knob** | Browse all **10 curated patches** on the active track (in JAM/MIX/GLO), or switch the **4 darkpop patterns** (`DUSK PULSE`, `NEON RAIN`, `DAWN LIFT`, `SHADOW`) in SEQ mode / while holding `SEQ` |
| **KNOB 1–4** | `CUTOFF`, `FM/RES`, `DECAY`, `DELAY` per active track |
| **MASTER Pot** | Smooth master output volume |

## Flash Storage & Data Compatibility

Dusk & Dawn stores its user data exclusively in flash sectors `0xFC000..0xFDFFF` (dual-bank ping-pong with magic `DND2`, version 2, and IEEE CRC32). It does **not** touch `0x97000..0xDFFFF` used by Felucca/SLOOP sample banks, nor the bootloader head `0x0000..0x3FFF`. Always back up your previous firmware's data before switching firmwares, and remember that returning to stock M-VAVE V15/V16 erases the entire flash.

## Building & Testing from Source (Linux x86_64)

```sh
# 1. Fetch JieLi pi32v2 Linux toolchain & verified AC79 SDK
mkdir -p ~/.jieli
curl -fL --retry 3 https://pkgman.jieliapp.com/s/linux-toolchain | tar -xJ -C ~/.jieli
ln -sfn "$(basename "$(ls -d ~/.jieli/jieli-linux-toolchains-* | sort | tail -1)")" ~/.jieli/toolchain
sh bsp/tools/get_sdk.sh ~/.jieli/ac79-sdk

# 2. Run ASan/UBSan host tests, render docs/card.png, build dusk-and-dawn-1.2.0.fwsc & verify Firmware Hub compliance
sh tests/run_tests.sh
```

Outputs in `build/`:
- `build/dusk-and-dawn-1.2.0.fwsc` — complete flashable FM-1 package (app + RAM update loader)
- `build/nocturne.bin` — raw XIP application binary
- `build/loader/ota.bin` — LZ4-compressed RAM update loader
- `build/dusk_and_dawn_demo.wav` — host-rendered stereo darkpop audio demo

## Installing & Returning to Stock

- **1-Click Web-MIDI Installer (Chrome / Edge)**: Open **[`https://xuneza.github.io/nocturne-fm1/`](https://xuneza.github.io/nocturne-fm1/)**, plug your FM-1 in over USB, click **Connect FM-1**, then click **Install to FM-1**.
- **Command-Line / Firmware Hub**: Install `dusk-and-dawn-1.2.0.fwsc` from [Releases](https://github.com/Xuneza/nocturne-fm1/releases) using [The Firmware Hub](https://thefirmwarehub.com/) or `python3 bsp/tools/fm1_install.py build/dusk-and-dawn-1.2.0.fwsc`.
- **Leave / Back to Official V15/V16**: Connect USB and install any other firmware or stock V15/V16 directly while Dusk & Dawn is running (it responds to the M-UPGRADE OTA protocol automatically), or hold **`OCT−`** while powering on to boot into Safe USB Rescue mode.

## Before Submitting to The Firmware Hub

Per [`https://thefirmwarehub.com/submit/`](https://thefirmwarehub.com/submit/):
1. Maker name is configured as **`Xuneza`** in [`fmhub.json`](fmhub.json) and USB manufacturer metadata.
2. Tagged releases (`v1.2.0`) automatically build and attach `dusk-and-dawn-1.2.0.fwsc`, `SHA256SUMS`, `LICENSES/Apache-2.0.txt`, and `NOTICE` with build provenance attestation.
3. **Test on a real M-VAVE FM-1**: install from stock V15 (or V16) and from another custom firmware, verify saving survives a power cycle, verify USB identity `FM-1_7390120`, and verify you can install another firmware back over it.
4. Submit the form on [thefirmwarehub.com/submit](https://thefirmwarehub.com/submit/), confirm your email link, and add the `"verify": "hub-..."` code to `fmhub.json`.

## Code Architecture Walkthrough

For a deep, beginner-friendly explanation of every file, DSP algorithm, anti-stuck-note IRQ design, music-theory LED engine, and hardware safety guard in this firmware, see **[`CODE_WALKTHROUGH.md`](CODE_WALKTHROUGH.md)**.

## License

Dusk & Dawn application code and `bsp/` (`felucca-bsp`) are licensed under **MPL-2.0** ([`LICENSE`](LICENSE)). Release `.fwsc` packages bundle three JieLi AC79 SDK files under **Apache-2.0** ([`LICENSES/Apache-2.0.txt`](LICENSES/Apache-2.0.txt)). See [`NOTICE`](NOTICE).
