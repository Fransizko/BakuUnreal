// Which part of the city is being built. BAKU_REGION=<id from data/full/regions.json> works on that region, its files are in data/full/regions/<id>.
const fs = require('fs'), P = require('path'), D = P.join(__dirname, 'data'), id = process.env.BAKU_REGION || ''; const RG = id ? JSON.parse(fs.readFileSync(P.join(D, 'full/regions.json'))).find(r => r.id === id) : null; if (id && !RG) throw Error('no such region ' + id);
const dir = RG ? P.join(D, 'full/regions', id) : D, OUT = RG ? P.join(dir, 'out') : P.join(__dirname, '../Assets/Baku/Resources'); if (RG) fs.mkdirSync(P.join(OUT, 'Textures'), { recursive: true });
module.exports = { RG, dir, OUT, T: 240, own: (x, z) => !RG || (x >= RG.i0 * 240 && x < RG.i1 * 240 && z >= RG.j0 * 240 && z < RG.j1 * 240), land: !RG || RG.center };
