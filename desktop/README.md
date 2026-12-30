# Desktop engine

The sound of the desktop version of Dusk & Dawn. The FM-1's own composer (`firmware/gen_engine.h`) still writes the music. Nothing in `firmware/` is changed, and the firmware does not use this folder.

| File | What it does |
| --- | --- |
| `engine/dd_engine.h` | The interface a plugin or app calls |
| `engine/dd_engine.c` | Joins the composer, the sound and the three-day journey |
| `engine/dd_hd.h` | The sound: voices, weather, effects and the live mix |
| `engine/dd_cal.inc` | Level of each of the 24 voices, so worlds are equally loud |
| `tools/dd_render.c` | Renders a world to a WAV file, or measures the voices |
| `tests/run_tests.sh` | Builds and runs the tests |

```sh
sh desktop/tests/run_tests.sh
cc -O3 -ffast-math desktop/tools/dd_render.c -lm -o build/dd_render
./build/dd_render preset 28 opening.wav 60       # the preset a new engine opens with
./build/dd_render play 9 9 final_hour.wav 60     # world 9, phase 9 (the Final Hour), 60 seconds
```

`dd_hd.h` grew out of the HD engine that recorded the Wallpaper Engine and Nexus soundtracks.

There are 29 presets: the 12 worlds, the same 12 with the melody an octave lower, the 4 soundtrack recordings, and the elegy from the first dawn, which is what a new engine opens with.

## Not done yet

- Converting to the host's sample rate. The engine always runs at 44,118 Hz inside.
- Saving and restoring a project.
- The `PFX_DROP` tape slowdown. Every other effect setting works.
- The plugin and the standalone app.
