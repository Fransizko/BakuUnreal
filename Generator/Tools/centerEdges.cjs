const fs=require('node:fs'), assert=require('node:assert/strict');

const edges=new Map(), city=require('./data/full/regions/m11_m23/out/cityinfo.json');
const roads=city.edges.filter(e=>e.name?.startsWith('Niyazi')).map(e=>[city.nodes[e.a],city.nodes[e.b],e.w/2]);
function railing([x,z],[X,Z]){
 if(x< -695||x> -430)return 0;
 let dx=X-x,dz=Z-z,len=Math.hypot(dx,dz);
 for(const [u,v,w] of roads){
  let a=v.x-u.x,b=v.z-u.z,L=Math.hypot(a,b);
  if(L<15||Math.abs(dx*b-dz*a)>.09*len*L)continue;
  const t=((x-u.x)*a+(z-u.z)*b)/L,off=((x-u.x)*b-(z-u.z)*a)/L;
  if(t<5||L-t<5||Math.abs(Math.abs(off)-w)>.65)continue;
  return Math.sign((x-u.x)*dz-(z-u.z)*dx);
 }
 return 0;
}
for(let i=-5;i<=6;i++)for(let j=-3;j<=5;j++){
 const file='Export/R/m11_m23/City_'+(i+'_'+j).replaceAll('-','m');
 if(!fs.existsSync(file+'.gltf'))continue;
 const g=JSON.parse(fs.readFileSync(file+'.gltf')), buf=fs.readFileSync(file+'.bin');
 for(const prim of g.meshes[0].primitives){
  const material=g.materials[prim.material].name, sea=material==='M_concrete';
  if(!sea && material!=='M_kerb')continue;
  const a=g.accessors[prim.attributes.POSITION],v=g.bufferViews[a.bufferView];
  assert(a.componentType===5126 && !v.byteStride);
  function pos(k){
   const p=v.byteOffset+(a.byteOffset||0)+12*k;
   return [240*i-buf.readFloatLE(p),240*j+buf.readFloatLE(p+8),buf.readFloatLE(p+4)];
  }
  for(let k=0;k+3<a.count;k+=4){
   const [l,r,b,c]=[k,k+1,k+2,k+3].map(pos);
   if(Math.hypot(l[0]-c[0],l[1]-c[1])+Math.hypot(r[0]-b[0],r[1]-b[1])>.002)continue;
   if(sea?(l[2]!==-6||r[2]!==-6):Math.abs(c[2]-l[2]-.23)>.008||Math.abs(b[2]-r[2]-.23)>.008)continue;
   const d=Math.hypot(c[0]-b[0],c[1]-b[1]);
   if(d<.4||d>12||Math.abs(c[2]-b[2])>.3*d)continue;
   if(sea && (c[2]<-.2||c[2]>4))continue;
   const row=[sea?2:railing(c,b),...c,...b].map(n=>+n.toFixed(3));
   edges.set(row.join(),row);
  }
 }
}

// Blok daxilində yalnız həmin hissənin kənarlarını çəkirik.
const block=e=>(Math.floor((e[1]+e[4])/960)+3)*6+Math.floor((e[2]+e[5])/960)+2;
const lines=[...edges.values()].sort((a,b)=>block(a)-block(b));
assert(lines.some(e=>e[0]===2)&&lines.some(e=>Math.abs(e[0])===1));
const offsets=Array(43).fill(0);
for(const e of lines){
 assert(e.every(Number.isFinite)&&block(e)>=0&&block(e)<42);
 offsets[1+block(e)]++;
}
for(let i=1;i<offsets.length;i++)offsets[i]+=offsets[i-1];
assert.equal(offsets[42],lines.length);
console.log(lines.length,lines.filter(e=>Math.abs(e[0])===1).length);
fs.writeFileSync('Baku/Source/Baku/CenterSurvey.inl','static constexpr int Starts[]={'+offsets.join(',')+'};\nstatic constexpr double Edges[][7]={\n'+lines.map(e=>' {'+e.join(',')+'},').join('\n')+'\n};\n');
