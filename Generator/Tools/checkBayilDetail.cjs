// Compare survey anchors with actual window corners in the exported mesh, in metres.
const fs=require('node:fs'),assert=require('node:assert/strict');
const survey=fs.readFileSync('Baku/Source/Baku/BayilSurvey.inl','utf8').split('static constexpr double Edges')[0];
const fronts=[...survey.matchAll(/    \{([^}]+)\}/g)].map(m=>m[1].split(',').map(Number));
assert.equal(fronts.length,10);
const grid=new Map();
for(const i of [-4,-3,-2])for(const j of [-14,-13]){
 const file='Export/R/m11_m23/City_m'+(-i)+'_m'+(-j);
 const g=JSON.parse(fs.readFileSync(file+'.gltf')),buf=fs.readFileSync(file+'.bin');
 for(const prim of g.meshes[0].primitives){
  if(!['M_pane','M_glass'].includes(g.materials[prim.material].name))continue;
  const a=g.accessors[prim.attributes.POSITION],v=g.bufferViews[a.bufferView];
  for(let k=0;k<a.count;k++){
   const p=v.byteOffset+(a.byteOffset||0)+12*k;
   const x=240*i-buf.readFloatLE(p),z=240*j+buf.readFloatLE(p+8),y=buf.readFloatLE(p+4);
   const key=Math.floor(x);
   if(!grid.has(key))grid.set(key,[]);
   grid.get(key).push([x,z,y]);
  }
 }
}
let windows=0;
for(const [id,x,z,X,Z,G,H] of fronts){
 const L=Math.hypot(x-X,z-Z),u=(x-X)/L,v=(z-Z)/L,level=(H-G-3.8)/4;
 function check(mid,w,b,face){
  const left=mid-w/2+.055;
  const east=X+left*u+(face+.09)*v,north=Z+left*v-(face+.09)*u;
  let d=Infinity;
  for(let k=Math.floor(east)-1;k<=Math.floor(east)+1;k++)
   for(const p of grid.get(k)||[]) d=Math.min(d,Math.hypot(east-p[0],north-p[1],b+.07-p[2]));
  assert(d<.02,'Front '+id+' offset '+d);
  windows++;
 }
 if(id===2||id===5){
  for(const side of [-1,1])for(let j=0;j<3;j++)for(let k=0;k<4;k++)
   check(L*(.5+side*(.126+(j+.5)*.374/3)),1.84,G+.57+k*level*1.2,.22);
 }else{
  const n=({7:11,8:5,9:7})[id]||9;
  for(let j=0;j<n;j++)for(let k=0;k<4;k++){
   const curved=(id===8?[0,3]:id===7?[1,3,8]:[2,4,7]).includes(j);
   check(L*(j+.5)/n,Math.min(id===9?2.77:1.83,L*.53/n),G+3.8+k*level+(curved&&k?.11:.36),.18);
  }
 }
}
console.log(windows,'window anchors checked against glass. Tolerance 2 cm.');
