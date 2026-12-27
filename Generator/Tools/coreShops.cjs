// Vitrinlərin yerini və mövcud tentləri yalnız yerli şəhər torundan götürürük.
const fs=require('node:fs');
const zones=require('./urbanZones.json');
const inside=(x,z)=>!(x>=-1800&&x<=1100&&z>=-4750&&z<=-950)&&zones.some(([u,v,a,b])=>((x-u)/a)**2+((z-v)/b)**2<1);
const fronts=JSON.parse(fs.readFileSync('Baku/Content/BakuData/fronts.json')).filter(f=>
 inside(f.x,f.z)&&!f.brand&&f.W>=3.2&&f.cat!==13&&
 /^(cafe|restaurant|bakery|confectionery|ice_cream|florist|clothes|shoes|pastry|coffee|fast_food|books)$/.test(f.kind));
const rows=[];
const grid=new Map();
for (const f of fronts) {
 const n=Math.floor(f.x/240),m=Math.floor(f.z/240);
 for(let i=n-1;i<=n+1;i++)for(let j=m-1;j<=m+1;j++){
  if(Math.abs(f.x-i*240-120)>150||Math.abs(f.z-j*240-120)>150)continue;
  const key='Fine_'+(i+'_'+j).replaceAll('-','m')+'.gltf';
  if(!grid.has(key))grid.set(key,[]);
  grid.get(key).push(f);
 }
}
for(const region of fs.readdirSync('Export/R')){
 const dir='Export/R/'+region;
 if(!fs.statSync(dir).isDirectory())continue;
 for(const name of fs.readdirSync(dir)){
 const nearby=grid.get(name);if(!nearby)continue;
 const [i,j]=name.slice(5,-5).replaceAll('m','-').split('_').map(Number);
 const path=dir+'/'+name.slice(0,-5);
 const g=JSON.parse(fs.readFileSync(path+'.gltf')),b=fs.readFileSync(path+'.bin');
 for(const p of g.meshes[0].primitives){
  const mat=g.materials[p.material].name;
  if(mat!=='M_shopPaint'&&mat!=='M_shopGlass')continue;
  const a=g.accessors[p.attributes.POSITION],v=g.bufferViews[a.bufferView];
  const m=new Float32Array(b.buffer,b.byteOffset+(v.byteOffset||0)+(a.byteOffset||0),3*a.count);
  for(let k=0;k+2<m.length;k+=3){
   const x=i*240-m[k],y=m[k+1],z=j*240+m[k+2];
   for(const f of nearby){
    const dx=x-f.x,dz=z-f.z,h=y-f.y;
    if(h<1.9||h>3.5||Math.abs(dx*f.nz-dz*f.nx)>f.W*.5+.06)continue;
    const depth=dx*f.nx+dz*f.nz;
    const d=(f.door[0]-f.x)*f.nx+(f.door[1]-f.z)*f.nz-.10;
    if(mat==='M_shopGlass'&&Math.abs(depth-d+.09)<.075&&h>2.58) f.height=h;
    if(mat==='M_shopPaint'&&depth>d+.42&&depth<d+1.75)f.cover=true;
   }
  }
 }
}
}
for(const f of fronts){
 if(f.cover||!f.height)continue;
 const d=(f.door[0]-f.x)*f.nx+(f.door[1]-f.z)*f.nz;
 const row=[f.x+f.nx*d,f.y+f.height-.03,f.z+f.nz*d,f.nx,f.nz,f.W-.22];
 if(row.every(Number.isFinite)&&row[5]<16)rows.push(row);
}
console.log({fronts:fronts.length,covered:fronts.filter(f=>f.cover).length,new:rows.length});
fs.writeFileSync('Baku/Source/Baku/UrbanZones.inl',zones.map(a=>'    {'+a.join(',')+'},').join('\n')+'\n');
if(new Set(rows.map(r=>r.slice(0,3).map(v=>v.toFixed(2)).join())).size!==rows.length)throw Error('Təkrar vitrin');
if(!rows.length)throw Error('Vitrin tapılmadı');
fs.writeFileSync('Baku/Source/Baku/CoreShops.inl','// Generator/Tools/coreShops.cjs\n'+rows.map(r=>'    {'+r.map(x=>+x.toFixed(3)).join(',')+'},').join('\n')+'\n');
