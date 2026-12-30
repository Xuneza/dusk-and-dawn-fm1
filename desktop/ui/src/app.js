/* SPDX-License-Identifier: MPL-2.0
 * The interface: reads layout.js, talks to engine.js, draws with scene.js. */
{
const L = window.DDLayout, E = window.DDEngine, S = window.DDScene, $ = id => document.getElementById(id);
const el = (tag, cls, text) => { const e = document.createElement(tag); if (cls) e.className = cls; if (text !== undefined) e.textContent = text; return e; };
const button = (text, cls, act) => { const b = el('button', cls, text); b.type = 'button'; if (act) b.onclick = act; return b; };
const clamp = (v, a, b) => Math.min(b, Math.max(a, v)), PHASE = 120, WHOLE = 1200, RATES = [0, .5, 1, 3, 12];
const full = s => L.full[s] || s[0] + s.slice(1).toLowerCase(), titled = s => (L.full[s] || s).toLowerCase().replace(/(^|\s)[a-z]/g, c => c.toUpperCase());
const six = n => String(n).padStart(6, '0');
const store = { get(k, d) { try { return JSON.parse(localStorage.getItem('dd.' + k)) ?? d; } catch { return d; } }, set(k, v) { try { localStorage.setItem('dd.' + k, JSON.stringify(v)); } catch { say('This browser will not keep saved worlds'); } } };

let spec = {}, names = null, P = {}, home = null, wantHome = true, T = null, motif = [], begun = false, tab = null, layer = 'drone', seenAt = 0, theme = store.get('theme', 'lantern');
let saved = store.get('saved', []), dawns = store.get('dawns', []);
const views = [], held = {};                       /* views: functions run whenever a control changes. held: controls being moved by hand */

function say(t) { $('note').textContent = t; $('note').classList.add('on'); clearTimeout(say.t); say.t = setTimeout(() => $('note').classList.remove('on'), 2200); }
function set(id, v) { v = clamp(Math.round(v), spec[id].lo, spec[id].hi); P[id] = v; held[id] = performance.now(); E.set(id, v); refresh(); }
const refresh = () => views.forEach(f => f());
const hint = (e, text) => { e.dataset.hint = text; return e; };
for (const t of ['pointerover', 'focusin']) document.addEventListener(t, e => { $('hint').textContent = e.target.closest?.('[data-hint]')?.dataset.hint || ''; });

/* ---- controls ---- */
function slider([id, name, about, o = {}]) {
  const box = hint(el('label', 'ctl'), about), num = el('input', 'num'), range = el('input'), p = spec[id];
  num.setAttribute('aria-label', name + ', exact value'); num.inputMode = 'numeric'; num.autocomplete = 'off'; range.type = 'range'; range.min = p.lo; range.max = p.hi; range.setAttribute('aria-label', name);
  const show = v => o.raw ? v : o.bipolar ? Math.round((v - 64) / .64) : Math.round((v - p.lo) / (p.hi - p.lo) * 100), back = v => o.raw ? v : o.bipolar ? 64 + v * .64 : p.lo + v / 100 * (p.hi - p.lo);
  box.append(el('b', '', name), num, range);
  range.oninput = () => set(id, +range.value);
  range.ondblclick = () => { if (home) set(id, home[id]); };
  range.addEventListener('wheel', e => { e.preventDefault(); set(id, P[id] + (e.deltaY < 0 ? 1 : -1) * (e.shiftKey ? 1 : 3)); }, { passive: false });
  num.onfocus = () => num.select(); num.onkeydown = e => { if (e.key === 'Enter') num.blur(); if (e.key === 'Escape') { num.value = show(P[id]); num.blur(); } e.stopPropagation(); };
  num.onblur = () => { const v = parseFloat(num.value); if (isFinite(v) && v !== show(P[id])) set(id, back(v)); num.value = show(P[id]); };
  box.view = () => {
    const v = P[id], f = (v - p.lo) / (p.hi - p.lo) * 100; if (+range.value !== v) range.value = v; if (document.activeElement !== num) num.value = show(v);
    range.setAttribute('aria-valuetext', show(v)); range.style.setProperty('--from', (o.bipolar ? Math.min(50, f) : 0) + '%'); range.style.setProperty('--to', (o.bipolar ? Math.max(50, f) : f) + '%');
  };
  return box;
}
function toggle(id, name, about, cls = 'small') { const b = hint(button(name, cls, () => set(id, P[id] ? 0 : 1)), about); b.view = () => b.setAttribute('aria-pressed', !!P[id]); return b; }
function choice(labels, current, pick, cls = 'seg') {
  const box = el('div', cls); box.setAttribute('role', 'group');
  labels.forEach(([text, about], i) => box.append(hint(button(text, '', () => pick(i)), about || '')));
  box.view = () => [...box.children].forEach((b, i) => b.setAttribute('aria-pressed', i === current())); return box;
}
function select(id, labels, name) { const s = el('select'); s.setAttribute('aria-label', name); labels.forEach((t, i) => s.append(new Option(t, i))); s.onchange = () => set(id, +s.value); s.view = () => { s.value = P[id]; }; return hint(s, name); }
function group(g, prefix = '') { const d = el('div'); d.append(el('h3', '', g.name), ...g.items.map(([id, ...r]) => slider([prefix + id, ...r]))); return d; }
const viewsIn = root => [...root.querySelectorAll('*')].filter(e => e.view).map(e => e.view);

/* ---- always in view ---- */
function buildMix() {
  L.layers.forEach((l, i) => {
    const box = el('div', 'layer'); box.style.setProperty('--c', l.colour);
    const top = el('div', 'top'), open = hint(button('', 'open', () => { layer = l.key; openTab('Voices', true); }), l.about + '. Click to shape its voice'), voice = el('div', 'voice'), live = el('div', 'live');
    open.append(el('h3', '', l.name)); live.append(l.bar = el('i')); top.append(open, toggle(l.key + '.mute', 'Mute', 'Silence this layer', 'mute'));
    box.view = () => { voice.textContent = full(names.voices[i][P[l.key + '.voice']]); box.classList.toggle('muted', !!P[l.key + '.mute']); };
    const c = slider([l.key + '.level', 'Level', 'How loud this layer is']); c.firstChild.replaceWith(voice); c.lastChild.setAttribute('aria-label', l.name + ' level'); c.children[1].setAttribute('aria-label', l.name + ' level, exact value');
    box.append(top, live, c); $('mix').append(box);
  });
  $('mix').append(el('hr'), ...L.main.map(slider));
}

/* ---- drawers ---- */
const drawers = {
  Voices() {
    const i = L.layers.findIndex(l => l.key === layer), l = L.layers[i], box = el('div', 'cols voices'), a = el('div'); box.style.setProperty('--c', l.colour); box.style.setProperty('--light', l.colour);
    a.append(choice(L.layers.map(l => [l.name, l.about]), () => i, n => { layer = L.layers[n].key; openTab('Voices', true); }));
    a.append(choice(names.voices[i].map(v => [full(v), 'Give the ' + l.name.toLowerCase() + ' this voice']), () => P[layer + '.voice'], n => set(l.key + '.voice', n), 'choices'));
    const step = hint(el('div', 'step'), 'Move this layer up or down by whole octaves'), v = el('span'), s = el('div', 'seg');
    s.append(button('Lower', '', () => set(l.key + '.octave', P[l.key + '.octave'] - 1)), button('Higher', '', () => set(l.key + '.octave', P[l.key + '.octave'] + 1)));
    step.view = () => { const o = P[l.key + '.octave']; v.textContent = 'Octave: ' + (o ? (o > 0 ? '+' : '\u2212') + Math.abs(o) : 'as written'); s.children[0].disabled = o <= -2; s.children[1].disabled = o >= 2; };
    step.append(v, s); a.append(step); box.append(a, ...L.voice.map(g => group(g, l.key + '.'))); return box;
  },
  Composer() {
    const box = el('div', 'cols composer'), a = el('div'), c = el('canvas'), t = el('div', 'toggles'), keys = el('div'); c.id = 'motif'; keys.id = 'keys'; c.setAttribute('aria-label', 'The sixteen notes the melody remembers'); hint(c, 'The sixteen notes the melody remembers. The bright one is where the phrase is now');
    t.append(toggle('gen.lock', 'Hold this melody', 'Stop the melody from changing'), hint(button('Change it a little', 'small', () => E.act('mutate')), 'Move a few notes without losing the world'), select('gen.root', names.roots, 'Key'), select('gen.scale', names.scales.map(full), 'Scale'), toggle('gen.snap', 'Keep keys in scale', 'Notes you press are moved to the nearest note of the scale'));
    for (let n = 53; n < 80; n++) { const k = hint(button('', [1, 3, 6, 8, 10].includes(n % 12) ? 'black' : '', () => { E.act('key', n); k.classList.add('hit'); setTimeout(() => k.classList.remove('hit'), 500); say(names.roots[n % 12] + ' is woven into the seed'); }), 'Press a key to weave its note into the seed. It joins the melody instead of sounding over it'); k.setAttribute('aria-label', names.roots[n % 12] + (Math.floor(n / 12) - 1)); keys.append(k); }
    a.append(el('h3', '', 'Melody'), c, t, keys); box.append(a, ...L.composer.map(g => group(g))); return box;
  },
  Effects() {
    const box = el('div', 'cols effects'), pads = el('div', 'pads'); pads.append(...L.pads.map(([id, n, about]) => toggle(id, n, about)));
    const drop = hint(button('Tape stop', 'small'), 'Not in the desktop engine yet'); drop.disabled = true; pads.append(drop); box.append(...L.effects.map(g => group(g)), pads); return box;
  },
  'Past worlds'() {
    const box = el('div', 'cols worlds'), f = el('form'), name = el('input'), list = el('div', 'list'); name.placeholder = titled(names.worlds[T.world].name) + ' ' + six(T.seed); name.setAttribute('aria-label', 'Name for this world'); name.maxLength = 40; name.id = 'savename';
    const go = el('button', 'fill', 'Save this world'); f.append(el('h3', '', 'Keep this one'), name, go); f.onsubmit = e => { e.preventDefault(); E.act('save', name.value.trim() || name.placeholder); };
    const card = (w, from, dawn) => {
      const c = el('div', 'card'), sky = el('i'), d = el('button'), s = w.snapshot; sky.style.background = 'linear-gradient(' + S.skies[s.phase].map(v => 'rgb(' + v + ')').join() + ')';
      d.append(el('b', '', dawn ? titled(names.worlds[s.world].name) : w.name), el('span', '', dawn ? 'Ended with seed ' + six(s.seed) : L.phases[s.phase])); d.onclick = () => { wantHome = true; E.act('open', { snapshot: s, fromDawn: dawn }); say(dawn ? 'It begins again' : 'Back to ' + w.name); };
      const x = button('Remove', 'x', () => { from.splice(from.indexOf(w), 1); store.set(dawn ? 'dawns' : 'saved', from); openTab(tab, true); }); c.append(sky, d, x); return c;
    };
    list.append(...saved.map(w => card(w, saved, false)), ...dawns.map(w => card(w, dawns, true)));
    if (!list.children.length) list.append(el('p', 'none', 'Nothing here yet. Save a world you want to return to. When a Final Hour ends, the world that ended is kept here too, up to the last six.'));
    box.append(f, list); return box;
  }
};
let panelViews = [];
function openTab(name, keep) {
  tab = name === tab && !keep ? null : name; $('panel').hidden = !tab; $('panel').replaceChildren(...(tab ? [drawers[tab]()] : []));
  panelViews = tab ? viewsIn($('panel')) : []; panelViews.forEach(f => f()); drawnMotif = '';
  [...$('tabs').children].forEach(b => b.setAttribute('aria-selected', b.textContent === tab));
}
views.push(() => panelViews.forEach(f => f()));

/* ---- the journey ---- */
function paintSky() {
  const c = $('sky').getContext('2d'), w = 600, h = 13, img = c.createImageData(w, h), B = [0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5], mix = (a, b, t) => a.map((v, i) => v + (b[i] - v) * t);
  for (let x = 0; x < w; x++) for (let y = 0; y < h; y++) {
    const d = (B[(y & 3) << 2 | x & 3] + .5) / 16 - .5, u = clamp((x + d * 16) / w * 10 - .5, 0, 9), i = Math.min(8, u | 0), f = clamp((u - i - .25) * 2, 0, 1), v = clamp(Math.floor((y / h * 3 + d * .9) * 2) / 2, 0, 3), j = Math.min(2, v | 0);
    let q = mix(mix(S.skies[i][j], S.skies[i][j + 1], v - j), mix(S.skies[i + 1][j], S.skies[i + 1][j + 1], v - j), f); if (x % 60 === 0 && x) q = mix(q, [8, 5, 14], .6);
    img.data.set([...q, 255], (y * w + x) * 4);
  }
  c.putImageData(img, 0, 0);
}
function travel(s) { E.act('travel', clamp(s, 0, WHOLE - .5)); T.journey = clamp(s, 0, WHOLE - .5); seenAt = performance.now(); }
{ const j = $('journey'); let drag = false;
  const at = e => { const r = $('sky').getBoundingClientRect(); return clamp((e.clientX - r.left) / r.width, 0, .9995); };
  const tell = e => { const p = Math.floor(at(e) * 10); hint(j, 'Travel to ' + L.phases[p].replace(/^(Dawn|Noon|Dusk)/, 'the $1').replace(/^The F/, 'the F') + '. ' + L.places[p]); $('hint').textContent = j.dataset.hint; };
  j.onpointerdown = e => { drag = true; j.setPointerCapture(e.pointerId); $('head').style.left = at(e) * 100 + '%'; }; j.onpointermove = e => { tell(e); if (drag) $('head').style.left = at(e) * 100 + '%'; };
  j.onpointerup = e => { if (drag) travel(at(e) * WHOLE); drag = false; }; j.onpointercancel = () => { drag = false; };
  j.onkeydown = e => { const d = { ArrowRight: 1, ArrowUp: 1, ArrowLeft: -1, ArrowDown: -1 }[e.key]; if (d) { e.preventDefault(); travel(((T.phase + d + 10) % 10) * PHASE); } };
  j.busy = () => drag;
}

/* ---- state from the engine ---- */
E.on('ready', m => {
  m.params.forEach(p => { spec[p.id] = p; }); names = m.names;
  E.on('state', onState);
});
let built = false;
function build() {
  built = true; buildMix(); paintSky();
  const sp = choice(L.speeds, () => P['journey.speed'], n => set('journey.speed', n)); $('speed').append(...sp.childNodes); $('speed').view = () => [...$('speed').children].forEach((b, i) => b.setAttribute('aria-pressed', i === P['journey.speed']));
  Object.keys(drawers).forEach(n => { const b = button(n, '', () => openTab(n)); b.setAttribute('role', 'tab'); $('tabs').append(b); });
  names.worlds.forEach((w, i) => { const b = button('', '', () => choose(i)); b.append(el('b', '', titled(w.name)), el('span', '', full(w.lore))); $('worldlist').append(b); });
  names.presets.forEach((n, i) => { if (i >= 24) { const b = button('', '', () => choose(i)); b.append(el('b', '', titled(n.replace('SOUNDTRACK: ', '')))); $('pieces').append(b); } });
  const th = choice(L.themes.map(t => [t[1]]), () => L.themes.findIndex(t => t[0] === theme), n => setTheme(L.themes[n][0])); $('themes').append(...th.childNodes); setTheme(theme);
  views.push(...viewsIn($('dock')).filter(f => !panelViews.includes(f)), () => { $('play').setAttribute('aria-pressed', !!P['journey.play']); $('play').setAttribute('aria-label', P['journey.play'] ? 'Pause' : 'Play'); });
  $('go').disabled = false; refresh(); fit();
}
function onState(m) {
  T = m.tele; seenAt = performance.now();
  if (m.params) {
    Object.keys(spec).forEach((id, i) => { if (!(performance.now() - held[id] < 450)) P[id] = m.params[i]; });
    if (wantHome) { home = { ...P }; wantHome = false; } motif = m.motif; $('undo').disabled = !m.undo; built ? refresh() : build();
  }
}
E.on('dawn', m => { dawns.unshift({ at: Date.now(), snapshot: m.snapshot }); dawns.length = Math.min(6, dawns.length); store.set('dawns', dawns); wantHome = true; if (tab === 'Past worlds') openTab(tab, true); });
E.on('saved', m => { saved.unshift({ name: m.tag, at: Date.now(), snapshot: m.snapshot }); store.set('saved', saved); say('Saved ' + m.tag); if (tab === 'Past worlds') openTab(tab, true); });
E.on('failed', () => { $('go').textContent = 'The sound engine could not start here'; });
function choose(i) { wantHome = true; E.act('preset', i); $('worlds').close(); }
function setTheme(t) { theme = t; store.set('theme', t); S.set({ theme: t }); document.documentElement.style.setProperty('--light', { lantern: '#f2b84b', bloodmoon: '#f58a52', ghostmist: '#7fdcec', mossruin: '#e3c65a' }[t]); [...$('themes').children].forEach((b, i) => b.setAttribute('aria-pressed', L.themes[i][0] === t)); }

/* ---- buttons and keys ---- */
$('go').onclick = () => { E.act('travel', 0); E.start().catch(() => say('Sound is blocked in this browser')); begun = true; document.body.classList.remove('waiting'); $('begin').hidden = true; fit(); $('play').focus({ preventScroll: true }); $('play').blur(); };
$('play').onclick = () => set('journey.play', P['journey.play'] ? 0 : 1);
$('pick').onclick = () => { [...$('worldlist').children].forEach((b, i) => b.setAttribute('aria-pressed', i === T.world)); $('worlds').showModal(); };
$('gear').onclick = () => $('settings').showModal();
document.querySelectorAll('dialog').forEach(d => { d.onclick = e => { if (e.target === d || e.target.matches('[data-close]')) d.close(); }; });
$('roll').onclick = () => { E.act('roll'); }; $('undo').onclick = () => { wantHome = true; E.act('undo'); };
$('restart').onclick = () => { E.act('restart'); say('A new journey begins. The last world is in Past worlds'); };
$('lean').onclick = () => { const on = $('lean').getAttribute('aria-pressed') !== 'true'; $('lean').setAttribute('aria-pressed', on); $('lean').textContent = on ? 'On' : 'Off'; S.set({ parallax: on }); };
$('seed').onfocus = () => $('seed').select(); $('seed').onkeydown = e => { e.stopPropagation(); if (e.key === 'Enter') $('seed').blur(); if (e.key === 'Escape') { $('seed').value = six(T.seed); $('seed').blur(); } };
$('seed').onblur = () => { const v = $('seed').value.replace(/\D/g, ''); if (v && +v !== T.seed) E.act('seed', +v); else $('seed').value = six(T.seed); };
function quiet(on) { document.body.classList.toggle('quiet', on); $('show').hidden = !on; fit(); }
$('hide').onclick = () => quiet(true); $('show').onclick = () => quiet(false);
document.addEventListener('pointermove', e => { S.pointer((e.clientX / innerWidth - .5) * 2, (e.clientY / innerHeight - .5) * 2); document.body.classList.add('stir'); clearTimeout(quiet.t); quiet.t = setTimeout(() => document.body.classList.remove('stir'), 1800); });
document.addEventListener('keydown', e => {
  if (!begun || e.ctrlKey || e.metaKey || e.altKey || document.querySelector('dialog[open]') || e.target.matches('input:not([type=range]), select')) return;
  const n = Object.keys(drawers)[+e.key - 1];
  if (e.key === ' ' && !e.target.closest('button')) { e.preventDefault(); $('play').click(); } else if (e.key === 'h' || e.key === 'H') quiet(!document.body.classList.contains('quiet')); else if (e.key === 'Escape') { if (document.body.classList.contains('quiet')) quiet(false); else if (tab) openTab(tab); } else if (n && !document.body.classList.contains('quiet')) openTab(n);
});

/* ---- drawing ---- */
S.attach($('world'));
let size = '';
function fit() { const r = $('stage').getBoundingClientRect(), d = devicePixelRatio || 1, k = [r.width, r.height, d].join(); if (k !== size && r.width) { size = k; S.resize(r.width, r.height, d); } }
new ResizeObserver(fit).observe($('stage')); fit();
let drawnMotif = '', shown = {}, animT = 0, was = performance.now(), due = 0, prelude = -6;
const calm = matchMedia('(prefers-reduced-motion: reduce)').matches;
const put = (id, v, prop = 'textContent') => { if (shown[id] !== v) { shown[id] = v; $(id)[prop] = v; } };
function drawMotif() {
  const c = $('motif'); if (!c) return; const now = T.step & 15, key = motif.join() + now + P['gen.lock']; if (key === drawnMotif) return; drawnMotif = key;
  c.width = 128; c.height = 26; const g = c.getContext('2d');
  for (let i = 0; i < 16; i++) { const o = motif[16 + i], h = 3 + (motif[i] + (o + 1) * 5) * 1.25; g.fillStyle = i === now ? '#f4eefb' : P['gen.lock'] ? '#f2b84b' : '#a994f5'; g.fillRect(i * 8, 26 - h, 6, h); }
}
function frame(now) {
  requestAnimationFrame(frame); if (now < due - 2) return; due = Math.max(due + 1000 / 30, now - 5);
  const dt = Math.min(.1, (now - was) / 1000); was = now; animT += calm ? 0 : dt;
  if (!begun) { prelude = Math.min(-.1, prelude + dt); S.draw(calm ? -.1 : prelude, animT, dt, 1, 0); return; }
  if (!T) return;
  const rate = P['journey.play'] ? RATES[P['journey.speed']] : 0, j = Math.min(WHOLE - .01, T.journey + Math.min(.3, (performance.now() - seenAt) / 1000) * rate), loud = Math.max(...T.peak);
  S.set({ seed: T.seed }); S.draw(j, animT, dt, rate, clamp(loud * 1.6, 0, 1));
  put('name', titled(names.worlds[T.world].name)); put('lore', full(names.worlds[T.world].lore)); put('phase', L.phases[T.phase]); put('place', P['journey.play'] ? L.places[T.phase] : 'Paused');
  if (document.activeElement !== $('seed')) put('seed', six(T.seed), 'value'); else shown.seed = null;
  if (document.body.classList.contains('quiet')) return;
  if (!$('journey').busy()) $('head').style.left = j / WHOLE * 100 + '%'; $('journey').setAttribute('aria-valuenow', T.phase); $('journey').setAttribute('aria-valuetext', L.phases[T.phase]);
  L.layers.forEach((l, i) => { l.bar.style.transform = 'scaleX(' + clamp(1 - Math.exp(-T.layers[i] * [1.6, .45, 1, 2.4][i]), 0, 1).toFixed(3) + ')'; });
  if (shown.dock !== T.phase) { shown.dock = T.phase; const s = S.skies[T.phase][0], m = Math.max(...s), k = v => Math.round(12 + v / m * 22); document.documentElement.style.setProperty('--dock', `rgb(${k(s[0])},${Math.round(k(s[1]) * .85)},${k(s[2]) + 3})`); }
  drawMotif();
}
requestAnimationFrame(frame);
}
