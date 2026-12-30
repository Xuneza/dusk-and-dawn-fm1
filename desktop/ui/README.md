# Desktop interface

The interface for the desktop version of Dusk & Dawn: one web page, driving the live engine in `desktop/engine`. In a browser the engine runs as WebAssembly. The app and the plugin can show the same page in a web view (JUCE 8 has one) and supply the native engine instead, so the design carries over.

## Changing it

```sh
sh desktop/ui/build.sh          # engine + page -> build/dusk-and-dawn-ui.html, which opens on its own in a browser
node desktop/ui/dev.mjs         # http://localhost:5178, reloads whenever a file in src/ changes
node desktop/ui/test.mjs        # every control reaches the engine; save, open and undo are exact; panic is silent at once
```

| To change | Edit |
| --- | --- |
| Names, order and explanations of controls | `src/layout.js` |
| Colours, type, spacing | `src/style.css` |
| The world: traveler, moon, landscapes | `src/scene.js` |
| How controls, drawers and the journey behave | `src/app.js` |
| Which engine settings exist | `wasm/ui_bridge.c`, one line each |

`build.sh` needs clang, lld, wasi-libc and the matching wasm32 compiler runtime (`libclang-rt-18-dev-wasm32` for clang 18), and node.

## Hooking up the app and the plugin

Set `window.DD_NATIVE` before the page's scripts run, with the four functions described at the top of `src/engine.js`. The list in `ui_bridge.c` gives each control a permanent id and range, which can become the plugin's parameter list.

## Not done yet

- The native side: `DD_NATIVE`, host automation, and saving inside a DAW project. Saved worlds live in the browser for now.
- MIDI input. The on-screen keys weave notes into the seed, as on the FM-1.
- The tape stop effect, which the engine does not have yet.

## Where it came from

`src/scene.js` is adapted from the Wallpaper Engine version of Dusk & Dawn; its header lists the changes. The fonts, Jersey 20 and Alegreya Sans, are under the SIL Open Font License (`fonts/OFL-*.txt`).
