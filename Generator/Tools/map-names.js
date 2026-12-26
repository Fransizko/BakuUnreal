// Each feature keeps its OSM type and id. Never invent a name for an unnamed park.
const fs=require('fs'),path=require('path');
function build(elements,{minX,minZ,maxX,maxZ}){
 const inside=([x,z])=>x>=minX&&x<=maxX&&z>=minZ&&z<=maxZ;
 const project=p=>[(p.lon-49.8395)*111320*Math.cos(40.366*Math.PI/180),(p.lat-40.366)*111132];
 const items=[];
 for(const e of elements){
  const t=e.tags||{},name=t['name:az']||t.name||'',park=['park','garden'].includes(t.leisure);
  if(!name&&!park)continue;
  const lines=(e.type==='node'?[[e]]:e.geometry?[e.geometry]:(e.members||[]).map(m=>m.geometry||[])).map(l=>l.map(project)).filter(l=>l.length);
  const points=lines.flat().filter(inside);if(!points.length)continue;
  const road=!!t.highway&&e.type==='way'&&t.area!=='yes';
  let p=points[0];
  if(road){
   let dist=[0];for(let j=1;j<points.length;j++)dist.push(dist[j-1]+Math.hypot(points[j][0]-points[j-1][0],points[j][1]-points[j-1][1]));
   const d=dist.at(-1)/2,k=dist.findIndex(a=>a>=d);
   if(k>0)p=points[k].map((a,i)=>a+(points[k-1][i]-a)*(dist[k]-d)/(dist[k]-dist[k-1]));
  }else if(points.length>2){
   // Choose an interior span, excluding courtyard holes and streets between polygons.
   const zs=points.map(q=>q[1]),lo=Math.min(...zs),hi=Math.max(...zs);
   let best=0;
   for(let j=0;j<21;j++){
    const v=(j+.5)/21,z=lo+(hi-lo)*v,xs=[];
    for(const line of lines)for(let i=1;i<line.length;i++){
     const [a,b]=line[i-1],[c,d]=line[i];
     if((b>z)!==(d>z))xs.push(a+(z-b)*(c-a)/(d-b));
    }
    xs.sort((x,y)=>x-y);
    for(let i=1;i<xs.length;i+=2){
     const a=Math.max(minX,xs[i-1]),b=Math.min(maxX,xs[i]),score=(b-a)*(1-Math.abs(.5-v));
     if(score>best){best=score;p=[(a+b)/2,z]}
    }
   }
  }
  const kind=park?1:road?2:t.historic||t.tourism||t.place?3:t.building?4:5;
  items.push({id:e.type+'/'+e.id,name,kind,x:+p[0].toFixed(2),z:+p[1].toFixed(2)});
 }
 items.sort((a,b)=>a.kind-b.kind||a.name.localeCompare(b.name,'az'));
 return {items};
}
module.exports=build;
if(require.main===module){
 const out=path.resolve(__dirname,'../Assets/Baku/Resources');
 const data=build(require('./data/osm.json').elements,require(path.join(out,'cityinfo.json')));
 fs.writeFileSync(path.join(out,'mapNames.json'),JSON.stringify(data));
 for(const kind of [1,2,3,4,5]){
  const a=data.items.filter(x=>x.kind===kind);
  console.log(kind,a.length,a.filter(x=>x.name).length,new Set(a.filter(x=>x.name).map(x=>x.name)).size)
 }
}
