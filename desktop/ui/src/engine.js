/* SPDX-License-Identifier: MPL-2.0
 * The one door between the interface and the sound.
 *
 *   engine.set(id, value)      change a control. Ids are in wasm/ui_bridge.c
 *   engine.act(name, arg)      preset, seed, roll, key, mutate, travel, restart, open, undo, save, panic
 *   engine.start()             begin playing (a browser needs a click first)
 *   engine.on(type, fn)        ready {params, names} · state {tele, params, motif, undo} · dawn {snapshot} · saved {tag, snapshot}
 *
 * In the browser this drives the WebAssembly build. In the app and the plugin, the host page object
 * window.DD_NATIVE supplies the same four functions and nothing else in the interface changes. */
window.DDEngine = (function () {
  if (window.DD_NATIVE) return window.DD_NATIVE;
  const RATE = 44118, AHEAD = 9216, hear = {};
  const on = (t, f) => (hear[t] ??= []).push(f), tell = m => (hear[m.type] || []).forEach(f => f(m));
  const blob = (s, type = 'text/javascript') => URL.createObjectURL(new Blob([s], { type }));
  const WORKLET = `registerProcessor('dd-sink', class extends AudioWorkletProcessor {
    constructor() { super(); this.q = []; this.old = []; this.oldAt = 0; this.fade = 0; this.at = 0; this.have = 0; this.asked = 0;
      this.port.onmessage = e => { this.out = e.data; this.out.onmessage = m => { if (m.data.cut) { this.old = this.q; this.oldAt = this.at; this.fade = 256; this.q = []; this.at = this.have = 0; return; } this.q.push(m.data); this.have += m.data.l.length; this.asked -= m.data.l.length; }; }; }
    process(_, [o]) {
      const L = o[0], R = o[1] || o[0];
      for (let i = 0; i < L.length; i++) { const c = this.q[0]; if (!c) break; L[i] = c.l[this.at]; R[i] = c.r[this.at]; this.have--; if (++this.at === c.l.length) { this.at = 0; this.q.shift(); } }
      for (let i = 0; i < L.length && this.fade; i++) { const c = this.old[0]; if (!c) { this.fade = 0; break; } const k = --this.fade / 256; L[i] += c.l[this.oldAt] * k; R[i] += c.r[this.oldAt] * k; if (++this.oldAt === c.l.length) { this.oldAt = 0; this.old.shift(); } }
      const want = ${AHEAD} - this.have - this.asked;
      if (this.out && want >= 1024) { const n = want >> 10 << 10; this.asked += n; this.out.postMessage(n); }
      return true;
    } });`;
  const worker = new Worker(blob(document.getElementById('worker-src').textContent));
  const bytes = Uint8Array.from(atob(document.getElementById('wasm-src').textContent.trim()), c => c.charCodeAt(0));
  let ctx = null, next = 0, bus = null;
  worker.onmessage = ({ data: m }) => m.type ? tell(m) : m.cut ? cut() : schedule(m);
  worker.onerror = e => tell({ type: 'failed', message: e.message });
  worker.postMessage({ type: 'init', wasm: bytes.buffer }, [bytes.buffer]);

  /* where AudioWorklet is not allowed: queue short buffers back to back */
  function cut() { if (bus) { bus.gain.setValueAtTime(1, ctx.currentTime); bus.gain.linearRampToValueAtTime(0, ctx.currentTime + 0.006); } bus = null; next = 0; }
  function schedule({ l, r }) {
    if (!bus) { bus = ctx.createGain(); bus.connect(ctx.destination); }
    const b = ctx.createBuffer(2, l.length, RATE), s = ctx.createBufferSource();
    b.copyToChannel(l, 0); b.copyToChannel(r, 1); s.buffer = b; s.connect(bus);
    if (next < ctx.currentTime) next = Math.ceil((ctx.currentTime + 0.03) * RATE) / RATE;
    s.start(next); next += l.length / RATE;
  }
  async function start() {
    if (ctx) return ctx.resume();
    ctx = new (window.AudioContext || window.webkitAudioContext)({ sampleRate: RATE, latencyHint: 'playback' });
    const resumed = ctx.resume();
    try {
      await ctx.audioWorklet.addModule(blob(WORKLET));
      const node = new AudioWorkletNode(ctx, 'dd-sink', { numberOfInputs: 0, outputChannelCount: [2] }), pipe = new MessageChannel();
      node.port.postMessage(pipe.port1, [pipe.port1]); worker.postMessage({ type: 'sink', port: pipe.port2 }, [pipe.port2]);
      node.connect(ctx.destination);
    } catch (e) {
      worker.postMessage({ type: 'sink' });
      setInterval(() => { const n = AHEAD * 2 - (next - ctx.currentTime) * RATE; if (ctx.state === 'running' && n >= 1024) worker.postMessage({ type: 'need', frames: Math.min(n, AHEAD * 2) >> 10 << 10 }); }, 60);
    }
    return resumed;
  }
  return { on, start, set: (id, value) => worker.postMessage({ type: 'set', id, value }), act: (name, arg) => worker.postMessage({ type: 'act', name, arg }) };
})();
