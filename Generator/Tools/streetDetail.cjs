// Mövcud şəhər torundan şüşələri, bordürləri və sahil divarlarını seçir.
// Faylın əvvəlində 80 metrlik hüceyrələr üzrə ünvan cədvəli yerləşir.
const fs=require('node:fs'), assert=require('node:assert/strict');
const root='Export/R',target='Baku/Content/BakuData/streetDetail.bin';
// Sıra textures.js-dəki fasad növləri ilə eynidir. Sütun və mərtəbə UV-dən alınır.
const styles=['house','facadeA','facadeB','facadeC','facadeD','facadeE','classic','tower','towerW','towerB','school','glass'];
const report={},walls=Array(styles.length).fill(0);
let current, baysTotal=0;
const cells=new Map(), totals=[0,0,0], bytes=20;
let count=0, regions=0;
const coord=s=>Number(s.replace('m','-'));
function add(x,z,h,yaw,width,height,type){
 if(x>=-1800&&x<=1100&&z>=-4750&&z<=-950)return;
 if(![x,z,h,yaw,width,height].every(Number.isFinite))throw Error('Koordinat');
 const i=Math.floor(x/80),j=Math.floor(z/80),key=i+','+j;
 let cell=cells.get(key);
 if(!cell){cell={i,j,parts:[],n:0};cells.set(key,cell)}
 if(cell.n%128===0)cell.parts.push(Buffer.allocUnsafe(bytes*128));
 const buf=cell.parts.at(-1),p=cell.n%128*bytes;
 buf.writeFloatLE(x,p);buf.writeFloatLE(z,p+4);buf.writeFloatLE(h,p+8);
 buf.writeInt16LE(Math.round(yaw*10000),p+12);
 const scale=type<3?1000:100;
 buf.writeUInt16LE(Math.round(width*scale),p+14);
 buf.writeInt16LE(Math.round(height*scale),p+16);
 buf.writeUInt16LE(type,p+18);cell.n++;
 if(type<3)totals[type]++;
 else {walls[type&15]++;current.sections++;baysTotal+=(type>>9)*Math.floor((height+.1)/3.3);}
}
for(const region of fs.readdirSync(root).sort()){
 const dir=root+'/'+region;
 if(!fs.statSync(dir).isDirectory())continue;
 current=report[region]={tiles:0,sections:0,steepArea:0,asphaltArea:0};
 for(const name of fs.readdirSync(dir)){
  const match=/^City_(m?\d+)_(m?\d+)\.gltf$/.exec(name);
  if(!match)continue;
  const i=coord(match[1]),j=coord(match[2]),file=dir+'/'+name;
  const g=JSON.parse(fs.readFileSync(file));count++;current.tiles++;
  let bin;
  for(const prim of g.meshes[0].primitives){
   const mat=g.materials[prim.material].name;
   const type=['M_pane','M_kerb','M_concrete'].indexOf(mat);
   const style=styles.indexOf(mat.slice(2));
   if(type<0&&style<0&&mat!=="M_asphalt"||type>0&&region==='m11_m23'&&i>=-5&&i<=6&&j>=-3&&j<=5)continue;
   bin??=fs.readFileSync(file.replace('.gltf','.bin'));
   function stream(key,size=3){
    const a=g.accessors[prim.attributes[key]],v=g.bufferViews[a.bufferView];
    assert(a.componentType===5126&&!v.byteStride&&a.type==='VEC'+size);
    return new Float32Array(bin.buffer,bin.byteOffset+(v.byteOffset||0)+(a.byteOffset||0),size*a.count);
   }
   const a=stream('POSITION'),n=stream('NORMAL');
   if(mat==='M_asphalt'){
    // İşıqlandırma normalı əvəzinə üçbucağın həqiqi meylini hesabla.
    const ix=g.accessors[prim.indices],view=g.bufferViews[ix.bufferView];
    const T=ix.componentType===5123?Uint16Array:Uint32Array;
    assert(ix.componentType===5123||ix.componentType===5125);
    const ids=new T(bin.buffer,bin.byteOffset+(view.byteOffset||0)+(ix.byteOffset||0),ix.count);
    for(let k=0;k<ids.length;k+=3){
     const p=ids[k]*3,q=ids[k+1]*3,r=ids[k+2]*3;
     const x=a[q]-a[p],y=a[q+1]-a[p+1],z=a[q+2]-a[p+2];
     const X=a[r]-a[p],Y=a[r+1]-a[p+1],Z=a[r+2]-a[p+2];
     const area=Math.abs(x*Z-z*X)*.5;
     if(area<.01)continue;
     current.asphaltArea+=area;
     if(Math.hypot(y*Z-z*Y,x*Y-y*X)>.4*area)current.steepArea+=area;
    }
    continue;
   }
   const uv=style<0?null:stream('TEXCOORD_0',2);
   for(let k=0;k+11<a.length;k+=12){
    const dx=a[k+3]-a[k],dz=a[k+5]-a[k+2],dy=a[k+4]-a[k+1];
    const w=Math.hypot(dx,dz),h=a[k+10]-a[k+1];
    if(Math.abs(a[k]-a[k+9])+Math.abs(a[k+2]-a[k+11])+Math.abs(a[k+3]-a[k+6])+Math.abs(a[k+5]-a[k+8])>.003||Math.abs(a[k+7]-a[k+4]-h)>.005)continue;
    const x=i*240-a[k]-dx*.5,z=j*240+a[k+2]+dz*.5;
    if(style>=0){
     if(h<1.9||h>300||w<1.45||Math.abs(dy)>.01||Math.abs(n[k+1])>.01)continue;
     const t=k/3*2, u=uv[t]*4,du=uv[t+2]*4-u,topV=(1-uv[t+5])*4;
     if(Math.abs((uv[t+1]-uv[t+5])*13.2-h)>.025||Math.abs(du)<.4)continue;
     const pitch=w/Math.abs(du);
     if(pitch<1.45||pitch>5.1)continue;
     const first=Math.ceil(Math.min(u,u+du)-.035),end=Math.floor(Math.max(u,u+du)+.035);
     const heading=Math.atan2(n[k+2],n[k]);
     if((dx*n[k+2]-dz*n[k])*Math.sign(du)<w*.99)continue;
     for(let col=first;col<end;col+=5){
      const bays=Math.min(5,end-col), f=(col+bays*.5-u)/du-.5;
      const flags=16+style+32*(col&3)+128*(Math.round(topV)&3)+512*bays;
      add(x-dx*f,z+dz*f,a[k+10],heading,bays*pitch,h,flags);
     }
     continue;
    }
    if(type===0){
     if(w<.68||w>3.65||h<.92||h>2.75||Math.abs(dy)>.003||Math.abs(n[k+1])>.01||Math.abs(n[k]*dx+n[k+2]*dz)>.01)continue;
     add(x,z,a[k+1],Math.atan2(n[k+2],n[k]),w,h,0);
    }else{
     if(w<.4||w>14||Math.abs(dy)>.3*w)continue;
     if(type===1?Math.abs(h-.23)>.008:a[k+1]!==-6||a[k+4]!==-6||h<5.8||h>10)continue;
     add(x,z,a[k+10]+dy*.5,Math.atan2(dz,dx),w,dy,type);
    }
   }
  }
 }
 if(++regions%10===0)console.log(regions,count,totals);
}
// Yarımçıq ixrac işlək şəhər məlumatını əvəz etməsin.
assert(count>=31470 && regions>=86 && totals.every(n=>n>0),'Şəhərin bütün hissələri ixrac edilməyib');
assert(walls.every(n=>n>0),'Fasad növü tapılmadı: '+walls);
fs.writeFileSync('Logs/CityCoverage.json',JSON.stringify({styles,walls,baysTotal,report},null,2));
console.log(walls,baysTotal);
if(process.argv.includes("--audit"))process.exit(0);
const idx=Buffer.alloc(8+16*cells.size);idx.write('BKD2');idx.writeUInt32LE(cells.size,4);
let pos=idx.length,k=8;
const fd=fs.openSync(target+'.tmp','w');
for(const {i,j,n,parts} of cells.values()){
 idx.writeInt32LE(i,k);idx.writeInt32LE(j,k+4);idx.writeUInt32LE(pos,k+8);idx.writeUInt32LE(n,k+12);k+=16;
 assert(n<=100000 && pos+n*bytes<2147483648);
 const body=Buffer.concat(parts,n*bytes);
 assert.equal(fs.writeSync(fd,body,0,body.length,pos),body.length);pos+=body.length;
}
assert.equal(fs.writeSync(fd,idx,0,idx.length,0),idx.length);
fs.closeSync(fd);require('node:child_process').execFileSync(process.execPath,['Generator/Tools/checkStreetDetail.cjs',target+'.tmp']);
fs.renameSync(target+'.tmp',target);
console.log({regions,count,totals,grid:cells.size,pos});
