const fs=require('node:fs');
function visit(i,j,cb){
 const base='Export/R/m11_m23/City_'+(i+'_'+j).replaceAll('-','m');
 const g=JSON.parse(fs.readFileSync(base+'.gltf')),raw=fs.readFileSync(base+'.bin');
 for(const p of g.meshes[0].primitives){
  const mat=g.materials[p.material].name.slice(2);
  if(!['shop','panel','white','glass','stone'].includes(mat))continue;
  const a=g.accessors[p.attributes.POSITION],v=g.bufferViews[a.bufferView];
  const data=new Float32Array(raw.buffer,raw.byteOffset+(v.byteOffset||0)+(a.byteOffset||0),a.count*3);
  const pos=k=>[240*i-data[k*3],240*j+data[k*3+2],data[k*3+1]].map(x=>+x.toFixed(3));
  cb(mat,a.count,pos);
 }
}
// Mövcud ticarət mərkəzlərinin torundan şüşə və örtük birləşmələri.
const assert=require('node:assert/strict'),rows=new Map();
function bar(k,a,b){
 const d=Math.hypot(...a.map((x,i)=>x-b[i]));
 if(d<.18||d>42)return;
 const key=[a.join(),b.join()].sort().join('/');
 rows.set(key,[k,...a,...b]);
}
const mix=(a,b,t)=>a.map((x,i)=>+(x+(b[i]-x)*t).toFixed(3));
function facade(mat,a,b,c,d){
 const h=d[2]-a[2],w=Math.hypot(b[0]-a[0],b[1]-a[1]);
 if(h<2.6||h>6.4||w<.7||Math.abs(a[2]-b[2])>.02||Math.hypot(a[0]-d[0],a[1]-d[1])>.02)return;
 const n=Math.max(1,Math.round(w/(mat==='panel'?1.28:1.85)));
 for(let j=0;j<n;j++)bar(mat==='panel'?2:1,mix(a,b,j/n),mix(d,c,j/n));
 for(const t of mat==='panel'?[.05,.5,.96]:[.05,.78,.98])bar(1,mix(a,d,t),mix(b,c,t));
}
visit(-1,-4,(m,n,p)=>{
 if(m==='stone')return;
 if(m==='white'||m==='glass'){
  const shell=m==='white',cols=shell?16:14,bands=shell?20:8;
  assert(n>=8*cols*bands*8);
  for(let k=0;k<8;k++)for(let i=0;i<bands;i++)for(let j=0;j<cols;j++){
   const start=((k*bands+i)*cols+j)*8;
   const [a,b,c,d]=[0,1,2,3].map(x=>p(start+x));
   if(shell){
    if(j%2===0)bar(0,a,d);
    if(j===cols-1)bar(0,b,c);
    if(i%4===3)bar(0,d,c);
   }else{
    bar(1,a,d);bar(1,a,b);
    if(j===cols-1)bar(1,b,c);
    if(i===bands-1)bar(1,c,d);
   }
  }
 }else for(let i=0;i<n;i+=4)facade(m,...[0,1,2,3].map(k=>p(i+k)));
});
visit(3,2,(m,n,p)=>{
 if(m!=='glass'&&m!=='shop')return;
 for(let i=0;i<n;i+=4){
  const a=p(i);
  if(Math.hypot(a[0]-882,a[1]-536)>114||a[2]>26)continue;
  facade(m,...[0,1,2,3].map(k=>p(i+k)));
 }
});
const values=Array.from(rows.values());
assert(values.every(r=>r.every(Number.isFinite)));
console.log('Dəniz Mall / Park Bulvar',values.filter(r=>r[1]<0).length,values.filter(r=>r[1]>0).length);
fs.writeFileSync('Baku/Source/Baku/UrbanGlazing.inl',values.map(r=>'    {'+r.join(',')+'},').join('\n')+'\n');


// İçərişəhərdə daş divarların həqiqi üst kənarları boyunca dam haşiyəsi.
const coping=new Map();
for(let i=-4;i<0;i++)for(let j=-2;j<=1;j++)visit(i,j,(m,n,p)=>{
 if(m!=='stone')return;
 for(let k=0;k+3<n;k+=4){
  const [a,b,c,d]=[0,1,2,3].map(t=>p(k+t));
  if(Math.hypot((c[0]+380)/405,(c[1]-25)/420)>1)continue;
  if(Math.abs(c[2]-d[2])>.005||c[2]-b[2]<3.2||c[2]-b[2]>32)continue;
  if(Math.hypot(c[0]-b[0],c[1]-b[1],d[0]-a[0],d[1]-a[1])>.01)continue;
  if(Math.hypot(c[0]-d[0],c[1]-d[1])<.48)continue;
  coping.set([c.join(),d.join()].sort().join('/'),[...c,...d]);
 }
});
assert(coping.size>100);
fs.writeFileSync('Baku/Source/Baku/UrbanCoping.inl',[...coping.values()].map(r=>'    {'+r.join(',')+'},').join('\n')+'\n');
console.log('Daş haşiyə',coping.size);
