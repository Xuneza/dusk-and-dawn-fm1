# Dusk & Dawn (`v0.6.1`)

**A purely generative melancholic lullaby instrument for the M-VAVE FM-1** (by **Xuneza**) — *fragile hope woven through quiet sorrow, sculpted by 6-digit World Seeds and key-seeded input as a weary young hero in a traveler's tunic journeys from sunlit fields through western swamps and northern volcanic peaks to a quiet graveyard beneath a sad, blood-weeping moon and an always-visible clock tower.*

![The three-day journey of Dusk & Dawn — Dawn, Noon and Dusk across the fields, swamp and volcano, ending at the graveyard in the Final Hour](docs/screens/journey.png)

### The Journey

| Fields outside the Clock Tower | | |
| :---: | :---: | :---: |
| ![Dawn of the First Day](docs/screens/00_dawn1.png) | ![Noon of the First Day](docs/screens/01_noon1.png) | ![Dusk of the First Day](docs/screens/02_dusk1.png) |
| **DAWN 1**: the hero wakes by the campfire | **NOON 1**: walking upright, the fields roll past | **DUSK 1**: camping at the edge of the swamp |
| **The Western Swamp** | | |
| ![Dawn of the Second Day](docs/screens/03_dawn2.png) | ![Noon of the Second Day](docs/screens/04_noon2.png) | ![Dusk of the Second Day](docs/screens/05_dusk2.png) |
| **DAWN 2**: tired, the fire burning low | **NOON 2**: hunched over, the lantern lowered | **DUSK 2**: beneath the smoking volcano |
| **The Northern Mountains & Volcano** | | |
| ![Dawn of the Final Day](docs/screens/06_dawn3.png) | ![Noon of the Final Day](docs/screens/07_noon3.png) | ![Dusk of the Final Day](docs/screens/08_dusk3.png) |
| **DAWN 3**: the blood rain begins | **NOON 3**: limping on with the sword as a cane | **DUSK 3**: kneeling in prayer at the grave |
| **The Graveyard outside the Clock Tower** | | |
| ![The Final Hour](docs/screens/09_final_hour.png) | ![Boot screen](docs/screens/splash.png) | ![Sound page](docs/screens/sound.png) |
| **THE FINAL HOUR**: lying on the grave, giving up | Boot screen | The `SOUND` page |

> **▶ [Play Dusk & Dawn in Your Browser](https://xuneza.github.io/dusk-and-dawn-fm1/)** · **[Web-MIDI Flasher](https://xuneza.github.io/dusk-and-dawn-fm1/flash.html)** · **[Printable Cheat Sheet](https://xuneza.github.io/dusk-and-dawn-fm1/cheatsheet.html)**
>
> Unofficial community firmware for the M-VAVE FM-1. Not affiliated with or endorsed by M-VAVE. **Back up your projects and presets before switching firmwares** — Dusk & Dawn saves its own customized worlds to onboard memory and does not read projects created by other firmwares.

## What Dusk & Dawn Is

Every sound in Dusk & Dawn — all **24 original instruments, 12 bittersweet worlds, and living environmental textures** — is an original creation crafted from scratch by **Xuneza**, with no external audio samples or third-party sound banks.

- **12 Bittersweet Lullaby Worlds**: Each selectable world carries its own melancholic theme, signature lullaby contour, harmonic movement, waltz or vigil rhythm, and acoustic pairing — balancing tender fragile hope with quiet grief: `HEAL LULLBY`, `MASKED GRIF`, `CLOCK VIGIL`, `CLAY ELEGY`, `RAIN REQUIM`, `SNOW LULLBY`, `SUNK CHORUS`, `EMBER VIGIL`, `WALTZ ASHES`, `CANYON HYMN`, `MOSS CRADLE`, and `PALE DAWN`.
- **Harmonic Unity — Fully Customizable, Always Musical**: Every knob, world, scale, voice, and frequency control stays completely open to sculpt, while an internal harmonic conductor keeps bass foundations, harmony swells, and fragile lead phrases locked together in clean breathing phrases so your world evolves naturally without turning jumbled or muddy.
- **Key-Seeded Generative Worlds (No Playing Over the Synth)**:
  - Pressing any of the 27 keys in `WORLD` or `SOUND` (or sending MIDI notes) **never plays live notes over the composition**. Instead, every key and interval reshapes the living 6-digit World Seed (`#000000`–`#999999`) and weaves its note into the lullaby memory (lower keys `F3–E4` gently pull the musical root).
  - Every 6-digit seed reshapes tempo, chord progression, waltz/vigil meter, voicing, register, rhythm, and tonal character so each seed feels like its own distinct place.
- **4 Mixable Layers — 24 Original Voices**:
  - **`DRON` (Mourning Foundations)**: `Mourn Sub`, `Worn Organ`, `Grief Bow`, `Hollow Chr`, `Toll Pedal`, `Fade Brass`.
  - **`SHAD` (Bittersweet Harmony Swells)**: `Heal Hymn`, `Weep Strng`, `Ash Choir`, `Reed Lamnt`, `Glass Veil`, `Last Breat`.
  - **`BELL` (Fragile Acoustic & Modal Leads)**: `Lull Box`, `Clay Flute`, `Felt Piano`, `Bowed Glas`, `Cath Toll`, `Weep Lute`.
  - **`ATMO` (Gentle Evolving Weather & Ambience)**: `Cold Wind`, `Black Rain`, `Deep Rmbl`, `Dying Fire`, `Tape Hiss`, `Void Pulse` — breathing softly beneath the music across high noon, twilight campfires, and crimson storms.
- **The 10-Phase Journey Across 4 Biomes (Dawn → Noon → Dusk → The Final Hour)**:
  - **Fields outside the Clock Tower (`DAWN 1` → `NOON 1`)**: Warm sunlit morning by the campfire, then bright high noon as the hero walks upright carrying their glowing lantern westward while the fields, fences, and clouds roll gently past.
  - **The Western Swamp (`DUSK 1` → `DAWN 2` → `NOON 2`)**: Gnarled mossy swamp trees and glowing fireflies around a twilight campfire; visibly more weary by morning as the hero marches hunched northward through the rolling swamp with a lowered lantern.
  - **The Northern Mountains & Volcano (`DUSK 2` → `DAWN 3` → `NOON 3`)**: Craggy peaks beneath a smoking volcanic caldera; exhausted at the dying campfire as diagonal crimson blood rain begins, then limping slowly with their sword as a cane as the rocky trail crawls by.
  - **The Graveyard outside the Clock Tower (`DUSK 3` → `THE FINAL HOUR`)**: Beneath pouring blood rain, the always-visible weeping moon, and the looming clock tower, the hero kneels in prayer at a carved grave during `DUSK 3` and lies down upon it giving up during **`THE FINAL HOUR`** — culminating in midnight chimes and a white-gold sunrise dissolve back into **`DAWN OF THE FIRST DAY`**.
  - **Control the Flow of Time**: Freeze, slow down, or speed up time across 5 speeds (`FROZEN`, `SLOW 4m`, `NORMAL 2m`, `SWIFT 40s`, `HASTE 10s`), or step directly to the next phase whenever you wish.
- **Cathedral Space & Analog Tape Atmosphere**:
  - Luminous modulated cathedral shimmer reverb with **Infinite Freeze**, warm stereo tape echo with analog drift, and a master tilt filter.
- **Works on All M-VAVE FM-1 Hardware Revisions**:
  - Compatible with both original and newer FM-1 onboard flash chips, with built-in safe USB rescue and one-click return to stock firmware.

## How to Use Dusk & Dawn (FM-1 Panel Controls)

| Printed Control | What It Does |
| --- | --- |
| **`27 Keys` / `USB-MIDI`** | **Seed Input** — In `WORLD` and `SOUND`, pressing keys reshapes the 6-digit World Seed and weaves notes into the lullaby memory (lower keys `F3–E4` pull the musical root). Keys never play dry notes over the generative music. |
| **`HOME`** | **World View** — Watch the weeping moon, always-visible clock tower, 4 biomes, campfires, the tunic-clad hero's journey, live seed, layer meters, and macro sculpting knobs (`DARK`, `TENSN`, `SPACE`, `DRIFT`). Press **`HOME` again** to reset voices and release Freeze. |
| **`GLO`** | **Global Instrument Frequency & Mix (2 Pages)** — **Page 1/2 (default)**: `KNOB 1–4` directly control how often each layer enters (`DRON F`, `SHAD F`, `BELL F`, `ATMO F`, `0–100%`). Press **`GLO`** or **`EDIT`** for **Page 2/2**: `LEVEL`, `THEME` (4 visual palettes), `LEDS` (4 LED modes), and `ROOT` (12 keys). White keys 1–4 mute layers, 5–8 solo layers, 9 toggles auto-play, 10 cycles Time Speed. |
| **`SEQ`** | **Seed Lab** — Inspect and sculpt the 6-digit `#SEED` and 4 rhythm loops. White keys 1–16 toggle step triggers; `OCT−`/`OCT+` change loop length (`3–16`); `ALGORITHM` dials the exact Seed; `KNOB 1–4` sculpt `DENS`, `DEJAVU`, `DRIFT`, and `EVOLVE`. |
| **`ENV`** | **Sound Lab** — Shape every layer's voice across 2 pages (press `ENV` or `EDIT` to flip `TONE` ↔ `ENV/LFO`; turn `PRESETS` to browse all 6 instruments on the active layer; `OCT−`/`OCT+` shifts layer octave). |
| **`FX`** | **FX Rack** — Shape Cathedral Shimmer Reverb and Tape Echo across 2 pages (`FX`/`EDIT` flips pages; white keys 1–4 trigger `FREEZE`, `DEEPLP`, `SHIM+`, `DROP`; white key 5 switches Hold/Latch). |
| **`PLAY`** | Start or pause the generative world (begins playing softly on power-up). |
| **`ARP`** | Roll a brand-new 6-digit **World Seed** (or hold **`SEL + ARP`** to restore the current World's signature seed). |
| **`REC`** | Gently **Mutate** the current world's rhythm and melody (or hold **`EDIT + REC`** to toggle **Cathedral Freeze**). |
| **`LFO`** | Toggle **Motif Lock** — holds your favorite lullaby phrase steady so it repeats without drifting away. |
| **`SEL` / `SELECT` Knob** | Choose the active layer (`DRON` → `SHAD` → `BELL` → `ATMO`). |
| **`EDIT`** | Cycle through **9 Scales** in `WORLD`/`SEED`, flip sub-pages in `ENV`/`FX`/`GLO`, or hold **`SEL + EDIT`** in `WORLD` to step forward one phase. |
| **`PRESETS` Knob** | Browse all **12 Bittersweet Worlds** (without resetting the moon's current phase) or browse 6 voices per layer inside `ENV`. |
| **`ALGORITHM` Knob** | Adjust ambient **BPM** (`32–84`), fine-dial the **Seed** in `SEQ`, or hold `EDIT` to browse scales. |
| **`SAVE`** | Save your customized World, Seed, instrument frequencies, voices, FX, visual theme, and LED preset to the FM-1's onboard memory. |
| **`OCT−` / `OCT+`** | Shift Seed Input octave (`−2..+2`), or hold **`SEL + OCT−`/`OCT+`** in `WORLD`/`GLO` to slow, freeze, or speed up Time. **Hold `OCT−` while switching on** for Safe USB Rescue. |

## Playing, Installing & Returning to Stock

- **Play in Browser (No Device Required)**: Open **[`https://xuneza.github.io/dusk-and-dawn-fm1/`](https://xuneza.github.io/dusk-and-dawn-fm1/)** to listen, turn every knob, feed keys into the World Seed, control Time Speed, step through all 10 phases & 4 biomes, and connect a USB-MIDI controller right in your browser.
- **Install to Your M-VAVE FM-1 (Chrome / Edge)**: Open **[`https://xuneza.github.io/dusk-and-dawn-fm1/flash.html`](https://xuneza.github.io/dusk-and-dawn-fm1/flash.html)**, connect your FM-1 with a USB data cable, click **Connect FM-1**, then click **Install to FM-1**. Do not unplug USB while writing.
- **Firmware Hub / Release Download**: Download `dusk-and-dawn-0.6.1.fwsc` from [Releases](https://github.com/Xuneza/dusk-and-dawn-fm1/releases) to install through [The Firmware Hub](https://thefirmwarehub.com/).
- **Return to Stock Firmware**: At any time, connect your FM-1 to the Web-MIDI Flasher or The Firmware Hub and install M-VAVE's official `FM-1.fwsc`. If ever needed, hold **`OCT−`** while powering on to enter Safe USB Rescue mode.

## License

Dusk & Dawn is open source under **MPL-2.0** ([`LICENSE`](LICENSE)). See [`NOTICE`](NOTICE) and [`LICENSES/Apache-2.0.txt`](LICENSES/Apache-2.0.txt) for third-party licensing notices.
