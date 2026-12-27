// Generatorun seçdiyi iş sahələrini və indeksli tor ölçülərini birlikdə yoxlayır.
const fs=require('node:fs'),assert=require('node:assert/strict');
const zones=require('./urbanZones.json'),geo=require('../../Baku/Content/BakuData/geo.json');
const inside=(x,z)=>!(x>=-1800&&x<=1100&&z>=-4750&&z<=-950)&&zones.some(([u,v,a,b])=>((x-u)/a)**2+((z-v)/b)**2<1);
function rows(file){
 return fs.readFileSync('Baku/Source/Baku/'+file+'.inl','utf8').split(/\r?\n/).filter(l=>l.includes('{')).map(l=>l.split('{')[1].split('}')[0].split(',').map(Number));
}
assert.deepEqual(rows('UrbanZones'),zones);
const sites=require('../../Baku/Content/BakuData/mapNames.json').items.filter(s=>['Dağüstü Park','Flame Towers','Dəniz Mall','Park Bulvar'].includes(s.name));
const anchors=geo.metro.filter(m=>m.n!=='Xocəsən').concat(sites);
assert(sites.length>=4);
for(const a of anchors)assert(inside(a.x,a.z),a.n||a.name);
for(const a of geo.areas)if(['Bayıl','Mərdəkan','Buzovna','Zığ','Biləcəri','Əmircan','Sabunçu','Xocəsən','Balaxanı','Ramana','Bülbülə','Qobu','Lökbatan','Nardaran'].includes(a.n))assert(!inside(a.x,a.z),a.n);
const shops=rows('CoreShops'),panels=rows('UrbanGlazing'),props=rows('UrbanFurniture');
for(const [x,y,z,u,v,w] of shops)assert(inside(x,z)&&Number.isFinite(y)&&Math.abs(Math.hypot(u,v)-1)<.003&&w>2.9&&w<16);
for(const [k,x,z,y,X,Z,Y] of panels){
 const len=Math.hypot(X-x,Y-y,Z-z);
 assert(len>=.179&&len<42.01&&inside(x,z)&&k>=0&&k<3);
 assert((x<0&&Math.hypot(x+178,z+862)<125)||(x>0&&Math.hypot(x-882,z-536)<136));
}
for(const [k,m,x,y,z,a,b,c] of props)assert(k>=0&&k<3&&m>=0&&m<3&&Math.min(a,b,c)>0&&[x,y,z].every(Number.isFinite));
const roofs=rows('UrbanCoping');
for(const [x,z,y,X,Z,Y] of roofs)assert(inside(x,z)&&Math.abs(y-Y)<.006&&Math.hypot(X-x,Z-z)>=.48);
const data=fs.readFileSync('Baku/Content/BakuData/streetDetail.bin');
const cells=data.readUInt32LE(4);
let urban=0,faces=0,windows=0,curbs=0;
for(let i=8;i<8+cells*16;i+=16){
 const x=data.readInt32LE(i)*80+40,z=data.readInt32LE(i+4)*80+40;
 if(!inside(x,z))continue;
 urban++;
 const start=data.readUInt32LE(i+8),count=data.readUInt32LE(i+12);
 for(let j=0;j<count;j++){
  const type=data.readUInt16LE(start+j*20+18);
  if(type>=16)faces++;else if(!type)windows++;else curbs++;
 }
}
assert(urban>1000&&faces&&windows&&curbs);
console.log({urban,faces,windows,curbs,anchors:anchors.length,shops:shops.length,roofs:roofs.length,profiles:panels.length,parts:props.length});

