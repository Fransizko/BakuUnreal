'use strict';
// Bütün mənbə hissələrini ayrıca saxla. Oyunda görünən həndəsəni build_city.js seçir.
const fs=require('node:fs'),path=require('node:path');
const dir=path.join(__dirname,'data/bakuModel');
const out=path.resolve(__dirname,'../../Export/BakuModel');
require('./bakuModel')(dir); // hər iki faylın SHA-256 yoxlaması
const b=fs.readFileSync(path.join(dir,'Baku.glb')),size=b.readUInt32LE(12);
const doc=JSON.parse(b.subarray(20,20+size));
const records=JSON.parse(fs.readFileSync(path.join(dir,'Binalar.json'))).records;
const names=['roof','flag','white','stone','flagDeck','metal','facadeB','tower','house','crystal','glass','copper'];
const materials=names.map(k=>({name:'M_'+k}));
function read(i){
  const a=doc.accessors[i],v=doc.bufferViews[a.bufferView];
  const Type=a.componentType===5125?Uint32Array:Float32Array;
  return new Type(b.buffer,b.byteOffset+28+size+v.byteOffset,v.byteLength/4);
}
fs.mkdirSync(out,{recursive:true});
const manifest=[];
for(const mesh of doc.meshes){
  if(!mesh.name.startsWith('Baku_'))continue;
  const tile=mesh.name.slice(5),name='Baku_'+tile.replaceAll('-','m');
  const primitives=[],accessors=[],bufferViews=[],chunks=[];
  let offset=0;
  function add(data,type,width){
    const idx=accessors.length;
    accessors.push({bufferView:idx,type,componentType:data instanceof Float32Array?5126:5125,count:data.length/width});
    bufferViews.push({buffer:0,byteOffset:offset,byteLength:data.byteLength});
    chunks.push(Buffer.from(data.buffer,data.byteOffset,data.byteLength));offset+=data.byteLength;
    return idx;
  }
  for(const p of mesh.primitives){
    const src=read(p.attributes.POSITION),ix=read(p.indices),uv=read(p.attributes.TEXCOORD_0);
    const pos=[],norm=[],tex=[],indices=[];
    // GLB-dən oyun oxlarına keçid: qərb, yuxarı, şimal. Hər üzün öz normalı var.
    for(let k=0;k<ix.length;k+=3){
      const tri=[ix[k],ix[k+1],ix[k+2]].map(i=>[-src[i*3],src[i*3+1],-src[i*3+2]]);
      const [a,b,c]=tri, u=b.map((x,i)=>x-a[i]),v=c.map((x,i)=>x-a[i]);
      const n=[u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0]];
      const len=Math.hypot(...n);
      if(len<1e-5)continue;
      const [nx,ny,nz]=n.map(x=>x/len);
      for(const [j,[x,y,z]] of tri.entries()){
        pos.push(x,y,z); norm.push(nx,ny,nz);indices.push(indices.length);
        const i=ix[k+j]*2;
        if([0,2,3,4,5,9,11].includes(p.material)) {
          if(Math.abs(ny)>.7)tex.push(x/16,z/16);
          else tex.push((x*nz-z*nx)/4,-y/4);
        } else if([6,7,8].includes(p.material))tex.push(uv[i]/4,uv[i+1]/4);
        else tex.push(uv[i],uv[i+1]);
      }
    }
    if(indices.length)primitives.push({material:p.material,attributes:{
      POSITION:add(Float32Array.from(pos),'VEC3',3),NORMAL:add(Float32Array.from(norm),'VEC3',3),
      TEXCOORD_0:add(Float32Array.from(tex),'VEC2',2)},indices:add(Uint32Array.from(indices),'SCALAR',1)});
  }
  const ids=records.filter(r=>r[1]===tile).map(r=>r[0]);
  if(!primitives.length)throw Error(name);
  fs.writeFileSync(path.join(out,name+'.bin'),Buffer.concat(chunks));
  fs.writeFileSync(path.join(out,name+'.gltf'),JSON.stringify({asset:{version:'2.0'},materials,accessors,bufferViews,
    buffers:[{byteLength:offset,uri:name+'.bin'}],meshes:[{primitives}]}));
  manifest.push({name,ids});
}
const ids=new Set(manifest.flatMap(m=>m.ids));
if(ids.size!==records.length)throw Error('Bütün qeydlər tapılmadı');
fs.writeFileSync(path.join(out,'tiles.json'),JSON.stringify(manifest));
console.log(manifest.length,'hissə',ids.size,'qeyd');

