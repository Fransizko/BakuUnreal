const fs=require('fs'),png=require('./png'),raw=fs.readFileSync('Logs/photos/sky.bgra');
const roads=[],coast=[];
for(const e of require('./data/osm.json').elements){
 const list=e.tags?.natural==='coastline'?coast:/^(trunk|primary|secondary|tertiary|residential|unclassified)$/.test(e.tags?.highway)?roads:null;
 if(!list||!e.geometry)continue;
 const p=e.geometry.map(g=>[(g.lon-49.8395)*111320*Math.cos(40.366*Math.PI/180),(g.lat-40.366)*111132]);
 for(let j=1;j<p.length;j++){
  const [x,z]=p[j-1],dx=p[j][0]-x,dz=p[j][1]-z,d=Math.hypot(dx,dz);
  for(let u=0;u<d;u+=2)list.push([x+dx*u/d,z+dz*u/d,-dz/d,dx/d]);
 }
}
let [a,b,s,r]=process.argv.slice(2).map(Number);
function score(a,b,s,r){
 let sum=0;
 for(let j=0;j<roads.length;j+=3){
  let [x,z]=roads[j],u=Math.round(4*(a+s*x+r*z)),v=Math.round(4*(b+r*x-s*z));
  if(u<6||v<6||u>=3786||v>=2127)continue;
  const i=4*(u+3792*v),g=raw[i+1];
  sum+=Math.exp(-((g-116)**2)/2400-Math.abs(raw[i+2]-raw[i]-14)/40-(Math.abs(raw[i-11]-g)+Math.abs(raw[i+45493]-g))/45);
 }
 return sum;
}
for(const step of [2,1,.5,.25,.125,.0625,.03125]){
 for(let n=0;n<10;n++){
  let best=score(a,b,s,r),p;
  for(let delta of [-step,step])for(let i=0;i<4;i++){
   let t=[a,b,s,r];t[i]+=delta/(i<2?1:1200);
   const v=score(...t);if(v>best){best=v;p=t}
  }
  if(!p)break;[a,b,s,r]=p
 }
}
console.log({a,b,s,r});
const img=Buffer.alloc(948*533*3);
for(let y=0;y<533;y++)for(let x=0;x<948;x++)for(let k=0;k<3;k++)img[(y*948+x)*3+k]=raw[(y*3792+x)*16+2-k];
for(let list of [roads,coast])for(let [x,z] of list){
 let i=Math.round(a+s*x+r*z),j=Math.round(b+r*x-s*z);
 if(i>=0&&i<948&&j>=0&&j<533)img.set(list===roads?[255,50,40]:[0,255,90],(948*j+i)*3)
}
png.write('Logs/fit.png',948,533,img);
