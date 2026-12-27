# Dusk & Dawn (`v1.0.0`)

*A purely generative melancholic lullaby instrument for the M-VAVE FM-1 — by **Xuneza**.*

<p align="center">
  <img src="docs/screens/final_hour.gif" alt="Dusk &amp; Dawn — The Final Hour" width="380">
</p>

<p align="center">
  <strong>▶ <a href="https://xuneza.github.io/dusk-and-dawn-fm1/">Play in Your Browser</a></strong> ·
  <strong>⚡ <a href="https://xuneza.github.io/dusk-and-dawn-fm1/flash.html">Web-MIDI Flasher</a></strong> ·
  <strong>📖 <a href="https://xuneza.github.io/dusk-and-dawn-fm1/cheatsheet.html">Printable Cheat Sheet</a></strong>
</p>

> **Install via The Firmware Hub:** Live now on **[The Firmware Hub](https://thefirmwarehub.com/firmware/duskanddawn/)**, or install directly from the [Web-MIDI Flasher](https://xuneza.github.io/dusk-and-dawn-fm1/flash.html) or [GitHub Releases](https://github.com/Xuneza/dusk-and-dawn-fm1/releases/latest).
>
> *Unofficial community firmware for the M-VAVE FM-1. Not affiliated with or endorsed by M-VAVE. **Back up your projects and presets before switching firmwares** — Dusk & Dawn stores its own worlds and past-dawn archives in onboard memory and does not read projects from other firmwares.*

---

## The Idea

**Dusk & Dawn** turns the M-VAVE FM-1 into a quiet, self-playing elegy — fragile hope woven through grief. You do not perform notes over it; you tend a living world as a lone traveler in a simple tunic walks three long days beneath a weeping moon and a distant clock tower.

On power-on, the wanderer limps through a dark, moonless forest before awakening beside a morning campfire on **Dawn of the First Day**. From the fields outside the Clock Tower, they travel **West** into the marsh, **North** toward the smoking volcanic peaks, and **South** back to the quiet graveyard beside the tower — growing visibly more worn as the days pass, until **The Final Hour** chimes midnight and dissolves in white-gold light into a brand-new Dawn, archiving the fallen world away and rolling a new seed.

<p align="center">
  <img src="docs/screens/intro.gif" alt="First-boot dark forest intro" width="240">
  &nbsp;&nbsp;
  <img src="docs/screens/noon_walk.gif" alt="Noon walking with rolling parallax scenery" width="240">
  &nbsp;&nbsp;
  <img src="docs/screens/final_hour.gif" alt="The Final Hour beneath crimson rain" width="240">
</p>
<p align="center">
  <em>Cold-boot forest prelude &nbsp;·&nbsp; Noon walk with rolling scenery &nbsp;·&nbsp; The Final Hour in crimson rain</em>
</p>

---

## The Three-Day Journey

![The ten phases of Dusk & Dawn across four biomes](docs/screens/journey.png)

- **Fields outside the Clock Tower (`DAWN 1` → `NOON 1`)**: Morning warmth by the campfire with the Clock Tower rising to the East behind you; by Noon, clouds drift overhead and the meadows roll past as the hero walks briskly West carrying their lantern.
- **The Western Swamp (`DUSK 1` → `DAWN 2` → `NOON 2`)**: Arriving smoothly at the marsh campfire as twilight falls. The Clock Tower gleams far to the East on the horizon while fireflies drift through the cypress trees; by Noon, the hero walks hunched Northward with a lowered lantern.
- **The Northern Mountains & Volcano (`DUSK 2` → `DAWN 3` → `NOON 3`)**: Camping beneath a smoking caldera as crimson rain begins. On the final afternoon, the hero limps slowly Southward leaning on their sword as a cane while the Clock Tower grows closer in the southern valley.
- **The Graveyard outside the Clock Tower (`DUSK 3` → `THE FINAL HOUR`)**: Beneath pouring crimson rain and the looming tower, the hero kneels in prayer at a carved grave during `DUSK 3`, then lies down upon it during **`THE FINAL HOUR`**. Midnight tolls dissolve the screen into a fresh **`DAWN OF THE FIRST DAY`**, automatically archiving the previous world into the `SAVE` menu and rolling a new seed.

---

## Sound & Sculpting

Every sound in Dusk & Dawn — all **24 original voices, 12 melancholic worlds, and living environmental textures** — is crafted from scratch by **Xuneza**, with no external audio samples or third-party banks.

| Screen | What You Can Shape |
| :---: | --- |
| ![Ambient Generation](docs/screens/gen.png) | **Ambient Generation (`SEQ`, 2 Pages)** — Tight control over the living piece: *Density*, *Memory*, *Drift*, *Pace* (Page 1) and *Sustain Hold*, *Voicing Spread*, *Ghost Shimmer*, *Evolution* (Page 2), plus quick key toggles for Motif Lock, Scale Snap, Freeze, and New Seed. |
| ![FX Rack](docs/screens/fx.png) | **3-Page FX Rack (`FX`)** — *Cathedral Shimmer* (`V-SIZE`, `SHIMMR`, `DARKNS`, `V-MIX`), *Tape Echo & Warmth* (`DLY TM`, `DLY FB`, `WOW`, `WARMTH`), and *Master & Space* (`M-TILT`, `WIDTH`, `DUST`, `DUCK`), plus 4 live performance pads (`FREEZE`, `SUBMRG`, `SHIM+`, `DROP`). |
| ![Global & Settings](docs/screens/global.png) | **Global Mixer & Settings (`GLO`, 3 Pages)** — Per-layer frequency faders (`DRON`, `SHAD`, `BELL`, `ATMO`), visual themes, LED modes, musical root, and **System Settings** (including a permanent **Boot Intro ON/OFF** toggle, Auto-Play, Scale Snap, Time Pacing, and battery readout). |
| ![Save & Past-Dawn Archive](docs/screens/save.png) | **Save & Past-Dawn Archive (`SAVE`)** — Commit your current world and settings to onboard flash, or browse and instantly recall up to **6 automatically archived Past-Dawn worlds** from earlier cycles. |

### The 12 Melancholic Worlds
`ASHEN DAWN` · `HOLLOW ROAD` · `LANTERN LOW` · `MUD & REEDS` · `RAIN REQUIM` · `CINDER PEAK` · `SUNK CHORUS` · `EMBER VIGIL` · `WALTZ ASHES` · `EMPTY GRAVE` · `MOSS CRADLE` · `FINAL VIGIL`

### The 4 Mixable Layers (24 Original Voices)
- **`DRON`**: `Mourn Sub`, `Worn Organ`, `Grief Bow`, `Hollow Chr`, `Toll Pedal`, `Fade Brass`
- **`SHAD`**: `Heal Hymn`, `Weep Strng`, `Ash Choir`, `Reed Lamnt`, `Glass Veil`, `Last Breat`
- **`BELL`**: `Lull Box`, `Clay Flute`, `Felt Piano`, `Bowed Glas`, `Cath Toll`, `Weep Lute`
- **`ATMO`**: `Cold Wind`, `Black Rain`, `Deep Rmbl`, `Dying Fire`, `Tape Hiss`, `Void Pulse`

---

## M-VAVE FM-1 Panel Controls

| Control | Function |
| --- | --- |
| **`27 Keys` / `USB-MIDI`** | **Gentle Seed Morph** — In `WORLD` and `SOUND`, keys softly weave their pitch into the living seed and motif without playing dry notes over the music. In `SEQ`, `FX`, `GLO`, and `SAVE`, illuminated white keys control on-screen toggles, FX pads, mutes/solos, and archive slots. |
| **`HOME`** | Return to the living `WORLD` landscape. Press again in `WORLD` to release Freeze and reset voices. |
| **`SEQ`** | Open / toggle the 2-page **Ambient Generation** screen. |
| **`ENV`** | Open / toggle the 2-page **Sound Lab** (turn `PRESETS` to swap the 6 voices per layer). |
| **`FX`** | Open / cycle the 3-page **FX Rack** (Cathedral, Tape & Warmth, Master & Space). |
| **`GLO` (Tap)** | Open / cycle **Global** (`1: Freq`, `2: Mix/Theme/LEDs`, `3: Settings` incl. Boot Intro ON/OFF). |
| **`GLO` (Hold)** | Archive the current world and restart from **Dawn of the First Day** with a new random seed. |
| **`SAVE`** | Open the **Save & Past-Dawn Archive** menu. Press `SAVE` again to write to Flash; press white keys `1–6` or `EDIT` to recall any archived past dawn. |
| **`SEL` (Tap)** | Cycle **Time Pacing** (`FROZEN`, `SLOW 4m`, `NORMAL 2m`, `SWIFT 40s`, `HASTE 10s`) smoothly without pausing. |
| **`SEL` + `EDIT`** | Step cleanly to the next phase (Dawn → Noon → Dusk → Final Hour → Dawn Rebirth). |
| **`PLAY` / `ARP` / `REC` / `LFO`** | Pause/Resume · Roll New Seed (`SEL+ARP` restores world seed) · Mutate Phrase (`EDIT+REC` latches Freeze) · Toggle Motif Lock. |
| **`PRESETS` / `ALGORITHM` / `SELECT`** | Browse 12 Worlds (or 6 voices in `ENV`) · Tempo BPM 32–84 (or fine-dial Seed in `SEQ`) · Active Layer (`DRON`/`SHAD`/`BELL`/`ATMO`). |

---

## Installing on Your M-VAVE FM-1

1. **Try it first in your browser** (desktop & mobile friendly): **[Play Dusk & Dawn Online](https://xuneza.github.io/dusk-and-dawn-fm1/)**
2. **Install over USB-MIDI**: Open the **[Web-MIDI Flasher](https://xuneza.github.io/dusk-and-dawn-fm1/flash.html)** in Chrome or Edge, connect your FM-1 directly via USB data cable, and click **Install to FM-1**.
3. **Hardware compatibility & safety**: Works on both original and newer M-VAVE FM-1 flash revisions, with built-in safe USB rescue (hold `OCT-` at power-on) and one-click return to stock firmware anytime.

---

## License

Released under the **Mozilla Public License 2.0 (MPL-2.0)**. Built with [felucca-bsp](https://github.com/hugelton/felucca-bsp).
