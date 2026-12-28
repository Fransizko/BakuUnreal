// Looks for ground, pavement or anything else that lies on top of the carriageway: node road_check.js <Export> <region> <out folder>
const BAKU=require('path').resolve(__dirname,'../..').replace(/\\/g,'/');   // project folder
const fs = require('fs'), P = require('path'), D = P.join(__dirname, 'data'), EX = process.argv[2] || BAKU+'/Export';
const RID = process.argv[3], info = JSON.parse(fs.readFileSync(P.join(EX, RID ? `R/${RID}/cityinfo.json` : 'Data/cityinfo.json'))), man = JSON.parse(fs.readFileSync(P.join(EX, RID ? `R/${RID}/manifest.json` : 'manifest.json'))); if (!man.tileSize) man.tileSize = 240;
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
const N = info.nodes, E = info.edges, seg = E.map((e, i) => { const a = N[e.a], b = N[e.b], L = Math.hypot(b.x - a.x, b.z - a.z); return { i0: e.a, a, b, L, d: [(b.x - a.x) / L, (b.z - a.z) / L], w: e.w, one: e.one, n: e.name || '' }; }).filter(s => s.L > 4);
const ROAD=/asphalt|concrete|neftchilar|Setts|marking|paving|roof|ballast/i,out=[],by={};let points=0,none=0;
function stack(x,z,y0){let road=-1e9,over=-1e9,name='';const t=tiles.get(Math.floor(x/S)+','+Math.floor(z/S));if(!t)return null;for(const[q,d,n]of load(t).get(Math.floor(x/CELL)*100003+Math.floor(z/CELL))||[]){const u=((x-q[0][0])*(q[2][2]-q[0][2])-(q[2][0]-q[0][0])*(z-q[0][2]))/d,v=((q[1][0]-q[0][0])*(z-q[0][2])-(x-q[0][0])*(q[1][2]-q[0][2]))/d;if(u<-1e-4||v<-1e-4||u+v>1.0001)continue;const y=q[0][1]+(q[1][1]-q[0][1])*u+(q[2][1]-q[0][1])*v;if(y>y0+1.6||y<y0-1.6)continue;if(/asphalt|neftchilar|concrete|Setts/i.test(n)){if(y>road)road=y}else if(!/marking/.test(n)&&y>over){over=y;name=n}}return{road,over,name}}
const own=info.own;for(const s of seg){if(own&&own.length&&!own[s.i0])continue;const n=Math.max(1,Math.round(s.L/3));for(let k=0;k<n;k++)for(const o of[-.4,0,.4]){const x=s.a.x+s.d[0]*s.L*(k+.5)/n-s.d[1]*o*s.w,z=s.a.z+s.d[1]*s.L*(k+.5)/n+s.d[0]*o*s.w,y=s.a.y+(s.b.y-s.a.y)*(k+.5)/n,h=stack(x,z,y);if(!h)continue;points++;if(h.road<-1e8){none++;if(h.over>-1e8)out.push([Math.round(x*10)/10,Math.round(z*10)/10,'no road, '+h.name,0,o,s.w,s.n]);by['none '+h.name]=(by['none '+h.name]||0)+1;continue}const d=h.over-h.road;if(d>.02){by[h.name]=(by[h.name]||0)+1;out.push([Math.round(x*10)/10,Math.round(z*10)/10,h.name,Math.round(d*100)/100,o,s.w,s.n])}}}
fs.mkdirSync(process.argv[4],{recursive:true});fs.writeFileSync(P.join(process.argv[4],(RID||'city')+'.json'),JSON.stringify({points,none,by,out}));console.log(RID,points,'none',none,JSON.stringify(by));