#pragma once
#include <Arduino.h>
const char PAGE[] PROGMEM = R"PAGE(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Writing bot</title>
</head>
<body>
<h1>Writing bot</h1>
<p id="status" role="status">Connecting...</p>

<h2>1. Set the start corner</h2>
<p>Move the pen to the front left corner of the paper, then press Set corner.</p>
<p>
<label>Step <select id="step"><option>1</option><option selected>10</option><option>50</option></select> mm</label>
<button data-jog="0,1">Back</button>
<button data-jog="0,-1">Front</button>
<button data-jog="-1,0">Left</button>
<button data-jog="1,0">Right</button>
</p>
<p>
<button id="up">Pen up</button> <label>angle <input id="upA" type="number" min="0" max="180" value="90"></label>
<button id="down">Pen down</button> <label>angle <input id="downA" type="number" min="0" max="180" value="60"></label>
</p>
<p><button id="corner">Set corner</button> <button id="off">Motors off</button></p>

<h2>2. Add an image</h2>
<p><label>Type <select id="mode"><option value="lines">Writing or line drawing</option><option value="shade">Photo</option></select></label></p>
<p><label>Width <input id="width" type="number" min="10" max="190" value="190"> mm</label></p>
<p><label>Speed <input id="speed" type="number" min="5" max="80" value="35"> mm/s</label></p>
<p><label>Dark level (0 = automatic) <input id="level" type="number" min="0" max="254" value="0"></label></p>
<p><label>Image <input id="file" type="file" accept="image/*"></label></p>
<p>Drawing starts by itself when the image is added.</p>
<p><button id="start">Draw again</button> <button id="stop">Stop</button></p>
<p id="msg" role="alert"></p>
<canvas id="view" width="420" height="594"></canvas>

<script>
const PAPER_W = 210, PAPER_H = 297, MARGIN = 10;

function otsu(g) {
  const h = new Array(256).fill(0);
  for (const v of g) h[v]++;
  let sum = 0;
  for (let i = 0; i < 256; i++) sum += i * h[i];
  let n0 = 0, s0 = 0, best = -1, first = 127, last = 127;
  for (let i = 0; i < 255; i++) {
    n0 += h[i]; s0 += i * h[i];
    const n1 = g.length - n0;
    if (!n0 || !n1) continue;
    const d = s0 / n0 - (sum - s0) / n1, v = n0 * n1 * d * d;
    if (v > best * (1 + 1e-9)) { best = v; first = last = i; } else if (v >= best * (1 - 1e-9)) last = i;
  }
  return best < 0 ? -1 : (first + last) >> 1;
}

function thin(b, w, h) {
  const R = [1, -w + 1, -w, -w - 1, -1, w - 1, w, w + 1];
  const spare = i => {
    let n = 0, c = 0;
    for (let k = 0; k < 8; k++) n += b[i + R[k]];
    for (let k = 0; k < 8; k += 2) if (!b[i + R[k]] && (b[i + R[k + 1]] || b[i + R[(k + 2) % 8]])) c++;
    return n > 1 && c === 1;
  };
  let list = [];
  for (let i = 0; i < b.length; i++) if (b[i]) list.push(i);
  for (let changed = true; changed;) {
    changed = false;
    for (let pass = 0; pass < 2; pass++) {
      const kill = [];
      for (const i of list) {
        const p2 = b[i - w], p3 = b[i - w + 1], p4 = b[i + 1], p5 = b[i + w + 1],
              p6 = b[i + w], p7 = b[i + w - 1], p8 = b[i - 1], p9 = b[i - w - 1];
        const n = p2 + p3 + p4 + p5 + p6 + p7 + p8 + p9;
        if (n < 2 || n > 6) continue;
        const a = (!p2 && p3) + (!p3 && p4) + (!p4 && p5) + (!p5 && p6) + (!p6 && p7) + (!p7 && p8) + (!p8 && p9) + (!p9 && p2);
        if (a !== 1) continue;
        if (pass ? (p2 * p4 * p8 || p2 * p6 * p8) : (p2 * p4 * p6 || p4 * p6 * p8)) continue;
        kill.push(i);
      }
      let gone = 0;
      for (const i of kill) if (spare(i)) { b[i] = 0; gone++; }
      if (gone) { changed = true; list = list.filter(i => b[i]); }
    }
  }
  for (const i of list) if (spare(i)) b[i] = 0;
  return list.filter(i => b[i]);
}

function trace(b, w, list) {
  const D = [1, -1, w, -w, w + 1, w - 1, -w + 1, -w - 1];
  const used = new Uint8Array(b.length), paths = [];
  const ends = i => { let n = 0; for (const d of D) n += b[i + d]; return n; };
  const extend = p => {
    let at = p[p.length - 1], dir = p.length > 1 ? at - p[p.length - 2] : 0;
    for (;;) {
      let next = 0, score = -9;
      for (const d of D) {
        if (!b[at + d] || used[at + d]) continue;
        const v = (d === dir ? 2 : 0) + (Math.abs(d) === 1 || Math.abs(d) === w ? 1 : 0);
        if (v > score) { score = v; next = d; }
      }
      if (!next) break;
      at += next; dir = next; used[at] = 1; p.push(at);
    }
    for (const d of D) {
      const j = at + d;
      if (used[j] && j !== p[p.length - 2] && j !== p[p.length - 3]) { p.push(j); p.joined = true; break; }
    }
  };
  const walk = s => {
    const p = [s]; used[s] = 1;
    extend(p); p.reverse();
    if (p.length < 3 || p[0] !== p[p.length - 1]) extend(p);
    paths.push(p);
  };
  for (const i of list) if (!used[i] && ends(i) === 1) walk(i);
  for (const i of list) if (!used[i]) walk(i);
  return paths.map(p => { const o = p.map(i => [i % w, Math.floor(i / w)]); o.joined = p.joined; return o; });
}

function simplify(p, tol) {
  const keep = new Uint8Array(p.length), todo = [[0, p.length - 1]];
  keep[0] = keep[p.length - 1] = 1;
  while (todo.length) {
    const [a, z] = todo.pop();
    const [ax, ay] = p[a], dx = p[z][0] - ax, dy = p[z][1] - ay, L2 = dx * dx + dy * dy;
    let far = tol, at = -1;
    for (let i = a + 1; i < z; i++) {
      const px = p[i][0] - ax, py = p[i][1] - ay;
      const t = L2 ? Math.max(0, Math.min(1, (px * dx + py * dy) / L2)) : 0;
      const e = Math.hypot(px - t * dx, py - t * dy);
      if (e > far) { far = e; at = i; }
    }
    if (at > 0) { keep[at] = 1; todo.push([a, at], [at, z]); }
  }
  return p.filter((_, i) => keep[i]);
}

function smooth(p) {
  const loop = p.length > 3 && p[0][0] === p[p.length - 1][0] && p[0][1] === p[p.length - 1][1];
  if (loop) return p;
  return p.map((q, i) => i && i < p.length - 1 ? [(p[i - 1][0] + 2 * q[0] + p[i + 1][0]) / 4, (p[i - 1][1] + 2 * q[1] + p[i + 1][1]) / 4] : q);
}

function linePaths(g, w, h, level, scale) {
  const t = level > 0 ? level : otsu(g);
  if (t < 0) return [];
  const b = new Uint8Array(w * h);
  for (let y = 1; y < h - 1; y++) for (let x = 1; x < w - 1; x++) b[y * w + x] = g[y * w + x] <= t ? 1 : 0;
  const out = [];
  for (const p of trace(b, w, thin(b, w, h))) {
    const m = simplify(smooth(p).map(([x, y]) => [(x + .5) * scale, (y + .5) * scale]), 0.08);
    let len = 0;
    for (let i = 1; i < m.length; i++) len += Math.hypot(m[i][0] - m[i - 1][0], m[i][1] - m[i - 1][1]);
    if (len >= 0.5) out.push(m);
    else if (!p.joined) out.push([m[0], [m[0][0] + 0.3, m[0][1]]]);
  }
  return out;
}

function shadePaths(g, w, h, level, scale) {
  const base = level > 0 ? level : 190, gap = Math.max(1, Math.round(1 / scale)), out = [];
  const run = (x, y, dx, dy, limit) => {
    let a = null, last = null;
    const end = () => { if (a && Math.hypot(last[0] - a[0], last[1] - a[1]) * scale >= 0.8) out.push([a, last].map(q => [(q[0] + .5) * scale, (q[1] + .5) * scale])); a = null; };
    for (; x >= 0 && y >= 0 && x < w && y < h; x += dx, y += dy) {
      if (g[y * w + x] <= limit) { if (!a) a = [x, y]; last = [x, y]; } else end();
    }
    end();
  };
  for (let y = 0; y < h; y += gap) run(0, y, 1, 0, base);
  for (let x = 0; x < w; x += gap) run(x, 0, 0, 1, base * 0.62);
  for (let k = 0; k < w + h - 1; k += Math.round(gap * 1.4)) run(k < w ? k : w - 1, k < w ? 0 : k - w + 1, -1, 1, base * 0.33);
  return out;
}

function order(paths) {
  const C = 10, cells = new Map(), key = (x, y) => Math.floor(x / C) + ',' + Math.floor(y / C);
  paths.forEach((p, i) => [0, 1].forEach(e => {
    const q = e ? p[p.length - 1] : p[0], k = key(q[0], q[1]);
    if (!cells.has(k)) cells.set(k, new Set());
    cells.get(k).add(i * 2 + e);
  }));
  const out = []; let x = 0, y = 0;
  for (let left = paths.length; left; left--) {
    let best = -1, dist = 1e9;
    const cx = Math.floor(x / C), cy = Math.floor(y / C);
    for (let r = 0; r < 60 && (r - 1) * C < dist; r++)
      for (let i = -r; i <= r; i++) for (let j = -r; j <= r; j++) {
        if (Math.max(Math.abs(i), Math.abs(j)) !== r) continue;
        const s = cells.get((cx + i) + ',' + (cy + j));
        if (s) for (const id of s) {
          const p = paths[id >> 1], q = id & 1 ? p[p.length - 1] : p[0], d = Math.hypot(q[0] - x, q[1] - y);
          if (d < dist) { dist = d; best = id; }
        }
      }
    const p = paths[best >> 1], a = p[0], z = p[p.length - 1];
    cells.get(key(a[0], a[1])).delete(best & ~1);
    cells.get(key(z[0], z[1])).delete(best | 1);
    const o = best & 1 ? p.slice().reverse() : p;
    out.push(o); [x, y] = o[o.length - 1];
  }
  return out;
}

function fit(iw, ih, want) {
  const s = Math.min((want || 190) / iw, (PAPER_W - 2 * MARGIN) / iw, (PAPER_H - 2 * MARGIN) / ih);
  return [iw * s, ih * s];
}

function toMoves(paths, hmm, speed, up, down) {
  const f = v => String(+v.toFixed(2)), X = p => f(MARGIN + p[0]), Y = p => f(PAPER_H - MARGIN - p[1]);
  const out = ['M5 S' + up]; let at = null;
  for (const p of paths) {
    if (!at || Math.hypot(at[0] - p[0][0], at[1] - p[0][1]) > 0.35) {
      if (at) out.push('M5');
      out.push('G0 X' + X(p[0]) + ' Y' + Y(p[0]), at ? 'M3' : 'M3 S' + down);
    } else out.push('G1 X' + X(p[0]) + ' Y' + Y(p[0]) + ' F' + speed * 60);
    for (let i = 1; i < p.length; i++) out.push('G1 X' + X(p[i]) + ' Y' + Y(p[i]) + (i === 1 ? ' F' + speed * 60 : ''));
    at = p[p.length - 1];
  }
  out.push('M5', 'G0 X0 Y0', 'M400');
  return out.join('\n') + '\n';
}

const $ = id => document.getElementById(id);
const say = t => { $('msg').textContent = t; };
let state = {}, image = null, working = false;

const num = id => {
  const e = $(id), v = parseFloat(e.value);
  if (!isFinite(v) || v < +e.min || v > +e.max) throw new Error(e.parentNode.textContent.trim().split('\n')[0] + ': enter ' + e.min + ' to ' + e.max);
  return v;
};

async function ask(url, opt) {
  let r;
  try { r = await fetch(url, opt); } catch (e) { throw new Error('No connection to the bot. Join its WiFi again.'); }
  const t = await r.text();
  if (!r.ok) throw new Error(t || 'Error ' + r.status);
  return t;
}
const send = c => ask('/cmd?c=' + encodeURIComponent(c), { method: 'POST' });
const press = (id, f) => { $(id).onclick = async () => { say(''); try { await f(); } catch (e) { say(e.message); } }; };

async function refresh() {
  try {
    state = JSON.parse(await ask('/status'));
    let t = state.online ? (state.running ? 'Drawing: ' + Math.floor(100 * state.line / Math.max(1, state.total)) + '%' : 'Ready') : 'The UNO is not answering. Check its power and wires';
    if (state.online && !state.running) t += state.origin ? '. Corner is set' : '. Corner is not set';
    if (state.message) t += '. ' + state.message;
    if ($('status').textContent !== t) $('status').textContent = t;
  } catch (e) { state = {}; $('status').textContent = e.message; }
}
async function poll() { await refresh(); setTimeout(poll, 1000); }

document.querySelectorAll('[data-jog]').forEach(b => {
  b.onclick = async () => {
    const [x, y] = b.dataset.jog.split(',').map(v => v * $('step').value);
    say(''); try { await send('J X' + x + ' Y' + y); } catch (e) { say(e.message); }
  };
});
press('up', () => send('M5 S' + num('upA')));
press('down', () => send('M3 S' + num('downA')));
press('corner', async () => { await send('G92'); say('Corner set.'); });
press('off', () => send('M18'));
press('stop', () => ask('/stop', { method: 'POST' }));
press('start', draw);
$('file').onchange = async () => {
  const f = $('file').files[0];
  if (!f) return;
  say('');
  try {
    const i = new Image(), u = URL.createObjectURL(f);
    try { await new Promise((ok, no) => { i.onload = ok; i.onerror = () => no(new Error('This file is not an image the browser can open.')); i.src = u; }); }
    finally { URL.revokeObjectURL(u); }
    image = i;
    await draw();
  } catch (e) { say(e.message); }
};

function show(paths) {
  const c = $('view').getContext('2d'), k = 2;
  c.fillStyle = '#fff'; c.fillRect(0, 0, 420, 594); c.strokeStyle = '#000'; c.strokeRect(0, 0, 420, 594);
  c.beginPath();
  for (const p of paths) p.forEach((q, i) => c[i ? 'lineTo' : 'moveTo']((MARGIN + q[0]) * k, (MARGIN + q[1]) * k));
  c.stroke();
}

async function draw() {
  if (!image) throw new Error('Add an image first.');
  if (working) throw new Error('Still working on the last image.');
  working = true;
  try {
    const shade = $('mode').value === 'shade', speed = num('speed'), up = num('upA'), down = num('downA'), level = num('level');
    const [wmm, hmm] = fit(image.naturalWidth, image.naturalHeight, num('width'));
    say('Working on the image...');
    await new Promise(r => setTimeout(r, 30));
    const pad = shade ? 0 : 2, k = shade ? 3 : 5;
    const w = Math.max(3, Math.round(wmm * k)) + 2 * pad, h = Math.max(3, Math.round(hmm * k)) + 2 * pad;
    const cv = document.createElement('canvas'); cv.width = w; cv.height = h;
    const c = cv.getContext('2d'); c.imageSmoothingQuality = 'high';
    c.fillStyle = '#fff'; c.fillRect(0, 0, w, h);
    c.drawImage(image, pad, pad, w - 2 * pad, h - 2 * pad);
    const d = c.getImageData(0, 0, w, h).data, g = new Uint8Array(w * h);
    for (let i = 0; i < g.length; i++) g[i] = (d[i * 4] * 77 + d[i * 4 + 1] * 150 + d[i * 4 + 2] * 29) >> 8;
    let paths = (shade ? shadePaths : linePaths)(g, w, h, level, 1 / k);
    if (!shade) paths = paths.map(p => p.map(q => [Math.max(0, Math.min(wmm, q[0] - pad / k)), Math.max(0, Math.min(hmm, q[1] - pad / k))]));
    if (!paths.length) throw new Error('No lines found in this image. Try another dark level.');
    paths = order(paths);
    show(paths);
    await refresh();
    if (!state.online) throw new Error('The image is ready, but the UNO is not answering.');
    if (state.running) throw new Error('The bot is already drawing. Press Stop first.');
    if (!state.origin) throw new Error('The image is ready. Set the corner in step 1, then press Draw again.');
    say('Sending...');
    const body = new FormData();
    body.append('job', new Blob([toMoves(paths, hmm, speed, up, down)], { type: 'text/plain' }), 'job.txt');
    await ask('/upload', { method: 'POST', body });
    await ask('/start', { method: 'POST' });
    say('Drawing started.');
  } finally { working = false; }
}
for (const id of ['upA', 'downA']) {
  try { const v = localStorage.getItem(id); if (v) $(id).value = v; $(id).onchange = () => localStorage.setItem(id, $(id).value); } catch (e) {}
}
poll();
</script>
</body>
</html>
)PAGE";
