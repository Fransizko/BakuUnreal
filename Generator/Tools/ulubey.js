// Mesh details around the Aquatic Palace. Court perimeters and park boundaries from OSM.
module.exports=({osm,line,polys,inside,props,trees,onRoad,clsAt,YR,boxAt,M,chunk,vert,quad,tri,UP,ribbon,bar,hash})=>{
 const ring=id=>polys(osm.find(e=>e.id===id))[0].o;
 const green=[358732509,370696244,1078885901,1079608208].map(ring);
 const pitches=[1078885902,1078885903].map(ring);
 const clear=(x,z)=>!onRoad(x,z)&&![7,6].includes(clsAt(x,z))&&!pitches.some(r=>inside(r,x,z));
 const insidePark=p=>green.some(r=>inside(r,...p));
 // Playground between the pitches. Equipment layout is approximate.
 const centre=[-764,-3441],d=[.944,-.33],n=[.33,.944];
 const local=(u,v)=>centre.map((x,i)=>x+d[i]*u+n[i]*v);
 const inPlay=([x,z])=>Math.abs((x+764)*d[0]+(z+3441)*d[1])<10&&Math.abs((x+764)*n[0]+(z+3441)*n[1])<13;
 // No trunks or parked street furniture on the playing areas.
 for(const list of [trees,props])for(let i=list.length-1;i>=0;i--){
  const p=list===trees?list[i]:[list[i][1],list[i][3]];
  if(inPlay(p)||pitches.some(r=>inside(r,...p)))list.splice(i,1)
 }
 function bed(a,b,c,d){
  const m=chunk(M.ulubeyGrass,...a),v=p=>vert(m,[p[0],YR(...p)+.042,p[1]],UP,[0,0]);
  quad(m,v(a),v(b),v(c),v(d))
 }
 // Follow the local elevation and leave the promenade paths exposed.
 for(const r of green){
  const xs=r.map(p=>p[0]),zs=r.map(p=>p[1]),right=Math.max(...xs),top=Math.max(...zs);
  for(let x=Math.min(...xs);x<right;x+=2)for(let z=Math.min(...zs);z<top;z+=2){
   if(!inside(r,x,z)||!clear(x,z))continue;
   bed([x-1,z-1],[x+1,z-1],[x+1,z+1],[x-1,z+1])
  }
 }
 function court(r,soccer){
  const o=r.reduce((s,p)=>[s[0]+p[0]/r.length,s[1]+p[1]/r.length],[0,0]);
  const a=r[0],b=r[1],c=r[2],dx=b[0]-a[0],dz=b[1]-a[1],D=Math.hypot(dx,dz),d=[dx/D,dz/D],n=[-d[1],d[0]];
  const L=D/2,W=Math.hypot(c[0]-b[0],c[1]-b[1])/2;
  const at=(u,v)=>[o[0]+u*d[0]+v*n[0],o[1]+u*d[1]+v*n[1]];
  const y=Math.max(...r.map(p=>YR(...p)),YR(...o))+.09;
  const box=(m,x1,x2,z1,z2,h1,h2)=>boxAt(m,o,d,n,x1,x2,z1,z2,y+h1,y+h2);
  const patch=(m,list,h)=>{const k=chunk(m,...o);quad(k,...list.map(([x,z])=>{const p=at(x,z);return vert(k,[p[0],y+h,p[1]],UP,[x,z])}))};
  const stroke=(a,b,c,e,width=.105,h=.02)=>{
   const s=width*.5/Math.hypot(c-a,e-b),x=(b-e)*s,z=(c-a)*s;
   patch(M.marking,[[a+x,b+z],[c+x,e+z],[c-x,e-z],[a-x,b-z]],h)
  };
  const circle=(x,z,r,h=.022)=>{for(let j=0;j<40;j++){const a=j*Math.PI/20,b=(j+1)*Math.PI/20;stroke(x+r*Math.cos(a),z+r*Math.sin(a),x+r*Math.cos(b),z+r*Math.sin(b),.115,h)}};
  const rect=(x,z,l,w)=>{for(const s of [-1,1]){stroke(x-l,z+s*w,x+l,z+s*w);stroke(x+s*l,z-w,x+s*l,z+w)}};
  box(M.concrete,-L,L,-W,W,-4,-.025);
  patch(soccer?M.ulubeyTurf:M.ulubeyCourt,[[-L,-W],[L,-W],[L,W],[-L,W]],0);
  for(const s of [-1,1]){
   const h=soccer?4:2.6;
   for(let j=0;j<=12;j++){
    const x=L*(j/6-1),z=W*(j/6-1);
    box(M.metal,x-.045,x+.045,s*W-.045,s*W+.045,0,h);
    if(j>0&&j<12)box(M.metal,s*L-.045,s*L+.045,z-.045,z+.045,0,h)
   }
   for(const t of [.7,h]){
    box(M.metal,-L,L,s*W-.035,s*W+.035,t,t+.05);
    for(const q of [-1,1])box(M.metal,s*L-.035,s*L+.035,Math.min(q*1.5,q*W),Math.max(q*1.5,q*W),t,t+.05)
   }
  }
  if(soccer){
   rect(0,0,L-1,W-.75);circle(0,0,3);stroke(-L+1,0,L-1,0);
   for(const s of [-1,1]){
    const z=s*(W-.75);
    rect(0,z-s*2,4.5,2);
    for(const i of [-1.65,1.65])box(M.white,i-.065,i+.065,z-.06,z+.06,0,2.15);
    box(M.white,-1.72,1.72,z-.07,z+.07,2.15,2.28)
   }
  }else for(const x of [-L*.47,L*.47])for(const z of [-W*.47,W*.47]){
   const l=L*.415,w=W*.385;
   rect(x,z,l,w);circle(x,z,1.64);stroke(x,z-w,x,z+w);
   for(const s of [-1,1]){
    const base=x+s*l;
    rect(base-s*2.2,z,2.2,2.05);circle(base-s*4.4,z,1.55);
    box(M.metal,base-.09,base+.09,z-.09,z+.09,0,3.68);
    box(M.white,base-s*.55-.05,base-s*.55+.05,z-.91,z+.91,2.96,4.02);
    circle(base-s*.85,z,.28,3.06)
   }
  }
  console.log('Bayil court',soccer,o,L,W,y)
 }
 court(pitches[0],true);court(pitches[1],false);
 // Planting follows actual paths, without placing trees on crossings or building plots.
 const planted=trees.filter(([x,z])=>x>-900&&x<-200&&z>-3700&&z<-3050);
 const add=(p,k,scale)=>{if(inPlay(p)||!insidePark(p)||!clear(...p)||planted.some(q=>Math.hypot(p[0]-q[0],p[1]-q[1])<4))return;
  planted.push(p);props.push([k,p[0],YR(...p)-.03,p[1],scale,hash(Math.floor(p[0]*91))*6.28])};
 for(const e of osm){
  if(!e.geometry||e.tags?.highway!=='footway')continue;
  const pts=line(e.geometry);
  for(let i=1;i<pts.length;i++){
   const a=pts[i-1],b=pts[i];if(a[0]<-900||a[0]>-200||a[1]<-3700||a[1]>-3050)continue;
   const dx=b[0]-a[0],dz=b[1]-a[1],l=Math.hypot(dx,dz);
   for(let j=5;j<l;j+=10)for(const side of [-1,1]){
    const p=[a[0]+(dx*j+dz*side*4.4)/l,a[1]+(dz*j-dx*side*4.4)/l];
    add(p,side>0&&j%30===5?4:hash(j+e.id)>.5?1:0,.72)
   }
  }
 }
 for(const r of green.slice(1)){
  const p=r.reduce((a,b)=>a.map((x,i)=>x+b[i]/r.length),[0,0]);
  for(let i=0;i<r.length;i++){
   const a=r[i],b=r[(i+1)%r.length],l=Math.hypot(a[0]-b[0],a[1]-b[1]);
   for(let j=2;j<l;j+=8)add(a.map((x,k)=>.84*(x+(b[k]-x)*j/l)+.16*p[k]),j%16===2?0:1,.86)
  }
 }
 for(const [a,b] of [[[-768,-3253],[-702,-3230]],[[-604,-3195],[-612,-3223]],[[-822,-3481],local(9,-15)],[local(9,-15),local(9,15)],[local(9,15),[-730,-3383]]])ribbon([a,b],2.3,.13,M.paving);
 // Rubber pads, two swings, climbing tower with ladder, slide and park benches.
 for(const v of [-6,6]){
  const p=local(0,v),y=YR(...p)+.16;
  const B=(m,a,b,c,e,f,g)=>boxAt(m,p,d,n,a,b,c,e,y+f,y+g);
  B(v<0?M.ulubeyCourt:M.ulubeyTurf,-6,6,-4,4,-1,0);
  if(v<0){
   for(const x of [-3,3])B(M.yellow,x-.085,x+.085,-.09,.09,0,2.68);
   B(M.yellow,-3.12,3.12,-.1,.1,2.65,2.81);
   for(const x of [-1.4,1.4]){
    for(const t of [x-.43,x+.43])B(M.metal,t-.022,t+.022,-.022,.022,.53,2.67);
    B(M.aquaticGlass,x-.51,x+.51,-.23,.23,.43,.56)
   }
  }else{
   for(const x of [-2,-.45])for(const z of [-.8,.8])B(M.yellow,x-.065,x+.065,z-.065,z+.065,0,2.95);
   B(M.trunk,-2.1,-.35,-.88,.88,1.25,1.39);B(M.roofRed,-2.26,-.21,-1,1,2.9,3.08);
   for(const z of [-.8,.8])B(M.metal,-2,-.45,z-.055,z+.055,1.95,2.05);
   for(let i=1;i<6;i++)B(M.metal,-2.12,-2,-.75,.75,i*.22,i*.22+.06);
   for(let i=0;i<36;i++){
    const x=-.35+i*.1,h=1.36-1.18*i/35;
    B(M.yellow,x,x+.101,-.56,.56,h-.12,h);
    for(const z of [-.56,.56])B(M.ulubeyCourt,x,x+.101,z-.05,z+.05,h-.13,h+.15)
   }
  }
  for(const side of [-1,1]){
   const x=side*7.6,h=YR(...local(x,v))-y;
   for(const z of [-.85,.85])B(M.metal,x-.14,x+.14,z-.06,z+.06,h-.25,h+.49);
   B(M.trunk,x-.26,x+.26,-1,1,h+.46,h+.55);
   B(M.trunk,x+side*.24-.045,x+side*.24+.045,-1,1,h+.58,h+.96)
  }
 }
 ribbon([local(-10,0),local(11,0)],2.5,.14,M.paving);
 ribbon([local(-9,-13),local(-9,13)],2,.14,M.paving);
 console.log('Bayil park props',planted.length)
}
