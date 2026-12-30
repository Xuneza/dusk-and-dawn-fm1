// SPDX-License-Identifier: MPL-2.0
// Checks the interface's bridge to the engine: node desktop/ui/test.mjs (after build.sh)
import fs from 'node:fs'; import assert from 'node:assert'; import vm from 'node:vm'; import path from 'node:path'; import { fileURLToPath } from 'node:url';
const here = path.dirname(fileURLToPath(import.meta.url)), wasm = fs.readFileSync(path.join(here, '../../build/dd_ui.wasm'));
const out = [], box = { postMessage: m => out.push(m), WebAssembly, TextDecoder, Uint8Array, Int32Array, Float32Array, Float64Array, Proxy, Math, JSON, Object, Array };
box.self = box; vm.createContext(box); vm.runInContext(fs.readFileSync(path.join(here, 'src/worker.js'), 'utf8'), box);
const send = data => box.onmessage({ data }), state = () => out.findLast(m => m.type === 'state' && m.params), save = () => { send({ type: 'act', name: 'save', arg: 't' }); return JSON.parse(JSON.stringify(out.findLast(m => m.type === 'saved').snapshot)); };
await send({ type: 'init', wasm });
const { params, names } = out.find(m => m.type === 'ready');
assert.equal(new Set(params.map(p => p.id)).size, params.length, 'every control has its own id'); assert.equal(names.worlds.length, 12);

/* every control the layout uses exists, and every engine control is somewhere in the interface */
const win = { window: {} }; vm.runInNewContext(fs.readFileSync(path.join(here, 'src/layout.js'), 'utf8'), win); const L = win.window.DDLayout, app = fs.readFileSync(path.join(here, 'src/app.js'), 'utf8');
const used = new Set([...L.main, ...L.composer.flatMap(g => g.items), ...L.effects.flatMap(g => g.items), ...L.pads].map(i => i[0])); for (const l of L.layers) for (const k of ['voice', 'level', 'mute', 'octave', ...L.voice.flatMap(g => g.items.map(i => i[0]))]) used.add(l.key + '.' + k);
for (const id of used) assert(params.some(p => p.id === id), 'the engine has ' + id);
for (const p of params) assert(used.has(p.id) || app.includes(`'${p.id}'`), p.id + ' is reachable');

/* each control reads back what was set, at both ends */
for (const p of params) for (const v of [p.lo, p.hi]) { send({ type: 'set', id: p.id, value: v }); assert.equal(state().params[params.indexOf(p)], v, `${p.id} = ${v}`); }

/* a saved world comes back exactly; undo returns to where you were */
send({ type: 'act', name: 'preset', arg: 6 }); send({ type: 'act', name: 'roll' }); send({ type: 'set', id: 'bells.octave', value: -1 }); send({ type: 'set', id: 'fx.damp', value: 12 }); send({ type: 'act', name: 'key', arg: 64 }); send({ type: 'act', name: 'travel', arg: 500 });
box.x_run = 1; vm.runInContext('x.ui_render(2048); read()', box);
const a = save(); send({ type: 'act', name: 'preset', arg: 2 }); assert.notEqual(save().seed, a.seed);
send({ type: 'act', name: 'undo' }); const u = save(); assert.deepEqual([u.seed, u.params, u.motif, u.gates], [a.seed, a.params, a.motif, a.gates], 'undo');
send({ type: 'act', name: 'preset', arg: 1 }); send({ type: 'act', name: 'open', arg: { snapshot: a } }); const b = save(); assert.deepEqual([b.world, b.seed, b.params, b.motif, b.gates], [a.world, a.seed, a.params, a.motif, a.gates], 'open'); assert(Math.abs(b.journey - a.journey) < .1);
console.log(`ok: ${params.length} controls, save, open and undo`);
