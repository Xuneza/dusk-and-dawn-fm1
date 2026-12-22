# Dusk & Dawn (`v2.1.1`)

**Original Melancholic Dark Ambient Seed Synthesizer for the M-VAVE FM-1** (by **Xuneza**) — *nostalgic grief and quiet farewell beneath a cracked, weeping moon, a distant clock tower ticking toward midnight, and a weary hooded knight keeping vigil until dawn breaks anew.*

![Dusk & Dawn](docs/card.png)

> **▶ [Play Dusk & Dawn live in your browser](https://xuneza.github.io/dusk-and-dawn-fm1/)** (same C firmware compiled to WebAssembly — real 240×240 display, real 24-engine DSP, Time Speed control, computer keyboard & Web-MIDI support!) · **[Web-MIDI Flasher](https://xuneza.github.io/dusk-and-dawn-fm1/flash.html)** · **[Cheat Sheet](https://xuneza.github.io/dusk-and-dawn-fm1/cheatsheet.html)**
>
> Unofficial community firmware built on [`hugelton/felucca-bsp`](https://github.com/hugelton/felucca-bsp) (MPL-2.0). Not affiliated with or endorsed by M-VAVE or JieLi. **Back up your projects and presets before switching firmwares** — Dusk & Dawn saves its own dual-bank settings in flash (`0xFC000..0xFDFFF`, magic `DND3`) and does not read projects created by other firmwares.

## Original Sound & Vision

Every single sound in Dusk & Dawn—all **24 real-time synthesis engines, 12 curated realms, and procedural environmental textures**—is synthesized 100% from scratch in original fixed-point C code by **Xuneza**, with **zero external audio samples, ROMs, or third-party sound banks**.

- **Nostalgic Grief & Veiled Dark Ambience**: Rooted in the quiet ache of sorrow carrying fragile glimmers of remembered warmth — minor, Dorian, Hirajoshi, and Phrygian realms (`38–56 BPM`), somber cello-register `SHAD` pads, lingering chimes, zero busy arpeggios, and 12 curated original realms (`CLOCKWORK`, `STAR TOWER`, `WISTFUL SNG`, `ABYSSAL SEA`, `SPRING MIST`, `AUTUMN MILL`, `HOLLOW WIND`, `OLD CARNVAL`, `LANTERN INN`, `MOSSY GROVE`, `MISTY SHORE`, and `LAST BELLS`).
- **Deterministic 6-Digit World Seeds (`#000000`–`#999999`)**: Every seed deterministically generates 4 unequal coprime polyrhythmic loop lengths, editable step gates, a shift-register melodic memory, far mountain silhouettes, distant ruins, and constellation stars. Roll a new seed with `ARP`, fine-dial an exact seed with `ALGORITHM` in `SEQ`, or gently `MUTATE` with `REC`.
- **4 Mixable Procedural Layers — 24 Original DSP Engines (0 Samples)**:
  - **`DRON` (Foundation & Sub)**: `ABYSS SUB`, `REESE FOG`, `CATHEDRAL`, `BOWED IRON`, `VOID CHOIR` (dual-formant vowel morphing), `HOLLOW HRN` — tuned for silky, speaker-safe bass warmth with a 35 Hz sub-sonic protector.
  - **`SHAD` (3-Voice Stereo Pad / Ghost Choir)**: `GHOST VOX`, `DUSK PAD`, `CRYPT ORG`, `GLASS FOG`, `CELLO MIST`, `ASH BRASS`.
  - **`BELL` (3-Voice Chimes / Harp / Music Box / Tines)**: `RUIN BELL`, `GLASS HARP`, `MUSIC BOX`, `CRYPT PLK`, `IRON GONG`, `WARM TINES`.
  - **`ATMO` (Real-Time Physical-Model Environments)**: `COLD WIND`, `BLACK RAIN`, `DEEP RMBL`, `DYING FIRE`, `TAPE HISS`, `VOID PULSE`.
- **Polished Dual-Stage Spatial FX Rack (128 KB `.pool` Audio Buffers)**:
  - **Modulated 4-Line Hadamard Shimmer Cathedral Reverb** with 0.39 Hz quadrature chorus modulation (zero metallic comb ringing), Darkness damping, smooth triangle-crossfaded velvet LP Shimmer, wider stereo hall projection, and **Infinite Freeze** (`EDIT + REC` or `FX` pad 1).
  - **Smooth Linearly Interpolated Stereo Tape Echo** with zipper-free delay-time glide, analog Wow/Flutter, bass-cleaning feedback HP filter, Tape Drive saturation, and **Master Tilt LP/HP Filter**.
  - **4 Live Performance FX Pads** on `FX` white keys 1–4: `FREEZE`, `DEEPLP`, `SHIM+`, `DROP` (momentary or latched via white key 5).
- **7-Phase Escalating Cycle, Distant Clock Tower, Hooded Knight & Seamless Dawn Rebirth (30 FPS Pure 32-Bit Integer Math)**:
  - Progresses unhurriedly across **7 distinct visible phases** (`DAWN 1` → `DUSK 1` → `DAWN 2` → `DUSK 2` → `DAWN 3` → `DUSK 3` → **`THE FINAL HOUR`**, 2 minutes per phase by default = 14-minute full journey).
  - **Controllable Time Movement**: Adjust time freely across 5 speeds (`FROZEN`, `SLOW 4m`, `NORMAL 2m`, `SWIFT 40s`, `HASTE 10s`) via **`SEL + OCT−`/`OCT+`**, `GLO` white key 10, or the browser player's Time dropdown — or step phases on demand with **`SEL + EDIT`** in `WORLD`.
  - **Unique Looming Moon (Preset-Invariant Position)**: Anchored strictly at `mx = 134` (never shifts when switching presets or seeds!) with a ghostly tilted orbital crescent ring, 3D cratered stone, jagged fracture veins that glow smoldering crimson-amber on Day 3 & The Final Hour, and falling ember tears.
  - **Distant Clock Tower**: Rises on the far horizon (`x = 198`) with a lit golden dial whose live moving clock hand sweeps steadily toward midnight at `THE FINAL HOUR`, sending pulsing golden chime rings during the final culmination.
  - **Progressively Weary Hooded Knight**: Transforms across 4 visual stages as the days pass — tall & vigilant with greatsword strapped on back (Day 1) → hunched & leaning on planted sword with frayed cloak (Day 2) → wounded & kneeling on one knee (Day 3) → collapsed against the cliff rock beside the upright sword and guttering lantern (`THE FINAL HOUR`).
  - **Seamless Final Moment → Dawn of the First Day Rebirth**: During the closing moments of `THE FINAL HOUR`, the Clock Tower tolls midnight twice, the Moon's fractures flare white-gold, the cathedral shimmer blooms into pure harmonic radiance, and the canvas dissolves seamlessly into warm morning sunlight revealing a restored `DAWN OF THE FIRST DAY` while the lingering golden shimmer carries the opening sunrise chord.
  - **4 Selectable Visual Themes** (`LANTERN`, `BLOODMOON`, `GHOSTMIST`, `MOSS RUIN`) and **4 Physical LED Presets** (`LANTERN`, `THEORY`, `NIGHT`, `STEALTH`).
- **Full New-Chip & Firmware Hub Compliance**:
  - Supports **both** 1 MiB NOR flash chips: original **Puya P25Q80 (`0x856014`)** AND autumn 2026+ **UC25HQ80 (`0xB36014`)** in both the app and RAM update loader.
  - Reports the detected flash JEDEC ID in the USB-MIDI `cmd 0x11` handshake reply (bytes 24–26), unique identity **`FM-1_7390211`**, bundled Felucca RAM update loader (`ota.bin`), AC79 `CPU.md` erratum auditing, and GitHub-signed attestation via `zvenson/fm1-build@v1`.

## Hardware Controls (Exact Printed FM-1 Panel)

| Printed Control | Function |
| --- | --- |
| **`HOME`** | **WORLD VIEW** — Living landscape, 7-Phase Moon, Distant Clock Tower, Hooded Knight, Seed, 4-layer meters & Macro Knobs (`DARK`, `TENSN`, `SPACE`, `DRIFT`). Press **`HOME` again** to reset voices/unfreeze; **`SEL + EDIT`** steps phase; **`SEL + OCT−`/`OCT+`** adjusts Time Speed. |
| **`SEQ`** | **SEED LAB** — 6-digit `#SEED`, 4 unequal coprime polyrhythmic loops (white keys 1–16 toggle step gates; `OCT−`/`OCT+` change loop length 3–16; `ALGORITHM` fine-dials Seed; `KNOB 1..4` = `DENS`, `DEJAVU`, `DRIFT`, `EVOLVE`). |
| **`ENV`** | **SOUND LAB** — Deep 2-page per-layer Voice Designer (press `ENV` or `EDIT` to flip `TONE` ↔ `ENV/LFO`; turn `PRESETS` to browse all 6 engines per layer; `OCT−`/`OCT+` sets per-layer octave). |
| **`FX`** | **FX RACK** — 2-page Modulated Cathedral Shimmer Reverb & Smooth Tape Echo/Master Filter (`FX`/`EDIT` flips pages; white keys 1–4 = `FREEZE`, `DEEPLP`, `SHIM+`, `DROP`; white key 5 = Hold/Latch mode). |
| **`GLO`** | **CUSTOMIZE & MIXER** — 4-stem animated faders (white keys 1–4 mute, 5–8 solo, 9 auto-play, 10 Time Speed); `KNOB 1..4` = `LEVEL`, `THEME` (4 skins), `LEDS` (4 LED modes), `ROOT` (12 keys); `EDIT` toggles Scale Lock. |
| **`PLAY`** | Start / Pause autonomous generative world (auto-plays gently from boot). |
| **`ARP`** | Roll a brand-new 6-digit **World Seed** (or hold **`SEL + ARP`** to toggle 1-Finger Chords). |
| **`REC`** | **Elastic Mutate** around current seed (or hold **`EDIT + REC`** for **Cathedral FREEZE**). |
| **`LFO`** | Toggle **Note / Drone Hold Latch** (holds live played notes/chords infinitely while you sculpt). |
| **`SEL` / `SELECT` Knob** | Cycle active layer (`DRON` → `SHAD` → `BELL` → `ATMO`). |
| **`EDIT`** | Swap **9 Scales** (`MAJOR`, `NAT MINOR`, `LYDIAN`, `DORIAN`, `MIXOLYDN`, `PHRYG DOM`, `MAJ PENT`, `HIRAJOSHI`, `PHRYGIAN`) in WORLD/SEED, flip sub-page in `ENV`/`FX`, or hold **`SEL + EDIT`** in `WORLD` to step forward 1 phase. |
| **`PRESETS` Knob** | Browse **12 Curated Realms** (moon stays fixed in its current phase!) or browse 6 DSP engines per layer inside `ENV`. |
| **`ALGORITHM` Knob** | Adjust ambient **BPM** (`32..130`), fine-dial **Seed** in `SEQ`, or hold `EDIT` to browse scales. |
| **`SAVE`** | Save full customized World, Seed, all 4 layer engines, FX rack, Theme & LED mode to dual-bank CRC32 Flash (`0xFC000..0xFDFFF`, magic `DND3`). |
| **`OCT−` / `OCT+`** | Transpose live keyboard (`−2..+2`), or hold **`SEL + OCT−`/`OCT+`** in WORLD/GLO to slow, freeze, or accelerate Time. **Hold `OCT−` at power-on** for Safe USB Rescue; **hold `OCT−` + `OCT+` 3s** for ROM UBOOT. |

## Playing in Browser, Installing & Returning to Stock

- **Play in Browser (No Device Needed)**: Open **[`https://xuneza.github.io/dusk-and-dawn-fm1/`](https://xuneza.github.io/dusk-and-dawn-fm1/)** — compiles and runs the exact same C firmware via WebAssembly with live 44.1 kHz audio, pixel-accurate 240×240 display, Time Speed control, computer keyboard, and Web-MIDI support.
- **1-Click Web-MIDI Installer (Chrome / Edge)**: Open **[`https://xuneza.github.io/dusk-and-dawn-fm1/flash.html`](https://xuneza.github.io/dusk-and-dawn-fm1/flash.html)**, plug in your FM-1 over USB, click **Connect FM-1**, then **Install to FM-1**.
- **Command-Line / Firmware Hub**: Install `dusk-and-dawn-2.1.1.fwsc` from [Releases](https://github.com/Xuneza/dusk-and-dawn-fm1/releases) using [The Firmware Hub](https://thefirmwarehub.com/) or `python3 bsp/tools/fm1_install.py build/dusk-and-dawn-2.1.1.fwsc`.
- **Return to Stock V15/V16**: Install official `FM-1.fwsc` directly over USB-MIDI while Dusk & Dawn is running, or hold **`OCT−`** at power-on for Safe USB Rescue mode.

## Code Architecture Walkthrough

See **[`CODE_WALKTHROUGH.md`](CODE_WALKTHROUGH.md)** for a complete explanation of the 24-engine DSP architecture, modulated 4-line Hadamard shimmer reverb, seed-based generative brain, 7-phase Final Hour & Dawn rebirth renderer, WebAssembly browser build, and Firmware Hub safety audits.

## License

Dusk & Dawn application code and `bsp/` (`felucca-bsp`) are licensed under **MPL-2.0** ([`LICENSE`](LICENSE)). Release `.fwsc` packages bundle three JieLi AC79 SDK files under **Apache-2.0** ([`LICENSES/Apache-2.0.txt`](LICENSES/Apache-2.0.txt)). See [`NOTICE`](NOTICE).
