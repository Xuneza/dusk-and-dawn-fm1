# Dusk & Dawn (`v2.3.0`)

**Original Purely Generative Melancholic Seed Synth for the M-VAVE FM-1** (by **Xuneza**) — *bittersweet healing lullabies that carry fragile hope inside deep sorrow, sculpted by Seed DNA and key-seeded input beneath a cracked, weeping moon, a distant clock tower ticking toward midnight, and a weary hooded knight keeping vigil until dawn breaks anew.*

![Dusk & Dawn](docs/card.png)

> **▶ [Play Dusk & Dawn live in your browser](https://xuneza.github.io/dusk-and-dawn-fm1/)** (same C firmware compiled to WebAssembly — real 240×240 display, real 24-engine DSP, key-seeded DNA input, GLO instrument frequency knobs, Time Speed control & Web-MIDI support!) · **[Web-MIDI Flasher](https://xuneza.github.io/dusk-and-dawn-fm1/flash.html)** · **[Cheat Sheet](https://xuneza.github.io/dusk-and-dawn-fm1/cheatsheet.html)**
>
> Unofficial community firmware built on [`hugelton/felucca-bsp`](https://github.com/hugelton/felucca-bsp) (MPL-2.0). Not affiliated with or endorsed by M-VAVE or JieLi. **Back up your projects and presets before switching firmwares** — Dusk & Dawn saves its own dual-bank settings in flash (`0xFC000..0xFDFFF`, magic `DND4`) and does not read projects created by other firmwares.

## Original Sound & Vision

Every single sound in Dusk & Dawn—all **24 real-time synthesis engines, 12 themed worlds, and procedural environmental textures**—is synthesized 100% from scratch in original fixed-point C code by **Xuneza**, with **zero external audio samples, ROMs, or third-party sound banks**.

- **12 Rebuilt Bittersweet Healing-Lullaby Worlds**: Every selectable world has its own special musical theme, custom 8-step sighing lullaby contour, harmonic progression style, waltz/sway/vigil meter, and acoustic pairing — balancing tender fragile hope with aching grief: `HEAL LULLBY`, `MASKED GRIF`, `CLOCK VIGIL`, `CLAY ELEGY`, `RAIN REQUIM`, `SNOW LULLBY`, `SUNK CHORUS`, `EMBER VIGIL`, `WALTZ ASHES`, `CANYON HYMN`, `MOSS CRADLE`, and `PALE DAWN`.
- **Truly Generative Seed DNA & 27-Key Seed Input (Zero Live Play Over the World)**:
  - Pressing any of the 27 keys in `WORLD` or `SOUND` (or sending USB-MIDI notes) **does not play live notes over the synth**; instead each pressed key and melodic interval deterministically hashes into the 6-digit World Seed (`#000000`–`#999999`) and weaves its pitch & sighing neighbor directly into the lullaby motif memory (lower keys `F3–E4` gently pull harmonic root gravity).
  - Every 6-digit seed derives full audible **Seed DNA**: tempo offset (`−8..+10 BPM`), harmonic progression archetype (6 bittersweet progressions), meter (`3/4` waltz, `6/8` sway, `4/4` vigil, `5/4` drift), chord voicing style, octave register lean, coprime loop lengths, and per-layer cutoff/timbre/detune offsets — so every seed sounds genuinely different!
- **Dedicated Global Instrument Frequency Knobs (`GLO` Page 1)**: Press **`GLO`** to immediately put all four instrument frequency/activity controls (`DRON F`, `SHAD F`, `BELL F`, `ATMO F`, `0–100%`) directly under **`KNOB 1–4`** (or external USB-MIDI `CC 24–27`), with live animated faders and `WORLD`-screen readouts. Press `GLO` or `EDIT` again for Page 2 (`LEVEL`, `THEME`, `LEDS`, `ROOT`).
- **4 Mixable Procedural Layers — 24 Original DSP Engines (0 Samples)**:
  - **`DRON` (Mourning Foundations w/ Pitch Sigh & Dying-Pulse Flutter)**: `MOURN SUB`, `WORN ORGAN`, `GRIEF BOW` (bowed contrabass w/ rosin friction), `HOLLOW CHR`, `TOLL PEDAL`, `FADE BRASS` — tuned with a 35 Hz sub-sonic protector for clean speaker-safe bass.
  - **`SHAD` (3-Voice Bittersweet Harmony w/ Release Pitch Sag)**: `HEAL HYMN`, `WEEP STRNG`, `ASH CHOIR`, `REED LAMNT`, `GLASS VEIL`, `LAST BREAT`.
  - **`BELL` (3-Voice Fragile Lullaby & Elegy Leads)**: `LULL BOX` (winding antique music box), `CLAY FLUTE` (breathy ceramic vessel flute), `FELT PIANO`, `TIN HARP`, `TOLL BELL` (2.43× minor-third bronze partial), `TEAR CHIME`.
  - **`ATMO` (Living Evolving Environments — 0 Samples)**: `COLD WIND`, `BLACK RAIN`, `DEEP RMBL`, `DYING FIRE`, `TAPE HISS`, `VOID PULSE` — driven by dual incommensurate weather squall LFOs (`~11 s` & `~18 s`) and the 7-phase storm arc so wind gusts sweep stereo & whistle, rain builds into squalls and eases to drizzle, thunder rolls, embers flare & sputter, tape ages, and sonar tracks the active root key.
- **Dramatic 7-Phase Evolution, 4-Act Living Arrangement & Final Hour Countdown Elegy**:
  - **Continuous Within-Phase Evolution**: A 4-Act arrangement engine dynamically spotlights and recedes each layer (`DRON`/`SHAD`/`BELL`/`ATMO`), modulates into a harmonic B-section bridge (`iv`/`bVI`), swells delay feedback & reverb space, and develops melodies across a 4-bar phrase form (Statement → Hopeful Answer → Weeping Inversion → Hollow Cadence).
  - **7 Distinct Chapters (`DAWN 1` → `DUSK 3` → `THE FINAL HOUR`)**: Each phase transforms chord progressions, layer mix balance, register, tempo (`108% → 70% → 82%`), filter darkness, pitch sag, and weather intensity — introducing chromatic half-step weeping tears and minor-darkened harmonies on Day 3.
  - **`THE FINAL HOUR` 16-Step Countdown Elegy**: Transforms into a two-verse tragic farewell — Verse A inevitable descending lament bass (`i → bVII → bVI → v`) and Verse B soaring octave-6 reach & collapse (`iv → bVI → bII → v`) over rhythmic clockwork ticks and surging storm ambience — culminating in two Clock Tower midnight tolls and a blinding white-gold shimmer dissolve back into **`DAWN OF THE FIRST DAY`**.
  - **Controllable Time Movement**: Adjust time across 5 speeds (`FROZEN`, `SLOW 4m`, `NORMAL 2m`, `SWIFT 40s`, `HASTE 10s`) via **`SEL + OCT−`/`OCT+`**, `GLO` white key 10, or the browser Time dropdown — or step phases on demand with **`SEL + EDIT`** in `WORLD`.
  - **Living 30 FPS Visual Canvas**: Preset-invariant looming cracked & weeping Moon (`mx = 134`), Distant Clock Tower (`x = 198`) with live sweeping clock hand, 4-stage progressively exhausted Hooded Knight, 4 Visual Themes (`LANTERN`, `BLOODMOON`, `GHOSTMIST`, `MOSS RUIN`), and 4 LED Presets (`LANTERN`, `THEORY`, `NIGHT`, `STEALTH`).
- **Polished Dual-Stage Spatial FX Rack (128 KB `.pool` Audio Buffers)**:
  - **Modulated 4-Line Hadamard Shimmer Cathedral Reverb** with quadrature chorus modulation, Darkness damping, velvet LP Shimmer, and **Infinite Freeze** (`EDIT + REC` or `FX` pad 1).
  - **Smooth Linearly Interpolated Stereo Tape Echo** with zipper-free delay-time glide, analog Wow/Flutter, bass-cleaning feedback HP filter, Tape Drive saturation, and **Master Tilt LP/HP Filter**.
- **Full New-Chip & Firmware Hub Compliance**:
  - Supports **both** 1 MiB NOR flash chips: original **Puya P25Q80 (`0x856014`)** AND autumn 2026+ **UC25HQ80 (`0xB36014`)** in both the app and RAM update loader.
  - Reports the detected flash JEDEC ID in the USB-MIDI `cmd 0x11` handshake reply (bytes 24–26), unique identity **`FM-1_7390230`**, bundled Felucca RAM update loader (`ota.bin`), AC79 `CPU.md` erratum auditing, and GitHub-signed attestation via `zvenson/fm1-build@v1`.

## Hardware Controls (Exact Printed FM-1 Panel)

| Printed Control | Function |
| --- | --- |
| **`27 Keys` / `USB-MIDI`** | **SEED INPUT** — In `WORLD` & `SOUND`, keys never play live notes over the synth; each pressed key hashes into the 6-digit Seed DNA and weaves its pitch & sigh into the lullaby motif memory (low keys `F3–E4` pull harmonic root). |
| **`HOME`** | **WORLD VIEW** — Living landscape, 7-Phase Moon, Distant Clock Tower, Hooded Knight, Seed, 4-layer meters w/ live frequency readouts & Macro Knobs (`DARK`, `TENSN`, `SPACE`, `DRIFT`). Press **`HOME` again** to reset voices/unfreeze; **`SEL + EDIT`** steps phase; **`SEL + OCT−`/`OCT+`** adjusts Time Speed. |
| **`GLO`** | **GLOBAL INSTRUMENT FREQ & MIX (2 Pages)** — **Page 1/2 (default)**: `KNOB 1–4` directly control `DRON F`, `SHAD F`, `BELL F`, `ATMO F` (`0–100%`). Press **`GLO`** or **`EDIT`** for **Page 2/2**: `LEVEL`, `THEME` (4 skins), `LEDS` (4 modes), `ROOT` (12 keys). White keys 1–4 mute, 5–8 solo, 9 auto-play, 10 Time Speed; **`SEL + EDIT`** toggles Seed Snap. |
| **`SEQ`** | **SEED LAB** — 6-digit `#SEED`, 4 meter-aware coprime polyrhythmic loops (white keys 1–16 toggle step gates; `OCT−`/`OCT+` change loop length 3–16; `ALGORITHM` fine-dials Seed & live DNA; `KNOB 1..4` = `DENS`, `DEJAVU`, `DRIFT`, `EVOLVE`). |
| **`ENV`** | **SOUND LAB** — Deep 2-page per-layer Voice Designer (press `ENV` or `EDIT` to flip `TONE` ↔ `ENV/LFO`; turn `PRESETS` to browse all 6 engines per layer; `OCT−`/`OCT+` sets per-layer octave). |
| **`FX`** | **FX RACK** — 2-page Modulated Cathedral Shimmer Reverb & Smooth Tape Echo/Master Filter (`FX`/`EDIT` flips pages; white keys 1–4 = `FREEZE`, `DEEPLP`, `SHIM+`, `DROP`; white key 5 = Hold/Latch mode). |
| **`PLAY`** | Start / Pause autonomous generative world (auto-plays gently from boot). |
| **`ARP`** | Roll a brand-new 6-digit **World Seed** with full DNA divergence (or hold **`SEL + ARP`** to restore the active World's signature seed). |
| **`REC`** | **Elastic Mutate** around current seed (or hold **`EDIT + REC`** for **Cathedral FREEZE**). |
| **`LFO`** | Toggle **Motif Lock** (freezes the current lullaby motif so your favorite key-seeded phrase repeats without drifting). |
| **`SEL` / `SELECT` Knob** | Cycle active layer (`DRON` → `SHAD` → `BELL` → `ATMO`). |
| **`EDIT`** | Swap **9 Scales** in `WORLD`/`SEED`, flip sub-page in `ENV`/`FX`/`GLO`, or hold **`SEL + EDIT`** in `WORLD` to step forward 1 phase. |
| **`PRESETS` Knob** | Browse **12 Bittersweet Lullaby Worlds** (moon stays fixed in its current phase!) or browse 6 DSP engines per layer inside `ENV`. |
| **`ALGORITHM` Knob** | Adjust ambient **BPM** (`32..130`), fine-dial **Seed** in `SEQ`, or hold `EDIT` to browse scales. |
| **`SAVE`** | Save full customized World, Seed, per-layer Instrument Frequencies, all 4 layer engines, FX rack, Theme & LED mode to dual-bank CRC32 Flash (`0xFC000..0xFDFFF`, magic `DND4`). |
| **`OCT−` / `OCT+`** | Shift Seed Input register (`−2..+2`), or hold **`SEL + OCT−`/`OCT+`** in WORLD/GLO to slow, freeze, or accelerate Time. **Hold `OCT−` at power-on** for Safe USB Rescue; **hold `OCT−` + `OCT+` 3s** for ROM UBOOT. |

## Playing in Browser, Installing & Returning to Stock

- **Play in Browser (No Device Needed)**: Open **[`https://xuneza.github.io/dusk-and-dawn-fm1/`](https://xuneza.github.io/dusk-and-dawn-fm1/)** — compiles and runs the exact same C firmware via WebAssembly with live 44.1 kHz audio, pixel-accurate 240×240 display, key-seeded input, GLO instrument frequency knobs, Time Speed control, and Web-MIDI support.
- **1-Click Web-MIDI Installer (Chrome / Edge)**: Open **[`https://xuneza.github.io/dusk-and-dawn-fm1/flash.html`](https://xuneza.github.io/dusk-and-dawn-fm1/flash.html)**, plug in your FM-1 over USB, click **Connect FM-1**, then **Install to FM-1**.
- **Command-Line / Firmware Hub**: Install `dusk-and-dawn-2.3.0.fwsc` from [Releases](https://github.com/Xuneza/dusk-and-dawn-fm1/releases) using [The Firmware Hub](https://thefirmwarehub.com/) or `python3 bsp/tools/fm1_install.py build/dusk-and-dawn-2.3.0.fwsc`.
- **Return to Stock V15/V16**: Install official `FM-1.fwsc` directly over USB-MIDI while Dusk & Dawn is running, or hold **`OCT−`** at power-on for Safe USB Rescue mode.

## Code Architecture Walkthrough

See **[`CODE_WALKTHROUGH.md`](CODE_WALKTHROUGH.md)** for a complete explanation of the 24-engine DSP architecture, Seed DNA & key-seeded generative brain, Global Instrument Frequency controls, Final Hour Countdown Elegy & Dawn rebirth renderer, WebAssembly browser build, and Firmware Hub safety audits.

## License

Dusk & Dawn application code and `bsp/` (`felucca-bsp`) are licensed under **MPL-2.0** ([`LICENSE`](LICENSE)). Release `.fwsc` packages bundle three JieLi AC79 SDK files under **Apache-2.0** ([`LICENSES/Apache-2.0.txt`](LICENSES/Apache-2.0.txt)). See [`NOTICE`](NOTICE).
