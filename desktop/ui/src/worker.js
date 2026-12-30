/* SPDX-License-Identifier: MPL-2.0
 * Runs the live C engine away from the page, so drawing can never make the sound stutter.
 * Sound goes to an AudioWorklet (or to the page, where worklets are not allowed); state goes to the page. */
let x, ids = [], index = {}, sink = null, undo = [], last = null, lastSnap = null, sinceTele = 0, sent = '';
const CHUNK = 1024, RATE = 44118;
const text = p => { const b = new Uint8Array(x.memory.buffer); let e = p; while (b[e]) e++; return new TextDecoder().decode(b.slice(p, e)); };
const ints = (p, n) => Array.from(new Int32Array(x.memory.buffer, p, n));
const snapshot = () => ({ v: 1, world: last.world, seed: last.seed, journey: last.journey, phase: last.phase, params: Object.fromEntries(ints(x.ui_params(), ids.length).map((v, i) => [ids[i].id, v])), motif: ints(x.ui_motif(), 32), gates: ints(x.ui_gates(), 4) });
const KEEP = ['master.volume', 'journey.speed', 'journey.play'];      /* how you listen, not what the world is */

function read() {
  const t = new Float64Array(x.memory.buffer, x.ui_telemetry(), 17);
  last = { world: t[0], seed: t[1], phase: t[2], journey: t[3], culmination: t[4], layers: [t[5], t[6], t[7], t[8]], peak: [t[9], t[10]], chord: t[11], step: t[12], pulse: t[13], notes: t[14], meter: t[15], lastKey: t[16] };
}
function report() {
  const before = last, snap = lastSnap; read();
  if (before && snap && before.phase === 9 && last.phase === 0 && before.seed !== last.seed) postMessage({ type: 'dawn', snapshot: snap });
  lastSnap = snapshot();
  const p = ints(x.ui_params(), ids.length), motif = ints(x.ui_motif(), 32), key = p.join() + motif.join() + undo.length;
  postMessage({ type: 'state', tele: last, params: key === sent ? null : p, motif: key === sent ? null : motif, undo: undo.length });
  sent = key;
}
function restore(s, withJourney) {
  x.ui_world(s.world); x.ui_seed(s.seed);
  for (const id in s.params) if (id in index && !KEEP.includes(id)) x.ui_set(index[id], s.params[id]);
  new Int32Array(x.memory.buffer, x.ui_motif(), 32).set(s.motif); new Int32Array(x.memory.buffer, x.ui_gates(), 4).set(s.gates);
  x.ui_motif_put();
  if (withJourney) x.ui_travel(Math.floor(s.journey / 120), s.journey % 120 / 120);
}
function pump(frames) {
  for (; frames > 0; frames -= CHUNK) {
    x.ui_render(CHUNK);
    const l = new Float32Array(x.memory.buffer, x.ui_left(), CHUNK).slice(), r = new Float32Array(x.memory.buffer, x.ui_right(), CHUNK).slice();
    sink.postMessage({ l, r }, [l.buffer, r.buffer]);
    if ((sinceTele += CHUNK) >= RATE / 30) { sinceTele = 0; report(); }
  }
}
const remember = journey => { undo.push({ s: snapshot(), journey }); if (undo.length > 30) undo.shift(); };
const act = {
  preset: n => { remember(true); x.ui_preset(n); },
  seed: n => { remember(); x.ui_seed(n); },
  roll: () => { remember(); x.ui_roll(Math.random() * 4294967296 >>> 0); },
  key: n => { remember(); x.ui_key(n); },
  mutate: () => { remember(); x.ui_mutate(); },
  travel: s => x.ui_travel(Math.floor(s / 120), s % 120 / 120),
  restart: () => { postMessage({ type: 'dawn', snapshot: snapshot() }); remember(true); x.ui_roll(Math.random() * 4294967296 >>> 0); x.ui_travel(0, 0); lastSnap = null; },
  open: o => { remember(true); restore(o.snapshot, true); if (o.fromDawn) x.ui_travel(0, 0); },
  undo: () => { const u = undo.pop(); if (u) restore(u.s, u.journey); },
  panic: () => { x.ui_panic(); sink?.postMessage({ cut: true }); },      /* cut: drop what was already on its way to the speakers */
  save: tag => postMessage({ type: 'saved', tag, snapshot: snapshot() })
};
onmessage = async ({ data: m }) => {
  if (m.type === 'init') {
    const wasi = new Proxy({}, { get: () => () => 0 });
    x = (await WebAssembly.instantiate(m.wasm, { wasi_snapshot_preview1: wasi })).instance.exports;
    x._initialize?.(); x.ui_init();
    for (let i = 0, s; (s = text(x.ui_param(i))); i++) { ids.push(JSON.parse(s)); index[ids[i].id] = i; }
    postMessage({ type: 'ready', params: ids, names: JSON.parse(text(x.ui_names())) });
    report();
  } else if (m.type === 'sink') {
    sink = m.port || self;
    if (m.port) m.port.onmessage = e => pump(e.data);
  } else if (m.type === 'need') pump(m.frames);
  else if (m.type === 'set') { x.ui_set(index[m.id], m.value); if (!sink) report(); }
  else if (m.type === 'act') { const phase = last.phase; act[m.name](m.arg); if (last.phase === phase) lastSnap = null; sent = ''; report(); }
};
