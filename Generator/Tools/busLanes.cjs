// Bakının real avtobus zolaqları: OSM-dəki lanes:bus, busway və bus:lanes yazılarından oyunun küçə şəbəkəsinə.
// Nəticə: Baku/Content/BakuData/busLanes.json, hər zolaq üçün [x1, z1, x2, z2, keçid] (metr, hərəkət istiqamətində; keçid: 1 əvvəlində, 2 sonunda piyada keçidi var). world.js-dən sonra işlədin.
const fs = require('fs'), P = require('path'), R = P.resolve(__dirname, '../..'), b = fs.readFileSync(P.join(R, 'Baku/Content/BakuData/world.bin')); let o = 0;
const I = () => { const v = b.readInt32LE(o); o += 4; return v; }, S = () => { const n = I(), s = b.toString('utf8', o, o + n); o += n + (4 - n % 4) % 4; return s; };
if (I() !== 0x554b4157 || I() !== 3) throw Error('world.bin başqa formatdadır'); const W = []; for (let n = I(); n > 0; n--) W.push(S()); for (let k = 0; k < 2; k++) for (let n = I(); n > 0; n--) S();
const N = []; for (let n = I(); n > 0; n--, o += 12) N.push([b.readFloatLE(o), b.readFloatLE(o + 8)]); const ne = I(), E = [];
for (let i = 0; i < ne; i++) { const p = o + i * 24, q = o + ne * 24 + i * 8; E.push({ a: b.readInt32LE(p), b: b.readInt32LE(p + 4), one: b.readInt32LE(p + 8), lanes: b.readInt32LE(p + 12), dir: b.readInt32LE(p + 16), name: W[b.readInt32LE(p + 20)], w: b.readFloatLE(q) }); }
const LAT0 = 40.366, KX = 111320 * Math.cos(LAT0 * Math.PI / 180), KZ = 111132, J = JSON.parse(fs.readFileSync(P.join(__dirname, 'data/full/osm_roads.json'))), G = new Map(), C = 30, key = (x, z) => Math.floor(x / C) + '_' + Math.floor(z / C);
const DR = /^(motorway|trunk|primary|secondary|tertiary|unclassified|residential|living_street)(_link)?$/, has = v => v && v !== 'no' && v !== '0' && v !== 'none';
for (const w of Array.isArray(J) ? J : J.elements || Object.values(J)[0]) {
  const t = w.tags || {}; if (!DR.test(t.highway || '') || !w.geometry) continue; const one = t.oneway === 'yes' || t.oneway === '-1' || (t.junction === 'roundabout' || t.highway === 'motorway') && t.oneway !== 'no';
  const mark = v => /designated|yes/.test(v || ''), both = t.busway === 'lane'; let f = has(t['lanes:bus:forward']) || has(t['lanes:psv:forward']) || mark(t['bus:lanes:forward']) || t['busway:right'] === 'lane' || both, r = has(t['lanes:bus:backward']) || has(t['lanes:psv:backward']) || mark(t['bus:lanes:backward']) || !one && (t['busway:left'] === 'lane' || both);
  if (one) f = f || has(t['lanes:bus']) || has(t['lanes:psv']) || mark(t['bus:lanes']); else if (!f && !r && +t['lanes:bus'] >= 2) f = r = true; if (one) r = false;
  const g = w.geometry.filter(Boolean).map(p => [(p.lon - 49.8395) * KX, (p.lat - LAT0) * KZ]); if (t.oneway === '-1') g.reverse();
  for (let i = 1; i < g.length; i++) { const a = g[i - 1], c = g[i], l = Math.hypot(c[0] - a[0], c[1] - a[1]); if (l < .3) continue; const s = { a, c, l, f, r }, n = Math.ceil(l / C), seen = new Set(); for (let k = 0; k <= n; k++) { const q = key(a[0] + (c[0] - a[0]) * k / n, a[1] + (c[1] - a[1]) * k / n); if (!seen.has(q)) { seen.add(q); (G.get(q) || G.set(q, []).get(q)).push(s); } } }
}
const cross = new Set(), dir = P.join(__dirname, 'data/full/osm'); for (const f of fs.readdirSync(dir).filter(f => f.endsWith('.json'))) { const j = JSON.parse(fs.readFileSync(P.join(dir, f))); for (const e of Array.isArray(j) ? j : j.elements || []) if (e.type === 'node' && e.tags && e.tags.highway === 'crossing') cross.add(((e.lon - 49.8395) * KX).toFixed(0) + '_' + ((e.lat - LAT0) * KZ).toFixed(0)); } console.log('piyada keçidi', cross.size);
const zebra = p => { const x = Math.round(p[0]), z = Math.round(p[1]); for (let a = -1; a < 2; a++) for (let b = -1; b < 2; b++) if (cross.has((x + a) + '_' + (z + b))) return 1; return 0; };
const out = [], by = {}; let km = 0, thin = 0;
for (const e of E) {
  const A = N[e.a], B = N[e.b], l = Math.hypot(B[0] - A[0], B[1] - A[1]); if (l < .3) continue; const m = [(A[0] + B[0]) / 2, (A[1] + B[1]) / 2], d = [(B[0] - A[0]) / l, (B[1] - A[1]) / l]; let best = null, bd = 1.2, dot = 0;
  for (const s of G.get(key(...m)) || []) { const q = [(s.c[0] - s.a[0]) / s.l, (s.c[1] - s.a[1]) / s.l], k = q[0] * d[0] + q[1] * d[1]; if (Math.abs(k) < .95) continue; const u = Math.max(0, Math.min(s.l, (m[0] - s.a[0]) * q[0] + (m[1] - s.a[1]) * q[1])), h = Math.hypot(s.a[0] + q[0] * u - m[0], s.a[1] + q[1] * u - m[1]); if (h < bd) { bd = h; best = s; dot = k; } }
  if (!best || !(dot > 0 ? best.f : best.r)) continue; const mine = e.dir > 0 ? e.dir : e.one ? e.lanes : Math.max(1, Math.floor(e.lanes / 2)); if (mine < 2) { thin += l; continue; } // maşınlara yer qalmır: zolaq çəkilmir
  out.push([...[A[0], A[1], B[0], B[1]].map(v => +v.toFixed(2)), zebra(A) + 2 * zebra(B)]); km += l / 1000; const n = e.name || '-'; by[n] = (by[n] || 0) + l;
}
fs.writeFileSync(P.join(R, 'Baku/Content/BakuData/busLanes.json'), JSON.stringify(out)); console.log('avtobus zolağı:', out.length, 'hissə,', km.toFixed(1), 'km; bir zolaqlı yolda buraxılan', (thin / 1000).toFixed(1), 'km'); console.log(Object.entries(by).sort((a, b) => b[1] - a[1]).map(([n, l]) => n + ' ' + (l / 1000).toFixed(1)).join(', '));
