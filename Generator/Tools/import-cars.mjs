// Import the five pinned GLBs in data/. See Assets/StreamingAssets/VehicleCredits.txt.
import fs from 'node:fs';
import decoder from './vendor/decoder.cjs';
import { MeshoptSimplifier as simplify } from './vendor/simplifier.mjs';
import assert from 'node:assert/strict';
await Promise.all([decoder.ready,simplify.ready]);
const out=[], write=a=>out.push(Buffer.from(a.buffer)), int=(...a)=>write(new Int32Array(a)), floats=a=>write(new Float32Array(a));
function string(s){const b=Buffer.from(s);int(b.length);out.push(b,Buffer.alloc((-b.length)&3))}
function load(file){
 const b=fs.readFileSync(new URL('data/'+file+'.glb',import.meta.url));
 const end=20+b.readUInt32LE(12),j=JSON.parse(b.subarray(20,end)),bin=b.subarray(end+8);
 const views=j.bufferViews.map(v=>{
  const c=v.extensions?.EXT_meshopt_compression;
  if(!c)return bin.subarray(v.byteOffset||0);
  const bytes=Buffer.alloc(v.byteLength);
  decoder.decodeGltfBuffer(bytes,c.count,c.byteStride,bin.subarray(c.byteOffset||0,(c.byteOffset||0)+c.byteLength),c.mode,c.filter);
  return bytes;
 });
 function read(id){
  const a=j.accessors[id],data=views[a.bufferView],v=j.bufferViews[a.bufferView];
  const [size,method,max]=({5120:[1,'readInt8',127],5122:[2,'readInt16LE',32767],5123:[2,'readUInt16LE'],5125:[4,'readUInt32LE'],5126:[4,'readFloatLE']})[a.componentType];
  const d=a.type==='VEC3'?3:1,stride=v.byteStride||d*size;
  return Array.from({length:a.count*d},(_,i)=>data[method]((a.byteOffset||0)+Math.floor(i/d)*stride+i%d*size)/(a.normalized?max:1));
 }
 return {j,read};
}
const materials={Body:'paint',Livery:'paint',Paint:'paint',Black:'dark',Interior:'dark',Rubber:'tire',Chrome:'chrome',Amber:'yellow',Glass:'carglass',LampHead:'headlight',LampTail:'taillight',Rims:'rim',Trim:'chrome',Roof:'white',Stripe:'white',Metal:'chrome'};
const bmw=['dark','trim','paint','white','trim','headlight',null,'dark','chrome','taillight','dark','paint','carglass','headlight','paint','taillight','rim','tire'];
const fleet=[
 ['m4','BMW M4 Competition','d',15],['estate','Škoda Octavia Combi','c',54],
 ['bulldog','Chevrolet Caprice Classic','c',23],['tourer','Aston Martin DB5','d',8],['bus','Mercedes-Benz Citaro II','b',1]
];
int(0x52414342,fleet.length);
for(const [file,name,palette,weight] of fleet){
 const {j,read}=load(file),special=file==='m4',body={},wheel={};
 const axle=k=>j.nodes.find(n=>n.name==='wheel_'+k)?.translation;
 // M4 local coordinates are X lateral, Y forward, -Z up. Its four wheels share meshes.
 const scale=4.794/19.782;
 const [front,radius,track]=special?[6.315*scale,1.495*scale,3.32*scale]:axle('FR');
 const rear=special?-5.45*scale:axle('RR')[0];
 for(const node of j.nodes){
  if(node.mesh==null||(!special&&!['body','wheel_FR'].includes(node.name)))continue;
  for(const p of j.meshes[node.mesh].primitives){
   const mat=j.materials[p.material],key=special?bmw[p.material]:materials[mat.name]||((mat.pbrMetallicRoughness?.baseColorFactor?.[0]||0)>.28?'rim':'trim');
   if(!key)continue;
   const rolling=special?p.material>=15:node.name==='wheel_FR';
   const group=rolling?wheel:body;
   
   const pos=read(p.attributes.POSITION),norm=read(p.attributes.NORMAL);
   let ix=read(p.indices);
   assert.equal(pos.length,norm.length);
   for(let i=0;i<pos.length;i+=3){
    const x=pos[i],y=pos[i+1],z=pos[i+2],nx=norm[i],ny=norm[i+1],nz=norm[i+2];
    if(special){
     const [a,b,c]=node.translation,s=node.scale[0];
     pos[i]=(285.6975-a-s*x)*scale;pos[i+1]=(-c-s*z)*scale;pos[i+2]=(165.409+b+s*y)*scale;
     norm[i]=-nx;norm[i+1]=-nz;norm[i+2]=ny;
    }else{
     pos[i]=z;pos[i+2]=x;norm[i]=nz;norm[i+2]=nx;
    }
   }
   if(special&&rolling)ix=ix.filter(k=>pos[3*k]>0&&pos[3*k+2]>0);
   assert.equal(ix.length%3,0);
   if(ix.length>900){
    const target=Math.floor(ix.length*(special ? (rolling ? .32 : .15) : .55)/3)*3;
    [ix]=simplify.simplify(new Uint32Array(ix),new Float32Array(pos),3,target,.005,['Permissive']);
   }
   for(const side of special&&p.material===5?[1,-1]:[0]){
   const label=side<0?'taillight':key;
   const dst=group[label]??={positions:[],normals:[],indices:[]};
   const map=new Map();
   function vertex(k){
    if(!map.has(k)){
     const i=k*3,offset=special&&rolling;
     map.set(k,dst.positions.length/3);
     dst.positions.push(pos[i]-(offset?track:0),pos[i+1]-(offset?1.572*scale:0),pos[i+2]-(offset?front:0));
     dst.normals.push(norm[i],norm[i+1],norm[i+2]);
    }
    return map.get(k);
   }
   for(let k=0;k<ix.length;k+=3){
    if(side && side*pos[ix[k]*3+2]<0)continue;
    dst.indices.push(vertex(ix[k]),vertex(ix[k+2]),vertex(ix[k+1]));
   }
   }
  }
 }
 // The Citaro glazing uses double-sided faces in glTF. Unity culls backfaces.
 if(file==='bus'){
  const glass=body.carglass,base=glass.positions.length/3,limit=glass.indices.length;
  glass.positions=glass.positions.concat(glass.positions);
  glass.normals=glass.normals.concat(glass.normals.map(v=>-v));
  for(let i=0;i<limit;i+=3)glass.indices.push(base+glass.indices[i],base+glass.indices[i+2],base+glass.indices[i+1]);
 }
 const low=[Infinity,Infinity,Infinity],high=low.map(()=>-Infinity);
 for(const part of Object.values(body))part.positions.forEach((v,i)=>{const a=i%3;low[a]=Math.min(low[a],v);high[a]=Math.max(high[a],v)});
 const mid=(high[2]+low[2])/2;
 for(const part of Object.values(body))for(let i=2;i<part.positions.length;i+=3)part.positions[i]-=mid;
 const dims=[high[2]-low[2],high[0]-low[0],high[1],front-mid,rear-mid,radius,track,weight];
 assert(dims.every(Number.isFinite)&&body.paint&&Object.keys(wheel).length);
 string(name);string(palette);floats(dims);
 let triangles=0;
 for(const group of [body,wheel]){
  int(Object.keys(group).length);
  for(const [key,{positions,normals,indices}] of Object.entries(group)){
   assert(positions.every(Number.isFinite)&&normals.every(Number.isFinite)&&indices.length);
   string(key);int(positions.length/3,indices.length);floats(positions);floats(normals);
   floats(positions.filter((_,i)=>i%3!==0));intArray(indices);
   triangles+=indices.length/3*(group===wheel?4:1);
  }
 }
 console.log(name,dims.map(x=>+x.toFixed(3)),triangles);
}
function intArray(a){write(new Int32Array(a))}
fs.writeFileSync(new URL('../Assets/Baku/Resources/cars.bytes',import.meta.url),Buffer.concat(out));
