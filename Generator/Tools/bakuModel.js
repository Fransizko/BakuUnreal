// Baku_Seher_3D v1. Fayllar şəxsi iş qovluğunda qalır.
'use strict';
const fs = require('node:fs');
const path = require('node:path');
const {createHash} = require('node:crypto');
const defaultDir = path.join(__dirname,'data','bakuModel');
const digests = {
  'Baku.glb':'81443a4923a579da97c4e82a9c6565dae62a529f6cffa770d77eb2e958e07b46',
  'Binalar.json':'aa37126509be173bddc0a557b733b3db83152dfacb8b9439485f8049a7a75135'
};
function load(dir=defaultDir, inBounds=()=>true) {
  if (!fs.existsSync(dir) && dir===defaultDir) return null;
  function read(name) {
    const b=fs.readFileSync(path.join(dir,name));
    if(createHash('sha256').update(b).digest('hex')!==digests[name])
      throw Error('Model versiyası uyğun deyil: '+name);
    return b;
  }
  const b=read('Baku.glb'), size=b.readUInt32LE(12);
  const doc=JSON.parse(b.subarray(20,20+size));
  const parts=new Map(), grid=new Map();
  const key=(x,z)=>Math.floor(x/16)+','+Math.floor(z/16);
  function array(id,Type) {
    const a=doc.accessors[id],v=doc.bufferViews[a.bufferView];
    return new Type(b.buffer,b.byteOffset+28+size+v.byteOffset,v.byteLength/4);
  }
  for(const m of doc.meshes) for(const p of m.primitives)
    parts.set(m.name+':'+p.material,{
      pos:array(p.attributes.POSITION,Float32Array),idx:array(p.indices,Uint32Array)
    });
  let count=0, used=0;
  // Hər divarın iki üçbucağından konturu bərpa edirik.
  // GLB-də +Z cənubdur. Generatorun +Z oxu şimala baxır.
  for(const [id,tile,name,x,z,bottom,top,levels,mat,start,n] of JSON.parse(read('Binalar.json')).records) {
    if(mat===-1||!inBounds(x,z)) continue;
    const {pos,idx}=parts.get('Baku_'+tile+':'+mat);
    const rings=[];
    let ring=[];
    for(let i=start;i+5<start+n;i+=6) {
      const a=3*idx[i], d=3*idx[i+1];
      // Material 0 üçün son üfüqi dam üçbucaqları divarlarla eyni aralıqdadır.
      if(mat===0 && pos[a+1]===pos[3*idx[i+2]+1]) break;
      ring.push([pos[a],-pos[a+2]]);
      if(pos[d]===ring[0][0] && -pos[d+2]===ring[0][1]) {
        rings.push(ring); ring=[];
      }
    }
    if(ring.length||!rings.length||rings.some(r=>r.length<3)) continue;
    const [o,...h]=rings;
    const k=key(...o[0]);
    if(!grid.has(k)) grid.set(k,[]);
    grid.get(k).push({id,name,o,h,height:top-bottom,levels,mat});
    count++;
  }
  // Hər iki konturun bütün nöqtələri qarşı tərəfin divarına yaxın olmalıdır.
  function error(a,b) {
    let worst=0;
    for(const [x,z] of a) {
      let best=Infinity;
      for(let i=0;i<b.length;i++) {
        const [u,v]=b[i],[s,t]=b[(i+1)%b.length],dx=s-u,dz=t-v;
        const f=Math.max(0,Math.min(1,((x-u)*dx+(z-v)*dz)/(dx*dx+dz*dz||1)));
        best=Math.min(best,(x-u-f*dx)**2+(z-v-f*dz)**2);
      }
      worst=Math.max(best,worst);
      if(worst>2.25) break;
    }
    return worst;
  }
  function take(q,onRoad=()=>false) {
    const keys=new Set();
    for(const [x,z] of q.o) for(const dx of [-2,2]) for(const dz of [-2,2]) keys.add(key(x+dx,z+dz));
    let choice,score=2.25;
    for(const k of keys) for(const r of grid.get(k)||[]) {
      if(r.used||r.id===366380||r.mat===0||r.h.length!==q.h.length) continue;
      const e=error(q.o,r.o);
      if(e>score) continue;
      const d=Math.max(e,error(r.o,q.o));
      if(d>score||r.h.some(h=>!q.h.some(p=>Math.max(error(h,p),error(p,h))<=2.25))) continue;
      if(r.o.some(([x,z],i)=>{
        const [u,v]=r.o[(i+1)%r.o.length],n=Math.ceil(Math.hypot(u-x,v-z));
        for(let j=0;j<n;j++) if(onRoad(x+(u-x)*j/n,z+(v-z)*j/n)) return true;
        return false;
      })) continue;
      score=d; choice=r;
    }
    if(choice) { choice.used=true; used++; }
    return choice;
  }
  function* models(){for(const group of grid.values()) yield* group}
  function complete({inside,own,inB,occupied,blocked,draw}) {
    const report={};
    for(const m of models()){
      const {o,h,id}=m;
      if(!inB(...o[0],2)) continue;
      const record=k=>{if(own(...o[0]))(report[k]??=[]).push(id)};
      if(m.used){record('matched');continue}
      if(id===366380){record('consulate');continue}
      const xs=o.map(p=>p[0]),zs=o.map(p=>p[1]);
      const x0=Math.min(...xs),x1=Math.max(...xs),z0=Math.min(...zs),z1=Math.max(...zs);
      let overlap=false, conflict=false, samples=0;
      function check(x,z){
        if(occupied(x,z)) overlap=true;
        if(blocked(x,z)) conflict=true;
      }
      // Yalnız divarları yoxlamaq həyətin içindən keçən yolları aşkar etmir.
      for(let x=Math.floor(x0)+.5;x<x1;x++) for(let z=Math.floor(z0)+.5;z<z1;z++)
        if(inside(o,x,z)&&!h.some(r=>inside(r,x,z))){samples++;check(x,z)}
      if(overlap){record('existing');continue}
      for(const [i,[x,z]] of o.entries()){
        const [a,b]=o[(i+1)%o.length],n=Math.max(1,Math.ceil(2*Math.hypot(a-x,b-z)));
        for(let j=0;j<n;j++)check(x+(a-x)*j/n,z+(b-z)*j/n);
      }
      if(overlap||conflict||!samples){record(overlap?'touching':'blocked');continue}
      draw(m);
      m.used=true;used++;record('added');
    }
    return report;
  }
  return {count,take,complete,models,get used(){return used}};
}
module.exports=load;
if(require.main===module) {
  const model=load(process.argv[2]);
  if(!model?.count) throw Error('Bakı modeli tapılmadı');
  const regions=require('./data/full/regions.json');
  const ids=new Set();
  for(const {o} of model.models()) for(const r of regions)
    if(o.some(([x,z])=>x>=(r.i0-1)*240&&x<(r.i1+1)*240&&z>=(r.j0-1)*240&&z<(r.j1+1)*240)) ids.add(r.id);
  console.log([...ids].join(' '));
}
