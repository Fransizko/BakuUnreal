// Arxa şüşənin üçbucaqlarından əyləc işığının yerini hesabla.
const fs=require('fs'),dir='Export/',rows=[];
const {cars}=JSON.parse(fs.readFileSync(dir+'Data/cars.json'));
for(const car of cars){
 const path=dir+'Car_'+car.id;
 if(!fs.existsSync(path+'.gltf')) continue;
 const g=JSON.parse(fs.readFileSync(path+'.gltf'));
 const p=g.meshes[0].primitives.find(p=>g.materials[p.material].name==='M_carglass');
 if(!p)continue;
 const data=fs.readFileSync(path+'.bin');
 function stream(i){
  const a=g.accessors[i],v=g.bufferViews[a.bufferView];
  const T=({5123:Uint16Array,5125:Uint32Array,5126:Float32Array})[a.componentType];
  if(v.byteStride||!T)throw Error(path);
  return new T(data.buffer,data.byteOffset+(v.byteOffset||0)+(a.byteOffset||0),a.count*(a.type==='VEC3'?3:1));
 }
 const pos=stream(p.attributes.POSITION),ids=stream(p.indices);
 function rear(x,h){
  let z=0;
  for(let i=0;i<ids.length;i+=3){
   const a=ids[i]*3,b=ids[i+1]*3,c=ids[i+2]*3;
   const u=pos[b]-pos[a],v=pos[b+1]-pos[a+1],r=pos[c]-pos[a],s=pos[c+1]-pos[a+1],det=u*s-v*r;
   if(Math.abs(det)<1e-8)continue;
   const m=((x-pos[a])*s-(h-pos[a+1])*r)/det,n=(u*(h-pos[a+1])-v*(x-pos[a]))/det;
   if(m>=0&&n>=0&&m+n<=1)z=Math.min(z,pos[a+2]*(1-m-n)+pos[b+2]*m+pos[c+2]*n);
  }
  return z;
 }
 for(let h=car.height*.57;h<car.height*.88;h+=.012){
  const z=rear(0,h);
  if(z>-.21*car.length||z<-.505*car.length)continue;
  if([-.19,-.09,.09,.19].some(x=>Math.abs(rear(x,h)-z)>.021)||!rear(0,h+.035))continue;
  rows.push('    {TEXT("'+car.id+'"), FVector(0, '+((z-.014)*100).toFixed(2)+', '+((h+.014)*100).toFixed(2)+')},');
  break;
 }
}
if(!rows.length)throw Error('No rear glass found');
console.log('Lamps:',rows.length,'of',cars.length);
fs.writeFileSync('Baku/Source/Baku/CityBrake.inl',rows.join('\n')+'\n');
