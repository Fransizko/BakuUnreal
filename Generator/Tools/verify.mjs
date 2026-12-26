import fs from 'node:fs';
import assert from 'node:assert/strict';
import {overlay} from './ortho.js';
const pixels=new Uint8Array(12);
const tile={w:2,h:2,c:3,d:Uint8Array.from({length:12},(_,i)=>i+1)};
overlay(pixels,2,[0,0,2,2],tile,[0,0,2,2]);
assert.deepEqual(pixels,tile.d);
pixels.fill(0);
overlay(pixels,2,[0,0,2,2],tile,[1,1,3,3]);
assert.deepEqual(Array.from(pixels),[0,0,0,7,8,9,0,0,0,0,0,0]);
const resource=f=>new URL('../Assets/Baku/Resources/'+f,import.meta.url);
const skyID=fs.readFileSync(resource('Textures/bakuSkySat.jpg.meta'),'utf8').match(/guid: (\w+)/)[1];
assert(fs.readFileSync(resource('Materials/ground.mat'),'utf8').split('_SkySat:')[1].split('m_Scale:')[0].includes(skyID));
assert(fs.readFileSync(resource('Textures/bakuSkySat.jpg')).equals(fs.readFileSync(new URL('data/photos/sky.jpg',import.meta.url))));
const json=url=>JSON.parse(fs.readFileSync(url));
const city=json(resource('cityinfo.json')),osm=json(new URL('data/osm.json',import.meta.url));
const ways=new Map(osm.elements.filter(e=>e.type==='way').map(e=>[e.id,e]));
const features=json(resource('mapNames.json')).items;
const source=new Map(osm.elements.map(e=>[e.type+'/'+e.id,e]));
assert.equal(new Set(features.map(p=>p.id)).size,features.length);
for(const p of features){
 const t=source.get(p.id)?.tags;
 assert(t && p.name===(t['name:az']||t.name||''));
 assert(p.x>=city.minX-.01&&p.x<=city.maxX+.01&&p.z>=city.minZ-.01&&p.z<=city.maxZ+.01);
}
console.log('Verified map names',features.filter(p=>p.name).length);
const segments=new Map();
const routes=new Set(city.edges.map(e=>[e.way,e.a,e.b].join('/')));
const ids=new Set();
let limits=0,surfaces=0;
for(const e of city.edges){
 const w=ways.get(e.way);
 assert(w&&city.nodes[e.a]&&city.nodes[e.b]&&e.a!==e.b);
 assert(e.directionLanes>=1&&e.directionLanes<=e.lanes&&e.w>0);
 if(!e.one)assert(routes.has([e.way,e.b,e.a].join('/')));
 if(w.tags.oneway==='yes')assert.equal(e.one,1);
 assert.equal(e.speedKmh,Number(w.tags.maxspeed)||0);
 assert.equal(e.surface,w.tags.surface||'');
 assert.equal(e.name,w.tags['name:az']||w.tags.name||'');
 if(!segments.has(w.id)){
  const geom=w.geometry.map(p=>[(p.lon-49.8395)*111320*Math.cos(40.366*Math.PI/180),(p.lat-40.366)*111132]);
  segments.set(w.id,geom);
 }
 const line=segments.get(w.id);
 const close=(p,n)=>Math.hypot(p[0]-n.x,p[1]-n.z)<.01;
 assert(line.some((p,i)=>i>0&&((close(line[i-1],city.nodes[e.a])&&close(p,city.nodes[e.b]))||
 (!e.one&&close(p,city.nodes[e.a])&&close(line[i-1],city.nodes[e.b])))),String(w.id));
 if(!ids.has(e.way)){
  if(e.speedKmh)limits++;
  if(e.surface)surfaces++;
  ids.add(e.way);
 }
}
// Independently enumerate the source segments in the drivable map interior.
const inBounds=([x,z])=>x>city.minX+15&&x<city.maxX-15&&z>city.minZ+15&&z<city.maxZ-15;
const actual=new Map();
for(const e of city.edges){
 const list=actual.get(e.way)||[];
 list.push(e);actual.set(e.way,list);
}
// The requested Azneft layout omits two mapped slip roads. Require a closed directed circle instead.
const omitted=new Set([172744180,353603377]);
for(const id of omitted){assert(ways.get(id)?.tags.highway.endsWith('_link'));assert(!actual.has(id))}
const arcIds=[167173312,514757734,514757731,926192526,1548441915,1548441916];
const arcs=arcIds.flatMap(id=>{assert(actual.get(id)?.length);return actual.get(id)});
const nextArc=new Map(arcs.map(e=>[e.a,e.b]));
assert.equal(nextArc.size,arcs.length);
let cursor=arcs[0].a;
const seenArc=new Set();
while(!seenArc.has(cursor)){assert(nextArc.has(cursor));seenArc.add(cursor);cursor=nextArc.get(cursor)}
assert.equal(cursor,arcs[0].a);assert.equal(seenArc.size,arcs.length);
console.log('Azneft directed ring',arcs.length);
let matched=0;
for(const w of ways.values()){
 if(omitted.has(w.id))continue;
 const t=w.tags;
 if(!t||t.area==='yes'||!/^((trunk|primary|secondary|tertiary)(_link)?|residential|living_street|unclassified)$/.test(t.highway))continue;
 if(t.tunnel&&!['no','building_passage'].includes(t.tunnel)&&!/primary|secondary|tertiary/.test(t.highway))continue;
 const points=[];
 for(const g of w.geometry||[]){
  const p=[(g.lon-49.8395)*111320*Math.cos(40.366*Math.PI/180),(g.lat-40.366)*111132],last=points.at(-1);
  if(!last||Math.hypot(last[0]-p[0],last[1]-p[1])>=.05)points.push(p);
 }
 if(t.oneway==='-1')points.reverse();
 const one=['yes','-1'].includes(t.oneway)||(t.junction==='roundabout'&&t.oneway!=='no');
 const list=actual.get(w.id)||[];
 const near=([x,z],i)=>Math.hypot(city.nodes[i].x-x,city.nodes[i].z-z)<.01;
 for(let i=1;i<points.length;i++){
  const a=points[i-1],b=points[i];
  if(!inBounds(a)||!inBounds(b))continue;
  for(const [p,q] of one?[[a,b]]:[[a,b],[b,a]]){
   const k=list.findIndex(e=>near(p,e.a)&&near(q,e.b));
   assert(k>=0,'Missing directed segment '+w.id+' at '+i);
   list.splice(k,1);matched++;
  }
 }
}
assert.equal(matched,city.edges.length);
console.log('Source directions matched',matched);
// The Bayil test window includes the waterfront and the residential hillside.
const district=city.edges.filter(e=>{
 const {x,z}=city.nodes[e.a];
 return x>-1150&&x<1100&&z>-3700&&z<-800;
});
const bayilWays=[...new Set(district.map(e=>e.way))].map(id=>ways.get(id));
assert(district.some(e=>e.way===153788778&&e.one&&e.name===ways.get(e.way).tags.name));
assert.deepEqual(city.street.map(s=>s.number).sort((a,b)=>a-b),[1,2,3,4,5,6,7,8,9,10]);
for(const s of city.street){
 assert(s.endX>s.x && s.top>Math.max(s.y0,s.y1)+15);
 assert(fs.statSync(resource('Facades/Yeni'+s.number+'.png')).size>0)
}
const fronts=new Map(city.bayilFronts.map(p=>[p.name,p]));
assert(fronts.get('local/49park').heading < -70 && fronts.get('node/3409596088').heading>0);
assert(new Set(city.facades.map(f=>f.name)).size===city.facades.length);
const yards=new Set(city.facades.map(f=>f.name.split('_')[0]));
assert(yards.size===15);
for(const f of city.facades){
 assert(Math.hypot(f.x-f.endX,f.z-f.endZ)>=.35);
 assert(Math.abs(f.top-f.base-16)<.01 && f.low<=f.base);
 assert(typeof f.door==='boolean');
}
console.log('Courtyard walls',city.facades.length,'buildings',yards.size);
for(const id of ['node/3409596088','node/3409596089','node/9913353939','node/3409596086','node/3330724039','node/9896110904','local/bayil-market']){
 const p=fronts.get(id);
 assert(p&&[p.x,p.y,p.z,p.heading].every(Number.isFinite),id);
 if(id.startsWith('node/')){
  const poi=features.find(f=>f.id===id);
  assert(poi&&Math.hypot(poi.x-p.x,poi.z-p.z)<75,id);
 }
}
for(const id of [355136732,249204041,732972138,152301644,249204940])assert(features.some(f=>f.id==='way/'+id),String(id));
console.log('Bayil window',district.length,'directions',bayilWays.length,'ways',bayilWays.filter(w=>w.tags.lanes).length,'with lane counts',bayilWays.filter(w=>w.tags.width).length,'with widths');
for(const s of city.signals)assert(city.edges[s.edge]&&Number.isFinite(s.back)&&s.back>=0);
for(const p of city.places)assert([p.x,p.y,p.z,p.heading].every(Number.isFinite));
console.log({ways:ids.size,limits,surfaces,edges:city.edges.length,signals:city.signals.length});
let data=fs.readFileSync(resource('cars.bytes')),offset=0;
const int=()=>data.readInt32LE((offset+=4)-4);
function str(){const n=int(),v=data.toString('utf8',offset,offset+n);offset+=(n+3)&~3;return v}
function floats(n){const v=new Float32Array(data.buffer,data.byteOffset+offset,n);offset+=4*n;assert(v.every(Number.isFinite));return v}
assert.equal(int(),0x52414342);assert.equal(int(),5);
for(let model=0;model<5;model++){
 const name=str(),palette=str(),[length,width,height,front,rear,radius,track,weight]=floats(8);
 assert('cdb'.includes(palette)&&length>width&&height>radius&&front>0&&rear<0&&weight>0&&track<width/2);
 for(const wheel of [false,true]){
  const count=int();assert(count>0);let good=0,bad=0,min=Infinity,max=-Infinity;
  for(let m=0;m<count;m++){
   const mat=str();assert(fs.existsSync(resource('Materials/'+mat+'.mat')),mat);
   const v=int(),n=int(),pos=floats(v*3),normal=floats(v*3);floats(v*2);
   for(let i=1;i<pos.length;i+=3){min=Math.min(min,pos[i]);max=Math.max(max,pos[i])}
   assert(n>0&&n%3===0);
   for(let i=0;i<n;i+=3){
    const a=3*int(),b=3*int(),c=3*int();
    for(const k of [a,b,c])assert(k>=0&&k<v*3);
    let dot=0;
    for(let d=0;d<3;d++){
     const x=(d+1)%3,y=(d+2)%3;
     dot+=((pos[b+x]-pos[a+x])*(pos[c+y]-pos[a+y])-(pos[b+y]-pos[a+y])*(pos[c+x]-pos[a+x]))*(normal[a+d]+normal[b+d]+normal[c+d]);
    }
    if(dot>0)good++;else if(dot<0)bad++;
   }
  }
  console.log(name,wheel?'wheel':'body',good,bad,min.toFixed(3),max.toFixed(3));
  assert(good>bad*5);
  if(wheel)assert(Math.abs(min+radius)<.04&&Math.abs(max-radius)<.04);
 }
}
assert.equal(offset,data.length);
data=fs.readFileSync(resource('city.bytes'));offset=0;
assert.equal(int(),0x554b4142);assert.equal(int(),2);
const photoNames=["qalaRibs","qalaBase","icherisheherWall","icherisheherSetts","nizami81","oldTownWalk","oldTownSetts","oldTownArch","oldTownDoor", "puppetFront", "governmentArch", "governmentWindows", "hiltonBlue", "museumWindows", "neftchilar", "museumEntrance", "museumFrieze", "museumPaving"];
const custom=["ulubeyTurf", "ulubeyCourt", "ulubeyGrass", "aquaticGlass", "aquaticSilver", "bayilBronze", "bayilStone", "bayilTrim", "flagStone", "flagDeck", "pane", "plasterYellow", "scalePave", "flowers", "mirror", "pool", "bulb", "trim", "govStone", "zinc", "blueGlass", "brickRed", "woodPanel"];const counts=new Uint32Array(photoNames.length+custom.length);
const chunks=int();
for(let i=0;i<chunks;i++){
 const mat=int(),v=int(),n=int();assert(mat>=0&&mat<47+counts.length&&n%3===0);
 if(mat>=47)counts[mat-47]+=n/3;
 floats(v*3);offset+=v*4;floats(v*2);
 const indices=v>65535?new Uint32Array(data.buffer,data.byteOffset+offset,n):new Uint16Array(data.buffer,data.byteOffset+offset,n);
 assert(indices.every(k=>k<v));offset+=(indices.byteLength+3)&~3;
}
assert.equal(offset,data.length);
// these photo facades were replaced by modelled buildings (Tools/sites.js) and must not appear any more
const replacedByModels=new Set(['puppetFront','governmentArch','governmentWindows','hiltonBlue']);
photoNames.forEach((name,i)=>{
 assert(replacedByModels.has(name)?!counts[i]:counts[i]>0,name);
 const mat=fs.readFileSync(resource('Materials/'+name+'.mat'),'utf8');
 for(const suffix of ['.png','_n.png']){
  const p=resource('Textures/'+name+suffix);
  assert(fs.statSync(p).size>0&&mat.includes(fs.readFileSync(new URL(p.href+'.meta'),'utf8').match(/guid: (\w+)/)[1]));
 }
 console.log(name,counts[i],'triangles');
});
custom.forEach((name,i)=>{assert(counts[i+photoNames.length]>0,name);assert(fs.existsSync(resource('Materials/'+name+'.mat')));});
console.log('Verified',chunks,'city meshes');
