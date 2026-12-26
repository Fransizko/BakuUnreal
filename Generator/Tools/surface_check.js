// Measures the finished road surface: drives a line across every two-way street and along every street
// over the exported triangles and reports each step higher than 5 cm.
// node surface_check.js [Export folder]
const BAKU=require('path').resolve(__dirname,'../..').replace(/\\/g,'/');   // project folder
const fs = require('fs'), P = require('path'), D = P.join(__dirname, 'data'), EX = process.argv[2] || BAKU+'/Export';
const RID = process.argv[4], info = JSON.parse(fs.readFileSync(P.join(EX, RID ? `R/${RID}/cityinfo.json` : 'Data/cityinfo.json'))), man = JSON.parse(fs.readFileSync(P.join(EX, RID ? `R/${RID}/manifest.json` : 'manifest.json'))); if (!man.tileSize) man.tileSize = 240;
const CELL = 4, tiles = new Map(), S = man.tileSize; for (const t of man.tiles) if (!t.fine) tiles.set(Math.round(t.origin[0] / S) + ',' + Math.round(t.origin[2] / S), t);
const ORI = man.tiles.find(t => !t.fine).origin, loaded = new Map();
// surfaces a wheel can stand on: triangles that look up, sorted into 4 m cells
function load(t) {
  if (loaded.has(t.file)) return loaded.get(t.file); const g = JSON.parse(fs.readFileSync(P.join(EX, t.file))), b = fs.readFileSync(P.join(EX, t.file.replace('.gltf', '.bin'))), C = new Map();
  for (const m of g.meshes) for (const p of m.primitives) {
    const name = g.materials[p.material]?.name || ''; const A = g.accessors[p.attributes.POSITION], V = g.bufferViews[A.bufferView], I = g.accessors[p.indices], W = g.bufferViews[I.bufferView];
    const pos = new Float32Array(b.buffer.slice(b.byteOffset + V.byteOffset + (A.byteOffset || 0), b.byteOffset + V.byteOffset + (A.byteOffset || 0) + A.count * 12)), o = b.byteOffset + W.byteOffset + (I.byteOffset || 0), idx = I.componentType === 5125 ? new Uint32Array(b.buffer.slice(o, o + I.count * 4)) : new Uint16Array(b.buffer.slice(o, o + I.count * 2));
    for (let k = 0; k < idx.length; k += 3) {
      const q = [0, 1, 2].map(e => [t.origin[0] - pos[idx[k + e] * 3], pos[idx[k + e] * 3 + 1] + t.origin[1], pos[idx[k + e] * 3 + 2] + t.origin[2]]); const d = (q[1][0] - q[0][0]) * (q[2][2] - q[0][2]) - (q[2][0] - q[0][0]) * (q[1][2] - q[0][2]); if (Math.abs(d) < 1e-4) continue;
      const x0 = Math.floor(Math.min(q[0][0], q[1][0], q[2][0]) / CELL), x1 = Math.floor(Math.max(q[0][0], q[1][0], q[2][0]) / CELL), z0 = Math.floor(Math.min(q[0][2], q[1][2], q[2][2]) / CELL), z1 = Math.floor(Math.max(q[0][2], q[1][2], q[2][2]) / CELL);
      for (let x = x0; x <= x1; x++) for (let z = z0; z <= z1; z++) { const key = x * 100003 + z; (C.get(key) || C.set(key, []).get(key)).push([q, d, name]); }
    }
  }
  if (loaded.size > 90) loaded.delete(loaded.keys().next().value); loaded.set(t.file, C); return C;
}
function height(x, z, near) { // highest surface not more than 1.2 m above the expected road
  let best = -1e9, name = ''; for (let a = -1; a <= 1; a++) for (let c = -1; c <= 1; c++) { const t = tiles.get((Math.floor(x / S) + a) + "," + (Math.floor(z / S) + c)); if (!t) continue;
    for (const [q, d, n] of load(t).get(Math.floor(x / CELL) * 100003 + Math.floor(z / CELL)) || []) { const u = ((x - q[0][0]) * (q[2][2] - q[0][2]) - (q[2][0] - q[0][0]) * (z - q[0][2])) / d, v = ((q[1][0] - q[0][0]) * (z - q[0][2]) - (x - q[0][0]) * (q[1][2] - q[0][2])) / d; if (u < -1e-4 || v < -1e-4 || u + v > 1.0001) continue; const y = q[0][1] + (q[1][1] - q[0][1]) * u + (q[2][1] - q[0][1]) * v; if (y > best && y < near + 1.2) { best = y; name = n; } } } return [best, name];
}
const N = info.nodes, E = info.edges, seg = E.map((e, i) => { const a = N[e.a], b = N[e.b], L = Math.hypot(b.x - a.x, b.z - a.z); return { a, b, L, d: [(b.x - a.x) / L, (b.z - a.z) / L], w: e.w, one: e.one, n: e.name || '' }; }).filter(s => s.L > 4);
const G = new Map(); seg.forEach(s => { const n = Math.ceil(s.L / 20); for (let k = 0; k <= n; k++) { const key = Math.floor((s.a.x + (s.b.x - s.a.x) * k / n) / 30) + ',' + Math.floor((s.a.z + (s.b.z - s.a.z) * k / n) / 30); (G.get(key) || G.set(key, new Set()).get(key)).add(s); } });
const around = (x, z) => { const o = new Set(); for (let a = -1; a < 2; a++) for (let b = -1; b < 2; b++) for (const s of G.get((Math.floor(x / 30) + a) + ',' + (Math.floor(z / 30) + b)) || []) o.add(s); return o; };
const cross = [], along = [];
for (const s of seg) {
  if (s.one) for (let k = 6; k < s.L - 3; k += 12) { // across: from the middle of this side to the middle of the opposite side
    const x = s.a.x + s.d[0] * k, z = s.a.z + s.d[1] * k; let best = null, bd = 34; for (const o of around(x, z)) { if (!o.one || o.d[0] * s.d[0] + o.d[1] * s.d[1] > -.9) continue; const u = (x - o.a.x) * o.d[0] + (z - o.a.z) * o.d[1]; if (u < 0 || u > o.L) continue; const q = [o.a.x + o.d[0] * u, o.a.z + o.d[1] * u], side = (q[0] - x) * -s.d[1] + (q[1] - z) * s.d[0]; if (side > 1 && side < bd && side - s.w / 2 - o.w / 2 < 16) { bd = side; best = [q, o.a.y + (o.b.y - o.a.y) * u / o.L]; } }
    if (best) cross.push({ p: [x, z], q: best[0], y: s.a.y + (s.b.y - s.a.y) * k / s.L, y2: best[1], n: s.n });
  }
  along.push({ p: [s.a.x, s.a.z], q: [s.b.x, s.b.z], y: s.a.y, y2: s.b.y, n: s.n });
}
function run(list, step, what) {
  list.sort((a, b) => Math.floor(a.p[0] / S) - Math.floor(b.p[0] / S) || a.p[1] - b.p[1]); let m = 0, bad = 0, max = 0, lines = 0, seen = 0, all = 0; const worst = [], by = {};
  for (const c of list) { const L = Math.hypot(c.q[0] - c.p[0], c.q[1] - c.p[1]), n = Math.ceil(L / step); let last = null, hit = 0; for (let k = 0; k <= n; k++) { const x = c.p[0] + (c.q[0] - c.p[0]) * k / n, z = c.p[1] + (c.q[1] - c.p[1]) * k / n, [y, name] = height(x, z, c.y + (c.y2 - c.y) * k / n + .3); all++; if (y < -1e8) { last = null; continue; } seen++; if (last) { const d = Math.abs(y - last[0]) - Math.abs(c.y2 - c.y) / L * step * 1.5; if (d > .05) { hit = Math.max(hit, d); bad++; const b = [last[1], name].sort().join(' | '); by[b] = (by[b] || 0) + 1; } } last = [y, name]; } m += L; lines++; if (hit) worst.push([hit, x_(c), c.n]); max = Math.max(max, hit); }
  worst.sort((a, b) => b[0] - a[0]); console.log(`${what}: ${lines} lines, ${(m / 1000).toFixed(1)} km, lines with a step over 5 cm: ${worst.length} (${(100 * worst.length / lines).toFixed(1)}%), steps ${bad}, highest ${max.toFixed(2)} m, surface found at ${(100 * seen / all).toFixed(1)}% of the points`); console.log('  between', Object.entries(by).sort((a, b) => b[1] - a[1]).slice(0, 7).map(q => q[0] + ' ' + q[1]).join('; ')); console.log('  worst', worst.slice(0, 5).map(w => w[0].toFixed(2) + ' at ' + w[1] + ' ' + w[2]).join('; '));
}
const x_ = c => c.p.map(v => v.toFixed(0)).join(',');
if (process.argv[3] !== 'along') run(cross, .25, 'ACROSS two-way streets'); if (process.argv[3] !== 'across') run(along.filter((_, i) => i % 3 === 0), .25, 'ALONG streets');
