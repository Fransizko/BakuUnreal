// Bayil-specific buildings. Keep their original polygons and courtyard holes.
// Key = OSM building or relation. Value = the POI whose label belongs here.
const schools=new Map([[10103602,3409596088],[370707120,3409596089],[370705374,9913353939],
 [249236498,3409596086],[249236477,0],[965446858,9896110904],[359125833,3639014637],
 [211869507,3639014638],[1080836852,4396755792]]);
const shops=new Set([730282816,730282817]);
const station=730282852;
const anchors=new Map([...schools,[station,3330724039]].filter(x=>x[1]).map(([id,p])=>['n'+p,id]));
const fronts=[],facades=[],street=[];
const edges={152945887:[0,1,3,5],152945823:[25,27,1],1079608216:[8,7]};
function streetFaces({q,id,YR,rec,boxAt,M},top){
 if(!edges[id])return;
 const r=q.o;
 rec.photoEdges=edges[id].map(i=>r[i]);
 // Looking at the street, left is east. Polygon 1079608216 runs in reverse.
 function add(number,a,b){
  const dx=b[0]-a[0],dz=b[1]-a[1],w=Math.hypot(dx,dz),n=[-dz/w,dx/w],d=[dx/w,dz/w];
  const ground=p=>YR(p[0]+n[0]*.7,p[1]+n[1]*.7);
  const y0=ground(a)-.09,y1=ground(b)-.09;
  street.push({number,x:a[0],z:a[1],endX:b[0],endZ:b[1],y0,y1,top,
    ...(number===2?{passageWidth}: {})});
  console.log('Street front',number,...[...a,...b,y0,y1,top].map(v=>v.toFixed(2)));
  if([2,5].includes(number)){
   const h=(y0+y1)/2;
   for(let k=0;k<5;k++)boxAt(M.sandstone,a,d,n,w*.413,w*.587,.14,2.25-k*.4,h-.6,h+.145*(k+1))
  }
 }
 if(id===152945887){add(1,r[0],r[2]);add(2,...atriumEnds(r));add(3,r[5],r[6])}
 if(id===152945823){add(4,r[25],r[26]);add(5,r[27],r[0]);add(6,r[1],r[2])}
 if(id===1079608216){
  const p=t=>r[9].map((v,k)=>v+(r[8][k]-v)*t);
  add(7,p(0),p(.439));add(8,p(.439),p(.648));add(9,p(.648),p(1));add(10,r[8],r[7]);
 }
}
// Separate the recessed centre from the two wings, including the roof and collision mesh.
const passageWidth=1.65;
function atriumEnds(r){
 const d=r[4].map((v,i)=>v-r[3][i]),w=Math.hypot(...d);
 if(w<36||w>39)throw Error('Check Yeni Seher footprint');
 const shift=(p,s)=>p.map((v,i)=>v+s*d[i]/w);
 const a=shift(r[3],passageWidth),b=shift(r[4],-passageWidth);
 const back=p=>p.map((v,i)=>v+16.1*(i?-d[0]:d[1])/w);
 return [a,b,back(b),back(a)];
}
function wings(r){
 return [[...r.slice(0,4),...r.slice(19)],atriumEnds(r),r.slice(4,17)].map(o=>({o,h:[]}));
}
// Include short returns and inner rings, but leave the ten street elevations alone.
function courtyard({id,q,area,lo},base,top,door){
 [q.o,...q.h].forEach((ring,index)=>{
  const sign=Math.sign(area(ring))*(index?-1:1);
  if(id===152945887&&!index){
   ring=ring.slice();
   const [,,east,west]=atriumEnds(ring);
   ring[17]=east;ring[18]=west;
  }
  ring.forEach((a,i)=>{
   if(id===152945887&&(i===16||i===18))return;
   if(!index&&edges[id]?.includes(i))return;
   const b=ring[(i+1)%ring.length],width=Math.hypot(b[0]-a[0],b[1]-a[1]);
   if(width<.35)return;
   // StreetFront takes the right-hand endpoint first, facing the viewer.
   const start=sign>0?b:a,end=sign>0?a:b;
   facades.push({name:id+'_'+(index?'inner'+index+'_':'')+i,x:start[0],z:start[1],endX:end[0],endZ:end[1],
     base,top,low:lo,door:door?.a===a&&width>6});
  });
 });
}
const stats={schools:[],market:[],five:[],police:[],balconies:0};
function draw(k){
 const {q,id,t,hi,lo,YR,rec,M,solid,entry,boxAt,cornice,area,onRoad,wall,roofbits,cx,cz,A,f}=k;
 if(id===1079608216){
  const floor=YR(...q.o[9]),top=floor+16;
  solid(q,M.bayilStone,lo-1.3,top);
  courtyard(k,floor,top,null);
  solid(q,M.metal,top,top+2.95);
  streetFaces(k,top+2.95);return true
 }
 const school=schools.has(id),police=id===station,market=shops.has(id);
 const five=!school&&+t['building:levels']===5&&['yes','apartments','residential'].includes(t.building)
   &&cz>-3450&&cz<-1350&&cx>-1110&&cx<390&&A>105;
 if(!school&&!police&&!market&&!five)return false;
 const type=school?'schools':police?'police':market?'market':'five';
 stats[type].push(id);
 if(police){
  // Road-facing edge of the mapped government building. Three-storey glazed stair hall
  // and recessed joint to the lower wing, as seen in the daytime street photograph.
  const r=q.o;
  let pair;
  for(let i=0;i<r.length;i++){
   const a=r[i],b=r[(i+1)%r.length],e=[a,b].sort((a,b)=>a[0]-b[0]);
   if(e[1][0]-e[0][0]>10&&(!pair||a[1]+b[1]<pair[0][1]+pair[1][1]))pair=e;
  }
  const [a,b]=pair,L=Math.hypot(b[0]-a[0],b[1]-a[1]),d=[(b[0]-a[0])/L,(b[1]-a[1])/L],n=[d[1],-d[0]];
  const y=YR(...a)+.25,B=(m,u,v,w,z,h,k)=>boxAt(m,a,d,n,L*u,L*v,w,z,y+h,y+k);
  solid(q,M.white,lo-1, y+6.65);
  B(M.metal,0,.37,-12,.42,lo-y-.85,11.6);
  B(M.bayilTrim,.37,.54,-8,.05,0,7.85);
  B(M.aquaticSilver,.54,1,-10,1,2.45,8.55);
  const panes=(x1,x2,z,h,k,cols,rows)=>{
   B(M.bayilBronze,x1,x2,z,z+.05,h,k);
   for(let i=0;i<=cols;i++){
    const u=x1+(x2-x1)*i/cols;
    B(M.aquaticSilver,u-.002,u+.002,z+.05,z+.12,h,k)
   }
   for(let i=0;i<=rows;i++){
    const v=h+(k-h)*i/rows;B(M.bayilTrim,x1,x2,z+.055,z+.14,v-.04,v+.04)
   }
  };
  panes(.04,.33,.43,.45,10.2,6,3);panes(.397,.51,.06,3.6,6.3,2,2);
  panes(.58,.994,1.01,3.8,6.95,6,1);
  B(M.aquaticGlass,.38,.53,.1,.2,.05,2.8);
  B(M.white,.36,.55,.1,1.55,2.82,3);
  for(let i=0;i<=80;i++){
   const u=i/80;if(u>.39&&u<.56)continue;
   B(M.metal,u-.0014,u+.0014,3.8,3.86,-.35,1.85)
  }
  for(const [u,v] of [[0,.39],[.56,1]]){
   B(M.white,u,v,3.75,3.92,-.6,.32);B(M.metal,u,v,3.76,3.91,1.72,1.79)
  }
  const mid=a.map((x,i)=>x+d[i]*L*.5);
  fronts.push({name:'node/3330724039',x:mid[0],z:mid[1],y,heading:Math.atan2(n[0],n[1])*180/Math.PI});
  rec.doorY=y;rec.dyp=true;return true
 }
 const levels=+t['building:levels']||1,step=school?3.65:market?4.1:police?4:3.2;
 const e=entry(q.o);
 // On the hillside tie the entrance to the sidewalk, not the highest rear corner.
 const pavement=e?YR(e.m[0]+e.n[0]*1.65,e.m[1]+e.n[1]*1.65):hi;
 const base=Math.max(pavement+.41,hi-step*.72),top=base+levels*step;
 rec.doorY=base;
 if(e&&school)console.log('School entrance',id,base-pavement,hi-lo);
 const m=school?M.school:market?M.shop:police?M.school:id%2?M.facadeD:M.facadeB;
 const ulubey=five&&cz<-3060&&cz>-3350&&cx>-890&&cx<-535;
 const blocks=id===152945887?wings(q.o):[q];
 for(const block of blocks){
  solid(block,M.sandstone,lo-1.35,base);
  solid(block,ulubey?M.bayilStone:m,base,top);cornice(block.o,top+.27);
  if(ulubey)solid(block,M.metal,top,top+2.95);
  else if(!market)roofbits(block.o,cx,cz,A,top+.28,f,m);
 }
 if(school&&levels>1){
  // Projecting stone string courses follow the actual outline, even on the courtyard wings.
  for(let i=0;i<q.o.length;i++){
   const a=q.o[i],b=q.o[(i+1)%q.o.length],length=Math.hypot(a[0]-b[0],a[1]-b[1]);
   if(length<2.3)continue;
   const d=[(b[0]-a[0])/length,(b[1]-a[1])/length],s=Math.sign(area(q.o)),n=[s*d[1],-s*d[0]];
   for(let k=1;k<levels;k++){
    const h=base+k*step;
    boxAt(M.cornice,a,d,n,0,length,-.02,.13,h-.13,h+.02)
   }
  }
 }
 // Additional entrance on the west wing opposite Bayil Park. Keep the east entrance.
 streetFaces(k,top+2.95);
 const entrances=e&&rec.photoEdges?.includes(e.a)?[]:[e];
 if(id===10103602){
  const r=q.o,s=Math.sign(area(r));
  const side=r.map((a,i)=>{
   const b=r[(i+1)%r.length],L=Math.hypot(b[0]-a[0],b[1]-a[1]),d=b.map((x,j)=>(x-a[j])/L);
   return {m:a.map((x,j)=>(x+b[j])/2),L,d,n:[s*d[1],-s*d[0]]}
  }).filter(k=>k.n[0]<-.8&&k.L>12).sort((a,b)=>a.m[0]-b.m[0])[0];
  if(!side)throw Error('Missing park side of school 49');
  entrances.push(side);
 }
 for(const door of entrances)if(door&&door.L>6){
  const e=door,secondary=door===entrances[1];
  const base=secondary?YR(e.m[0]+e.n[0]*2,e.m[1]+e.n[1]*2)+.38:rec.doorY;
  const key=secondary?'local/49park':anchors.get('n'+schools.get(id))?'node/'+schools.get(id):police?'node/3330724039':id===730282816?'local/bayil-market':null;
  if(key)fronts.push({name:key,x:e.m[0],z:e.m[1],y:base,heading:Math.atan2(e.n[0],e.n[1])*180/Math.PI});
  const {m:mid,d,n,L}=e,B=(mat,u,v,w,x,y,z)=>boxAt(mat,mid,d,n,u,v,w,x,base+y,base+z);
  const span=Math.min(L*.39,market?8:3.25);
  let depth=market?2.15:school?2.35:1.45;
  for(let u=-span;u<=span;u+=.65)for(let j=.35;j<depth;j+=.32)
   if(onRoad(mid[0]+d[0]*u+n[0]*j,mid[1]+d[1]*u+n[1]*j))depth=Math.max(.12,j-.28);
  if(!market){
   B(M.glass,-1.38,1.38,.015,.10,0,2.62);
   for(const u of [-1.4,0,1.4])B(M.metal,u-.055,u+.055,.1,.17,0,2.66);
   B(M.cornice,-1.5,1.5,.1,.19,2.62,2.8);
  }
  if(depth>.7){
   const bottom=YR(mid[0]+n[0]*depth,mid[1]+n[1]*depth)-base;
   const steps=Math.max(2,Math.ceil(-bottom/.16));
   for(let j=0;j<steps;j++){
    const out=depth-j*depth/steps;
    B(M.sandstone,-span,span,out-depth/steps,out,lo-base-.45,.04+bottom*(steps-j-1)/steps);
   }
   B(market?M.roofRed:M.cornice,-span,span,.02,depth,2.95,3.17);
   for(const u of [-span+.16,span-.16])B(market?M.metal:M.white,u-.10,u+.10,depth-.29,depth-.07,-.12,2.97);
   if(market)for(let j=0;j<24;j++)B(j%2?M.white:M.roofRed,-span+j*span/12,-span+(j+1)*span/12,depth-.06,depth+.05,2.63,3.18);
  }
 }
 if(ulubey){
  courtyard(k,base,top,entrances[0]);
  for(const {o} of blocks)for(const a of o){
   const i=o.indexOf(a),b=o[(i+1)%o.length],L=Math.hypot(b[0]-a[0],b[1]-a[1]);
   if(L<.35||edges[id]?.includes(q.o.indexOf(a))||(id===152945887&&o.length===4&&i===0))continue;
   const d=[(b[0]-a[0])/L,(b[1]-a[1])/L],sign=Math.sign(area(o));
   boxAt(M.bayilTrim,a,d,[d[1]*sign,-d[0]*sign],0,L,0,.22,top+2.83,top+2.95);
  }
  return true;
 }
 if(!five)return true;
 const r=q.o,s=area(r)>0?1:-1;
 for(let i=0;i<r.length;i++){
  const a=r[i],b=r[(i+1)%r.length],L=Math.hypot(a[0]-b[0],a[1]-b[1]);
  if(L<12)continue;
  const d=[(b[0]-a[0])/L,(b[1]-a[1])/L],n=[d[1]*s,-d[0]*s],count=Math.round(L/3.2);
  for(let j=1;j<count-1;j+=3){
   const u=(j+.5)*L/count;
   if(onRoad(a[0]+d[0]*u+n[0]*1.45,a[1]+d[1]*u+n[1]*1.45))continue;
   for(let h=1;h<levels;h++){
    const y=base+h*step;
    boxAt(M.concrete,a,d,n,u-1.45,u+1.45,-.02,1.03,y-.13,y+.04);
    const pt=(w,v)=>[a[0]+d[0]*(u+w)+n[0]*v,a[1]+d[1]*(u+w)+n[1]*v];
    const rail=[pt(-1.4,0),pt(-1.4,1),pt(1.4,1),pt(1.4,0)];
    wall((id+h+j)%5===0?M.glass:M.railing,rail,y+.04,y+1.05,1);
    stats.balconies++;
   }
  }
 }
 return true
}
// The park geometry and both walking paths are from OSM. Street furniture is illustrative.
function park({osm,line,inside,polys,X,Z,YR,onRoad,clsAt,props,trees,boxAt,M}){
 const polygon=polys(osm.find(e=>e.id===249204940))[0].o;
 const paths=[249236505,1082421381].map(id=>line(osm.find(e=>e.id===id).geometry));
 const landmark=osm.find(e=>e.id===3409596056),p=[X(landmark.lon),Z(landmark.lat)];
 // Monument and fountain are built by streetModels.
 const dist=(p,a,b)=>Math.hypot(p[0]-a,p[1]-b);
 const allowed=(x,z)=>inside(polygon,x,z)&&!onRoad(x,z)&&clsAt(x,z)!==7&&dist(p,x,z)>4;
 for(const path of paths)for(let i=1;i<path.length;i++){
  const a=path[i-1],b=path[i],L=dist(b,...a),d=[(b[0]-a[0])/L,(b[1]-a[1])/L],n=[d[1],-d[0]];
  for(let j=9;j<L-4;j+=16)for(const side of [-1,1]){
   const at=w=>a.map((v,k)=>v+j*d[k]+side*w*n[k]);
   const [x,z]=at(5.6);
   if(allowed(x,z)&&trees.every(q=>dist(q,x,z)>3.8))props.push([0,x,YR(x,z)-.05,z,.97,j]);
   const c=at(2.55),h=YR(...c);if(!allowed(...c))continue;
   if(side===1)props.push([4,c[0],h,c[1],.72,Math.atan2(-n[0],-n[1])]);
   else{
    const bench=(m,u,v,w,e,l,r)=>boxAt(m,c,d,n,u,v,w,e,h+l,h+r);
    for(const k of [-.76,.76])bench(M.metal,k-.06,k+.06,-.24,.24,-.25,.45);
    bench(M.trunk,-1,1,-.27,.27,.45,.54);bench(M.trunk,-1,1,-.28,-.19,.62,.96)
   }
  }
 }
}
module.exports={street,facades,draw,anchors,stats,fronts,park};
