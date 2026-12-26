// Fit a similarity transform to the Sentinel RGB crop using the OSM shoreline.
// World coordinates are east/north metres. Samples face land on the left.
const fs=require('fs'),P=require('path'),png=require('./png');
const sat=fs.readFileSync(P.join(__dirname,'../Logs/photos/sat.bgra'));
const samples=[];
for(const e of require('./data/osm.json').elements.filter(e=>e.tags?.natural==='coastline')){
 const p=e.geometry.map(g=>[(g.lon-49.8395)*111320*Math.cos(40.366*Math.PI/180),(g.lat-40.366)*111132]);
 for(let i=1;i<p.length;i++){
  const [x,y]=p[i-1],u=p[i][0]-x,v=p[i][1]-y,l=Math.hypot(u,v);
  for(let d=0;d<l;d+=12){
   const X=x+d*u/l,Z=y+d*v/l;
   if(X>-2500&&X<2200&&Z>-4850&&Z<1700)samples.push([X,Z,-v/l,u/l]);
  }
 }
}
function land(x,y){
 const i=4*(Math.round(y)*1250+Math.round(x));
 return Math.max(0,Math.min(1,(sat[i+2]+sat[i+1]-70)/105));
}
function score([a,b,s,r],off){
 let total=0;
 for(const [x,z,u,v] of samples){
  const px=a+s*x+r*z,py=b+r*x-s*z,dx=off*(u*s+v*r),dy=off*(u*r-v*s);
  total+=land(px+dx,py+dy)-land(px-dx,py-dy);
 }
 return total/samples.length;
}
let fit=[582,683,.1,.001];
for(const [step,n,off] of [[4,7,48],[2,3,33],[1,2,23],[.5,2,16],[.25,2,12]]){
 let top=-Infinity,next;
 for(let i=-n;i<=n;i++)for(let j=-n;j<=n;j++)for(let k=-2;k<=2;k++)for(let l=-2;l<=2;l++){
  const p=[fit[0]+i*step,fit[1]+j*step,fit[2]+k*step/4000,fit[3]+l*step/3000],q=score(p,off);
  if(q>top){top=q;next=p}
 }
 fit=next;console.log(off,fit,top);
}
const [a,b,s,r]=fit,img=Buffer.alloc(1250*1200*3);
for(let i=0;i<1250*1200;i++)for(let c=0;c<3;c++)img[i*3+c]=sat[i*4+2-c];
for(const [x,z] of samples){
 const i=3*(Math.round(b+r*x-s*z)*1250+Math.round(a+s*x+r*z));
 img[i]=255;img[i+1]=220;img[i+2]=0;
}
png.write(P.join(__dirname,'../Logs/coast.png'),1250,1200,img);
fs.writeFileSync(P.join(__dirname,'data/photos/registration.json'),JSON.stringify({a,b,s,r}));
