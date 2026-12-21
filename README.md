# NOCTURNE-1

**Darkpop 4-Track Groovebox, 16-Step Sequencer & Interactive Hardware Coach for the M-VAVE FM-1.**

![NOCTURNE-1 Screen Capture](docs/card.png)

> Unofficial community firmware built on [`hugelton/felucca-bsp`](https://github.com/hugelton/felucca-bsp) (MPL-2.0). Not affiliated with or endorsed by M-VAVE or JieLi. Install at your own risk — always back up existing projects/presets from your previous firmware first.

## Highlights

- **4-Track Darkpop Sound Engine (100% Procedural Real-Time DSP @ 44.1 kHz)**
  - **DRUM**: 4-voice kit (Sub 808/909 Kick, Gated 80s Darkpop Snare, Metallic Crisp Hat, Resonant FM Perc) — 4 curated kits (`808 NOIR`, `GATE 84`, `CLUB SUB`, `MINIMAL`).
  - **BASS**: Mono detuned Reese / Sub-Saw FM bass with portamento glide and 2-pole oversampled State Variable Filter (`REESE SUB`, `DARK SAW`, `NIGHT 808`, `FM GROWL`).
  - **CHRD**: 3-voice stereo-spread Velvet Pad / Glass Pluck / Neon Keys / Noir Brass with optional **One-Finger Darkpop Chord Assist**.
  - **LEAD**: 2-voice Noir FM Lead / Crystal Bell with vibrato LFO and built-in **Darkpop Arpeggiator** (`UP`, `DOWN`, `DARK`).
  - **Stereo Dark FX Bus**: Tempo-synced ping-pong low-pass tape delay (`1/8D`, `1/8`, `1/4`) + warm cubic analog saturation.
- **16-Step Sequencer Built Around the FM-1's 16 White Keys**
  - In **SEQ** mode, the FM-1's 16 physical white keys (`F3..G5`) map 1-to-1 to Steps 1–16 with live playhead and beat-marker LEDs.
  - Ships with **4 ready-to-jam darkpop factory grooves**: `MIDNIGHT` (112 BPM, Cm), `NEON RAIN` (100 BPM, Am), `VELVET` (122 BPM, D Dorian), and `SHADOW` (92 BPM, F Harmonic Minor).
- **Interactive 6-Lesson Hardware Coach (`GLO` button)**
  - Teaches real groovebox & keyboard skills using the FM-1's **41 physical LEDs** and **240×240 IPS screen**:
    1. **1: BEAT GRID** — Build a darkpop kick & snare groove on the 16-step white-key grid.
    2. **2: DARK SCALE** — Walk C Natural Minor (`b3` Eb & `b6` Ab) with lit key LEDs and scale degrees.
    3. **3: POP CHORDS** — Play the iconic darkpop `i – VI – III – VII` (`Cm → Ab → Eb → Bb`) chord progression.
    4. **4: SUB GROOVE** — Lock a pulsing Reese sub bassline to a live drum beat.
    5. **5: SYNTH LAB** — Hands-on Cutoff, FM/Resonance, Decay, and Dark Delay sound sculpting with Knobs 1–4.
    6. **6: NOIR ECHO** — Call-and-response darkpop solo game with streak scoring and 1–3 star ratings saved to Flash!
- **Full New-Chip & Firmware Hub Hardware Compatibility**
  - Supports **both** 1 MiB NOR flash chips: original **Puya P25Q80 (`0x856014`)** AND autumn 2026+ **UC25HQ80 (`0xB36014`)**.
  - Reports the detected flash JEDEC ID in the USB-MIDI `cmd 0x11` handshake reply (bytes 24–26) for The Firmware Hub.
  - Unique Firmware Hub identity: **`FM-1_7390100`** (`FM-1 NOCTURNE` USB-MIDI + class-compliant 44.1 kHz stereo USB Audio capture).
  - Bundles `felucca-bsp`'s RAM update loader (`ota.bin`) and full OTA entry so you can always update or return to stock V15/V16 over USB-MIDI.
  - Mitigates the AC79 (`pi32v2`) 64-bit multiply silicon erratum (`bsp/docs/CPU.md`) with automated disassembly auditing.

## Hardware Controls

| Control | Function |
| --- | --- |
| **HOME** | Switch to **JAM** play view (27-key darkpop keyboard with scale-lit LEDs) |
| **SEQ** | Switch to **16-Step Sequencer** view (16 white keys = steps 1–16; first 4 black keys = drum lanes) |
| **GLO** | Switch to **COACH** interactive 6-lesson mode (turn `SELECT` encoder to pick lessons 1–6) |
| **FX** | Toggle **MIX / FX** view (white keys 1–4 mute tracks; Knobs 1–4 adjust Level, Delay FB, Tape Drive, Swing) |
| **PLAY** | Start / Stop 16-step sequencer |
| **REC** | Live-record notes into the sequencer (in JAM) or clear active track (in SEQ) |
| **SEL** | Cycle active track (`DRUM` → `BASS` → `CHRD` → `LEAD`) |
| **ENV** | Cycle 4 curated darkpop presets on the active track |
| **LFO** | Toggle **Scale Lock** (`ON` snaps every key into the active darkpop scale; hold `LFO` + turn `ALGORITHM` to change scale) |
| **ARP** | Toggle **One-Finger Chords** (on CHRD track) or **Darkpop Arpeggiator** (on LEAD track) |
| **EDIT** | Cycle drum lane (`KICK`/`SNAR`/`HAT`/`PERC`) or delay division (`1/8D`, `1/8`, `1/4`) |
| **SAVE** | Save all 4 patterns, sound tweaks, FX & Coach stars to dual-bank CRC32 Flash (`0xFC000..0xFDFFF`) |
| **OCT− / OCT+** | Transpose keyboard octave (`−2..+2`). **Hold `OCT−` at power-on** for Safe USB Rescue; **hold `OCT−` + `OCT+` for 3s** for ROM UBOOT |
| **SELECT Enc** | Switch track (JAM/SEQ/MIX) or switch lesson 1–6 (COACH) |
| **ALGORITHM Enc** | Adjust **BPM** (70–165 BPM), or hold `LFO` to change Darkpop Scale |
| **PRESETS Enc** | Switch pattern slot (`MIDNIGHT`, `NEON RAIN`, `VELVET`, `SHADOW`) |
| **KNOB 1–4** | `CUTOFF`, `FM/RES`, `DECAY`, `DELAY` (per active track) |
| **MASTER Pot** | Smooth master output volume |

## Flash Storage & Data Compatibility

NOCTURNE-1 stores its user data exclusively in flash sectors `0xFC000..0xFDFFF` (dual-bank ping-pong with magic `NCT1` and IEEE CRC32). It does **not** touch `0x97000..0xDFFFF` used by Felucca/SLOOP sample banks, nor the bootloader head `0x0000..0x3FFF`. Always back up your previous firmware's data before switching firmwares, and remember that returning to stock M-VAVE V15/V16 erases the entire flash.

## Building & Testing from Source (Linux x86_64)

```sh
# 1. Fetch JieLi pi32v2 Linux toolchain & verified AC79 SDK
mkdir -p ~/.jieli
curl -fL --retry 3 https://pkgman.jieliapp.com/s/linux-toolchain | tar -xJ -C ~/.jieli
ln -sfn "$(basename "$(ls -d ~/.jieli/jieli-linux-toolchains-* | sort | tail -1)")" ~/.jieli/toolchain
sh bsp/tools/get_sdk.sh ~/.jieli/ac79-sdk

# 2. Run ASan/UBSan host tests, render docs/card.png, build nocturne-1.0.0.fwsc & verify Firmware Hub compliance
sh tests/run_tests.sh
```

Outputs in `build/`:
- `build/nocturne-1.0.0.fwsc` — complete flashable FM-1 package (app + RAM update loader)
- `build/nocturne.bin` — raw XIP application binary
- `build/loader/ota.bin` — LZ4-compressed RAM update loader
- `build/nocturne_demo.wav` — host-rendered stereo darkpop audio demo

## Installing & Returning to Stock

- **1-Click Web-MIDI Installer (Chrome / Edge)**: Open **[`https://xuneza.github.io/nocturne-fm1/`](https://xuneza.github.io/nocturne-fm1/)**, plug your FM-1 in over USB, click **Connect FM-1**, then click **Install to FM-1**.
- **Command-Line / Firmware Hub**: Install `nocturne-1.0.0.fwsc` from [Releases](https://github.com/Xuneza/nocturne-fm1/releases) using [The Firmware Hub](https://thefirmwarehub.com/) or `python3 bsp/tools/fm1_install.py build/nocturne-1.0.0.fwsc`.
- **Leave / Back to Official V15/V16**: Connect USB and install any other firmware or stock V15/V16 directly while NOCTURNE-1 is running (it responds to the M-UPGRADE OTA protocol automatically), or hold **`OCT−`** while powering on to boot into Safe USB Rescue mode.

## Before Submitting to The Firmware Hub

Per [`https://thefirmwarehub.com/submit/`](https://thefirmwarehub.com/submit/):
1. Maker name is configured as **`Xuneza`** in [`fmhub.json`](fmhub.json) and USB manufacturer metadata.
2. Push this repository to GitHub and create a tagged release (`git tag v1.0.0 && git push origin v1.0.0`) so GitHub Actions builds and attaches `nocturne-1.0.0.fwsc`.
3. **Test on a real M-VAVE FM-1**: install from stock V15 (or V16) and from another custom firmware, verify saving survives a power cycle, verify USB identity `FM-1_7390100`, and verify you can install another firmware back over it.
4. Submit the form on [thefirmwarehub.com/submit](https://thefirmwarehub.com/submit/), confirm your email link, and add the `"verify": "hub-..."` code to `fmhub.json`.

## Code Architecture Walkthrough

For a deep, beginner-friendly explanation of every file, DSP algorithm, hardware register contract, and safety guard in this firmware, see **[`CODE_WALKTHROUGH.md`](CODE_WALKTHROUGH.md)**.

## License

NOCTURNE-1 application code and `bsp/` (`felucca-bsp`) are licensed under **MPL-2.0** ([`LICENSE`](LICENSE)). Release `.fwsc` packages bundle three JieLi AC79 SDK files under **Apache-2.0** ([`LICENSES/Apache-2.0.txt`](LICENSES/Apache-2.0.txt)). See [`NOTICE`](NOTICE).
