// OSM outlines. Window modules, canopy dimensions and roof heights estimated from exterior views.
module.exports=({SITES:S,M,solid,boxAt,face,face4,byId,mark2,done,YR,metro,records,grow,norm,cross,sub,UP})=>{
 const mass=(r,m,l,h,deck=M.roof)=>solid({o:S.ccw(r),h:[]},m,l,h,false,deck);
 const mix=(a,b,t)=>a.map((x,i)=>x+(b[i]-x)*t);
 function beam(a,b,w,m=M.aquaticSilver){
  const v=norm(sub(b,a)),u=norm(cross(v,Math.abs(v[1])>.95?[1,0,0]:UP)),n=cross(v,u);
  const p=(c,i)=>c.map((x,k)=>x+w*((i%3?1:-1)*u[k]+(i<2?1:-1)*n[k])/2);
  for(let i=0;i<4;i++)face4(m,p(a,i),p(b,i),p(b,(i+1)%4),p(a,(i+1)%4),null,true)
 }
 function station(){
  mark2(3983639,(r,b,y,lo,q)=>{
   y=lo+.48;solid(q,M.concrete,lo-2,y+.18);
   solid(q,M.pane,y+.18,y+10.6);
   for(const h of [4.3,10.5])mass(grow(r,.55),M.aquaticSilver,y+h,y+h+1.16);
   S.each(r,(a,b,e)=>{
    if(e.L<8)return;
    const n=Math.round(e.L/6.1);
    for(let i=0;i<=n;i++)S.strip(M.govStone,a,e,i*e.L/n-.34,i*e.L/n+.34,-.18,.51,y+.16,y+10.55);
   });
   const tower=S.ccw(byId(249192721));
   done.push(249192721);
   const start=y+11.6,end=start+14*3.12;
   mass(tower,M.pane,start,end);
   S.each(tower,(a,b,e)=>{
    const n=Math.round(e.L/2.55);
    for(let j=0;j<=n;j++)S.strip(M.white,a,e,e.L*j/n-.19,e.L*j/n+.19,-.02,.36,start,end);
    for(let j=0;j<14;j++)S.strip(M.aquaticSilver,a,e,0,e.L,0,.21,start+j*3.12,start+j*3.12+.94);
   });
   mass(grow(tower,.32),M.white,end,end+1.55);
   Object.assign(records.at(-1),{signY:y+4.39,shop:true});
   console.log('Station base and roof',lo,y,end)
  })
 }
 function mall(){
  mark2(188605211,(r,b,y,lo)=>{
   y=lo+.55;records.at(-1).y=y;mass(r,M.flagDeck,lo-2,y+.2);
   mass(r,M.govStone,y+.2,y+24);
   // The long elevations have two-storey poster bays and a setback clerestory.
   S.each(r,(a,b,e)=>{
    if(e.L<7)return;
    const n=Math.max(1,Math.round(e.L/8)),w=e.L/n;
    const B=(m,l,h,f,g,v=.4,o=.01)=>S.strip(m,a,e,l,h,o,v,y+f,y+g);
    if(e.L<19){
     B(M.sandstone,0,e.L,.2,28,.9,-1.1);
     B(M.cornice,-.38,e.L+.38,27.8,28.65,1.32,-1.5);
     B(M.pane,1,e.L-1,.24,5,1.02);
     B(M.aquaticGlass,.5,e.L-.5,5,5.25,3.2);
     B(M.trim,2,e.L-2,7.6,23,1);
     B(M.white,2.4,e.L-2.4,8,22.6,1.06);
     // Raised dark numerals on the two faces of each corner sign.
     const unit=Math.min(.49,(e.L-5)/10),mid=e.L/2;
     for(const [digit,off] of [['1110101',-2.45],['1111111',2.45]]){
      const x=mid+off*unit;
      const seg=(u,v,h,k)=>B(M.pane,x+u*unit,x+v*unit,15+h*unit,15+k*unit,1.16,1.055);
      for(const k of [-3,0,3])seg(-1.72,1.72,k-.3,k+.3);
      if(digit==='1111111'){seg(-1.72,-1.12,0,3);seg(1.12,1.72,-3,0)}
      seg(-1.72,-1.12,-3,0);seg(1.12,1.72,0,3)
     }
     for(let j=1;j<6;j++)B(M.aquaticSilver,e.L*j/6-.07,e.L*j/6+.07,.23,4.95,1.12,1);
     for(const x of [1.4,e.L-1.4])B(M.metal,x-.09,x+.09,.2,5,2.95,2.77);
     return
    }
    for(let i=0;i<n;i++){
     const u=i*w;
     B(M.pane,u+.4,u+w-.4,.22,17,.14);
     B(M.cornice,u,u+.55,.21,18,.68);
     B(M.trim,u+.4,u+w-.4,5.1,5.48,.23);
     B(M.metal,u+w/2-.08,u+w/2+.08,.24,17,.22);
     B(M.pane,u+.65,u+w-.65,18.6,22.95,.16);
     B(M.cornice,u+w/2-.16,u+w/2+.16,18.5,23,.32)
    }
    B(M.cornice,0,e.L,17,17.8,.83);
    B(M.cornice,0,e.L,23.5,24.4,.97);
    if(e.L>50){
     B(M.aquaticSilver,e.L*.33,e.L*.67,24,24.55,3);
     for(let i=0;i<5;i++){const u=e.L*(.34+.08*i);B(M.govStone,u-.3,u+.3,17.65,24,2.7,2)}
    }
   });
   console.log('28 Mall',lo,y)
  })
 }
 function pyramid(){
  mark2(153520484,(r,b,y,lo)=>{
   // Middle survey vertices on the NW and SW sides lie on the eaves.
   const apex=[r.reduce((s,p)=>s+p[0],0)/r.length,y+12.8,r.reduce((s,p)=>s+p[1],0)/r.length];
   metro.push([apex[0],apex[2],48]);
   mass(r,M.sandstone,lo-2,y+.66);
   const P=p=>[p[0],y+.66,p[1]];
   S.each(r,(a,b,e)=>{
    const A=P(a),B=P(b),n=Math.round(e.L/2.8);
    face(M.aquaticGlass,A,B,apex,null,true,10);
    for(let i=0;i<n;i++)beam(mix(A,B,i/n),apex,i?.089:.19);
    for(let j=1;j<10;j++)beam(mix(A,apex,j/10),mix(B,apex,j/10),.115);
    if(e.n[0]>-.7||a[1]*.5+b[1]*.5< -18)return;
    const u=e.L*.57;
    const at=(x,z,h)=>[a[0]+e.d[0]*(x+u)+e.n[0]*z,y+h,a[1]+e.d[1]*(x+u)+e.n[1]*z];
    S.strip(M.pane,a,e,u-4,u+4,-.1,.25,y+.12,y+4.1);
    for(const x of [-4,-2,0,2,4])beam(at(x,.32,.1),at(x,.32,4.22),.16);
    for(const x of [-4,4])beam(at(x,4.3,-1),at(x,4.3,4.9),.27,M.metal);
    for(let i=-5;i<5;i++){
     const p=(x,z)=>at(x,z,4.3+.14*z+.23*Math.cos(x*.61));
     face4(M.aquaticSilver,p(i,-4),p(i+1,-4),p(i+1,5),p(i,5),null,true);
     beam(p(i,5),p(i+1,5),.18)
    }
   });
   console.log('Icherisheher apex',apex)
  })
 }
 return {station,mall,pyramid}
}
