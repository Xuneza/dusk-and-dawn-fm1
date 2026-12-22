# Dusk & Dawn (`v2.0.3` — *"The Hero Is Lost"*)

**Bittersweet Melancholy-Yet-Cheery Seed-Based Ambient Generative Synthesizer for the M-VAVE FM-1** (by **Xuneza**).

![Dusk & Dawn — The Hero Is Lost](docs/card.png)

> Unofficial community firmware built on [`hugelton/felucca-bsp`](https://github.com/hugelton/felucca-bsp) (MPL-2.0). Not affiliated with or endorsed by M-VAVE or JieLi. Install at your own risk — always back up existing projects/presets from your previous firmware first.

## Vision & Inspirations

Crafted as a poignant, endlessly customizable **seed-based ambient generative instrument** channeling the bittersweet magic of the *Majora's Mask* soundtrack—where bright, nostalgic music-box and harp melodies slowly deepen into heartbreaking melancholy as the smiling moon descends across 6 visible Dawn/Dusk phases. It synthesizes ideas from beloved ambient hardware & community FM-1 firmwares (`AMB-1`, `GR!MM`, `Sillon`, `Textura`, `Sonicware LIVEN Ambient Ø`, and `Mutable Instruments Marbles + Clouds + Rings`) into one cohesive 100% procedural FM-1 firmware:

- **Deterministic 6-Digit World Seeds (`#000000`–`#999999`)**: Every seed deterministically generates a complete musical & visual world — 4 coprime Brian-Eno tape loop lengths, sparse step gates, a Turing-Machine / Marbles pitch register, mountain peaks, ancient ruin silhouettes, and constellation stars. Roll a new seed with `ARP`, fine-dial an exact seed with `ALGORITHM` in `SEQ`, or gently `MUTATE` with `REC`!
- **12 Curated Realms** (keeping **`ABYSSAL SEA`** & **`HOLLOW WIND`**, alongside 10 melancholy-yet-cheery bittersweet worlds): `CLOCKWORK`, `STAR TOWER`, `HEALING SNG`, `ABYSSAL SEA`, `FAIRY FOUNT`, `AUTUMN MILL`, `HOLLOW WIND`, `OLD CARNVAL`, `LANTERN INN`, `DEKU GROVE`, `MISTY SHORE`, and `FINAL HOURS`.
- **4 Mixable Procedural Ambient Layers — 24 Real-Time DSP Engines (0 Samples)**:
  - **`DRON` (Foundation & Sub)**: `ABYSS SUB`, `REESE FOG`, `CATHEDRAL`, `BOWED IRON`, `VOID CHOIR` (dual-formant vowel morphing), `HOLLOW HRN` — tuned for silky, speaker-safe bass warmth with a 35 Hz sub-sonic protector.
  - **`SHAD` (3-Voice Stereo Pad / Ghost Choir)**: `GHOST VOX`, `DUSK PAD`, `CRYPT ORG`, `GLASS FOG`, `CELLO MIST`, `ASH BRASS`.
  - **`BELL` (3-Voice Music Box / Harp / Chimes / Rhodes)**: `RUIN BELL`, `GLASS HARP`, `MUSIC BOX`, `CRYPT PLK`, `IRON GONG`, `WARM RHODE`.
  - **`ATMO` (Real-Time Physical-Model World Environment)**: `COLD WIND`, `BLACK RAIN`, `DEEP RMBL`, `DYING FIRE`, `TAPE HISS`, `VOID PULSE`.
- **Vast Dual-Stage Abyssal FX Rack (128 KB `.pool` Audio Buffers)**:
  - **4-Line Hadamard Shimmer Cathedral Reverb** with Darkness damping, octave-up ghostly Shimmer, and **Infinite Freeze** (`EDIT + REC` or `FX` pad 1).
  - **Stereo Modulated Tape Echo** with analog Wow/Flutter, Tape Drive saturation, and **Master Tilt LP/HP Filter**.
  - **4 Live Performance FX Pads** on `FX` white keys 1–4: `FREEZE`, `DEEPLP`, `SHIM+`, `DROP` (momentary or latched via white key 5).
- **6-Phase Escalating Dawn/Dusk Cycle & Fixed-Track Looming Moon (30 FPS Pure 32-Bit Integer Math)**:
  - Progresses across **6 distinct visible phases** (`DAWN 1` → `DUSK 1` → `DAWN 2` → `DUSK 2` → `DAWN 3` → `DUSK 3`, 45 s per phase) with automatic Majora-style transition banners.
  - **Preset-Invariant Moon Position**: The smiling cratered moon stays strictly locked to the Day/Dusk cycle (`r = 11 → 32 px`, `y = 41 → 74`) and **never jumps when switching presets or seeds**.
  - **Escalating Musical Melancholy**: As the moon draws closer, tempos grow slightly slower and more solemn, harmonies shift from wistful-cheery `I–V–vi–IV` toward aching minor cadences, cathedral reverb and nostalgic tape wow deepen, and bright major 3rds/6ths/7ths soften into minor during the Final Day (while preserving `ABYSSAL SEA` & `HOLLOW WIND`'s signature scales). Hold **`SEL + EDIT`** in `WORLD` to step through all 6 phases on demand!
  - **4 Selectable Visual Themes** (`LANTERN`, `BLOODMOON`, `GHOSTMIST`, `MOSS RUIN`) and **4 Physical LED Presets** (`LANTERN`, `THEORY`, `NIGHT`, `STEALTH`).
- **Full New-Chip & Firmware Hub Compliance**:
  - Supports **both** 1 MiB NOR flash chips: original **Puya P25Q80 (`0x856014`)** AND autumn 2026+ **UC25HQ80 (`0xB36014`)**.
  - Reports the detected flash JEDEC ID in the USB-MIDI `cmd 0x11` handshake reply (bytes 24–26), unique identity **`FM-1_7390203`**, bundled RAM update loader (`ota.bin`), and AC79 `CPU.md` erratum auditing.

## Hardware Controls (Exact Printed FM-1 Panel)

| Printed Control | Function |
| --- | --- |
| **`HOME`** | **WORLD VIEW** — Living animated "Lost Hero" landscape + 6-Phase Dawn/Dusk Looming Moon + Seed + 4-layer meters + Macro Knobs (`DARK`, `TENSN`, `SPACE`, `DRIFT`). Press **`HOME` again while in WORLD** to reset all voices & unfreeze; hold **`SEL + EDIT`** to step forward 1 Dawn/Dusk phase (`DAWN 1` → `DUSK 1` → … → `DUSK 3`). |
| **`SEQ`** | **SEED LAB** — 6-digit `#SEED`, 4 unequal Brian-Eno tape loops (white keys 1–16 toggle step gates; `OCT−`/`OCT+` change loop length 3–16; `ALGORITHM` fine-dials Seed; `KNOB 1..4` = `DENS`, `DEJAVU`, `DRIFT`, `EVOLVE`). |
| **`ENV`** | **SOUND LAB** — Deep 2-page per-layer Voice Designer (press `ENV` or `EDIT` to flip `TONE` <-> `ENV/LFO`; turn `PRESETS` to browse all 6 engines per layer; `OCT−`/`OCT+` sets per-layer octave). |
| **`FX`** | **FX RACK** — 2-page Cathedral Shimmer Reverb & Tape Echo/Master Filter (`FX`/`EDIT` flips pages; white keys 1–4 = `FREEZE`, `DEEPLP`, `SHIM+`, `DROP`; white key 5 = Hold/Latch mode). |
| **`GLO`** | **CUSTOMIZE & MIXER** — 4-stem animated faders (white keys 1–4 mute, 5–8 solo, 9 auto-play); `KNOB 1..4` = `LEVEL`, `THEME` (4 skins), `LEDS` (4 LED modes), `ROOT` (12 keys); `EDIT` toggles Scale Lock. |
| **`PLAY`** | Start / Pause autonomous generative world (auto-plays gently from boot). |
| **`ARP`** | Roll a brand-new 6-digit **World Seed** (or hold **`SEL + ARP`** to toggle 1-Finger Chords). |
| **`REC`** | **Elastic Mutate** around current seed (or hold **`EDIT + REC`** for **Cathedral FREEZE**). |
| **`LFO`** | Toggle **Note / Drone Hold Latch** (holds live played notes/chords infinitely while you sculpt). |
| **`SEL` / `SELECT` Knob** | Cycle active layer (`DRON` -> `SHAD` -> `BELL` -> `ATMO`). |
| **`EDIT`** | Swap **9 Scales** (`MAJOR`, `NAT MINOR`, `LYDIAN`, `DORIAN`, `MIXOLYDN`, `PHRYG DOM`, `MAJ PENT`, `HIRAJOSHI`, `PHRYGIAN`) in WORLD/SEED, flip sub-page in `ENV`/`FX`, or hold **`SEL + EDIT`** in `WORLD` to step forward 1 Dawn/Dusk phase. |
| **`PRESETS` Knob** | Browse **12 Curated Realms** (moon stays fixed in its current Dawn/Dusk phase!) or browse 6 DSP engines per layer inside `ENV`. |
| **`ALGORITHM` Knob** | Adjust ambient **BPM** (`32..130`), fine-dial **Seed** in `SEQ`, or hold `EDIT` to browse scales. |
| **`SAVE`** | Save full customized World, Seed, all 4 layer engines, FX rack, Theme & LED mode to dual-bank CRC32 Flash (`0xFC000..0xFDFFF`, magic `DND3`). |
| **`OCT−` / `OCT+`** | Transpose live keyboard (`−2..+2`). **Hold `OCT−` at power-on** for Safe USB Rescue; **hold `OCT−` + `OCT+` 3s** for ROM UBOOT. |

## Installing & Returning to Stock

- **1-Click Web-MIDI Installer (Chrome / Edge)**: Open **[`https://xuneza.github.io/nocturne-fm1/`](https://xuneza.github.io/nocturne-fm1/)**, plug in your FM-1 over USB, click **Connect FM-1**, then **Install to FM-1**.
- **Command-Line / Firmware Hub**: Install `dusk-and-dawn-2.0.3.fwsc` from [Releases](https://github.com/Xuneza/nocturne-fm1/releases) using [The Firmware Hub](https://thefirmwarehub.com/) or `python3 bsp/tools/fm1_install.py build/dusk-and-dawn-2.0.3.fwsc`.
- **Return to Stock V15/V16**: Install official `FM-1.fwsc` directly over USB-MIDI while Dusk & Dawn is running, or hold **`OCT−`** at power-on for Safe USB Rescue mode.

## Code Architecture Walkthrough

See **[`CODE_WALKTHROUGH.md`](CODE_WALKTHROUGH.md)** for a complete explanation of the 24-engine DSP architecture, 4-line Hadamard shimmer reverb, seed-based generative brain, procedural Lost Hero landscape renderer, and Firmware Hub safety audits.

## License

Dusk & Dawn application code and `bsp/` (`felucca-bsp`) are licensed under **MPL-2.0** ([`LICENSE`](LICENSE)). Release `.fwsc` packages bundle three JieLi AC79 SDK files under **Apache-2.0** ([`LICENSES/Apache-2.0.txt`](LICENSES/Apache-2.0.txt)). See [`NOTICE`](NOTICE).
