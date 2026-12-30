/* SPDX-License-Identifier: MPL-2.0
 * Dusk & Dawn desktop interface: the living world.
 *
 * This is the pixel art engine from the Wallpaper Engine version (its ten-phase edition, whose scenes match the
 * instrument's journey), with these changes:
 *   - it shows the engine's true place in the journey instead of keeping its own clock
 *   - the seed shapes the land, so different seeds are different places
 *   - the Final Hour dissolves straight into a new Dawn, as the music does
 *   - the traveler is the FM-1 original: bare-headed, chestnut hair, cerulean tunic, leather pack
 * Use it through window.DDScene at the end of the file.
 */
(function () {
  'use strict';

  var W = 860, H = 360, GROUND_Y = 286;
  var INTRO_SEC = 6.0, PHASE_SEC = 120.0, PHASE_COUNT = 10;
  var CYCLE_SEC = PHASE_COUNT * PHASE_SEC, TOTAL_SEC = INTRO_SEC + CYCLE_SEC;
  var TAU = Math.PI * 2;

  var canvas = null, ctx = null, cfg = { theme: 'lantern', parallax: true, level: 0 };
  var imgData = null, bufMain = null, bufA = null, bufB = null, snap = null;
  var px = null, p32 = null, TW = 0, TH = 0;   /* current draw target */
  var LAY = {}, sprites = {}, puddle = null, TERR = 0, STAR = 0;   /* TERR, STAR: how the seed moves the land and the sky */

  function mkBuf(w, h, u8) { u8 = u8 || new Uint8ClampedArray(w * h * 4); return { u8: u8, u32: new Uint32Array(u8.buffer), w: w, h: h }; }
  function target(b) { px = b.u8; p32 = b.u32; TW = b.w; TH = b.h; }

  function resizeCanvas(cssW, cssH, dpr) {
    var vw = Math.max(1, cssW * dpr), vh = Math.max(1, cssH * dpr);
    var S = Math.max(1, Math.round(Math.min(vh / 300, vw / 420)));
    var nw = Math.max(240, Math.ceil(vw / S)), nh = Math.max(150, Math.ceil(vh / S));
    /* exact integer scale in device pixels: the canvas may overhang by <1 art pixel, never stretches */
    canvas.style.width = (nw * S / dpr) + 'px'; canvas.style.height = (nh * S / dpr) + 'px';
    if (nw === W && nh === H && imgData) return;
    W = nw; H = nh; canvas.width = W; canvas.height = H;
    imgData = ctx.createImageData(W, H);
    bufMain = mkBuf(W, H, imgData.data); bufA = mkBuf(W, H); bufB = mkBuf(W, H); snap = null; puddle = null; sprites = {};
    target(bufMain);

    GROUND_Y = Math.round(H * 0.7944);
    var P = H > W, heroX = Math.round(W * (P ? 0.30 : 0.36)), moundX = Math.round(W * (P ? 0.30 : 0.377));
    var tGrave = Math.round(W * 0.823);
    LAY = {
      isPortrait: P, scaleW: W / 860,
      moonX: Math.round(W * 0.50), moonY: Math.round(H * 0.228), moonScale: P ? 0.82 : 1,
      heroX: heroX, campX: heroX + 38,
      walkX: Math.round(W * (P ? 0.34 : 0.372)), walkSpan: Math.round(W * 0.112),
      moundX: moundX, stoneX: moundX + 48,
      towerX: [Math.round(W * 0.137), Math.round(W * 0.833), Math.round(W * 0.81), tGrave],
      volcanoX: Math.round(W * 0.191), volcanoTop: Math.max(40, GROUND_Y - 172),
      townX: Math.round(W * 0.744), millX: Math.round(W * 0.62), mausX: Math.round(W * 0.19),
      gateX: Math.max(moundX + 100, tGrave - 122),
      introX: Math.round(W * 0.30), introSpan: 52
    };
  }

  /* ---- Maths, noise ---- */
  var BAYER4 = [0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5].map(function (v) { return (v + 0.5) / 16; });
  function bayer(x, y) { return BAYER4[((y & 3) << 2) | (x & 3)]; }
  function hash32(a, b) {
    var x = (a ^ Math.imul(b, 0x9E3779B9) ^ 0xA511E9B3) >>> 0;
    x ^= x >>> 16; x = Math.imul(x, 0x7FEB352D) >>> 0;
    x ^= x >>> 15; x = Math.imul(x, 0x846CA68B) >>> 0;
    x ^= x >>> 16; return x >>> 0;
  }
  function h01(a, b) { return hash32(a, b) / 4294967296; }
  function noise1(x, s) { var i = Math.floor(x), f = x - i; f = f * f * (3 - 2 * f); return h01(s, i) * (1 - f) + h01(s, i + 1) * f; }
  function noise2(x, y, s) {
    var iy = Math.floor(y), f = y - iy; f = f * f * (3 - 2 * f);
    return noise1(x, s + iy * 7919) * (1 - f) + noise1(x, s + (iy + 1) * 7919) * f;
  }
  function clamp(x, lo, hi) { return x < lo ? lo : (x > hi ? hi : x); }
  function lerp(a, b, t) { return a + (b - a) * t; }
  function smoothstep(a, b, x) { var t = clamp((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
  function frac(x) { return x - Math.floor(x); }
  function mod(a, n) { return ((a % n) + n) % n; }
  function mixC(a, b, t) { t = clamp(t, 0, 1); return [a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t]; }
  function mulC(a, b) { return [a[0] * b[0], a[1] * b[1], a[2] * b[2]]; }
  function pack(c) { return ((255 << 24) | (clamp(c[2] + 0.5, 0, 255) << 16) | (clamp(c[1] + 0.5, 0, 255) << 8) | clamp(c[0] + 0.5, 0, 255)) >>> 0; }
  function wrap(base, off, span, pad) { return mod(base - off, span) - pad; }
  function gust(x, T) { return Math.sin(x * 0.021 - T * 1.15) * 0.6 + Math.sin(x * 0.047 - T * 1.9 + 1.3) * 0.4; }
  /* flame/lantern flicker: smooth noise, never a metronomic sine */
  function flick(T, s) { return noise1(T * 5.5, 900 + s) * 0.65 + noise1(T * 13, 950 + s) * 0.35; }

  /* ---- Primitives (clip to current target) ---- */
  function pset(x, y, c) {
    x = Math.floor(x); y = Math.floor(y);
    if (x < 0 || y < 0 || x >= TW || y >= TH) return;
    p32[y * TW + x] = pack(c);
  }
  function pblend(x, y, c, a) {
    x = Math.floor(x); y = Math.floor(y);
    if (x < 0 || y < 0 || x >= TW || y >= TH || a <= 0) return;
    if (a > 1) a = 1;
    var i = (y * TW + x) << 2, ia = 1 - a;
    px[i] = px[i] * ia + c[0] * a; px[i + 1] = px[i + 1] * ia + c[1] * a; px[i + 2] = px[i + 2] * ia + c[2] * a;
  }
  function padd(x, y, c, a) {
    x = Math.floor(x); y = Math.floor(y);
    if (x < 0 || y < 0 || x >= TW || y >= TH || a <= 0) return;
    var i = (y * TW + x) << 2;
    px[i] += c[0] * a; px[i + 1] += c[1] * a; px[i + 2] += c[2] * a;
  }
  function rect(x, y, w, h, c) {
    x = Math.floor(x); y = Math.floor(y); w = Math.floor(w); h = Math.floor(h);
    var x0 = Math.max(0, x), y0 = Math.max(0, y), x1 = Math.min(TW, x + w), y1 = Math.min(TH, y + h), v = pack(c);
    if (x1 <= x0) return;
    for (var yy = y0; yy < y1; yy++) p32.fill(v, yy * TW + x0, yy * TW + x1);
  }
  function rectBlend(x, y, w, h, c, a) {
    if (a <= 0) return;
    x = Math.floor(x); y = Math.floor(y); w = Math.floor(w); h = Math.floor(h);
    var x0 = Math.max(0, x), y0 = Math.max(0, y), x1 = Math.min(TW, x + w), y1 = Math.min(TH, y + h), ia = 1 - a;
    var r = c[0] * a, g = c[1] * a, b = c[2] * a;
    for (var yy = y0; yy < y1; yy++) for (var i = (yy * TW + x0) << 2, e = (yy * TW + x1) << 2; i < e; i += 4) {
      px[i] = px[i] * ia + r; px[i + 1] = px[i + 1] * ia + g; px[i + 2] = px[i + 2] * ia + b;
    }
  }
  function ellipse(cx, cy, rx, ry, c) {
    cx = Math.round(cx); cy = Math.round(cy);
    for (var dy = -Math.floor(ry); dy <= ry; dy++) {
      var m = Math.floor(rx * Math.sqrt(Math.max(0, 1 - (dy * dy) / (ry * ry + 0.01))) + 0.3);
      rect(cx - m, cy + dy, m * 2 + 1, 1, c);
    }
  }
  function circle(cx, cy, r, c) { ellipse(cx, cy, r, r, c); }
  function line(x0, y0, x1, y1, c, a) {
    var n = Math.max(1, Math.ceil(Math.max(Math.abs(x1 - x0), Math.abs(y1 - y0))));
    for (var i = 0; i <= n; i++) {
      var x = Math.round(x0 + (x1 - x0) * i / n), y = Math.round(y0 + (y1 - y0) * i / n);
      if (a === undefined) pset(x, y, c); else pblend(x, y, c, a);
    }
  }
  /* Tapered limb with a lit and a shaded side */
  var LX = 1;
  function limb(x0, y0, x1, y1, r0, r1, c, cd) {
    var R = Math.max(r0, r1), dx = x1 - x0, dy = y1 - y0, L2 = dx * dx + dy * dy || 1e-6;
    var vc = pack(c), vd = pack(cd || c);
    var ax = Math.max(0, Math.floor(Math.min(x0, x1) - R)), bx = Math.min(TW - 1, Math.ceil(Math.max(x0, x1) + R));
    var ay = Math.max(0, Math.floor(Math.min(y0, y1) - R)), by = Math.min(TH - 1, Math.ceil(Math.max(y0, y1) + R));
    for (var y = ay; y <= by; y++) for (var x = ax; x <= bx; x++) {
      var t = clamp(((x - x0) * dx + (y - y0) * dy) / L2, 0, 1), ex = x - x0 - dx * t, ey = y - y0 - dy * t, r = r0 + (r1 - r0) * t;
      if (ex * ex + ey * ey <= r * r) p32[y * TW + x] = (ex * LX - ey * 0.55 < -r * 0.30) ? vd : vc;
    }
  }

  /* Soft light: smooth falloff, ordered-dither rounding, optional vertical squash */
  var FALL = new Float32Array(257);
  for (var fi = 0; fi <= 256; fi++) { var fq = 1 - Math.sqrt(fi / 256); FALL[fi] = fq * fq * (3 - 2 * fq) * 0.75 + fq * fq * fq * 0.25; }
  function halo(cx, cy, r, c, a, additive, squash, maxY) {
    if (r < 1.5 || a <= 0) return;
    squash = squash || 1; cx = Math.round(cx); cy = Math.round(cy);
    var k = 256 / (r * r), u = 256; while (u > 0 && FALL[u] * a < 0.004) u--;   /* skip the invisible rim */
    var re2 = r * r * (u + 1) / 257, ry = Math.sqrt(re2) * squash, y0 = Math.max(0, Math.ceil(cy - ry)), y1 = Math.min(maxY === undefined ? TH - 1 : maxY, TH - 1, Math.floor(cy + ry));
    for (var y = y0; y <= y1; y++) {
      var ey = (y - cy) / squash, ey2 = ey * ey, m = Math.floor(Math.sqrt(Math.max(0, re2 - ey2)));
      var x0 = Math.max(0, cx - m), x1 = Math.min(TW - 1, cx + m), i = (y * TW + x0) << 2, by = (y & 3) << 2;
      for (var x = x0; x <= x1; x++, i += 4) {
        var ex = x - cx, f = FALL[((ex * ex + ey2) * k) | 0] * a, d = BAYER4[by | (x & 3)] - 0.5;
        if (additive) { px[i] += c[0] * f + d; px[i + 1] += c[1] * f + d; px[i + 2] += c[2] * f + d; }
        else { px[i] += (c[0] - px[i]) * f + d; px[i + 1] += (c[1] - px[i + 1]) * f + d; px[i + 2] += (c[2] - px[i + 2]) * f + d; }
      }
    }
  }
  /* Vertical gradient with real per-pixel ordered dithering */
  function gradient(y0, y1, cols, levels) {
    var n = cols.length - 1, span = Math.max(1, y1 - y0), pat = [0, 0, 0, 0];
    for (var y = Math.max(0, y0); y < Math.min(TH, y1); y++) {
      var u = clamp((y - y0) / span, 0, 0.9999) * n, s = u | 0, q = (u - s) * levels, qi = q | 0, qf = q - qi;
      var a = pack(mixC(cols[s], cols[s + 1], qi / levels)), b = pack(mixC(cols[s], cols[s + 1], (qi + 1) / levels));
      for (var k = 0; k < 4; k++) pat[k] = qf > bayer(k, y) ? b : a;
      for (var x = 0, i = y * TW; x < TW; x++, i++) p32[i] = pat[x & 3];
    }
  }
  /* Filled ridge line with lit crest */
  function ridge(fn, base, c, crest, crestPx) {
    var v = pack(c), vc = pack(crest || c); crestPx = crestPx || 1;
    for (var x = 0; x < TW; x++) {
      var top = Math.max(0, Math.round(base - fn(x)));
      for (var y = top, i = top * TW + x; y < base; y++, i += TW)
        p32[i] = (y - top < crestPx || (y - top < crestPx + 3 && bayer(x, y) > 0.35 + (y - top - crestPx) * 0.2)) ? vc : v;
    }
  }
  /* Drifting mist with no rectangular edges */
  function mist(yc, half, c, a, T, speed, seed) {
    for (var x = 0; x < TW; x++) {
      var n = noise1((x + T * speed) * 0.011, seed) * 0.65 + noise1((x + T * speed * 1.7) * 0.031, seed + 5) * 0.35;
      var hh = half * (0.45 + n), aa = a * smoothstep(0.18, 0.85, n);
      if (aa < 0.01) continue;
      for (var y = Math.max(0, Math.ceil(yc - hh)); y <= Math.min(TH - 1, yc + hh); y++) {
        var q = 1 - Math.abs(y - yc) / hh, f = aa * q * q * (3 - 2 * q), i = (y * TW + x) << 2, d = bayer(x, y) - 0.5;
        px[i] += (c[0] - px[i]) * f + d; px[i + 1] += (c[1] - px[i + 1]) * f + d; px[i + 2] += (c[2] - px[i + 2]) * f + d;
      }
    }
  }
  function blade(x, y, h, bend, c) { for (var k = 0; k < h; k++) { var q = k / h; pset(x + Math.round(bend * q * q), y - k, c); } }

  /* ---- Tone sprites: shape cached once as palette indices, coloured at draw time ---- */
  function Tone(w, h, ox, oy) { this.w = w; this.h = h; this.ox = ox; this.oy = oy; this.d = new Uint8Array(w * h); }
  Tone.prototype.put = function (x, y, t) { x = Math.round(x) + this.ox; y = Math.round(y) + this.oy; if (x >= 0 && y >= 0 && x < this.w && y < this.h) this.d[y * this.w + x] = t; };
  Tone.prototype.get = function (x, y) { x += this.ox; y += this.oy; return (x >= 0 && y >= 0 && x < this.w && y < this.h) ? this.d[y * this.w + x] : 0; };
  Tone.prototype.box = function (x, y, w, h, t) { for (var j = 0; j < h; j++) for (var i = 0; i < w; i++) this.put(x + i, y + j, t); };
  /* cluster of spheres shaded as one mass: tones 1 (shadow) .. 4 (light) */
  Tone.prototype.puffs = function (cs, floorY, rough, seed) {
    for (var y = -this.oy; y < this.h - this.oy; y++) for (var x = -this.ox; x < this.w - this.ox; x++) {
      if (y > floorY) continue;
      var best = -1, L = 0, wob = (noise2(x * 0.35, y * 0.35, seed) - 0.5) * rough;
      for (var i = 0; i < cs.length; i++) {
        var c = cs[i], dx = x - c[0], dy = y - c[1], r = c[2] + wob * 3, z2 = r * r - dx * dx - dy * dy;
        if (z2 > 0) { var z = Math.sqrt(z2); if (z > best) { best = z; L = (-dx * 0.42 - dy * 0.82 + z * 0.35) / r; } }
      }
      if (best < 0) continue;
      L += wob * 0.55 + (bayer(x + 64, y + 64) - 0.5) * 0.22;
      this.put(x, y, L > 0.72 ? 4 : (L > 0.38 ? 3 : (L > -0.02 ? 2 : 1)));
    }
    return this;
  };
  Tone.prototype.limb = function (x0, y0, x1, y1, r0, r1, t, tl) {
    var n = Math.ceil(Math.hypot(x1 - x0, y1 - y0) * 1.5) + 1;
    for (var i = 0; i <= n; i++) {
      var q = i / n, r = lerp(r0, r1, q), cx = lerp(x0, x1, q), cy = lerp(y0, y1, q);
      for (var dy = -Math.ceil(r); dy <= r; dy++) for (var dx = -Math.ceil(r); dx <= r; dx++) if (dx * dx + dy * dy <= r * r + 0.2) this.put(cx + dx, cy + dy, dx < -r * 0.45 ? tl : t);
    }
  };
  Tone.prototype.draw = function (x, y, pal, alpha, mirror) {
    x = Math.round(x) - (mirror ? this.w - 1 - this.ox : this.ox); y = Math.round(y) - this.oy;
    if (x >= TW || x + this.w <= 0) return;
    var cols = pal.map(function (c) { return c ? pack(c) : 0; });
    for (var j = Math.max(0, -y); j < this.h && y + j < TH; j++) for (var i = Math.max(0, -x); i < this.w && x + i < TW; i++) {
      var t = this.d[j * this.w + (mirror ? this.w - 1 - i : i)];
      if (!t || !pal[t]) continue;
      var k = (y + j) * TW + x + i;
      if (alpha === undefined) p32[k] = cols[t];
      else { var c = pal[t], q = k << 2; px[q] += (c[0] - px[q]) * alpha; px[q + 1] += (c[1] - px[q + 1]) * alpha; px[q + 2] += (c[2] - px[q + 2]) * alpha; }
    }
  };
  function sprite(key, make) { return sprites[key] || (sprites[key] = make()); }

  /* ---- Sky ---- */
  function drawStars(S, T) {
    var gy = GROUND_Y, dawn = S.phase === 0 || S.phase === 3 || S.phase === 6, k = dawn ? 0.55 : 1, i, h;
    var mw = Math.round(520 * LAY.scaleW);
    for (i = 0; i < mw; i++) {           /* milky way: soft diagonal river of dust */
      h = hash32(0x1111B, i);
      var bx = h % W, off = (h01(i, 77) + h01(i, 78) + h01(i, 79) - 1.5) * 62, by = gy * 0.08 + (bx / W) * gy * 0.42 + off;
      if (by > 1) padd(bx, by, (h & 8) ? [150, 150, 222] : [206, 176, 220], k * (0.05 + ((h >>> 5) & 7) * 0.018));
    }
    var n = Math.round((dawn ? 80 : 150) * LAY.scaleW + 14);
    for (i = 0; i < n; i++) {
      h = hash32(0x57A45 ^ STAR, i);
      var sx = mod((h % W) + S.mx * 0.08, W), sy = 4 + ((h >>> 9) % ((gy * 0.72) | 0)), fade = 1 - smoothstep(gy * 0.35, gy * 0.74, sy);
      var tw = noise1(T * (0.5 + (h & 7) * 0.12) + i * 3.1, 31), a = (0.25 + tw * 0.75) * fade * k;
      var c = (i & 3) === 0 ? [255, 224, 162] : ((i & 7) === 1 ? [174, 216, 255] : [236, 234, 255]);
      padd(sx, sy, c, a);
      if ((i & 7) === 0) { var g = smoothstep(0.45, 0.95, tw) * a * 0.55; padd(sx - 1, sy, c, g); padd(sx + 1, sy, c, g); padd(sx, sy - 1, c, g); padd(sx, sy + 1, c, g); }
    }
    var cyc = mod(T, 23.5);
    if (cyc < 1.3) {
      var hs = hash32(0x54007, Math.floor(T / 23.5)), p = cyc / 1.3, e = 1 - (1 - p) * (1 - p);
      var hx = W * 0.1 + (hs % Math.round(W * 0.6)) + e * 150, hy = 14 + ((hs >>> 8) % 60) + e * 52, L = 34 * Math.sin(Math.PI * Math.min(1, p * 1.1 + 0.05));
      for (var s = 0; s < L; s++) padd(hx - s, hy - s * 0.35, [255, 240, 214], Math.pow(1 - s / L, 1.6) * Math.sin(Math.PI * p));
    }
  }

  function cloudSprite(k) {
    return sprite('cloud' + k, function () {
      var w = 44 + (hash32(0xC1, k) % 40), cs = [], n = 7 + (k % 3);
      for (var i = 0; i < n; i++) {
        var u = i / (n - 1), env = Math.sin(Math.PI * (0.12 + u * 0.76));
        cs.push([(u - 0.5) * w * 1.7, -env * (5 + h01(k, i) * 9), 6 + env * (6 + h01(k, i + 20) * 9)]);
      }
      return new Tone(w * 2 + 50, 48, w + 25, 38).puffs(cs, 4, 1.5, 300 + k);
    });
  }
  function drawClouds(S, T, front) {
    var p = S.pal, hz = p[3], noon = S.noon, wh = S.phase === 1 ? [255, 252, 246] : mixC([232, 234, 232], hz, 0.35);
    var pal = noon ? [0, mixC(p[1], hz, 0.35), mixC(p[2], wh, 0.35), mixC(p[2], wh, 0.75), wh]
                   : [0, mixC(p[1], p[0], 0.4), mixC(p[1], p[2], 0.35), mixC(p[1], p[2], 0.8), mixC(p[2], hz, 0.55)];
    var n = front ? 4 : 6, span = W + 260;
    for (var i = 0; i < n; i++) {
      var h = hash32(front ? 0xC10D5 : 0xC1445, i), sp = cloudSprite((front ? 0 : 4) + (i % 4));
      var x = wrap((i + 0.3 + (h & 63) / 110) * span / n, T * (front ? 3.4 : 1.7) + S.scroll * (front ? 0.05 : 0.025) - S.mx * (front ? 0.2 : 0.1), span, 130);
      var y = GROUND_Y * (front ? 0.40 : 0.16) + ((h >>> 8) % 26);
      var al = noon ? (front ? 0.92 : 0.72) : (front ? 0.55 : 0.34);
      sp.draw(x, y, pal, al);
    }
  }

  function drawBirds(S, T) {
    var crow = S.phase >= 8, c = crow ? [14, 9, 20] : (S.noon ? [44, 58, 80] : [30, 24, 40]), n = crow ? 7 : 6;
    for (var i = 0; i < n; i++) {
      var h = hash32(0xB14D5, i), x, y, dir = 1;
      if (crow) {
        var a = T * (0.26 + (i & 3) * 0.05) + i * 1.1;
        x = LAY.towerX[3] + Math.cos(a) * (50 + (i % 3) * 20) + S.mx * 0.25; y = GROUND_Y - 172 + Math.sin(a) * (15 + (i & 1) * 9); dir = Math.sin(a) > 0 ? -1 : 1;
      } else {                              /* loose V formation */
        x = wrap(60 - ((i + 1) >> 1) * 13, -T * 11, W + 240, 90) + S.mx * 0.18; y = 74 + ((i + 1) >> 1) * (i & 1 ? 6 : -5) + noise1(T * 0.6 + i * 9, 5) * 7;
      }
      var glide = noise1(T * 0.45 + i * 7.3, 12) > 0.58, f = glide ? 0.35 : Math.sin(T * (crow ? 8 : 9.5) + i * 2.1), L = crow ? 5 : 4;
      pset(x, y, c); pset(x + dir, y, c); if (crow) pset(x - dir, y, c);
      for (var w = 1; w <= L; w++) { var up = w < 3 ? f * w * 0.9 : f * (1.8 + (w - 2) * 0.35) - (w - 2) * 0.35 * (f > 0 ? 1 : -1); pset(x - w, Math.round(y - up), c); pset(x + w, Math.round(y - up), c); }
    }
  }

  /* ---- Weeping Moon: the original v2 face (same proportions, stone, brows, sockets,
   * eyes, mouth), with cleaner edges, wet eyes, glossier tears and subtle life. ---- */
  function moonSprite(r) {
    return sprite('moon' + r, function () {
      var s = new Tone(r * 2 + 3, r * 2 + 3, r + 1, r + 1), x, y;
      for (y = -r; y <= r; y++) for (x = -r; x <= r; x++) {
        if (x * x + y * y >= r * r) continue;
        var nx = x / r, ny = y / r, nz = Math.sqrt(Math.max(0, 1 - nx * nx - ny * ny));
        var L = clamp((-0.44 * nx - 0.50 * ny + 0.74 * nz) * 1.12 + 0.08, 0, 1) + Math.sin(nx * 5.2 + 0.8) * Math.cos(ny * 4.4 - 0.5) * 0.10 - (bayer(x + 128, y + 128) - 0.5) * 0.16;
        s.put(x, y, L > 0.68 ? 4 : (L > 0.42 ? 3 : (L > 0.22 ? 2 : 1)));
      }
      [[-0.42, -0.56, 0.15], [0.34, -0.60, 0.12], [-0.64, -0.06, 0.10], [0.62, 0.14, 0.11], [-0.10, -0.72, 0.08]].forEach(function (c) {
        var cr = Math.max(2, (r * c[2]) | 0), cx = Math.trunc(r * c[0]), cy = Math.trunc(r * c[1]);
        for (y = -cr - 1; y <= cr + 1; y++) for (x = -cr - 1; x <= cr + 1; x++) {
          var d = x * x + y * y, d1 = (x - 1) * (x - 1) + (y - 1) * (y - 1), t = 0;
          if (d <= cr * cr) t = (d1 <= (cr - 2) * (cr - 2) && cr >= 3) ? 2 : 1;       /* bowl: shadowed rim, paler floor */
          else if (d1 <= cr * cr) t = 5;                                             /* lit lower lip */
          if (t && s.get(cx + x, cy + y)) s.put(cx + x, cy + y, t);
        }
      });
      return s;
    });
  }
  function drawMoon(S, T) {
    var ph = S.phase, noon = S.noon, culm = S.culm, th = S.th, r = Math.round([22, 26, 30, 34, 38, 42, 46, 50, 54, 58][ph] * LAY.moonScale), i, s, k;
    var mx = Math.round(LAY.moonX + S.mx * 0.14), my = Math.round(LAY.moonY + ph * 4 + S.my * 0.10 + culm * 10), dread = ph / 9, pulse = 0.5 + 0.5 * Math.sin(T * 1.7);
    var aura = noon ? mixC([252, 246, 242], [244, 108, 128], ph >= 6 ? 0.35 : 0.08) : mixC(th.aura, [244, 58, 86], dread * 0.65);
    aura = mixC(aura, [255, 242, 198], culm);
    halo(mx, my, r * 2.3 + 34 + culm * 44, aura, (noon ? 0.13 : 0.18) + dread * 0.07 + culm * 0.26 + pulse * 0.02 + S.audio * 0.10, true);
    halo(mx, my, r * 1.4 + 8, aura, 0.24 + S.audio * 0.08, true);
    var stDk = noon ? [102, 108, 134] : [82, 78, 110], stMar = noon ? [154, 158, 182] : [132, 128, 162], stMid = noon ? [206, 210, 226] : [188, 184, 218], stHi = noon ? [244, 244, 252] : [238, 234, 250];
    var cav = [18, 7, 22], blDk = [126, 10, 24], blMid = [216, 22, 46], blHi = [255, 96, 118];
    moonSprite(r).draw(mx, my, [0, stDk, stMar, stMid, stHi, mixC(stMid, stHi, 0.55)]);
    if (ph >= 6) for (var y = Math.round(r * 0.05); y < r; y++) {            /* blood-lit lower right limb */
      var w = Math.floor(Math.sqrt(Math.max(0, r * r - y * y - 1)));
      for (k = 0; k < 4; k++) if (w - k > r * 0.25) pblend(mx + w - k, my + y, blMid, (0.42 + culm * 0.3) * (1 - k / 4) * smoothstep(0.05, 0.4, y / r));
    }
    /* cracks: spread from the forehead as the days darken */
    var crackC = ph >= 9 ? mixC(blMid, [255, 200, 78], 0.28 + pulse * 0.28) : (ph >= 6 ? mixC(stDk, blMid, 0.60 + pulse * 0.25) : stDk);
    crackC = mixC(crackC, [255, 250, 234], culm);
    var cn = Math.round(r * (0.26 + dread * 0.24));
    for (s = 0; s < (ph >= 8 ? 3 : 2); s++) {
      var kx = mx + [-0.20, 0.30, -0.56][s] * r, ky = my + [-0.84, -0.62, -0.44][s] * r, sl = [-0.45, 0.85, 0.30][s];
      for (i = 0; i < cn * [1, 0.8, 0.5][s]; i++) { kx += sl + (noise1(i * 0.5, 60 + s) - 0.5) * 1.5; if ((kx - mx) * (kx - mx) + (ky + i - my) * (ky + i - my) < (r - 1) * (r - 1)) pset(kx, ky + i, crackC); }
    }

    /* ---- the face ---- */
    var ex = (r * 0.37) | 0, ey = Math.round(my - r * 0.14), ew = Math.max(4, (r * 0.22) | 0), eh = Math.max(3, (r * 0.17) | 0), er = Math.max(2, eh - 1);
    var boost = clamp(S.audio * 1.45 + pulse * 0.25, 0, 1);
    var eyeC = ph >= 6 ? mixC(blMid, [255, 200, 76], 0.30 + boost * 0.42) : mixC(stHi, blHi, 0.38 + dread * 0.52);
    eyeC = mixC(eyeC, [255, 250, 232], culm);
    /* a slow, heavy blink; now and then a second one, as if holding back tears */
    var bt = mod(T + 2, 11.5), bl = bt < 0.9 ? Math.sin(Math.PI * bt / 0.9) : (bt > 1.2 && bt < 1.8 ? 0.7 * Math.sin(Math.PI * (bt - 1.2) / 0.6) : 0);
    var gx = Math.round(clamp((noise1(T * 0.17, 70) - 0.5) * 2 + S.mxN * 1.2, -1, 1) * (r > 40 ? 2 : 1)), gy = Math.round(clamp(S.myN, -1, 1));
    var grief = noise1(T * 0.22, 73) > 0.62 && r > 28 ? 1 : 0;               /* inner brows lift as sorrow swells */
    if (ph >= 5) for (s = -1; s <= 1; s += 2) halo(mx + s * ex, ey, ew * 2.4, eyeC, 0.09 + boost * 0.12, true);
    for (s = -1; s <= 1; s += 2) {
      var ox = mx + s * ex, sock = [];
      for (k = -eh - 1; k <= eh + 1; k++) {                                   /* original socket: box with a rounded middle */
        var hw = Math.abs(k) < eh ? ew : 0, cw = Math.abs(k) <= eh ? Math.floor(Math.sqrt(eh * eh - k * k)) : -1;
        if (Math.abs(k) === eh - 1) hw = ew - 1;
        hw = Math.max(hw, cw); if (Math.abs(k) > eh) continue;
        rect(ox - hw, ey + k, hw * 2 + 1, 1, cav); sock.push([k, hw]);
      }
      circle(ox + gx, ey + 1 + gy, er, mixC(eyeC, blDk, 0.30));               /* darker iris rim */
      circle(ox + gx, ey + 1 + gy, Math.max(1, er - 1), eyeC);
      if (er > 3) for (k = -er + 2; k <= er - 2; k++) pblend(ox + gx + k, ey + 1 + gy + Math.round(Math.sqrt((er - 1.5) * (er - 1.5) - k * k * 0.8)), [255, 236, 214], 0.45);   /* light pooling in wet eyes */
      var gs = er > 5 ? 2 : 1; rect(ox + gx - (er >> 1) + (s < 0 ? 1 : 0), ey - 1 + gy, gs, gs, [255, 254, 250]);
      if (er > 4 && noise1(T * 1.6 + s, 74) > 0.35) pset(ox + gx + (er >> 1), ey + 2 + gy, mixC(eyeC, [255, 255, 255], 0.65));
      if (bl > 0.04) for (i = -ew; i <= ew; i++) {                            /* lid slides out from under the brow, column by column */
        var u = clamp((ew + 2 - s * i) / (ew * 2 + 4), 0, 1), top = ey - ((u * (eh + 3)) | 0), sag = Math.round((1 - (i * i) / (ew * ew)) * 1.4), bot = ey + eh - 1 + sag, lo = Math.round(lerp(top, bot, bl));
        if (top < ey - eh) top = ey - eh;
        for (k = top; k <= lo; k++) pset(ox + i, k, k === lo ? cav : (k < top + 2 ? stMar : (k > lo - 3 && Math.abs(i) < ew * 0.6 ? mixC(stMid, stHi, 0.6) : stMid)));
      }
      pblend(ox - ew + 1, ey + eh + 1, stMar, 0.7); rectBlend(ox - ew + 2, ey + eh + 1, ew * 2 - 3, 1, stMar, 0.8);   /* tired lower lid */
      if (r > 36) rectBlend(ox - ew + 4, ey + eh + 3, ew * 2 - 7, 1, stMid, 0.8);
      /* heavy slanted brow pressing on the eye, exactly as drawn originally */
      var bn = ew * 2 + 4, th2 = r > 48 ? 3 : 2;
      for (i = 0; i < bn; i++) {
        var q = i / bn, lift = ((i * (eh + 3)) / bn | 0) + (q > 0.6 ? grief : 0), bx = ox + s * (ew + 2 - i);
        rect(bx, ey - 2 - lift - (th2 - 2), 1, th2, cav); rect(bx - 1 + (s < 0 ? 0 : 1), ey - 2 - lift, 1, 2, cav);
        pset(bx, ey - 3 - lift - (th2 - 2), stHi);
      }
      if (r > 34) { line(ox - s * (ew + 1), ey - eh - 4 - grief, ox - s * (ew + 2), ey - eh - 8 - grief, stMar); }     /* furrow */
    }
    rect(mx - 2, ey + 2, 4, (r * 0.30) | 0, stMar); rect(mx - 1, ey + 2, 2, (r * 0.28) | 0, stDk);                    /* nose */

    /* tears: the same thick, rippling blood streams, now glossy and flowing down smoothly */
    var tw = Math.max(2, ((r * 0.08) + (ph >= 6 ? 1 : 0)) | 0), slen = ((r * 0.92) + (ph >= 6 ? 12 : 4)) | 0, ends = [0, 0];
    for (s = -1; s <= 1; s += 2) for (i = 0; i < slen; i++) {
      var ty = ey + eh + i, tx = Math.round(mx + s * (ex + i / 7 - Math.sin(T * 1.3 - i * 0.24) * 0.9)), dd = (tx - mx) * (tx - mx) + (ty - my) * (ty - my);
      if (dd >= r * r) break;
      var x0 = s < 0 ? tx : tx - tw + 1, f = mod(i - T * 9 + (s > 0 ? 3 : 0), 8);
      rect(x0, ty, tw, 1, blMid); pset(s < 0 ? x0 - 1 : x0 + tw, ty, blDk);
      if (f < 4) pset(x0 + (tw > 3 ? 1 : 0), ty, f < 1 ? [255, 176, 186] : blHi); if (f < 1 && tw > 3) pset(x0 + 2, ty, blHi); if (f > 6.5) pset(x0 + tw - 1, ty, blDk);
      ends[s < 0 ? 0 : 1] = [x0 + (tw >> 1), ty];
    }
    /* drops swell at the end of each stream, let go, and accelerate */
    var n = 4 + (ph >= 3 ? 2 : 0) + (ph >= 6 ? 4 : 0);
    for (i = 0; i < n; i++) {
      var e = ends[i & 1], per = 2.9 + (i % 3) * 0.6, pt = mod(T + i * 1.31, per), ft = Math.max(0, pt - 0.6), dx = e[0] + ((i >> 1) ? ((i * 7) % 9) - 4 : 0), dy = e[1] + 1 + 62 * ft * ft, len = 2 + Math.min(4, ft * 4);
      if (dy < GROUND_Y - 4) { var da = Math.min(1, pt * 2.5); rectBlend(dx, dy, 2, 2, blHi, da); for (k = 1; k < len; k++) pblend(dx, dy - k, k < 2 ? blMid : blDk, da * (1 - k / len)); }
    }
    /* the frown, with a faint tremble */
    var fy = (my + r * 0.36) | 0, mw = (r * 0.40) | 0, mT = Math.max(2, (r * 0.10) | 0), tr = noise1(T * 0.5, 82) > 0.6;
    for (i = -mw; i <= mw; i++) {
      var cy = fy + (((i * i) / Math.max(8, r * 0.56)) | 0) + (tr && Math.abs(i) < mw * 0.35 && Math.sin(T * 13) > 0 ? 1 : 0), lh = Math.max(1, mT - (((Math.abs(i) * mT) / (mw + 4)) | 0));
      rect(mx + i, cy, 1, lh + 1, cav); if (Math.abs(i) < mw * 0.75) pset(mx + i, cy + lh + 1, stDk);
    }
  }

  /* ---- Gothic Clock Tower ---- */
  /* tones: 1 deep 2 dark 3 mid 4 light 5 rim 6 window 7 slate 8 slate-light */
  function towerSprite(sc) {
    return sprite('tower' + sc, function () {
      var w = [24, 34, 42][sc], h = [84, 114, 142][sc], bw = w - 8, bh = [20, 27, 35][sc], rh = [27, 36, 48][sc], x, y, k;
      var s = new Tone(w + 28, h + bh + rh + 18, (w >> 1) + 14, h + bh + rh + 16), L = -(w >> 1);
      function wall(x0, y0, ww, hh, seed) {
        for (var j = 0; j < hh; j++) for (var i = 0; i < ww; i++) {
          var u = i / ww, row = j >> 2, off = (row & 1) * 3, mort = (j & 3) === 3 || ((i + off) % 7) === 6;
          var v = u < 0.07 ? 5 : (u < 0.30 ? 4 : (u < 0.66 ? 3 : 2)), b = h01(seed + row, Math.floor((i + off) / 7));
          if (v < 5) { if (b > 0.86) v++; else if (b < 0.14) v--; if (mort && v > 1 && b < 0.6) v--; if (u > 0.60 && u < 0.72 && bayer(i, j) > 0.5) v = 2; }
          s.put(x0 + i, y0 + j, Math.max(1, v));
        }
      }
      wall(L - 6, -24, w + 12, 26, 11);                                      /* plinth */
      for (k = 0; k < 6; k++) { s.box(L - 6 + k, -25 - k, 1, k + 1, 4); s.box(-L + 5 - k, -25 - k, 1, k + 1, 1); }
      wall(L, -h, w, h - 24, 23);
      for (k = 0; k < 2; k++) for (y = -h + 8; y < -24; y++) s.box(k ? -L - 1 : L - 3, y, 4, 1, k ? 1 : 4);   /* buttresses */
      s.box(L - 4, -h - 4, w + 8, 5, 2); s.box(L - 4, -h - 4, w + 8, 1, 5); s.box(L - 2, -h + 1, w + 4, 1, 1);
      wall(-(bw >> 1), -h - bh, bw, bh - 4, 37);
      var ar = sc === 0 ? [[0, 7]] : [[-1, 5 + sc], [1, 5 + sc]];           /* belfry arches */
      ar.forEach(function (a) { var cx = a[0] * (bw >> 2), hw = a[1] >> 1; for (y = 0; y < bh - 10; y++) { var q = y < hw + 1 ? Math.round(hw * Math.sqrt(1 - Math.pow(1 - y / (hw + 1), 2))) : hw; s.box(cx - q, -h - bh + 4 + y, q * 2 + 1, 1, 6); } });
      s.box(-(bw >> 1) - 3, -h - bh - 2, bw + 6, 3, 2); s.box(-(bw >> 1) - 3, -h - bh - 2, bw + 6, 1, 5);
      for (k = 0; k < rh; k++) {                                            /* spire with a slight flare */
        var q = 1 - k / rh, hw2 = Math.max(0, Math.round(((bw >> 1) + 3) * (q * 0.78 + q * q * 0.22)));
        for (x = -hw2; x <= hw2; x++) s.put(x, -h - bh - 3 - k, x < -hw2 * 0.35 ? 8 : ((k % 4 === 0 && ((x + (k >> 2)) & 1)) ? 1 : 7));
        s.put(-hw2, -h - bh - 3 - k, 5);
      }
      [-1, 1].forEach(function (d) { for (k = 0; k < 9; k++) { var z = Math.max(0, 1 - (k >> 2)); s.box(d * (bw >> 1) - z + d, -h - bh - 3 - k, z * 2 + 1, 1, d < 0 ? 8 : 7); } });  /* pinnacles */
      s.box(0, -h - bh - rh - 12, 1, 12, 5); s.box(-3, -h - bh - rh - 8, 7, 1, 5);
      for (y = 0; y < 12; y++) { var dq = y < 4 ? Math.round(4 * Math.sqrt(1 - Math.pow(1 - y / 4, 2))) : 4; s.box(-dq, -12 + y, dq * 2 + 1, 1, 1); }   /* door */
      if (sc > 0) for (k = 0; k < sc + 1; k++) { s.box(-1, -h + 50 + k * 22, 3, 7, 6); s.box(-2, -h + 57 + k * 22, 5, 1, 5); s.put(-1, -h + 50 + k * 22, 3); s.put(1, -h + 50 + k * 22, 3); }
      return s;
    });
  }
  function drawTower(tx, by, sc, S, T) {
    var noon = S.noon, hz = S.pal[3], culm = S.culm, th = S.th, chime = S.chime, f = noon ? 0.22 : 0.10;
    function a(n, d) { return mixC(noon ? n : d, hz, f); }
    var win = mixC(mixC(th.lan, [244, 92, 72], S.phase >= 8 ? 0.4 : 0.08), [255, 250, 226], Math.max(culm, chime * 0.6)), fl = 0.86 + flick(T * 0.5, 3) * 0.14;
    var h = [84, 114, 142][sc], bh = [20, 27, 35][sc], R = [8, 11, 14][sc], bw = [16, 26, 34][sc];
    tx = Math.round(tx); 
    towerSprite(sc).draw(tx, by, [0, a([44, 48, 68], [14, 11, 24]), a([60, 66, 88], [24, 19, 38]), a([80, 88, 112], [38, 31, 56]), a([102, 110, 136], [54, 45, 76]), a([146, 154, 178], [92, 80, 120]), noon ? mixC([58, 54, 70], win, 0.35) : mulC(win, [fl, fl, fl]), a([48, 54, 78], [20, 16, 34]), a([74, 82, 108], [40, 33, 60])]);
    var wy = by - h - bh + 5;
    /* bell, swinging when it tolls */
    var sw = Math.sin(T * 4.2) * 3 * Math.max(chime, culm), bcx = sc === 0 ? 0 : -(bw >> 2), nb = sc === 0 ? 1 : 2;
    for (var b = 0; b < nb; b++) { var bx = tx + (b ? -bcx : bcx), hb = [22, 14, 26]; line(bx, wy, bx + sw * 0.5, wy + 3, hb); rect(bx - 1 + sw * 0.7, wy + 3, 3, 3, hb); rect(bx - 2 + sw, wy + 6, 5, 1, hb); }
    if (!noon) halo(tx, wy + (bh >> 2), 30 + sc * 6, win, 0.30 * fl + S.audio * 0.1, true);
    var dy = by - h + R + 10, dc = mixC(S.phase >= 8 ? [249, 142, 70] : th.lan, [255, 250, 232], culm);
    if (!noon || culm > 0) halo(tx, dy, R * 3.2 + 8 + culm * 30 + chime * 16, dc, 0.40 + culm * 0.3 + chime * 0.2, true);
    circle(tx, dy, R + 2, [22, 15, 28]); circle(tx, dy, R + 1, mixC(dc, [70, 44, 40], 0.62));
    circle(tx, dy, R, mixC(dc, [255, 250, 232], noon ? 0.72 : 0.42 + culm * 0.5));
    circle(tx, dy, R - 3, mixC(dc, [255, 252, 240], noon ? 0.84 : 0.60 + culm * 0.35));
    var ink = [30, 18, 32], fr = clamp(S.cyc / CYCLE_SEC, 0, 1);
    for (var i = 0; i < 12; i++) { var aa = i * TAU / 12, r0 = R - 1; pset(tx + Math.round(Math.sin(aa) * r0), dy - Math.round(Math.cos(aa) * r0), ink); if (i % 3 === 0) pset(tx + Math.round(Math.sin(aa) * (r0 - 1)), dy - Math.round(Math.cos(aa) * (r0 - 1)), ink); }
    var ha = Math.PI + fr * Math.PI, ma = (fr * 10 * TAU) % TAU;
    if (S.focus) { ha = TAU; ma = TAU; }
    line(tx, dy, tx + Math.sin(ma) * (R - 2), dy - Math.cos(ma) * (R - 2), mixC(ink, dc, 0.22));
    line(tx, dy, tx + Math.sin(ha) * (R - 5), dy - Math.cos(ha) * (R - 5), ink); rect(tx, dy, 1, 1, [168, 40, 44]);
    var st = Math.max(culm * 0.8, chime);
    if (st > 0.05) for (i = 0; i < 3; i++) {
      var p = frac(T * 0.30 + i / 3), rr = R + 6 + p * 96, n = Math.round(rr * 5), ra = Math.sin(Math.PI * Math.min(1, p * 1.15)) * (1 - p) * st * 0.34;
      for (var s = 0; s < n; s++) { var an = s * TAU / n; padd(tx + Math.cos(an) * rr, dy + Math.sin(an) * rr, [255, 220, 130], ra); }
    }
  }

  /* ---- Fire & lantern ---- */
  function drawCampfire(cx, cy, S, T, dying) {
    var fl = flick(T, 1), n = S.noon ? 0.5 : 1, H0 = (dying ? 13 : 30) + fl * (dying ? 4 : 7) + S.audio * 5, B = dying ? 5.5 : 9, lc = dying ? [226, 84, 40] : mixC(S.th.lan, [255, 140, 52], 0.35), i, x, y;
    halo(cx, cy - 12, (dying ? 62 : 128) + fl * 10 + S.audio * 14, lc, (dying ? 0.26 : 0.40) * n * (0.85 + fl * 0.3), true);
    halo(cx, cy + 3, (dying ? 60 : 120) + fl * 10, [255, 140, 62], (dying ? 0.24 : 0.36) * n * (0.85 + fl * 0.3), true, 0.20);
    for (i = 0; i < 9; i++) {                      /* ring of stones, lit from inside */
      var a = Math.PI + i / 8 * Math.PI, sx = cx + Math.cos(a) * 15, sy = cy + 1 + Math.sin(a) * 2.5;
      ellipse(sx, sy, 2, 1.6, [70, 60, 74]); rect(sx - 1, sy - 1, 2, 1, [186, 130, 94]);
    }
    limb(cx - 11, cy + 1, cx + 8, cy - 4, 2, 1.8, [92, 52, 32], [54, 28, 22]); limb(cx + 11, cy + 1, cx - 8, cy - 4, 2, 1.8, [106, 60, 34], [62, 32, 24]);
    for (x = -7; x <= 7; x++) for (y = 0; y < 4; y++) { var g = noise2(x * 0.5 + 20, y * 0.7 + T * 0.7, 210) + 0.25 - Math.abs(x) * 0.05; if (g > 0.5) pset(cx + x, cy - y, mixC([176, 34, 20], [255, 190, 74], (g - 0.5) * 2.4)); }
    /* flame body: rising noise eats into a teardrop */
    var lean = (noise1(T * 1.3, 220) - 0.35) * 7;
    for (y = 0; y < H0 * 1.2; y++) for (x = -16; x <= 16; x++) {
      var v = y / H0, w = B * Math.pow(Math.max(0, 1.08 - v), 0.75) * (0.72 + 0.5 * Math.sin(Math.min(1, v * 2.2 + 0.25) * Math.PI * 0.5)), c = lean * v * v + Math.sin(T * 7 - y * 0.22) * v * 1.6;
      if (w < 0.6) continue;
      var d = Math.abs(x - c) / w, nz = noise2(x * 0.24 + 50, y * 0.15 - T * 4.6 + 500, 230) * 0.68 + noise2(x * 0.5 + 90, y * 0.32 - T * 7.5 + 900, 240) * 0.32;
      var I = 1.08 - d * d * 0.75 - v * 0.62 + (nz - 0.5) * (0.7 + v * 1.5);
      if (I > 0.24) pset(cx + x, cy - 3 - y, I > 0.93 ? [255, 246, 210] : (I > 0.72 ? [255, 210, 92] : (I > 0.48 ? [250, 146, 40] : [212, 62, 28])));
    }
    for (i = 0; i < (dying ? 9 : 7); i++) {        /* smoke curling downwind */
      var st = frac(T * 0.16 + i / 8), sm = S.phase === 6 ? [150, 140, 148] : [92, 84, 106];
      halo(cx + lean * 0.5 + st * 34 + Math.sin(T * 0.9 + st * 6 + i) * 5 * st, cy - H0 - st * 78, 5 + st * 16, sm, Math.sin(Math.PI * st) * (dying ? 0.30 : 0.17), false);
    }
    for (i = 0; i < (dying ? 7 : 20); i++) {       /* embers: born at the fire, wander, cool */
      var L = 1.7 + (i % 5) * 0.45, k = T / L + i * 0.37, id = Math.floor(k), p = k - id, hh = hash32(0xE3BE + i, id);
      var ex = cx + ((hh % 13) - 6) + p * p * (10 + (hh >>> 8) % 34) + Math.sin(T * 3 + i) * 3 * p, ey = cy - 8 - p * (46 + (hh >>> 16) % 56);
      padd(ex, ey, mixC([255, 226, 120], [230, 60, 26], p * 1.2), (1 - p) * (p < 0.06 ? p / 0.06 : 1)); if (p < 0.4) padd(ex, ey + 1, [200, 80, 30], 0.35);
    }
  }
  function drawLantern(x, y, c, S, T, seed, size) {
    x = Math.round(x); y = Math.round(y);
    var fl = flick(T, seed), n = S.noon ? 0.55 : 1;
    halo(x, y, (size || 44) + fl * 7 + S.audio * 14, c, 0.40 * n * (0.8 + fl * 0.35), true);
    rect(x - 2, y - 4, 5, 1, [44, 32, 34]); rect(x - 1, y - 5, 3, 1, [84, 62, 50]); rect(x - 2, y + 3, 5, 1, [44, 32, 34]);
    rect(x - 2, y - 3, 5, 6, mixC(c, [160, 70, 30], 0.35)); rect(x - 1, y - 2, 3, 4, mixC(c, [255, 252, 232], 0.45 + fl * 0.4)); pset(x, y + (fl > 0.5 ? -1 : 0), [255, 255, 246]);
  }

  /* ---- Hero rig -------------------------------------------------------------
   * Poses are plain numbers in local space (x right, y up is negative, ground 0).
   * The rig draws into its own small buffer, then gets an automatic outline,
   * ambient tint and a rim light, so every pose reads the same way. */
  var RB = mkBuf(150, 96), ROX = 74, ROY = 82;
  /* Head sprite. h/H hair, s/d skin, e eye, m mouth, E/D ear, C/c/B cap light/mid/shade */
  var HEADS = {
    traveler: [
      '...............',
      '.....hhhhh.....',
      '...hhHHHHHhh...',
      '..hhHHhHHHHHh..',
      '.hhHhhHHhhHHhh.',
      '.hhhhHhhhHhhHh.',
      'hhhHhhhHhhhhhh.',
      'hhhhhhHhhshhhs.',
      '.hhhhshsssews..',
      '..hhsdhsssesss.',
      '..hhddsssssss..',
      '...hhdsssssd...',
      '....hddsmms....',
      '......ddd......']
  };
  function heroId() { return 'traveler'; }
  function ik(x0, y0, x1, y1, l, bend) {
    var dx = x1 - x0, dy = y1 - y0, d = Math.hypot(dx, dy) || 1e-3, m = Math.min(d, l * 2 - 0.05), h = Math.sqrt(Math.max(0, l * l - m * m / 4)) * bend;
    return [x0 + dx / 2 + dy / d * h, y0 + dy / 2 - dx / d * h, x0 + dx / d * m, y0 + dy / d * m];
  }
  var WORN = [1, 0.86, 0.72];
  function outfit(w) {        /* w = wear: colours fade and dirty as the days pass */
    var id = heroId(), f = WORN[w], o = {
      id: id, wide: 0, tu: [58, 124, 182], td: [32, 72, 116], tr: [32, 72, 116], sl: [232, 222, 194], sd2: [176, 162, 136], fa: [138, 88, 50], fd: [92, 56, 38],
      cl: [52, 108, 160], cd: [28, 62, 100], ch: [112, 174, 224], pa: [74, 74, 98], pd: [46, 46, 66], bo: [134, 82, 44], bd: [86, 52, 34],
      sk: [246, 206, 168], sd: [206, 152, 118], ha: [92, 56, 36], hh: [142, 92, 58]
    }; 
    for (var k in o) if (Array.isArray(o[k])) o[k] = o[k].map(function (v) { return v * (k === 'sk' || k === 'sd' || k === 'tr' ? (1 + f) / 2 : f); });
    o.li = [226, 214, 194]; o.le = [116, 70, 42]; o.be = o.le; o.b2 = [78, 46, 32]; o.bk = [250, 206, 96]; o.st = [204, 214, 234]; o.sD = [136, 148, 178];
    return o;
  }
  function P(o) {     /* default standing pose */
    var d = { hx: 0, hy: -19, lean: 0.05, tilt: 0, ff: [3, 0, 0], fb: [-3, 0, 0], hf: [4, -20], hb: [6, -20], wind: 0.25, cloak: 25, bendF: 1, bendB: 1, headDy: 0, sword: null, blink: 0, back: 1 };
    for (var k in o) d[k] = o[k]; return d;
  }
  function mixP(a, b, t) {
    var r = {};
    for (var k in a) r[k] = typeof a[k] === 'number' ? lerp(a[k], b[k], t) : (Array.isArray(a[k]) && Array.isArray(b[k]) ? a[k].map(function (v, i) { return lerp(v, b[k][i], t); }) : (a[k] || b[k]));
    return r;
  }
  function boot(x, y, rot, c, d) {     /* rot >0 heel up, <0 toe up */
    for (var i = -2; i <= 5; i++) { var l = rot > 0 ? Math.max(0, (3 - i) * rot * 0.8) : Math.max(0, (i + 1) * -rot * 0.55), t = i < 1 ? 5 : (i < 4 ? 3 : 2); for (var k = 0; k < t; k++) pset(x + i, Math.round(y - l) - k, k === 0 ? d : c); }
  }
  function sword(hx, hy, tx, ty, c) {  /* hilt -> tip */
    var d = Math.hypot(tx - hx, ty - hy) || 1, ux = (tx - hx) / d, uy = (ty - hy) / d;
    limb(hx + ux * 3, hy + uy * 3, tx, ty, 0.9, 0.6, c.st, c.sD);
    line(hx + ux * 3 - uy * 3, hy + uy * 3 + ux * 3, hx + ux * 3 + uy * 3, hy + uy * 3 - ux * 3, [214, 162, 74]);
    line(hx - ux * 2, hy - uy * 2, hx + ux * 2, hy + uy * 2, c.le); pset(hx - ux * 3, hy - uy * 3, [240, 196, 96]);
  }
  /* cloth: two hanging edges with travelling phase lag, folds shaded across */
  function cloth(ax, ay, bx, by, len, wind, T, c) {
    var N = 10, sg = len / N, A = [[ax, ay]], B = [[bx, by]], i, g = noise1(T * 0.7, 401) * 0.5 + 0.75;
    for (i = 1; i <= N; i++) {
      var q = i / N, w = Math.sin(T * 3.4 - i * 0.62) * (0.05 + wind * 0.17) * q + Math.sin(T * 5.7 - i * 0.95 + 1) * wind * 0.07 * q;
      var tA = wind * g * (0.55 + q * 0.75) + 0.10 + w * 1.6, tB = wind * g * (0.22 + q * 0.35) + w * 0.8;
      A.push([A[i - 1][0] - Math.sin(tA) * sg * 1.04, A[i - 1][1] + Math.cos(tA) * sg]); B.push([B[i - 1][0] - Math.sin(tB) * sg, B[i - 1][1] + Math.cos(tB) * sg]);
    }
    for (var e = 0; e < 2; e++) { var Q = e ? B : A; for (i = 1; i <= N; i++) if (Q[i][1] > ROY) { Q[i][0] -= (Q[i][1] - ROY) * 0.7; Q[i][1] = ROY; } }
    var hi = pack(c.ch), md = pack(c.cl), dk = pack(c.cd);
    for (i = 0; i < N * 6; i++) {
      var f = i / 6, k = f | 0, z = f - k, x0 = lerp(A[k][0], A[k + 1][0], z), y0 = lerp(A[k][1], A[k + 1][1], z), x1 = lerp(B[k][0], B[k + 1][0], z), y1 = lerp(B[k][1], B[k + 1][1], z), n = Math.ceil(Math.hypot(x1 - x0, y1 - y0) * 1.6) + 1;
      for (var u = 0; u <= n; u++) {
        var v = u / n; if (f > N - 0.9 && Math.sin(v * 15 + 1) > 0.35) continue;         /* worn hem */
        var X = Math.round(lerp(x0, x1, v)), Y = Math.round(lerp(y0, y1, v)), s = Math.sin(v * 8.5 - f * 0.22 + T * 1.3 * wind);
        if (X >= 0 && X < TW && Y >= 0 && Y < TH) p32[Y * TW + X] = v < 0.10 ? hi : (s > 0.55 - (1 - v) * 0.3 ? hi : (s > -0.45 ? md : dk));
      }
    }
  }
  function headAt(hx, hy, tilt, T, c, lie, blink) {
    var H = HEADS[c.id], n = H.length, pal = {
      h: c.ha, H: c.hh, j: mixC(c.ha, c.hh, 0.5), f: mixC(c.ha, c.sk, 0.28), s: c.sk, d: c.sd, e: [30, 26, 34], w: mixC(c.ha, c.sk, 0.15), m: mixC(c.sd, [186, 72, 78], 0.55), E: c.sk, D: c.sd
    };
    hx = Math.round(hx); hy = Math.round(hy);
    var oy = n - 6 - (c.cloaked ? 1 : 0), ta = tilt * 0.55, tb = tilt * 0.45, det = 1 + ta * tb;
    for (var Y = -13; Y <= 12; Y++) for (var X = -13; X <= 13; X++) {            /* inverse-mapped, so a bowed head never tears */
      var i = lie ? 7 - Y : Math.round((X + ta * Y) / det) + 7, r = lie ? oy - X : Math.round((Y - tb * X) / det) + oy;
      if (r < 0 || r >= n || i < 0 || i > 14) continue;
      var q = H[r][i]; if (q === '.') continue;
      if (q === 'e' && blink) q = H[r + 1][i] === 'e' ? 's' : 'd';
      pset(hx + X, hy + Y, pal[q]);
    }
  }
  /* ---- Drinking. A vessel is placed by the edge of its rim (L) and tips around it, so it always meets the lips.
   * gu,gv = where it is held, in vessel pixels (across the rim, down the side) */
  var CUPS = {
    traveler: { w: 5, gu: -0.6, gv: 2.6, tip: 0.95, two: 1, px: ['aaaaa', 'bcccd', 'bcccd', 'bcccd', '.ddd.'], c: { a: [232, 226, 222], b: [190, 188, 198], c: [156, 152, 166], d: [112, 108, 126] } }
  };
  function vessel(V, lx, ly, a, am) {
    a = Math.round(a / 0.19) * 0.19; lx = Math.round(lx); ly = Math.round(ly);              /* a few clean angles, no crawling pixels */
    var s = Math.sin(a), k = Math.cos(a), at = function (X, Y) { var i = Math.round(X * k - Y * s), r = Math.round(X * s + Y * k), q = V.px[r] && V.px[r][i]; return q && q !== '.' ? V.c[q] : null; };
    for (var Y = -8; Y <= 13; Y++) for (var X = -4; X <= 13; X++) {
      var q = at(X, Y); if (q) pset(lx + X, ly + Y, am ? mulC(q, am) : q);
      else if (am && (at(X - 1, Y) || at(X + 1, Y) || at(X, Y - 1) || at(X, Y + 1))) pblend(lx + X, ly + Y, [20, 16, 28], 0.8);
    }
  }
  function gripAt(V, L, a, gu) { var s = Math.sin(a), k = Math.cos(a); return [L[0] + gu * k + V.gv * s, L[1] - gu * s + V.gv * k]; }
  /* one unhurried drink every so often: raise, tip back, swallow, lower, breathe out */
  function sipAt(T, every, key) {
    var n = Math.floor(T / every), u = T - n * every - 1 - h01(n, key) * (every - 8), tip = smoothstep(1.0, 1.7, u) * (1 - smoothstep(3.3, 3.95, u));
    return { up: smoothstep(0, 1.15, u) * (1 - smoothstep(3.75, 5.0, u)), tip: tip * (0.80 + 0.20 * smoothstep(1.7, 3.2, u)), gulp: u > 1.8 && u < 3.2 && mod(u - 1.8, 0.7) < 0.22 ? 1 : 0, out: clamp((u - 4.5) / 1.7, 0, 1) };
  }
  /* where the front of the lips ends up once the head is tilted (same mapping as headAt) */
  var LIPS = {};
  function lipAt(id, hx, hy, tilt, cloaked) {
    var q = LIPS[id], H = HEADS[id]; if (!q) for (var r = 0; r < H.length; r++) { var m = H[r].lastIndexOf('m'); if (m >= 0) { q = LIPS[id] = [m + 1 - (H[0].length >> 1), r - (H.length - 6 - (cloaked ? 1 : 0))]; break; } }
    return [Math.round(hx) + q[0] - tilt * 0.55 * q[1], Math.round(hy) + q[1] + tilt * 0.45 * q[0]];
  }
  function travelPack(x, y, c, a) {       /* worn leather travel pack with a rolled blanket */
    for (var r = -5; r <= 6; r++) { var X = x + r * a; for (var i = -4; i <= 3; i++) { if ((r === -5 || r === 6) && (i === -4 || i === 3)) continue; pset(X + i, y + r, i < -2 ? c.le : (r === 0 ? [214, 162, 74] : (r < 0 ? c.fa : c.fd))); } }
    limb(x - 5 * a - 4, y - 6, x - 5 * a + 3, y - 6, 1.9, 1.9, c.sl, c.sd2); pset(x - 5 * a - 2, y - 6, c.le); pset(x - 5 * a + 1, y - 6, c.le);
  }
  function drawRig(p, X, Y, S, T, wear, light, prop) {
    var c = outfit(wear), W = c.wide, o = ROX, g = ROY, keepU = px, i;
    var tb = { u8: px, u32: p32, w: TW, h: TH };
    RB.u32.fill(0); target(RB); LX = light.x;
    var hx = o + p.hx, hy = g + p.hy, nx = hx + Math.sin(p.lean) * 14, ny = hy - Math.cos(p.lean) * 14, sx = nx - Math.sin(p.lean) * 2, sy = ny + Math.cos(p.lean) * 2;
    var V = CUPS[c.id], cupL = null, cupA = 0, lip = lipAt(c.id, nx + 1 + p.tilt * 2, ny - 5 + p.headDy + Math.abs(p.tilt) * 1.5, p.tilt, c.cloaked);
    if (p.sip) {                                                                /* hands follow the vessel, the vessel follows the lips */
      var hk = p.sipHand || 'hf', h0 = p[hk], r0 = [o + h0[0] - V.gu, g + h0[1] - V.gv]; cupA = p.sip.tip * V.tip;
      cupL = [lerp(r0[0], lip[0], p.sip.up), lerp(r0[1], lip[1], p.sip.up) + p.sip.gulp * 0.6 * p.sip.tip]; cupA += (1 - p.sip.tip) * p.sip.up * 0.2;
      var gh = gripAt(V, cupL, cupA, V.gu); p[hk] = [gh[0] - o, gh[1] - g]; if (V.two) { gh = gripAt(V, cupL, cupA, 4.6); p.hb = [gh[0] - o, gh[1] - g]; }
    }
    var bl = p.blink || mod(T + 1.3, 4.7) < 0.13;
    if (prop === 'rest') { sword(o - 17, g - 25, o - 14, g, c); }
    /* far arm + far leg */
    var k = ik(sx + 1, sy + 1, o + p.hb[0], g + p.hb[1], 7.6, -1);
    limb(sx + 1, sy + 1, k[0], k[1], 2.2 + W * 0.3, 1.9, c.sd2, c.sd2); limb(k[0], k[1], k[2], k[3], 1.9, 1.4, c.fd, c.fd); if (c.cloaked) limb(lerp(k[0], k[2], 0.65), lerp(k[1], k[3], 0.65), lerp(k[0], k[2], 0.8), lerp(k[1], k[3], 0.8), 1.6, 1.6, mulC(c.tr, [0.6, 0.6, 0.6]), mulC(c.tr, [0.5, 0.5, 0.5])); limb(k[2], k[3], k[2], k[3], 1.7, 1.7, c.sd, c.sd);
    var kb = ik(hx - 0.5, hy, o + p.fb[0], g + p.fb[1] - 3, 10.2, p.bendB);
    limb(hx - 0.5, hy, kb[0], Math.min(g - 2, kb[1]), 3.0, 2.4, c.pd, c.pd); limb(kb[0], Math.min(g - 2, kb[1]), kb[2], kb[3], 2.4, 1.7, c.pd, c.pd); boot(Math.round(kb[2]), Math.round(kb[3] + 3), p.fb[2], c.bd, [44, 26, 24]);
    /* near leg */
    var kf = ik(hx + 0.5, hy, o + p.ff[0], g + p.ff[1] - 3, 10.2, p.bendF);
    limb(hx + 0.5, hy, kf[0], Math.min(g - 2, kf[1]), 3.4, 2.6, c.pa, c.pd); limb(kf[0], Math.min(g - 2, kf[1]), kf[2], kf[3], 2.6, 1.8, c.pa, c.pd); boot(Math.round(kf[2]), Math.round(kf[3] + 3), p.ff[2], c.bo, c.bd);
    limb(hx, hy, lerp(hx, kf[0], 0.42), lerp(hy, kf[1], 0.42), 4.6, 3.7, c.tu, c.td);     /* tunic skirt over the thigh */
    /* torso: chest, waist, skirted tunic, belt */
    limb(hx, hy + 1.5, hx, hy - 2, 5.0 + W, 4.2 + W * 1.3, c.tu, c.td); limb(hx, hy - 2, sx, sy + 2, 4.2 + W * 1.3, 4.9 + W * 0.8, c.tu, c.td);
    var ux = Math.sin(p.lean), uy = -Math.cos(p.lean);
    for (i = -5 - Math.round(W); i <= 5 + Math.round(W); i++) { if (c.cloaked) pset(hx - ux * 4 - uy * i * 0.92, hy - uy * 4 + ux * i * 0.92, c.tr); var bxx = hx + ux * 1.5 - uy * i * 0.92, byy = hy + uy * 1.5 + ux * i * 0.92; pset(bxx, byy, i === 2 ? c.bk : c.be); pset(bxx, byy + 1, i === 2 ? mulC(c.bk, [0.7, 0.7, 0.7]) : c.b2); }
    if (c.cloaked) { for (i = 0; i < 9; i++) pset(sx + 3.6 + ux * -i, sy + 1 + i, c.tr); cloth(sx - (4.5 + W) * p.back, sy - 0.5, sx - 1.5, sy - 1, p.cloak, p.wind, T, c); }
    else if (prop !== 'none') travelPack(sx - 6 - ux * 5, sy + 6, c, -ux);
    if (prop !== 'rest' && prop !== 'cane' && prop !== 'planted' && prop !== 'none') { limb(sx - 11, sy - 5, sx - 7, sy, 0.9, 0.9, c.le, c.le); pset(sx - 12, sy - 6, [240, 196, 96]); }
    if (prop !== 'none' && c.cloaked) { limb(sx - 6, sy - 1, sx - 2, sy - 2.5, 2.1, 2.1, [92, 84, 112], [58, 52, 76]); pset(sx - 5, sy - 2, c.tr); }
    headAt(nx + 1 + p.tilt * 2, ny - 5 + p.headDy + Math.abs(p.tilt) * 1.5, p.tilt, T, c, false, bl);
    if (c.cloaked) { limb(sx - 3, sy - 0.4, sx + 3, sy + 0.3, 1.4, 1.2, c.ch, c.cl); pset(sx + 3, sy + 1, c.bk); } else limb(sx - 2, sy - 0.6, sx + 3, sy - 0.2, 1.1, 1.1, c.sl, c.sd2);                 /* scarf */
    if (prop === 'cane') sword(o + p.hf[0], g + p.hf[1], o + p.sword[0], g + p.sword[1], c);
    if (prop === 'planted') sword(o + p.hf[0], g + p.hf[1] - 2, o + p.sword[0], g + p.sword[1], c);
    if (prop === 'stick') { limb(o + p.hf[0] - 2, g + p.hf[1] - 1, o + p.sword[0], g + p.sword[1], 0.7, 0.6, [122, 84, 52], [84, 54, 38]); }
    if (cupL && !p.sipHand) vessel(V, cupL[0], cupL[1], cupA);
    /* near arm, separated from the torso by a dark underlay */
    var kn = ik(sx, sy + 1.5, o + p.hf[0], g + p.hf[1], 7.6, -1);
    limb(sx, sy + 2, kn[0], kn[1], 3.0, 2.6, c.td, c.td); limb(kn[0], kn[1] + 0.6, kn[2], kn[3] + 0.6, 2.5, 1.9, c.fd, c.fd);
    limb(sx, sy + 1.5, kn[0], kn[1], 2.4 + W * 0.3, 2.0 + W * 0.2, c.sl, c.sd2); limb(sx, sy + 1.5, lerp(sx, kn[0], 0.35), lerp(sy + 1.5, kn[1], 0.35), 2.6, 2.4, c.tu, c.td); limb(kn[0], kn[1], kn[2], kn[3], 1.9, 1.5, c.fa, c.fd); if (c.cloaked) { limb(lerp(kn[0], kn[2], 0.55), lerp(kn[1], kn[3], 0.55), lerp(kn[0], kn[2], 0.8), lerp(kn[1], kn[3], 0.8), 1.8, 1.8, c.tr, mulC(c.tr, [0.6, 0.6, 0.6])); } limb(kn[2], kn[3], kn[2], kn[3], 1.8, 1.8, c.sk, c.sd);
    target(tb); compositeRig(X, Y, S, light);
    return { hf: [X + kn[2] - o, Y + kn[3] - g], hb: [X + k[2] - o, Y + k[3] - g], cup: cupL && [X + cupL[0] - o, Y + cupL[1] - g, cupA], lip: [X + lip[0] - o, Y + lip[1] - g] };
  }
  function compositeRig(X, Y, S, light) {
    X = Math.round(X); Y = Math.round(Y);
    var w = RB.w, h = RB.h, s = RB.u32, u = RB.u8, am = S.ambient, oc = mulC([22, 15, 28], [0.7, 0.7, 0.8]);
    for (var y = 1; y < h - 1; y++) for (var x = 1; x < w - 1; x++) {
      var i = y * w + x, sx = X + x - ROX, sy = Y + y - ROY;
      if (sx < 0 || sy < 0 || sx >= TW || sy >= TH) continue;
      if (s[i]) {
        var q = i << 2, r = u[q] * am[0], g = u[q + 1] * am[1], b = u[q + 2] * am[2];
        var e = !s[i + light.x] ? 0.62 : ((!s[i - w] || !s[i + light.x * 2]) ? 0.26 : 0.05); e *= light.a;
        var k = (sy * TW + sx) << 2;
        px[k] = r + (light.c[0] - r * 0.4) * e; px[k + 1] = g + (light.c[1] - g * 0.4) * e; px[k + 2] = b + (light.c[2] - b * 0.4) * e;
      } else if (y <= ROY && (s[i - 1] || s[i + 1] || s[i - w] || s[i + w])) pblend(sx, sy, oc, 0.86);
    }
  }
  function shadow(x, y, r, a) { halo(x, y, r, [6, 4, 10], a, false, 0.16); }

  /* Planted-foot gait. Stance foot moves at exactly ground speed, so it never slides. */
  function footAt(ph, duty, L, lift) {
    ph = frac(ph);
    if (ph < duty) { var q = ph / duty; return [L * (0.5 - q), 0, q > 0.72 ? (q - 0.72) * 2.6 : (q < 0.12 ? -(0.12 - q) * 6 : 0)]; }
    var u = (ph - duty) / (1 - duty), e = u * u * (3 - 2 * u);
    return [L * (e - 0.5), -Math.sin(Math.PI * Math.pow(u, 0.8)) * lift, u < 0.45 ? 0.73 * (1 - u / 0.45) : -0.72 * (u - 0.45) / 0.55];
  }
  function walkPose(dist, T, o) {
    var stride = o.L / o.duty, ph = dist / stride, bob = Math.cos(4 * Math.PI * (ph - o.duty / 2));
    var F = footAt(ph, o.duty, o.L, o.lift), B = footAt(ph + (o.limp ? 0.56 : 0.5), o.duty, o.limp ? o.L * 0.7 : o.L, o.limp ? 0.6 : o.lift), a = Math.cos(ph * TAU);
    F[0] += o.fx || 0; B[0] += (o.fx || 0) - (o.limp ? 3 : 0);
    var hy = -o.hip + bob * -o.bob + (o.limp ? Math.sin(ph * TAU) * 1.3 : 0), nx = Math.sin(o.lean) * 14, ny = hy - Math.cos(o.lean) * 14;
    return P({ hy: hy, lean: o.lean + bob * 0.015, tilt: o.tilt, ff: F, fb: B, hf: [nx - 1 - a * o.arm, ny + 13.5 - Math.abs(a) * 1.4], hb: [nx + 12, ny + 7 + bob * 0.5], wind: o.wind, cloak: o.cloak || 25, headDy: bob > 0.6 ? 0 : 0 });
  }
  function limpPose(dist, T) {
    var p = walkPose(dist, T, { L: 11, duty: 0.66, lift: 2.5, hip: 19.6, bob: 0.6, lean: 0.36, tilt: 0.45, arm: 0, wind: 0.42, limp: 1, cloak: 24 });
    var s = footAt(dist / (11 / 0.66) + 0.52, 0.66, 11, 3), tx = 15 + s[0], nx = Math.sin(0.36) * 14;
    p.sword = [tx, s[1]]; p.hf = [nx + 8.5 + s[0] * 0.35, p.hy - 6]; p.hb = [nx + 3, p.hy - 3];
    return p;
  }
  function kneelPose(T) { var b = Math.sin(T * 1.25) > 0.2 ? 1 : 0; return P({ hx: 0, hy: -9, lean: 0.26, tilt: 0.55, ff: [-9, 0, 0.9], fb: [-11, 0, 0.9], hf: [10, -19 + b], hb: [11, -20 + b], wind: 0.16, cloak: 26, headDy: b, blink: 1 }); }

  function drawHero(S, T) {
    var gy = GROUND_Y, ph = S.phase, wear = ph >= 6 ? 2 : (ph >= 3 ? 1 : 0), lan = S.th.lan, wx = LAY.walkX + Math.round(S.inFrac * LAY.walkSpan), R, br = Math.sin(T * 1.35) > 0 ? 1 : 0, fl = flick(T, 1), p;
    if (ph === 0 || ph === 2 || ph === 3 || ph === 5 || ph === 6) {
      var hx = LAY.heroX, y = gy + 2, dying = ph === 6, fire = { x: 1, c: dying ? [236, 98, 52] : [255, 170, 74], a: (dying ? 0.45 : 0.72) * (0.8 + fl * 0.35) };
      shadow(hx - 8, y + 1, 34, 0.6);
      var wood = [72, 48, 40], wl = mixC([126, 82, 56], fire.c, 0.25);                        /* log seat */
      if (ph < 5) { limb(hx - 13, y - 4, hx + 5, y - 4, 4.2, 4.2, wood, [44, 30, 32]); rect(hx - 12, y - 8, 16, 1, wl); ellipse(hx + 6, y - 4, 2, 4, wl); ellipse(hx + 6, y - 4, 1, 2, wood); }
      else { ellipse(hx - 3, y - 4, 12, 5, [46, 36, 46]); ellipse(hx - 2, y - 6, 9, 2, [84, 62, 66]); }
      drawCampfire(LAY.campX, y + 1, S, T, dying);
      p = P({ hx: -2, hy: -11, lean: 0.10, ff: [12, 0, 0], fb: [8, 0, 0], wind: 0.07, cloak: 24, hf: [13, -19], hb: [14, -21], headDy: br });
      p.hy += 0; var prop = 'rest';
      if (ph === 0) { var rub = Math.sin(T * 5.2) * smoothstep(0.42, 0.6, noise1(T * 0.28, 501)); p.hf = [14, -20 + br + rub * 1.4]; p.hb = [15, -21 + br - rub * 1.4]; }
      else if (ph === 2) { var pk = smoothstep(0.5, 0.68, noise1(T * 0.33, 502)); prop = 'stick'; p.lean = 0.16 + pk * 0.10; p.hf = [12 + pk * 2, -17 + br]; p.hb = [9, -14]; p.sword = [28 + pk * 5 + Math.sin(T * 4) * pk * 1.6, -9 + pk * 3]; }
      else if (ph === 3) {
        var sp3 = sipAt(T, 13, 503), k3 = sp3.tip; prop = 'mug'; p.sip = sp3; p.lean = 0.14 - k3 * 0.10; p.tilt = 0.06 - k3 * 0.46; p.hf = [11, -17 + br * (1 - sp3.up)]; p.headDy = br * (1 - k3); if (k3 > 0.55) p.blink = 1;
        if (!CUPS[heroId()].two) p.hb = [11, -13.5];
      }
      else if (ph === 5) { prop = 'planted'; p.lean = 0.24; p.tilt = 0.25; p.hf = [14, -22 + br]; p.hb = [14, -21 + br]; p.sword = [15, 0]; }
      else { prop = 'planted'; p.lean = 0.42; p.tilt = 0.6; p.hf = [15, -19 + br]; p.hb = [15, -18 + br]; p.sword = [16, 0]; p.blink = noise1(T * 0.4, 9) > 0.4 ? 1 : 0; }
      R = drawRig(p, hx, y, S, T, wear, fire, prop);
      if (ph === 3 && CUPS[heroId()].two) {
        for (var i = 0; i < 3; i++) { var st = frac(T * 0.4 + i / 3); halo(R.cup[0] + 2 + Math.sin(T * 1.6 + i * 2 + st * 4) * 2, R.cup[1] - 2 - st * 14, 2 + st * 3, [220, 220, 226], Math.sin(Math.PI * st) * 0.42 * (1 - p.sip.up), false); }
        var ex = p.sip.out; if (ex > 0 && ex < 1) for (i = 0; i < 3; i++) halo(R.lip[0] + 2 + ex * (9 + i * 3), R.lip[1] - ex * (3 + i * 2), 1.6 + ex * 3, [226, 226, 232], Math.sin(Math.PI * ex) * 0.34, false);     /* warm breath */
      }
      drawLantern(hx - 25, y - 3, dying ? [240, 120, 50] : lan, S, T, 7, dying ? 26 : 36);
    } else if (ph === 1 || ph === 4 || ph === 7) {
      var y2 = gy + 10, sun = { x: -1, c: ph === 1 ? [255, 246, 208] : (ph === 4 ? [214, 232, 222] : [246, 190, 180]), a: 0.40 };
      shadow(wx, y2 + 1, 24, 0.62);
      if (ph === 7) p = limpPose(S.scroll, T);
      else p = walkPose(S.scroll, T, ph === 1 ? { L: 17, duty: 0.6, lift: 4.5, hip: 21.4, bob: 0.9, lean: 0.10, tilt: 0, arm: 6.5, wind: 0.85, cloak: 26 } : { L: 14, duty: 0.63, lift: 3.4, hip: 20.8, bob: 0.7, lean: 0.24, tilt: 0.22, arm: 4, wind: 0.5 });
      var lx, ly, sp = ph === 1 ? 17 / 0.6 : 14 / 0.63;
      if (ph === 7) { R = drawRig(p, wx, y2, S, T, wear, sun, 'cane'); lx = wx - 7; ly = y2 - 13 + Math.round(Math.sin(S.scroll / 16.6 * TAU)); drawLantern(lx, ly, [249, 125, 40], S, T, 8, 24); }
      else {
        R = drawRig(p, wx, y2, S, T, wear, sun, 'back');
        var an = Math.sin(S.scroll / sp * 2 * TAU - 0.9) * 0.20 + Math.sin(T * 1.7) * 0.05; lx = R.hb[0] + 1 + Math.sin(an) * 9; ly = R.hb[1] + 1 + Math.cos(an) * 8;
        line(R.hb[0] + 1, R.hb[1] + 1, lx, ly - 5, [70, 54, 52]); drawLantern(lx, ly, lan, S, T, 8, 30);
        if (ph === 1) for (var d = 0; d < 5; d++) { var dk = frac(S.scroll / sp * 2 - 0.12 + 0) + d * 0.02, da = (1 - dk) * 0.34; pblend(wx - 10 - dk * (10 + d * 3), y2 - 1 - dk * (2 + d * 1.6), [214, 194, 158], da); }
      }
    } else if (ph === 8) {
      var sX = LAY.stoneX, kx = sX - 20, yk = gy + 3;
      sword(sX - 6, gy - 31, sX - 3, gy + 1, outfit(2)); shadow(kx - 6, yk + 1, 32, 0.6);
      drawLantern(kx - 30, yk - 3, lan, S, T, 7, 54);
      drawRig(kneelPose(T), kx, yk, S, T, 2, { x: 1, c: [255, 190, 110], a: 0.5 * (0.8 + fl * 0.3) }, 'none');
    } else drawSupine(S, T);
  }
  function drawSupine(S, T) {
    var c = outfit(2), mx = LAY.moundX, y = GROUND_Y - 6, lan = S.th.lan, tb = { u8: px, u32: p32, w: TW, h: TH }, o = ROX, g = ROY - 4, br = Math.sin(T * 0.95) > 0.15 ? 1 : 0, i;
    var gut = flick(T * 0.7, 6), lc = mixC(mixC([249, 115, 22], [244, 63, 94], 0.25), [255, 240, 210], S.culm);
    drawLantern(mx - 46, GROUND_Y + 1, lc, S, T * 0.7, 6, 26 + S.culm * 60 + gut * 8);
    RB.u32.fill(0); target(RB); LX = 1;
    for (i = -24; i < 20; i++) { var hgt = 2 + noise1(i * 0.3, 33) * 2; rect(o + i, g + 4 - hgt, 1, hgt + 2, noise1(i * 0.45, 34) > 0.5 ? c.cl : c.cd); }   /* cloak spread beneath */
    limb(o - 6, g, o - 26, g + 1, 3, 2, c.pd, c.pd); limb(o - 5, g - 1, o - 15, g - 5, 3.1, 2.5, c.pa, c.pd); limb(o - 15, g - 5, o - 23, g + 1, 2.5, 1.8, c.pa, c.pd);
    limb(o - 26, g + 1, o - 27, g - 4, 1.9, 1.4, c.bd, c.bd); limb(o - 23, g + 1, o - 24, g - 3, 1.9, 1.5, c.bo, c.bd);
    limb(o - 5, g - 1, o + 10, g - 1 - br, 4.2 + c.wide, 4.8 + c.wide * 0.6, c.tu, c.td); rect(o - 4, g - 5, 2, 9, c.be); pset(o - 3, g - 4, c.bk);
    headAt(o + 21, g - 2, 0, T, c, true, 1);
    limb(o + 13, g - 1, o + 14, g + 2, 2, 2, c.ch, c.cl);
    limb(o + 10, g - 2 - br, o + 5, g - 3 - br, 2.4, 2, c.sl, c.sd2); limb(o + 5, g - 3 - br, o + 1, g - 5 - br, 2, 1.6, c.fa, c.fd); if (c.cloaked) limb(o + 3.5, g - 4 - br, o + 2.4, g - 4.6 - br, 1.7, 1.7, c.tr, mulC(c.tr, [0.6, 0.6, 0.6])); limb(o, g - 6 - br, o, g - 6 - br, 1.7, 1.7, c.sk, c.sd);
    target(tb); compositeRig(mx, y + 4, S, { x: -1, c: mixC([240, 80, 84], [255, 238, 200], S.culm), a: 0.38 + S.culm * 0.35 });
    if (S.culm > 0.15) for (i = 0; i < 12; i++) { var p = frac(T * 0.14 + i / 12); padd(mx - 14 + h01(i, 5) * 36 + Math.sin(T + i * 2) * 5, y - 8 - p * 92, [255, 232, 170], Math.sin(Math.PI * p) * S.culm * 0.9); }  /* spirit motes rising */
  }

  /* ---- Scenery sprites ---- */
  function bushSprite(k) { return sprite('bush' + k, function () { var cs = []; for (var i = 0; i < 5; i++) cs.push([(i - 2) * 7 + h01(k, i) * 4, -4 - h01(k, i + 9) * 5 - (2 - Math.abs(i - 2)) * 2.4, 6 + h01(k, i + 19) * 4]); return new Tone(64, 34, 32, 30).puffs(cs, 1, 2.6, 500 + k); }); }
  function oakSprite(k) {      /* round-canopied field tree; 5/6 trunk */
    return sprite('oak' + k, function () {
      var s = new Tone(90, 96, 45, 92), cs = [];
      s.limb(0, 0, 1, -42, 4.5, 2.5, 5, 6); s.limb(0, -26, -13, -44, 2, 1.2, 5, 6); s.limb(1, -30, 14, -46, 2, 1.2, 5, 6); s.limb(-4, 1, -8, 2, 2, 1, 5, 6); s.limb(4, 1, 9, 2, 2, 1, 5, 6);
      for (var i = 0; i < 9; i++) { var a = i / 9 * TAU; cs.push([Math.cos(a) * 19 + h01(k, i) * 5, -55 + Math.sin(a) * 13 + h01(k, i + 9) * 4, 11 + h01(k, i + 20) * 4]); } cs.push([0, -58, 17]);
      return s.puffs(cs, -36, 3.2, 520 + k);
    });
  }
  function cypressSprite(k) {  /* flared swamp cypress with layered crowns; 5/6 trunk */
    return sprite('cyp' + k, function () {
      var h = 88 + k * 15, s = new Tone(100, 150, 50, 146), cs = [], i, b = (h01(k, 3) - 0.5) * 10;
      for (i = 0; i < h; i++) { var q = i / h, w = 2.4 + Math.pow(1 - q, 5) * 11 + (1 - q) * 1.6, x = b * Math.sin(q * 2.6); for (var j = -Math.round(w); j <= w; j++) s.put(x + j, -i, (j < -w * 0.35 || (Math.abs(j * 3 + i * 0.12) % 7 < 1 && q < 0.3)) ? 6 : 5); }
      [[-1, 0.55], [1, 0.68], [-1, 0.80], [1, 0.9]].forEach(function (a, n) {
        var y = -h * a[1], x = b * Math.sin(a[1] * 2.6), ex = x + a[0] * (24 - n * 3), ey = y - 9; s.limb(x, y, ex, ey, 1.8, 0.8, 5, 6);
        for (var m = 0; m < 4; m++) cs.push([ex + (m - 1.5) * 7.5, ey - 2 - h01(k + n, m) * 4, 5.5 + h01(k + n, m + 7) * 3.5]);
      });
      for (i = 0; i < 6; i++) cs.push([b * 0.5 + (i - 2.5) * 7, -h - 4 - Math.sin(i / 5 * Math.PI) * 7, 7 + h01(k, i + 30) * 3]);
      return s.puffs(cs, -20, 3, 540 + k);
    });
  }
  function deadSprite(k) {     /* gnarled bare tree; 1/2 */
    return sprite('dead' + k, function () {
      var s = new Tone(130, 130, 65, 126), n = 0;
      (function grow(x, y, a, l, r) {
        if (l < 4 || n > 60) return; n++;
        var a2 = a + (h01(700 + k, n) - 0.5) * 0.5, x1 = x + Math.sin(a2) * l, y1 = y - Math.cos(a2) * l; s.limb(x, y, x1, y1, r, r * 0.7, 1, 2);
        grow(x1, y1, a2 - 0.25 - h01(k, n + 50) * 0.55, l * 0.76, r * 0.66); grow(x1, y1, a2 + 0.25 + h01(k, n + 90) * 0.55, l * 0.72, r * 0.62);
      })(0, 0, 0.05, 30, 5);
      s.limb(-3, 0, -10, 2, 2.5, 1, 1, 2); s.limb(3, 0, 10, 2, 2.5, 1, 1, 1); return s;
    });
  }
  function trunkSprite(k, tall) {    /* tall prelude forest trunk, runs off the top */
    return sprite('trunk' + k, function () {
      var GY = tall || GROUND_Y, s = new Tone(90, GY + 12, 45, GY + 4), w = 6 + (k % 3) * 1.5, b = (h01(k, 1) - 0.5) * 16;
      for (var i = 0; i < GY + 4; i++) { var q = i / GY, r = w * (1 - q * 0.45) + Math.pow(Math.max(0, 1 - i / 34), 2) * 8, x = b * q + Math.sin(q * 5 + k) * 3; for (var j = -Math.round(r); j <= r; j++) s.put(x + j, -i, j < -r * 0.55 ? 3 : ((noise2(j * 0.5, i * 0.07, 60 + k) > 0.62) ? 2 : 1)); }
      for (i = 0; i < 6; i++) { var y = -GY * (0.36 + i * 0.10), d = (i + k) & 1 ? 1 : -1, L = 14 + h01(k, i + 4) * 20, bx = b * (-y / GY); s.limb(bx, y, bx + d * L * 0.6, y - 5 - h01(k, i) * 6, 2.2, 1.4, 1, 3); s.limb(bx + d * L * 0.6, y - 8, bx + d * L, y - 5 + h01(k, i + 8) * 8, 1.3, 0.6, 1, 3); s.limb(bx + d * L * 0.5, y - 7, bx + d * L * 0.7, y - 18, 1, 0.5, 1, 3); }
      return s;
    });
  }
  function rockSprite(k) {     /* faceted boulder; 1..4 */
    return sprite('rock' + k, function () {
      var s = new Tone(60, 50, 30, 46), w = 13 + h01(k, 1) * 9, h = 14 + h01(k, 2) * 20, px0 = (h01(k, 3) - 0.5) * w * 0.8;
      for (var x = -Math.round(w); x <= w; x++) { var u = x < px0 ? (x + w) / (px0 + w) : (w - x) / (w - px0), t = Math.round(h * Math.pow(clamp(u, 0, 1), 0.55) * (0.82 + noise1(x * 0.3, 800 + k) * 0.3)); for (var y = 0; y < t; y++) { var ed = x - px0 - (t - y) * 0.12 + noise1(y * 0.3, 810 + k) * 4; s.put(x, -y, y === t - 1 ? 4 : (ed < -w * 0.35 ? 3 : (ed < 2 ? 2 : 1))); } }
      return s;
    });
  }
  function townSprite() {      /* 1 wall 2 wall-dark 3 roof 4 roof-light 5 window 6 window-warm */
    return sprite('town', function () {
      var s = new Tone(270, 90, 4, 84), x = 0, i = 0;
      while (x < 236) {
        var w = 17 + (hash32(91, i) % 12), h = 19 + (hash32(92, i) % 20), k, church = i === 5; if (church) { w = 15; h = 40; }
        for (k = 0; k < w; k++) s.box(x + k, -h, 1, h + 3, k > w * 0.62 ? 2 : 1);
        var rh = church ? 26 : 8 + (hash32(93, i) % 5); for (k = 0; k < rh; k++) { var hw = Math.round((w / 2 + 2) * (1 - k / rh)); s.box(x + (w >> 1) - hw, -h - k, hw * 2 + 1, 1, 3); s.box(x + (w >> 1) - hw, -h - k, Math.max(1, hw >> 1), 1, 4); }
        if (!church && (i & 1)) s.box(x + 3, -h - 9, 3, 8, 2);
        if (church) { s.box(x + 7, -h - 32, 1, 7, 4); s.box(x + 5, -h - 30, 5, 1, 4); }
        for (var wy = -h + 5; wy < -6; wy += 9) for (var wx = 4; wx < w - 4; wx += 7) if (hash32(94 + i, wx * 31 + wy) % 5 > 1) s.box(x + wx, wy, 2, 4, (hash32(95 + i, wx + wy) & 1) ? 5 : 6);
        x += w + (hash32(96, i) % 4) - 1; i++;
      }
      return s;
    });
  }
  function volcanoSprite() {   /* 1..4 rock, 5 rim */
    return sprite('volc', function () {
      var vh = GROUND_Y - LAY.volcanoTop, s = new Tone(420, vh + 8, 210, vh + 4);
      for (var y = 0; y < vh; y++) {
        var q = y / vh, hl = 15 + q * 66 + q * q * 78 + (noise1(y * 0.10, 71) - 0.5) * 7, hr = 14 + q * 58 + q * q * 92 + (noise1(y * 0.12, 72) - 0.5) * 7;
        for (var x = -Math.round(hl); x <= hr; x++) {
          var u = x / (x < 0 ? hl : hr), rg = noise2(u * 5.5 + 20, q * 2.2, 73) * 0.7 + noise2(u * 15 + 40, q * 6, 74) * 0.3;
          var L = 0.52 - u * 0.42 + (rg - 0.5) * 1.05 + (bayer(x + 512, y) - 0.5) * 0.18;
          s.put(x, y - vh, x === -Math.round(hl) ? 5 : (L > 0.86 ? 4 : (L > 0.58 ? 3 : (L > 0.28 ? 2 : 1))));
        }
      }
      return s;
    });
  }
  function mausSprite() {      /* 1..4 stone, 5 door, 6 glow */
    return sprite('maus', function () {
      var s = new Tone(90, 100, 45, 96), k, x, y;
      for (y = 0; y < 48; y++) for (x = -28; x < 28; x++) s.put(x, -y, ((y & 7) === 7 || ((x + ((y >> 3) & 1) * 6) % 12) === 0) ? 1 : (x < -10 ? 3 : 2));
      [-26, -14, 10, 22].forEach(function (cx) { s.box(cx, -46, 5, 46, 3); s.box(cx, -46, 1, 46, 4); s.box(cx + 4, -46, 1, 46, 1); s.box(cx - 1, -48, 7, 2, 4); s.box(cx - 1, -3, 7, 3, 3); });
      s.box(-32, -52, 64, 5, 3); s.box(-32, -52, 64, 1, 4);
      for (k = 0; k < 17; k++) { var hw = Math.round(31 * (1 - k / 17)); s.box(-hw, -53 - k, hw * 2, 1, 2); s.box(-hw, -53 - k, 3, 1, 4); }
      s.box(0, -80, 2, 11, 4); s.box(-3, -77, 8, 2, 4); s.box(-6, -28, 13, 28, 5); s.box(-5, -30, 11, 2, 5); s.box(-3, -31, 7, 1, 5);
      s.box(0, -28, 1, 28, 1); s.box(-3, -20, 2, 8, 6); s.box(2, -20, 2, 8, 6); s.box(-34, -2, 68, 3, 3); s.box(-34, -2, 68, 1, 4); return s;
    });
  }
  function graveSprite(k) {
    return sprite('grave' + k, function () {
      var s = new Tone(30, 50, 15, 46), h = 17 + (k * 5) % 11, x, y, tl = (k % 3 - 1) * 0.10;
      if (k % 3 === 1) { for (y = 0; y < h + 11; y++) s.box(Math.round(-2 - y * tl), -y, 4, 1, 2); for (y = 0; y < h + 11; y++) s.put(-2 - y * tl, -y, 4); s.box(Math.round(-7 - h * tl), -h - 3, 14, 4, 2); s.box(Math.round(-7 - h * tl), -h - 3, 14, 1, 4); }
      else for (y = 0; y < h; y++) { var q = h - y, hw = q < 7 ? Math.round(7 * Math.sqrt(1 - Math.pow(1 - q / 7, 2))) : 7; for (x = -hw; x <= hw; x++) s.put(x - y * tl, -y, x === -hw || q === 1 ? 4 : (x > hw - 2 ? 1 : (noise2(x * 0.4 + 9, y * 0.4, k) > 0.68 ? 5 : 2))); if (y === h - 9 || y === h - 12) s.box(Math.round(-3 - y * tl), -y, 7, 1, 1); }
      s.box(-9, -2, 18, 3, 1); return s;
    });
  }

  function drawWindmill(x, by, S, T) {
    var f = S.noon, hz = S.pal[3], a = function (n, d) { return mixC(f ? n : d, hz, 0.2); }, i, y, k;
    var w1 = a([150, 112, 82], [62, 46, 54]), w2 = a([112, 82, 62], [44, 32, 42]), w3 = a([186, 146, 108], [92, 70, 76]), sl = a([240, 230, 206], [140, 126, 146]);
    x = Math.round(x);
    for (y = 0; y < 56; y++) { var hw = 13 - Math.floor(y * 6 / 56); rect(x - hw, by - y, hw * 2, 1, y % 5 === 0 ? w2 : w1); rect(x - hw, by - y, 2, 1, w3); rect(x + hw - 5, by - y, 5, 1, w2); }
    for (k = 0; k < 10; k++) rect(x - 10 + k, by - 56 - k, 20 - k * 2, 1, k < 2 ? w3 : w2);
    rect(x - 2, by - 30, 4, 6, f ? w2 : S.th.lan); rect(x - 4, by - 11, 8, 12, w2); if (!f) halo(x, by - 27, 14, S.th.lan, 0.25, true);
    var hy = by - 51, ang = T * 0.42 + Math.sin(T * 0.21) * 0.25;
    for (i = 0; i < 4; i++) {
      var an = ang + i * Math.PI / 2, ca = Math.cos(an), sa = Math.sin(an);
      for (var s = 9; s <= 35; s += 0.5) for (var w = 0; w <= 8; w += 0.5) { var fr = w > 7.2 || w < 0.6 || s > 34.2 || Math.abs((s - 9) % 6.5) < 0.6; var X = x + ca * s - sa * w, Y = hy + sa * s + ca * w; if (fr) pset(X, Y, w2); else pblend(X, Y, sl, 0.55); }
      line(x, hy, x + ca * 36, hy + sa * 36, w2);
    }
    circle(x, hy, 2, w3);
  }
  function grassRow(y, n, seed, off, hMin, hVar, cols, T, span) {
    span = span || W + 20;
    for (var i = 0; i < n; i++) { var h = hash32(seed, i), x = wrap(h % span, off, span, 10), L = hMin + ((h >>> 12) % (hVar + 1)); blade(x, y + ((h >>> 20) & 1), L, gust(x + off * 0.4, T) * L * 0.32 + ((h >>> 24) % 3 - 1), cols[(h >>> 8) % cols.length]); }
  }

  /* ---- Biomes ---- */
  function drawFields(S, T) {
    var gy = GROUND_Y, n = S.noon, hz = S.pal[3], sc = S.scroll, m = S.mx, i, x;
    var c = function (a, b, k) { return mixC(n ? a : b, hz, k); };
    ridge(function (x) { var u = (x + TERR + sc * 0.03 - m * 0.10) * 0.011; return 58 + Math.sin(u * 1.3) * 16 + noise1(u * 4 + 90, 21) * 26; }, gy, c([104, 146, 176], [66, 70, 112], 0.55), c([150, 184, 200], [104, 98, 134], 0.5));
    var tx = wrap(LAY.townX, sc * 0.05 - m * 0.18, W + 560, 280), wl = 0.85 + flick(T * 0.3, 40) * 0.15;
    ridge(function (x) { var u = (x + TERR + sc * 0.09 - m * 0.18) * 0.016; return 36 + Math.sin(u) * 13 + Math.sin(u * 2.3 + 1.1) * 6; }, gy, c([102, 158, 118], [48, 62, 84], 0.30), c([146, 194, 134], [78, 86, 110], 0.30));
    townSprite().draw(tx, gy - 20, [0, c([150, 128, 122], [48, 42, 66], 0.24), c([116, 98, 104], [34, 30, 52], 0.24), c([134, 78, 74], [34, 26, 48], 0.24), c([176, 104, 88], [62, 48, 74], 0.24), n ? [92, 96, 118] : mulC(S.th.lan, [wl, wl, wl]), n ? [104, 108, 128] : [240, 150, 74]]);
    if (!n) halo(tx + 118, gy - 34, 110, [255, 170, 90], 0.14, true, 0.42);
    for (i = 0; i < 3; i++) for (var k = 0; k < 5; k++) { var st = frac(T * 0.09 + k / 5 + i * 0.13); halo(tx + 30 + i * 74 + st * 24, gy - 58 - st * 34, 2 + st * 6, n ? [236, 238, 240] : [120, 112, 140], Math.sin(Math.PI * st) * 0.26, false); }
    drawTower(LAY.towerX[0] + m * 0.22, gy - 14, n ? 1 : 2, S, T);
    drawWindmill(wrap(LAY.millX, sc * 0.14 - m * 0.24, W + 260, 130), gy - 18, S, T);
    ridge(function (x) { var u = (x + TERR + sc * 0.30 - m * 0.34) * 0.024; return 18 + Math.sin(u) * 7 + Math.sin(u * 2.7) * 2; }, gy, c([74, 136, 82], [30, 46, 56], 0.10), c([128, 184, 96], [58, 76, 80], 0.10), 2);
    var leaf = [0, c([36, 88, 54], [16, 28, 36], 0.05), c([56, 122, 62], [24, 42, 46], 0.05), c([92, 158, 72], [38, 60, 58], 0.05), c([152, 200, 92], [66, 86, 78], 0.05), c([88, 62, 46], [30, 24, 32], 0), c([134, 98, 66], [58, 44, 50], 0)];
    var span = W + 300, mo = TERR + sc * 0.55 - m * 0.42;
    for (i = 0; i < 3; i++) { x = wrap([330, 720, 1010][i] * span / 1160, mo, span, 150); if (!n && (Math.abs(x - LAY.campX) < 70 || Math.abs(x - LAY.towerX[0]) < 60)) continue; oakSprite(i).draw(x, gy - 6, leaf); }
    for (i = 0; i < 10; i++) bushSprite(i % 4).draw(wrap(i * span / 10 + 30 + (i * 37) % 50, mo, span, 150), gy - 5, leaf);
    var wd = c([124, 88, 60], [58, 42, 44], 0), wh = c([170, 128, 86], [92, 68, 62], 0), fx = wrap(150, mo, span, 150);
    for (i = 0; i < 7; i++) { rect(fx + i * 20, gy - 19 + (i % 3), 3, 20, wd); rect(fx + i * 20, gy - 19 + (i % 3), 1, 20, wh); }
    for (i = 0; i < 124; i++) { pset(fx - 2 + i, gy - 15 + Math.round(Math.sin(i * 0.16) * 0.8), wh); pset(fx - 2 + i, gy - 14 + Math.round(Math.sin(i * 0.16) * 0.8), wd); pset(fx - 2 + i, gy - 7, wh); pset(fx - 2 + i, gy - 6, wd); }
    var gH = c([128, 190, 92], [62, 92, 72], 0), gM = c([86, 152, 72], [40, 66, 56], 0), gL = c([48, 100, 56], [24, 42, 42], 0), gD = c([26, 60, 40], [12, 22, 28], 0), pa = c([190, 160, 116], [84, 68, 62], 0), pd = c([150, 120, 84], [58, 46, 46], 0), fo = sc - m * 0.72;
    gradient(gy - 5, gy + 6, [gH, gM], 4); gradient(gy + 6, gy + 19, [pa, pd], 5); gradient(gy + 19, H, [gM, gL, gD], 9);
    for (i = 0; i < 90; i++) { var h = hash32(0xF1E1D, i); x = wrap(h % (W + 20), fo, W + 20, 10); if (i < 50) { rect(x, gy + 9 + (h >>> 9) % 8, 2 + (h >>> 14) % 4, 1, i & 1 ? pd : c([212, 184, 140], [104, 86, 76], 0)); } }
    grassRow(gy + 6, 260, 31, fo, 2, 3, [gH, gM, gM], T); grassRow(gy + 20, 220, 32, fo, 2, 4, [gH, gM], T);
    for (i = 0; i < 5; i++) grassRow(gy + 30 + i * 9, 70, 33 + i, fo * (1 + i * 0.07), 3, 4 + (i >> 1), i < 2 ? [gH, gM] : [gM, gL, gL], T);
    for (i = 0; i < 80; i++) {
      var hf = hash32(0xF10, i), dp = (hf >>> 9) % (H - gy - 26), yf = gy + 24 + dp, xf = wrap(hf % (W + 20), fo * (1 + dp / 160), W + 20, 10), b = Math.round(gust(xf, T) * 1.3), fc = [[250, 206, 92], [246, 240, 250], [232, 112, 116], [168, 150, 236]][i & 3];
      if (!n) fc = mixC(fc, [44, 50, 84], 0.55); pset(xf, yf, gH); pset(xf + b, yf - 1, fc); pset(xf + b + 1, yf - 1, fc); pset(xf + b, yf - 2, mixC(fc, [255, 255, 255], 0.25));
    }
  }
  function foreGrass(S, T, cD, cE, n, hh) {
    var off = S.scroll * 1.5 - S.mx * 1.1;
    grassRow(H + 1, Math.round(n * LAY.scaleW), 77, off, hh, 10, [cD, cD, cE], T, W + 40);
  }

  function drawSwamp(S, T) {
    var gy = GROUND_Y, n = S.noon, hz = S.pal[3], sc = S.scroll, m = S.mx, i, x;
    var c = function (a, b, k) { return mixC(n ? a : b, hz, k); };
    /* far treeline, hazed */
    ridge(function (x) { var u = x + TERR + sc * 0.05 - m * 0.10; return 40 + noise1(u * 0.05, 22) * 26 + noise1(u * 0.22, 23) * 9; }, gy, c([122, 150, 142], [56, 66, 84], 0.52), c([150, 172, 160], [76, 84, 98], 0.5));
    ridge(function (x) { var u = x + TERR + sc * 0.12 - m * 0.18; return 20 + noise1(u * 0.045 + 50, 24) * 24 + noise1(u * 0.28, 25) * 6; }, gy, c([84, 118, 108], [34, 48, 60], 0.30), c([112, 144, 124], [52, 68, 76], 0.28));
    mist(gy - 34, 16, mixC(hz, S.th.mist, 0.4), 0.42, T, 5, 330);
    var rx = Math.round(wrap(W * 0.68, sc * 0.22 - m * 0.26, W + 240, 120)), a1 = c([126, 138, 130], [62, 74, 80], 0.14), a2 = c([88, 102, 98], [40, 50, 58], 0.14), ms = c([98, 142, 92], [44, 76, 64], 0.05), y;
    for (y = 0; y < 52; y++) { rect(rx, gy - y, 9, 1, (y & 7) === 7 ? a2 : a1); rect(rx + 6, gy - y, 3, 1, a2); if (y < 42) { rect(rx + 40, gy - y, 9, 1, (y & 7) === 3 ? a2 : a1); rect(rx + 46, gy - y, 3, 1, a2); } }
    for (i = 0; i <= 40; i++) { var ay = Math.sqrt(Math.max(0, 1 - Math.pow((i - 20) / 21, 2))) * 17; if (i > 27 && i < 33) continue; rect(rx + 4 + i, gy - 46 - ay, 1, 6, a1); pset(rx + 4 + i, gy - 47 - ay, ms); }
    for (i = 0; i < 5; i++) for (y = 0; y < 8 + (i * 5) % 9; y++) pset(rx + 7 + i * 6 + Math.round(Math.sin(T * 1.1 + i + y * 0.2) * y * 0.10), gy - 50 - Math.sin(i / 4 * Math.PI) * 8 + y, ms);
    drawTower(LAY.towerX[1] + m * 0.22, gy - 10, 0, S, T);
    var span = W + 200, cnt = Math.max(5, Math.round(8 * LAY.scaleW)), mo = TERR + sc * 0.5 - m * 0.42;
    var pal = [0, c([30, 54, 48], [12, 20, 28], 0.06), c([44, 76, 60], [18, 32, 38], 0.06), c([66, 104, 72], [28, 48, 50], 0.06), c([104, 142, 90], [50, 74, 66], 0.06), c([54, 58, 52], [20, 22, 30], 0.06), c([92, 92, 78], [42, 44, 52], 0.06)];
    for (i = 0; i < cnt; i++) {
      x = Math.round(wrap(60 + i * span / cnt + (i % 3) * 14, mo, span, 100)); if (!n && (Math.abs(x - LAY.campX) < 84 || Math.abs(x - LAY.towerX[1]) < 54)) continue;   /* static scenes only: scrolling trees must never blink out */
      var k = i % 3, th = 88 + k * 15; cypressSprite(k).draw(x, gy + 2, pal);
      for (var q = -4; q <= 4; q++) { var L = 12 + hash32(i, q + 9) % 16, sx = x + q * 7, sy = gy - th * (0.74 + (Math.abs(q) % 3) * 0.08); for (y = 0; y < L; y++) { var w = Math.round(Math.sin(T * 0.9 + x * 0.05 + q - y * 0.11) * y * 0.10); pset(sx + w, sy + y, y < 3 ? pal[3] : pal[2]); if (y < L * 0.6) pset(sx + w + 1, sy + y, pal[2]); } }
    }
    mist(gy - 9, 15, mixC(hz, S.th.mist, 0.35), n ? 0.52 : 0.40, T, 9, 340);
    var mh = c([112, 136, 86], [48, 72, 60], 0), md = c([92, 88, 66], [44, 42, 44], 0), dk = c([54, 54, 44], [24, 24, 30], 0);
    gradient(gy - 3, gy + 5, [mh, md], 4); gradient(gy + 5, gy + 19, [md, dk], 6); rect(0, gy + 19, W, H, dk);
    grassRow(gy + 4, 200, 41, sc - m * 0.72, 2, 4, [mh, c([82, 112, 76], [36, 56, 52], 0)], T);
  }
  /* Real mirrored water: samples the picture above the bank */
  function drawWater(S, T, y0) {
    var tint = S.noon ? mixC([70, 100, 98], S.pal[2], 0.35) : mixC([12, 20, 32], S.pal[1], 0.25), hl = mixC(S.pal[3], [255, 255, 255], 0.25), w = TW;
    for (var y = y0; y < H; y++) {
      var d = y - y0, src = Math.round(y0 - 1 - d * 1.75), a = 0.42 + d / (H - y0) * 0.26, amp = 0.6 + d * 0.07; if (src < 0) src = 0;
      var o = Math.round(Math.sin(d * 0.85 + T * 1.6) * amp + Math.sin(d * 0.31 - T * 0.9) * amp * 0.7);
      for (var x = 0; x < w; x++) { var sx = x + o; sx = sx < 0 ? 0 : (sx >= w ? w - 1 : sx); var s = (src * w + sx) << 2, i = (y * w + x) << 2; px[i] = px[s] * (1 - a) + tint[0] * a; px[i + 1] = px[s + 1] * (1 - a) + tint[1] * a; px[i + 2] = px[s + 2] * (1 - a) + tint[2] * a; }
    }
    var i2, h, off = S.scroll - S.mx * 0.72;
    for (i2 = 0; i2 < 60; i2++) {                                  /* glints */
      h = hash32(0x61, i2); var dp = (h >>> 9) % (H - y0 - 4), gl = Math.sin(T * (0.7 + (h & 3) * 0.2) + i2 * 2.4), L = (4 + dp * 0.22) * gl, gx = wrap(h % (W + 40), off * (1 + dp / 120), W + 40, 20);
      if (gl > 0.1) rectBlend(gx - L, y0 + 3 + dp, L * 2, 1, hl, 0.34 * gl);
    }
    var pg = S.noon ? [[88, 138, 84], [126, 172, 100]] : [[34, 62, 56], [56, 88, 72]];
    for (i2 = 0; i2 < 16; i2++) {                                  /* lily pads */
      h = hash32(0x62, i2); var ly = y0 + 9 + (h >>> 9) % (H - y0 - 14), lx = Math.round(wrap(h % (W + 40), off * (1 + (ly - y0) / 120), W + 40, 20)), r = 4 + (h & 3) + (ly - y0) / 16;
      ly += Math.sin(T * 0.8 + i2) > 0.6 ? 1 : 0; rectBlend(lx - r, ly + 1, r * 2, 1, [0, 0, 0], 0.3); ellipse(lx, ly, r, r * 0.32, pg[0]); rect(lx - r * 0.6, ly - 1, r, 1, pg[1]);
      if (i2 % 4 === 0) { pset(lx + 1, ly - 2, [246, 196, 214]); pset(lx, ly - 2, [226, 140, 176]); pset(lx + 2, ly - 2, [226, 140, 176]); pset(lx + 1, ly - 3, [255, 232, 238]); }
    }
    var rc = S.noon ? [54, 78, 52] : [18, 30, 32], rh = S.noon ? [112, 76, 50] : [60, 42, 40];
    for (i2 = 0; i2 < 34; i2++) {                                  /* cattails in clumps */
      h = hash32(0x63, i2 >> 2); var cx = wrap(h % (W + 120), S.scroll * 1.4 - S.mx, W + 120, 60) + (i2 & 3) * 5, hh = 20 + hash32(0x64, i2) % 18, b = gust(cx, T) * 5 + (i2 & 3) - 1.5;
      blade(cx, H, hh, b, rc); blade(cx + 2, H, hh * 0.6, b * 0.8 + 3, rc); for (var z = 0; z < 6; z++) rect(cx + b - 1 + (z > 2 ? 0 : 0), H - hh - z, 2, 1, rh);
    }
  }

  function lavaX(y) { return Math.sin(y * 0.055) * (4 + y * 0.07) + Math.sin(y * 0.17) * 2.4; }
  function drawVolcano(S, T) {
    var gy = GROUND_Y, n = S.noon, hz = S.pal[3], sc = S.scroll, m = S.mx, i, x, y;
    var c = function (a, b, k) { return mixC(n ? a : b, hz, k); }, vx = Math.round(LAY.volcanoX + m * 0.14), vy = LAY.volcanoTop, vh = gy - vy, pulse = noise1(T * 0.8, 88);
    var jag = function (off, s, a, b) { return function (x) { var u = (x + off) * s, p = 1 - Math.abs(frac(u) * 2 - 1), q = 1 - Math.abs(frac(u * 2.7 + 0.3) * 2 - 1); return a + p * b * (0.6 + h01(61, Math.floor(u)) * 0.6) + q * b * 0.28 + noise1(u * 14, 62) * 5; }; };
    ridge(jag(TERR + sc * 0.02 - m * 0.08, 0.0085, 26, 62), gy, c([140, 116, 134], [70, 46, 72], 0.50), c([180, 146, 152], [116, 68, 84], 0.45));
    halo(vx, vy, 150, [236, 74, 30], (n ? 0.20 : 0.34) + pulse * 0.08, true);
    for (i = 0; i < 20; i++) { var pt = frac(T * 0.045 + i / 20), pw = noise1(i * 3.1, 7); halo(vx + pt * pt * 190 + (pw - 0.5) * 26 * pt + Math.sin(T * 0.5 + i) * 4, vy - 4 - Math.pow(pt, 0.8) * (vy + 16), 9 + pt * 34, mixC(mixC([226, 92, 48], n ? [130, 114, 126] : [70, 48, 62], clamp(pt * 5, 0, 1)), hz, n ? 0.2 : 0.05), Math.sin(Math.PI * Math.pow(pt, 0.6)) * 0.50, false); }
    volcanoSprite().draw(vx, gy, [0, c([60, 48, 62], [22, 14, 28], 0.10), c([80, 64, 76], [34, 22, 38], 0.10), c([104, 84, 92], [50, 33, 48], 0.12), c([134, 108, 110], [74, 47, 58], 0.12), c([164, 130, 128], [118, 66, 66], 0.10)]);
    /* lava rivers: heat travels downhill */
    var glow = n ? 0.7 : 1;
    for (var b = 0; b < 3; b++) { var y0 = [2, 34, 62][b], y1 = [vh - 8, vh - 26, vh - 14][b]; for (y = y0; y < y1; y++) {
      var bx = lavaX(y) + (b === 1 ? (y - 34) * 0.42 : (b === 2 ? -(y - 62) * 0.50 : 0)), w = (b ? 1 : 1.6) + y * 0.010 * (b ? 0.6 : 1), t = noise1(y * 0.13 - T * 0.9, 90 + b) * 0.7 + noise1(y * 0.4 - T * 1.7, 95 + b) * 0.3, q = y > y1 - 14 ? (y1 - y) / 14 : 1, X = vx + bx;
      halo(X, vy + y, 7, [220, 60, 20], (y % 3 ? 0 : 0.20 * glow * q), true);
      for (var k = -Math.ceil(w); k <= w; k++) pblend(X + k, vy + y, Math.abs(k) > w - 0.7 ? [150, 34, 20] : mixC([224, 70, 24], [255, 226, 120], t * 1.5 - 0.35), q);
    } }
    ellipse(vx, vy, 15, 3, [120, 30, 22]); for (x = -13; x <= 13; x++) for (y = -1; y <= 1; y++) pset(vx + x, vy + y, mixC([230, 72, 24], [255, 232, 134], noise2(x * 0.25 + T * 0.8, y * 0.5, 99) * 1.3 - 0.2));
    halo(vx, vy, 40, [255, 130, 50], 0.34 + pulse * 0.14, true);
    for (i = 0; i < 18; i++) {                                     /* lava spatter, with a bigger burst now and then */
      var per = 2.6 + (i % 5) * 0.4, kk = T / per + i * 0.31, id = Math.floor(kk), tt = (kk - id) * per, hh = hash32(0x1A7A + i, id), big = mod(T, 27) < 5 ? 1.5 : 0.8; if (i > 7 && big < 1) continue;
      var vx0 = ((hh % 100) / 50 - 1) * 24 * big, vy0 = (40 + (hh >>> 8) % 30) * big, X2 = vx + vx0 * tt, Y2 = vy - vy0 * tt + 38 * tt * tt; if (tt < 2.4 && Y2 < vy + 40) { padd(X2, Y2, [255, 170, 70], 1); padd(X2 - vx0 * 0.03, Y2 + (vy0 - 76 * tt) * 0.03, [230, 80, 30], 0.7); }
    }
    ridge(jag(TERR + sc * 0.10 - m * 0.18 + 300, 0.0135, 6, 26), gy, c([98, 80, 98], [40, 26, 44], 0.20), c([140, 112, 122], [86, 50, 62], 0.18));
    drawTower(LAY.towerX[2] + m * 0.22, gy - 8, n ? 1 : 0, S, T);
    var span = W + 180, mo = TERR + sc * 0.5 - m * 0.42, pr = [0, c([54, 44, 58], [18, 13, 24], 0.03), c([78, 62, 74], [30, 21, 34], 0.03), c([106, 84, 92], [48, 32, 46], 0.03), c([156, 122, 122], [96, 56, 62], 0.03)];
    for (i = 0; i < 11; i++) { x = wrap(i * span / 11 + (i * 53) % 40, mo, span, 90); if (!n && Math.abs(x - LAY.campX + 14) < 74) continue; rockSprite(i % 6).draw(x, gy + 1, pr); }
    mist(gy - 6, 13, mixC(hz, [90, 60, 70], 0.4), 0.34, T, 7, 350);
    var g1 = c([128, 104, 106], [70, 46, 54], 0), g2 = c([98, 80, 86], [46, 32, 42], 0), g3 = c([64, 52, 62], [26, 18, 28], 0), g4 = c([38, 30, 42], [13, 9, 17], 0), fo = sc - m * 0.72;
    gradient(gy - 4, gy + 5, [g1, g2], 4); gradient(gy + 5, gy + 19, [mixC(g2, g1, 0.5), g2], 5); gradient(gy + 19, H, [g2, g3, g4], 9);
    for (i = 0; i < 26; i++) {                                     /* cooling fissures */
      var hb = hash32(0xBA5A7, i), dp = (hb >>> 9) % (H - gy - 30), cx = wrap(hb % (W + 90), fo * (1 + dp / 160), W + 90, 45), cy = gy + 25 + dp, L = 14 + (hb >>> 4) % 26, ht = noise1(T * 0.45 + i * 5, 97);
      halo(cx + L / 2, cy, L * 0.9, [220, 66, 22], ht * 0.20 * glow, true, 0.35);
      for (k = 0; k < L; k++) { var yy = cy + Math.round((noise1(k * 0.22, 1000 + i) - 0.5) * 7), e = Math.sin(Math.PI * k / L); pset(cx + k, yy - 1, g4); pblend(cx + k, yy, mixC([130, 30, 18], [255, 190, 84], ht * e * 1.4 - 0.15), 0.4 + e * 0.6); }
    }
    for (i = 0; i < 70; i++) { hb = hash32(0xBA5B0, i); dp = (hb >>> 9) % (H - gy - 8); x = wrap(hb % (W + 20), fo * (1 + dp / 160), W + 20, 10); rect(x, gy + 6 + dp, 2 + (hb & 3) + dp / 20, 1 + (dp > 30 ? 1 : 0), g4); rect(x, gy + 5 + dp, 1 + (hb & 3), 1, g1); }
  }

  function drawGraveyard(S, T) {
    var gy = GROUND_Y, hz = S.pal[3], m = S.mx, i, x, y, P = LAY.isPortrait, lan = S.th.lan, c = function (b, k) { return mixC(b, hz, k); };
    ridge(function (x) { var u = (x + TERR - m * 0.10) * 0.012; return 44 + Math.sin(u) * 12 + noise1(u * 5, 26) * 16; }, gy, c([44, 28, 54], 0.42), c([84, 44, 66], 0.42));
    ridge(function (x) { var u = (x + TERR - m * 0.18) * 0.022; return 27 + Math.sin(u) * 9 + noise1((x - m * 0.18) * 0.3, 27) * 3; }, gy, c([28, 20, 40], 0.16), c([64, 38, 58], 0.2));
    mist(gy - 26, 14, mixC(hz, S.th.mist, 0.35), 0.28, T, 5, 360);
    var st = [0, c([24, 20, 34], 0.04), c([52, 46, 66], 0.06), c([74, 67, 90], 0.06), c([128, 118, 150], 0.05), c([44, 60, 58], 0)], fl = flick(T * 0.6, 44);
    if (!P) { var ma = Math.round(LAY.mausX + m * 0.22); mausSprite().draw(ma, gy, [0, st[1], c([46, 40, 58], 0.06), st[3], st[4], [15, 11, 22], mixC(lan, [120, 50, 30], 0.35 - fl * 0.3)]); halo(ma, gy - 16, 34, lan, 0.20 + fl * 0.12, true); }
    drawTower(LAY.towerX[3] + m * 0.22, gy - 8, 2, S, T);
    var gx = Math.round(LAY.gateX + m * 0.35), fe = [16, 11, 22], fh = [62, 50, 76], off = m * 0.35;
    for (x = Math.round(mod(off, 10)) - 6; x < W; x += 10) { if (!P && x >= gx - 1 && x <= gx + 48) continue; var tl = (x / 10 | 0) % 7 === 3 ? 2 : 0; rect(x, gy - 42 + tl, 2, 42, fe); pset(x, gy - 44 + tl, fh); rect(x - 1, gy - 43 + tl, 1, 1, fe); rect(x + 2, gy - 43 + tl, 1, 1, fe); pset(x, gy - 38 + tl, fh); }
    [-36, -10].forEach(function (yy) { if (P) rect(0, gy + yy, W, 2, fe); else { rect(0, gy + yy, gx - 2, 2, fe); rect(gx + 50, gy + yy, W, 2, fe); } });
    if (!P) {
      [gx - 6, gx + 44].forEach(function (q) { rect(q, gy - 56, 10, 57, st[2]); rect(q, gy - 56, 2, 57, st[4]); rect(q + 7, gy - 56, 3, 57, st[1]); for (y = 8; y < 56; y += 8) rect(q + 2, gy - y, 6, 1, st[1]); rect(q - 2, gy - 60, 14, 4, st[3]); rect(q - 2, gy - 60, 14, 1, st[4]); drawLantern(q + 5, gy - 64, lan, S, T, 20 + (q & 7), 26); });
      for (i = 0; i <= 40; i++) { y = gy - 62 - Math.sin(i / 40 * Math.PI) * 17; rect(gx + 4 + i, y, 1, 2, fe); if (i % 5 === 0) rect(gx + 4 + i, y - 4, 1, 4, fe); if (i % 10 === 5) rect(gx + 4 + i, y, 1, gy - 58 - y, fe); }
      rect(gx + 4, gy - 58, 40, 2, fe); for (i = 0; i < 4; i++) { rect(gx + 6 + i * 3, gy - 50, 1, 50, fe); rect(gx + 41 - i * 3, gy - 50, 1, 50, fe); }
    }
    deadSprite(0).draw(LAY.isPortrait ? 14 : W * 0.065 + m * 0.45, gy + 2, [0, [14, 10, 20], [50, 36, 56]]); deadSprite(3).draw(W * 0.945 + m * 0.45, gy + 2, [0, [14, 10, 20], [50, 36, 56]], undefined, true);
    var gr = P ? [0.62, 0.92] : [0.10, 0.145, 0.265, 0.305, 0.52, 0.56, 0.62, 0.655, 0.76, 0.885];
    for (i = 0; i < gr.length; i++) { x = Math.round(gr[i] * W + m * 0.40); graveSprite(i).draw(x, gy + 1, st); if (i % 3 === 1) { rect(x + 9, gy - 4, 2, 5, [226, 214, 196]); y = flick(T, 50 + i); pset(x + 9, gy - 6 - (y > 0.6 ? 1 : 0), [255, 240, 190]); pset(x + 9, gy - 5, lan); halo(x + 9, gy - 5, 24 + y * 5, lan, 0.34, true); } }
    var e1 = [66, 66, 74], e2 = [42, 36, 52], e3 = [24, 18, 34], e4 = [12, 8, 18]; gradient(gy - 2, gy + 8, [e1, e2], 4); gradient(gy + 8, H, [e2, e3, e4], 9); grassRow(gy + 1, 220, 51, -m * 0.5, 2, 4, [[72, 82, 80], [48, 56, 62]], T);
    var mc = LAY.moundX, sX = LAY.stoneX; shadow(mc, gy + 7, 62, 0.5);
    for (x = -42; x <= 42; x++) { var h = Math.round(11 * Math.pow(Math.cos(x / 42 * Math.PI / 2), 0.7)); for (y = 0; y < h; y++) pset(mc + x, gy + 5 - h + y, y < 2 ? (h01(x + 60, 4) > 0.5 ? [96, 104, 92] : [70, 78, 74]) : (noise2(x * 0.4, y * 0.5, 8) > 0.6 ? [58, 46, 58] : [44, 34, 46])); }
    /* the hero's headstone */
    for (y = 0; y < 50; y++) { var hw = y > 37 ? Math.round(15 * Math.sqrt(Math.max(0, 1 - Math.pow((y - 37) / 13.5, 2)))) : 15; rect(sX + 14 - hw, gy + 1 - y, hw * 2, 1, st[2]); rect(sX + 14 - hw, gy + 1 - y, 2, 1, st[4]); rect(sX + 14 + hw - 4, gy + 1 - y, 4, 1, st[1]); if (hw > 5 && y > 4) rect(sX + 14 - hw + 4, gy + 1 - y, 1, 1, st[1]); }
    rect(sX - 4, gy - 1, 36, 5, st[3]); rect(sX - 4, gy - 1, 36, 1, st[4]); rect(sX + 13, gy - 40, 3, 20, st[4]); rect(sX + 8, gy - 34, 13, 3, st[4]); rect(sX + 14, gy - 38, 1, 17, [190, 178, 206]);
    for (i = 0; i < 3; i++) rect(sX + 7, gy - 15 + i * 3, 14 - i * 3, 1, st[1]);
    [[0, 210, 40, 58], [4, 236, 72, 84], [-3, 188, 30, 50]].forEach(function (r) { pset(sX + r[0], gy, [48, 92, 54]); rect(sX + r[0] - 1, gy - 3, 3, 2, [r[1], r[2], r[3]]); pset(sX + r[0], gy - 3, [255, 130, 140]); });
    rect(sX + 35, gy - 7, 4, 9, [236, 228, 212]); rect(sX + 38, gy - 7, 1, 9, [180, 162, 160]); y = flick(T, 61); rect(sX + 36, gy - 10 - (y > 0.55 ? 1 : 0), 2, 3, [255, 226, 140]); halo(sX + 37, gy - 9, 42 + y * 8, lan, 0.46, true);
    for (i = 0; i < 9; i++) {                                      /* will-o'-wisps wander with tails */
      for (k = 0; k < 7; k++) { var tt = T - k * 0.16, w = frac(tt * 0.055 + i * 0.111), X = (i + 0.5) / 9 * W + Math.sin(tt * 0.7 + i * 2) * 20 + Math.sin(tt * 1.6 + i) * 6, Y = gy - 8 - w * 78, a = Math.sin(Math.PI * w) * (1 - k / 7); padd(X, Y, [96, 214, 236], a * 0.8); if (!k) halo(X, Y, 11, [80, 190, 230], a * (0.32 + S.audio * 0.3), true); } var k; }
    mist(gy + 3, 11, mixC(S.th.mist, hz, 0.3), 0.30, T, 8, 370);
  }
  function drawPuddles(S, T) {
    var y0 = GROUND_Y + 12, w = TW, h = H - y0, x, y;
    if (!puddle) { puddle = new Float32Array(w * h); for (y = 0; y < h; y++) for (x = 0; x < w; x++) puddle[y * w + x] = smoothstep(0.56, 0.66, noise2(x * 0.022 + 7, y * 0.13 + 3, 420) * 0.75 + noise2(x * 0.08, y * 0.3, 421) * 0.25) * smoothstep(0, 5, y); }
    for (y = 0; y < h; y++) { var src = Math.max(0, Math.round(GROUND_Y - 2 - y * 2.1)), o = Math.round(Math.sin(y * 0.9 + T * 1.9) * 1.3); for (x = 0; x < w; x++) { var q = puddle[y * w + x]; if (q < 0.02) continue; q *= 0.62; var i = ((y + y0) * w + x) << 2, s = (src * w + clamp(x + o, 0, w - 1)) << 2; px[i] = px[i] * (1 - q) + (px[s] * 0.8 + 16) * q; px[i + 1] = px[i + 1] * (1 - q) + (px[s + 1] * 0.8 + 4) * q; px[i + 2] = px[i + 2] * (1 - q) + (px[s + 2] * 0.8 + 12) * q; } }
  }

  /* ---- Themes, skies, labels ---- */
  var THEMES = {
    lantern:   { skyTint: [20, 14, 38], tintAmt: 0.00, lan: [251, 191, 36], aura: [224, 218, 250], mist: [88, 108, 128] },
    bloodmoon: { skyTint: [64, 10, 22], tintAmt: 0.30, lan: [251, 146, 60], aura: [244, 68, 98],   mist: [122, 38, 56] },
    ghostmist: { skyTint: [10, 44, 62], tintAmt: 0.30, lan: [103, 232, 249], aura: [186, 248, 255], mist: [66, 152, 178] },
    mossruin:  { skyTint: [10, 44, 34], tintAmt: 0.28, lan: [251, 191, 36], aura: [210, 248, 228], mist: [64, 128, 104] }
  };

  var SKY_PALS = [
    [[26, 38, 86],   [68, 72, 124],  [158, 108, 124], [240, 152, 98]],
    [[48, 118, 202], [96, 162, 222], [156, 198, 224], [228, 216, 178]],
    [[22, 18, 54],   [54, 34, 80],   [118, 54, 78],   [188, 88, 68]],
    [[24, 38, 64],   [52, 78, 98],   [108, 114, 116], [168, 134, 118]],
    [[74, 106, 130], [114, 142, 156],[158, 174, 174], [202, 206, 190]],
    [[22, 12, 40],   [54, 24, 48],   [116, 42, 46],   [184, 76, 46]],
    [[34, 20, 36],   [72, 34, 48],   [128, 54, 58],   [178, 78, 60]],
    [[98, 76, 98],   [134, 100, 114],[168, 122, 126], [204, 146, 136]],
    [[14, 8, 26],    [38, 14, 34],   [82, 24, 44],    [128, 36, 52]],
    [[8, 3, 14],     [24, 8, 22],    [64, 16, 32],    [116, 26, 40]]
  ];

  /* ---- Weather & motes ---- */
  function drawBloodRain(S, T) {
    var ph = S.phase, n = Math.round([70, 110, 160, 200][ph - 6] * LAY.scaleW + 12), i, s, wind = 0.26 + noise1(T * 0.05, 45) * 0.10;
    for (i = 0; i < n; i++) {
      var L = i % 3, spd = [190, 270, 370][L], span = H + 40, k = T * spd / span + h01(0xB1, i), id = Math.floor(k), y = (k - id) * span - 20, x = mod(hash32(0xB100D + i, id) - y * 0.28, W), len = [6, 10, 15][L], a = [0.22, 0.36, 0.52][L], c = L === 2 ? [234, 62, 80] : (S.noon ? [168, 40, 58] : [176, 26, 46]);
      if (L === 0 && y > GROUND_Y + 6) continue;
      for (s = 0; s < len; s++) pblend(x + s * wind, y - s, s === 0 && L === 2 ? [255, 142, 152] : c, a * (1 - s / len));
    }
    var m = Math.round([16, 26, 38, 46][ph - 6] * LAY.scaleW + 6);
    for (i = 0; i < m; i++) {        /* splash crowns + spreading ripples */
      var kk = T * 2.1 + i * 0.37, d = Math.floor(kk), p = kk - d, hh = hash32(0x5A1A5 + i, d), X = hh % W, Y = GROUND_Y + 6 + (hh >>> 10) % (H - GROUND_Y - 8), pr = 0.5 + (Y - GROUND_Y) / 90;
      if (p < 0.45) { var q = p / 0.45, hgt = Math.sin(Math.PI * q) * 4 * pr; pblend(X - 1 - q * 3 * pr, Y - hgt, [240, 90, 106], 0.7 * (1 - q)); pblend(X + 1 + q * 3 * pr, Y - hgt, [240, 90, 106], 0.7 * (1 - q)); if (q < 0.4) pblend(X, Y - 1, [255, 160, 168], 0.7); }
      var rr = p * 7 * pr; for (s = 0; s < 14; s++) pblend(X + Math.cos(s * TAU / 14) * rr, Y + Math.sin(s * TAU / 14) * rr * 0.32, [214, 84, 104], (1 - p) * 0.30);
    }
  }
  function drawMotes(S, T) {
    var b = S.biome, n = Math.round((b === 1 ? 30 : 38) * LAY.scaleW + 8), i;
    for (i = 0; i < n; i++) {
      var h = hash32(0xF10FE, i), x, y, a;
      if (b === 1) {                 /* fireflies: wander and blink */
        x = wrap((h % W) + Math.sin(T * 0.31 + i) * 26 + Math.sin(T * 0.83 + i * 2.3) * 9, S.scroll * 0.6, W + 20, 10); y = GROUND_Y - 6 - ((h >>> 9) % 92) + Math.sin(T * 0.47 + i * 1.7) * 13;
        a = Math.pow(Math.max(0, Math.sin(T * (0.7 + (h & 3) * 0.13) + i * 1.9)), 2) * (S.noon ? 0.45 : 1); if (a > 0.03) { halo(x, y, 9, [170, 240, 110], a * 0.42, true); padd(x, y, [226, 255, 170], a); }
      } else {
        var sp = b === 2 ? -7 - (h & 7) : (S.noon ? 4 : 5) + (h & 3), span = GROUND_Y - 10, k = T * sp / span + (h & 1023) / 1024; y = GROUND_Y - frac(k) * span; x = wrap((h >>> 10) % W + Math.sin(T * 0.5 + i * 1.3) * 16 + T * (b === 2 ? 9 : 5), S.scroll * 0.5, W + 20, 10);
        a = Math.sin(Math.PI * frac(k)) * (0.35 + 0.4 * noise1(T * 1.3 + i * 7, 46) + S.audio * 0.3);
        if (b === 2) pblend(x, y, (i % 5) ? [160, 142, 150] : [255, 140, 60], a * 0.8); else padd(x, y, S.noon ? [255, 250, 220] : mixC(S.th.lan, [255, 236, 190], 0.4), a * (S.noon ? 0.5 : 0.75));
      }
    }
  }

  /* ---- Forest Death Prelude ---- */
  function drawForest(S, T) {
    var gy = GROUND_Y, t = clamp(S.inP, 0, 6), i, x, mist0 = [70, 98, 116];
    var dist = 40 * (t < 3 ? t : 3 + (1 - Math.pow(1 - clamp((t - 3) / 0.6, 0, 1), 2)) * 0.2), sc = dist * 0.55, m = S.mx;
    gradient(0, gy, [[12, 18, 34], [20, 32, 50], [38, 58, 74], [66, 92, 102]], 12);
    halo(W * 0.56 + m * 0.1, gy * 0.40, 190, [150, 190, 214], 0.30, true);
    for (i = 0; i < 15; i++) trunkSprite(i % 4).draw(wrap(i * (W + 120) / 15 + (i * 29) % 31, sc * 0.25 - m * 0.15, W + 120, 60), gy, [0, [40, 58, 74], [44, 64, 80], [52, 76, 92]]);
    mist(gy - 40, 50, mist0, 0.55, T, 5, 380);
    for (i = 0; i < 10; i++) trunkSprite((i + 1) % 4).draw(wrap(i * (W + 140) / 10 + (i * 47) % 53, sc * 0.55 - m * 0.3, W + 140, 70), gy + 1, [0, [22, 33, 46], [27, 40, 54], [40, 60, 76]]);
    for (var s = 0; s < 5; s++) {     /* moonlight shafts through the canopy */
      var bx = W * (0.30 + s * 0.13), al = 0.05 + noise1(T * 0.25 + s * 4, 47) * 0.09;
      for (var y = 0; y < gy; y++) { var w = 9 + y * 0.06, cx = bx - y * 0.34; for (x = Math.floor(cx - w); x < cx + w; x++) padd(x, y, [150, 190, 210], al * (1 - Math.abs(x - cx) / w) * (1 - y / gy * 0.7) + (bayer(x, y) - 0.5) * 0.008); }
    }
    gradient(gy, H, [[34, 48, 50], [18, 27, 32], [8, 12, 17]], 9); grassRow(gy + 1, 260, 61, dist - m * 0.7, 2, 4, [[52, 74, 72], [34, 50, 52]], T);
    for (i = 0; i < 4; i++) { var bl = mod(T * 0.8 + i * 1.7, 5) < 0.18 ? 0 : 1, ex = wrap([90, 260, 590, 780][i] * W / 860, sc * 0.55, W + 60, 30), ey = gy - 34 - (i * 17) % 40; if (bl) { padd(ex, ey, [255, 196, 90], 0.7); padd(ex + 5, ey, [255, 196, 90], 0.7); } }
    /* one continuous performance: stagger, buckle, fall */
    var hx = LAY.introX + LAY.introSpan * Math.min(1, t / 3.3), y2 = gy + 8, kD = smoothstep(2.9, 3.6, t), fD = smoothstep(3.75, 4.35, t); fD = fD * fD;
    var A = limpPose(dist, T); A.wind = 0.4;
    var K = P({ hx: 0, hy: -9, lean: 0.34 + Math.sin(t * 9) * 0.03, tilt: 0.7, ff: [-9, 0, 0.9], fb: [-11, 0, 0.9], hf: [12, -12], hb: [10, -9], wind: 0.12, cloak: 26, sword: [15, 0], blink: 1 });
    var F = P({ hx: 2, hy: -4, lean: 1.48, tilt: 0.55, ff: [-16, 0, 1], fb: [-18, 0, 1], hf: [26, -2], hb: [24, -2], wind: 0.9, cloak: 20, sword: [44, 0], headDy: 3, blink: 1 });
    A.blink = 0; var p = fD > 0 ? mixP(K, F, fD) : mixP(A, K, kD); p.sword = fD > 0 ? [lerp(15, 46, fD), 0] : (kD > 0 ? [lerp(A.sword[0], 15, kD), lerp(A.sword[1], 0, kD)] : A.sword);
    shadow(hx + fD * 8, y2 + 1, 28 + fD * 12, 0.7); drawRig(p, hx, y2, S, T, 2, { x: 1, c: [150, 196, 220], a: 0.42 }, 'cane');
    if (t > 4.3 && t < 5.3) for (i = 0; i < 14; i++) { var q = (t - 4.3), dir = (i & 1 ? 1 : -1); halo(hx + 14 + dir * (6 + q * (14 + i * 2)), y2 - 1 - q * (3 + i % 4 * 3), 3 + q * 6, [96, 116, 122], (1 - q) * 0.30, false); }
    mist(gy + 2, 20, mist0, 0.42, T, 12, 390);
    for (i = 0; i < 5; i++) { var fxx = wrap(i * (W + 260) / 5 + 60, dist * 1.5 - m, W + 260, 130), fp = [0, [7, 11, 17], [9, 14, 21], [17, 27, 36]]; trunkSprite(i % 4 + 4, H + 14).draw(fxx, H + 6, fp); }
    for (i = 0; i < 40; i++) { var h = hash32(0xA5, i); padd(wrap(h % W, T * 7 + sc, W, 0) + Math.sin(T * 0.6 + i) * 6, mod((h >>> 9) + T * 6, gy), [130, 164, 176], 0.18 + 0.3 * noise1(T + i * 3, 48)); }
    grassRow(H + 1, Math.round(150 * LAY.scaleW), 62, dist * 1.6 - m, 8, 14, [[6, 10, 14], [10, 16, 20]], T, W + 40);
  }

  /* ---- Scene assembly ---- */
  var AMBIENT = [[0.86, 0.84, 1.0], [1.04, 1.03, 1.0], [0.84, 0.76, 0.92], [0.84, 0.88, 0.96], [0.98, 1.0, 0.98], [0.84, 0.72, 0.84], [0.88, 0.76, 0.84], [1.0, 0.94, 0.96], [0.82, 0.72, 0.88], [0.80, 0.68, 0.84]];
  function renderScene(sc, T, env) {
    var S = { phase: sc.phase, inP: sc.inP, inFrac: sc.focus ? 0.5 : sc.inP / PHASE_SEC, focus: sc.focus, th: env.th, mx: env.mx, my: env.my, mxN: env.mxN, myN: env.myN, audio: env.audio, culm: 0, chime: 0, scroll: 0, ambient: [0.72, 0.84, 0.98] };
    if (sc.phase < 0) { drawForest(S, T); return; }
    var ph = S.phase, i; S.noon = ph === 1 || ph === 4 || ph === 7; S.biome = ph <= 1 ? 0 : (ph <= 4 ? 1 : (ph <= 7 ? 2 : 3)); S.cyc = sc.focus ? CYCLE_SEC : ph * PHASE_SEC + sc.inP; S.ambient = AMBIENT[ph];
    if (sc.focus) { var c = mod(T, 14); S.chime = smoothstep(0, 0.35, c) * (1 - smoothstep(0.35, 5.2, c)) * 0.9; S.culm = 0.05 + 0.05 * Math.sin(T * 0.5); }
    else if (ph === 9) S.culm = smoothstep(PHASE_SEC - 18, PHASE_SEC - 5, sc.inP);
    if (S.noon) S.scroll = T * (ph === 1 ? 36 : (ph === 4 ? 22 : 13));
    var pal = SKY_PALS[ph].slice();
    if (!sc.focus && ph + 1 < PHASE_COUNT) { var bt = smoothstep(PHASE_SEC - 45, PHASE_SEC + 25, sc.inP); for (i = 0; i < 4; i++) pal[i] = mixC(pal[i], SKY_PALS[ph + 1][i], bt); }
    if (ph > 0 && !sc.focus) { var bf = 1 - smoothstep(-25, 45, sc.inP); for (i = 0; i < 4; i++) pal[i] = mixC(pal[i], SKY_PALS[ph - 1][i], bf * 0.6); }
    for (i = 0; i < 4; i++) pal[i] = mixC(pal[i], S.th.skyTint, S.th.tintAmt * (S.noon ? 0.45 : 1));
    pal[3] = mixC(pal[3], [251, 191, 96], S.culm * 0.55); pal[2] = mixC(pal[2], [190, 96, 84], S.culm * 0.35); S.pal = pal;

    gradient(0, GROUND_Y, pal, 12);
    if (!S.noon) drawStars(S, T);
    halo(W * 0.5, GROUND_Y, W * 0.62, pal[3], S.noon ? 0.10 : 0.16, true, 0.30, GROUND_Y);
    drawClouds(S, T, false); drawClouds(S, T, true); drawMoon(S, T);   /* nothing ever covers the moon's face */
    if (ph <= 1 || ph >= 8) drawBirds(S, T);
    [drawFields, drawSwamp, drawVolcano, drawGraveyard][S.biome](S, T);
    drawHero(S, T);
    if (S.biome === 1) drawWater(S, T, GROUND_Y + 19);
    if (S.biome === 3) drawPuddles(S, T);
    if (S.biome === 0) foreGrass(S, T, S.noon ? [22, 54, 36] : [10, 18, 24], S.noon ? [40, 84, 48] : [22, 36, 38], 190, 6);
    if (ph >= 6) drawBloodRain(S, T); if (ph < 7) drawMotes(S, T);
  }

  function sceneAt(j) {       /* j: seconds into the journey, or negative for the prelude (-6 .. 0) */
    if (j < 0) return { phase: -1, inP: j + INTRO_SEC };
    var c = Math.min(j, CYCLE_SEC - 1e-4), p = (c / PHASE_SEC) | 0; return { phase: p, inP: c - p * PHASE_SEC, len: PHASE_SEC };
  }

  /* tSec: place in the journey. T: animation clock. rate: how fast the journey passes. */
  var turn = -1;
  function renderFrame(tSec, T, rate) {
    var par = cfg.parallax, env = { th: THEMES[cfg.theme] || THEMES.lantern, mx: par ? mouseX * 18 : 0, my: par ? mouseY * 14 : 0, mxN: par ? mouseX : 0, myN: par ? mouseY : 0, audio: clamp(cfg.level, 0, 1) };
    var a = sceneAt(tSec), left = a.len - a.inP, xf = 4.5 * clamp(rate, 0.25, 6), b = null, k = 0;
    if (a.phase < 0) { target(bufMain); renderScene(a, T, env); return; }
    if (left >= xf) { turn = -1; target(bufMain); renderScene(a, T, env); }
    else {
      k = smoothstep(0, 1, 1 - left / xf);
      b = { phase: (a.phase + 1) % PHASE_COUNT, inP: -left };
      /* two scenes at once: refresh them on alternate frames so a dissolve costs no more than one */
      var both = turn < 0; turn = turn === 1 ? 0 : 1;
      if (both || turn === 0) { target(bufA); renderScene(a, T, env); }
      if (both || turn === 1) { target(bufB); renderScene(b, T, env); }
      target(bufMain); bufMain.u32.set(bufA.u32); blendIn(bufB, k);
      var v = Math.sin(Math.PI * k);  /* mist rolls through the change */
      mist(GROUND_Y - 14, 44, mixC(env.th.mist, [150, 150, 170], 0.35), v * 0.60, T, 24, 410); mist(GROUND_Y + 30, 34, mixC(env.th.mist, [120, 120, 145], 0.35), v * 0.45, T, -17, 412);
    }
  }
  function blendIn(buf, k) { var s = buf.u8, d = bufMain.u8, n = d.length, q = Math.round(k * 256), r = 256 - q; for (var i = 0; i < n; i++) d[i] = (d[i] * r + s[i] * q + 128) >> 8; }

  /* ---- What the interface uses ---- */
  var mouseTX = 0, mouseTY = 0, mouseX = 0, mouseY = 0, lastJ = null, snapT = 0;
  function dissolve() { if (imgData && lastJ !== null) { snap = { u8: new Uint8ClampedArray(bufMain.u8) }; snapT = 1; } }
  window.DDScene = {
    attach: function (el) { canvas = el; ctx = el.getContext('2d', { alpha: false }); },
    resize: resizeCanvas,
    pointer: function (x, y) { mouseTX = clamp(x, -1, 1); mouseTY = clamp(y, -1, 1); },
    set: function (o) {      /* theme, seed, parallax */
      if (o.parallax !== undefined) cfg.parallax = o.parallax;
      if (o.theme !== undefined && o.theme !== cfg.theme) { dissolve(); cfg.theme = o.theme; }
      if (o.seed !== undefined && o.seed !== cfg.seed) { dissolve(); cfg.seed = o.seed; TERR = hash32(o.seed, 11) % 9000; STAR = hash32(o.seed, 12) >>> 8; }
    },
    /* journey: seconds, negative for the prelude. T: animation time. rate: journey speed. level: loudness 0..1 */
    draw: function (journey, T, dt, rate, level) {
      if (lastJ !== null && Math.abs(journey - lastJ) > 2 + rate * 1.5 && !(lastJ > CYCLE_SEC - 3 - rate && journey < 3 + rate)) dissolve();
      lastJ = journey; cfg.level += (level - cfg.level) * Math.min(1, dt * 6);
      var e = 1 - Math.exp(-dt * 5); mouseX += (mouseTX - mouseX) * e; mouseY += (mouseTY - mouseY) * e;
      renderFrame(journey, T, rate);
      if (snap) { snapT -= dt / 1.4; if (snapT <= 0 || snap.u8.length !== bufMain.u8.length) snap = null; else blendIn(snap, smoothstep(0, 1, snapT)); }
      ctx.putImageData(imgData, 0, 0);
    },
    skies: SKY_PALS
  };
})();
