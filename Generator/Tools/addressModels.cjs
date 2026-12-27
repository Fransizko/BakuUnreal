const fs=require('fs'),P='Generator/Tools/data/facades/',read=a=>JSON.parse(fs.readFileSync(a)),O=read(P+'outlines.json'),S=read(P+'specs.json'),M=read(P+'match.json');
function scan(i,j,layer,fn){
const path='Export/R/m11_m23/'+layer+'_'+(i+'_'+j).replaceAll('-','m');
if(!fs.existsSync(path+'.gltf'))return;
const g=read(path+'.gltf'),b=fs.readFileSync(path+'.bin');
for(const p of g.meshes[0].primitives){
 const mat=g.materials[p.material].name.slice(2);
 if(!['railing','trunk','pane'].includes(mat))continue;
 const a=g.accessors[p.attributes.POSITION],v=g.bufferViews[a.bufferView];
 const data=new Float32Array(b.buffer,b.byteOffset+(v.byteOffset||0)+(a.byteOffset||0),a.count*3);
 if(mat==='pane'){
  const ia=g.accessors[p.indices],iv=g.bufferViews[ia.bufferView];
  const Index=ia.componentType===5123?Uint16Array:Uint32Array;
  const index=new Index(b.buffer,b.byteOffset+(iv.byteOffset||0)+(ia.byteOffset||0),ia.count);
  for(let t=0;t+2<index.length;t+=3){
   const q=[0,1,2].map(s=>index[t+s]*3).sort((a,b)=>data[a+1]-data[b+1]);
   const [a,b0,c]=q;
   if(Math.abs(data[a+1]-data[b0+1])>.002||data[c+1]-data[a+1]<1.32)continue;
   if(![a,b0].some(k=>Math.hypot(data[k]-data[c],data[k+2]-data[c+2])<.002))continue;
   fn(mat,240*i-data[a],240*j+data[a+2],data[a+1],data[a]-data[b0],data[b0+2]-data[a+2],data[c+1]-data[a+1],Math.hypot(data[a]-data[b0],data[b0+2]-data[a+2]));
  }
  continue;
 }
 for(let k=0;k+11<data.length;k+=12){
  const x=240*i-data[k],z=240*j+data[k+2],y=data[k+1],dx=data[k]-data[k+3],dz=data[k+5]-data[k+2],h=data[k+10]-y;
  
  if(h<.8||Math.abs(data[k+4]-y)>.003||Math.abs(data[k+7]-data[k+10])>.003||Math.hypot(data[k]-data[k+9],data[k+2]-data[k+11])>.003)continue;
  const w=Math.hypot(dx,dz);if(w<.6)continue;
  fn(mat,x,z,y,dx,dz,h,w);
 }
}
}
// Eyvan naxışları, pəncərə bölmələri, yuxarı işıqlıq və taxta çərçivə.
// Yalnız ünvan və ya adla tutuşdurulan yerli fotoşəkillər.
const profiles={
2347893:[2,2,.23,1],3983666:[0,2,0,0],4136675:[0,2,.22,0],133880999:[0,3,.17,0],133881000:[2,2,.21,0],
153876690:[1,2,.22,2],153876698:[0,2,0,0],153885403:[2,2,.21,0],153885404:[2,2,.25,0],153885409:[2,2,.23,0],
172754962:[1,2,.28,0],175763828:[1,2,.24,0],175963917:[2,2,.22,3],175963920:[2,2,.22,0],
175966511:[2,2,.2,0],175966512:[1,2,.21,0],175966514:[3,2,.21,0],175966515:[2,2,.28,0],
175966516:[1,2,.19,0],175998192:[2,2,.24,0],175998196:[1,2,.21,0],176305749:[0,2,.28,0],
176305750:[2,2,.26,0],176828389:[1,2,.2,0],196291853:[2,2,.23,0],200195779:[0,2,.26,0],
286017124:[1,2,.2,0],299469586:[1,2,.22,0],488696642:[2,2,.24,0]};
const assert=require('node:assert/strict'),tiles=new Map(),pieces=[],counts={},seen=new Set;
for(const id in profiles){
 assert(M[id].some(m=>['name','address'].includes(m.how)));
 if(!S[id]||S[id].startsWith('x'))continue;
 const ring=O[id];
 const outward=Math.sign(ring.reduce((sum,[x,z],i)=>{
  const [X,Z]=ring[(i+1)%ring.length];
  return sum+x*Z-z*X;
 },0));
 assert(outward);
 counts[id]=[0,0,0];
 for(let k=0;k<ring.length;k++){
  const [x,z]=ring[k],[X,Z]=ring[(k+1)%ring.length],w=Math.hypot(X-x,Z-z);
  if(w<1.5)continue;
  const e={id,outward,x,z,w,dx:(X-x)/w,dz:(Z-z)/w};
  for(let i=Math.floor((Math.min(x,X)-4)/240);i<=Math.floor((Math.max(x,X)+4)/240);i++)
   for(let j=Math.floor((Math.min(z,Z)-4)/240);j<=Math.floor((Math.max(z,Z)+4)/240);j++){
    const key=i+','+j;if(!tiles.has(key))tiles.set(key,[]);
    tiles.get(key).push(e);
   }
 }
}

function add(e,kind,u,y,w,h,side,offset){
 // Eyni divarı paylaşan qonşu binanın pəncərəsini götürmə.
 if(e.outward!==side)return;
 const [rail,panes,upper,wood]=profiles[e.id];
 if(kind===1&&!rail||kind===2&&!wood)return;
 const nx=side*e.dz,nz=-side*e.dx;
 const X=e.x+u*e.dx+nx*offset,Z=e.z+u*e.dz+nz*offset;
 const key=[X,Z,y,kind].map(n=>n.toFixed(2)).join(',');
 if(seen.has(key))return;
 seen.add(key);
 const row=[+e.id,kind,X,Z,y,nx,nz,w,h,rail,panes,upper,wood].map(n=>+n.toFixed(5));
 assert(row.every(Number.isFinite));
 pieces.push(row);counts[e.id][kind]++;
}
for(const [key,edges] of tiles){
 const [i,j]=key.split(',').map(Number);
 for(const layer of ['City','Fine'])scan(i,j,layer,(mat,x,z,y,dx,dz,h,w)=>{
  for(const e of edges){
   const u=(x-e.x)*e.dx+(z-e.z)*e.dz,d=(x-e.x)*e.dz-(z-e.z)*e.dx;
   if(u<-.015||u>e.w+.015)continue;
   if(mat==='pane'){
    if(Math.abs(Math.abs(d)-.3)>.008)continue;
    if(Math.abs(e.dx*dz-e.dz*dx)>.003||w<.64||w>2.25||h>3.55)continue;
    const v=u+dx*e.dx+dz*e.dz;
    if(v>=0&&v<=e.w)add(e,0,(u+v)/2,y,w,h,-Math.sign(d),-.30);
    continue;
   }
   if(Math.abs(e.dx*dz-e.dz*dx)>.002||w<1.15)continue;
   const v=u+dx*e.dx+dz*e.dz;
   if(v<-.015||v>e.w+.015)continue;
   const rail=mat==='railing';
   if(Math.abs(h-(rail?1:.95))>.003||Math.abs(Math.abs(d)-(rail?.9:.99))>.008)continue;
   add(e,rail?1:2,(u+v)/2,y,w,h,Math.sign(d),Math.abs(d));
  }
 });
}
console.log('Binalar',Object.values(counts).filter(c=>c.some(Boolean)).length,'Açılışlar',pieces.length,'Növlər',pieces.reduce((a,r)=>{a[r[1]]++;return a},[0,0,0]));
assert(pieces.length>100);
for(const [id,k,x,z,y,nx,nz,w,h] of pieces){
 assert(Math.abs(Math.hypot(nx,nz)-1)<.00002 && w>.6 && h>.8 && y>0);
 assert(Math.floor(x/480)>=-3&&Math.floor(x/480)<=3&&Math.floor(z/480)>=-2&&Math.floor(z/480)<=3);
}
fs.writeFileSync('Baku/Source/Baku/AddressParts.inl',pieces.map(p=>'    {'+p.join(',')+'},').join('\n')+'\n');
