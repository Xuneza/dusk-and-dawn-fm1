# Dusk & Dawn Constitution

**Status:** Draft 2, written 2026-12-30. It takes effect when Zach merges it.

This document says what Dusk & Dawn is and what must stay true as it becomes a desktop synth, both standalone and as a VST. It does not say how or when to build it. That belongs in the plan. If the plan, the code, or an imported idea conflicts with this document, this document wins until Zach changes it.

Each rule is marked with where it comes from:

- **[Zach]** Zach asked for it directly.
- **[v1.0.0]** The released FM-1 version already works this way.
- **[Inferred]** A reading of the project that Zach has not confirmed. Correct these first.

## 1. The vision

> **Dusk & Dawn is a quiet, self-playing elegy: fragile hope woven through grief. You do not perform over it. You tend a living world while a lone traveler walks three days beneath a weeping moon, until the Final Hour dissolves into a new dawn.**

The wording follows the v1.0.0 README. **v1.0.0 is the reference for the original vision [Inferred].** Earlier versions are history: the project began as a groovebox with a step sequencer and became this instrument by leaving that behind.

The desktop version is the same concept as the FM-1 version, with more customization, more power, a proper desktop interface and a modern sound engine. **[Zach]**

## 2. What must never be lost

**2.1 It plays itself.** The music composes itself continuously, and leaving it alone is a complete way to use it. **[v1.0.0]**

**2.2 You tend it, you do not play over it.** Keys and MIDI notes reshape the seed and weave into the melody's memory. They never trigger a dry note on top of the music. The desktop app and the VST work the same way as the FM-1. **[Zach]**

**2.3 Hope and grief are always both present, and grief leads.** The mix leans toward sorrow, and the sound you first open to is sad. **[Zach]** The music is bittersweet, slow and spacious. It is never horror, never cheerful, and never busy. Silence between phrases is part of the writing. Drum patterns and fast arpeggios do not belong. **[Inferred]**

**2.4 It is always musical.** Bass, harmony and melody follow one shared chord. No combination of controls, seeds or worlds may produce a clashing or muddy result. **[v1.0.0]**

**2.5 The seed is the world.** A six-digit seed shapes the music and the landscape together. The same seed, world and settings always begin from the same musical material, and different seeds are clearly different places. **[v1.0.0]**

**2.6 The three-day journey is the form.** Ten phases run from Dawn of the First Day to the Final Hour, through fields, swamp, volcano and graveyard. Sound and picture change together: the days darken, the traveler wears down, and the harmony sinks toward minor. The Final Hour has its own elegy, then midnight tolls and a white-gold dissolve lead into a new Dawn with a new seed. The world that ended is archived. **[v1.0.0]**

**2.7 Time belongs to the listener.** Time can be frozen, slowed, sped up or stepped forward. **[v1.0.0]**

**2.8 Four layers, twelve worlds, twenty-four voices.** Drone, Shade, Bells and Atmosphere stay the structure. The original worlds and voices stay available and recognizable. New ones may join them but may not replace them. **[Inferred]**

**2.9 Everything is original.** All sound is synthesized: no samples and no third-party sound banks. **[v1.0.0]** Other games and instruments may inspire, but their names, characters, artwork and melodies are never used. **[Inferred]**

**2.10 More to shape, same concept.** The desktop version offers more customization and more power than the FM-1. **[Zach]** Added depth lets you shape the world further: its voices, layers, effects, generation, journey and look. It does not turn the instrument into a general-purpose synth, a sequencer or a keyboard to perform on, and the untouched starting point still sounds like Dusk & Dawn. **[Inferred]**

## 3. The sound engine

**3.1 Modern means better, not different.** The FM-1's hardware limits are not part of the vision. Fixed-point math, one fixed sample rate, short echo and reverb memory, and low voice counts may all be replaced. The character may not: slow swells, worn and breathing tone, tape drift, a dark cathedral space and a soft top end. **[Inferred]**

**3.2 The composer and the sound are separate.** The logic that chooses notes can be kept and tested while the synthesis beneath it improves. With the same starting state and settings, the desktop version should choose the same notes as v1.0.0. A deliberate change to that needs Zach's approval. **[Inferred]**

**3.3 It behaves properly in a DAW.** **[Inferred]**

- Several copies run in one project without affecting each other.
- Pitch, tempo and the length of the journey are the same at every sample rate and buffer size.
- The journey runs on audio time, not on the window. It continues with the window closed and is correct in an offline export. In v1.0.0 the journey clock runs in the interface code, so this must change.
- A saved project reopens as the same world, with the same settings, at the same point in the journey.
- The audio thread never waits on the interface, the disk or memory allocation.
- Every sound control can be automated without clicks, and control identities never change after release.
- Syncing to the host's tempo is optional. The journey keeps its own slowing tempo by default.

**3.4 The levels are safe and gentle.** No setting, seed or sample rate may cause clipping, runaway feedback or a sudden jump in volume. **[Inferred]**

## 4. Bringing in the newer sound work

The Wallpaper Engine and Nexus versions may hold newer sound engine work. It is welcome here only where it complies with the original vision. **[Zach]**

Each piece is judged on its own, not adopted as a whole. To come in, it must pass all of these: **[Inferred]**

1. It breaks no rule in sections 2 and 3.
2. Its origin is known, and it contains no samples or code we have no right to use.
3. It is compared with v1.0.0 at matched loudness, using the same worlds and seeds, across a Dawn, a Dusk and the Final Hour.
4. Each world is still recognizable as itself.
5. Zach has listened to the comparison and chosen the new version.

Being newer is not a reason to accept something. If a piece sounds better but changes the vision, it goes to Zach as a proposed amendment.

## 5. The desktop interface

**5.1 It is a desktop interface, not a picture of the FM-1.** It does not reproduce the small screen, the hardware panel or its button combinations. This is how Zach's "proper desktop interface" is read here. **[Inferred]**

**5.2 The living world is the center.** The landscape, moon, clock tower and traveler are the first thing you see and always show the true state of the music. They are not a decorative background. **[Inferred]**

**5.3 Quiet first, deep when asked.** The opening view needs only a few controls. Everything v1.0.0 lets you shape, across world, generation, voices, effects, mix and archive, is reachable without memorizing shortcuts, and so is the added desktop depth. **[Inferred]**

**5.4 It uses the desktop well.** The window resizes and stays sharp on high-density displays. Text is readable, controls have plain names and visible values, exact values can be typed, and the mouse and keyboard are enough. **[Inferred]**

**5.5 It keeps the pixel art identity.** Art may be redrawn with more detail, but it stays pixel art with the same characters, places and palettes. **[Inferred]**

**5.6 Standalone and VST are one instrument.** They share the same sound, worlds, interface and saved worlds. Only audio setup and host features differ. **[Inferred]**

## 6. The FM-1 version

The FM-1 firmware and browser player keep working. Desktop work must not break their build or tests, or change their sound without Zach's approval. **[Inferred]**

## 7. Proving it

A change is finished only when these are true: **[Inferred]**

- The existing tests still pass.
- Rules that can be measured have automated tests: same seed gives the same notes, harmony stays consonant, copies stay independent, results match across sample rates and buffer sizes, saved state is restored, and levels stay safe.
- Rules about feeling are judged by Zach's ear and eye, with a comparison against v1.0.0. A passing test never overrides that judgment.

## 8. Decisions still open

These belong to Zach. Nobody should settle them by building.

- Who it is for: personal use, a free release or a paid product.
- Which systems it supports: Windows only, or Mac as well.
- The license for the desktop version. The repository is MPL-2.0 today, and the plugin framework's license must fit the choice.

## 9. Changing this document

Only Zach can change it. Anyone, including an AI assistant, may propose an amendment as a pull request that names the rule, the reason and what would be lost. Work that depends on the change waits until Zach merges it. When Zach confirms an **[Inferred]** rule, its mark becomes **[Zach]**.

| Version | Date | Change |
| --- | --- | --- |
| Draft 1 | 2026-12-30 | First draft for Zach's review |
| Draft 2 | 2026-12-30 | Zach confirmed the same concept as the FM-1, with more customization and more power (sections 1, 2.2, 2.10, 5.3), and that the sound leans sad (2.3) |
