// Measurements in metres. Photos guide detailing; the surveyed address controls position.
// U runs to the viewer's right, V toward the viewer. Y is relative to pavement.
module.exports=function({M,boxAt,solid,face4,chunk,vert,quad,YR,signs,lathe,byId,mark2,SITES:S,inside,area,fill,osm,X,Z,polys,surface}){
 let wave=null;
 const labels=signs.filter(s=>s.kind==='detail');
 const local=(origin,n,y=YR(...origin))=>{
  const d=[-n[1],n[0]],p=(u,v)=>origin.map((x,i)=>x+d[i]*u+n[i]*v),P=(u,v,h)=>{const a=p(u,v);return[a[0],y+h,a[1]]};
  const B=(m,u,w,v,t,h,H)=>boxAt(m,origin,d,n,u-w/2,u+w/2,v,v+t,y+h,y+H);
  const F=(m,...a)=>face4(m,...a.map(q=>P(...q)),null,true);
  function sign(i,u,v,h,w,H){
   const s=labels[i],c=chunk(M.names3,...origin),V=(a,b)=>vert(c,P(u+(a-.5)*w,v+.025,h+b*H),[n[0],0,n[1]],[(s.x+4+a*(s.w-8))/4096,1-(s.y+61-b*58)/4096]);
   B(M.metal,u,w,v-.14,.14,h,h+H);quad(c,V(0,0),V(1,0),V(1,1),V(0,1))
  }
  function steps(u,v,w,h,count,run,rail=true){
   const ground=YR(...p(u,v+run*count))-y;
   const rise=(h-ground)/count;
   if(rise<.02)return;
   for(let j=0;j<count;j++)B(M.flagDeck,u,w,v+j*run,run+.008,ground-1,h-rise*j);
   if(rail)for(const s of [-1,1]){
    const x=u+s*(w/2-.08);
    for(let j=0;j<=count;j+=2)B(M.aquaticSilver,x,.048,v+j*run,.048,h-rise*j-.2,h-rise*j+.88);
    for(const z of [.32,.58,.89]){
     const a=h+z,b=ground+z;
     F(M.aquaticSilver,[x,v,a],[x,v+count*run,b],[x,v+count*run,b+.055],[x,v,a+.055])
    }
   }
  }
  function doors(u,v,w,h,H,k){
   B(M.pane,u,w,v-.25,.25,h,h+H);
   for(let j=0;j<=k;j++)B(M.aquaticSilver,u+w*(j/k-.5),.072,v,.08,h,h+H);
   for(let a of [h+.05,h+H*.79,h+H-.08])B(M.metal,u,w,v,.07,a,a+.075);
   for(let a of [-.14,.14])B(M.aquaticSilver,u+a,.038,v+.09,.045,h+.78,h+1.39)
  }
  return {B,p,P,F,sign,steps,doors,d,n,y}
 };
 function shops(){
  // Yandex 162A / 164A street photographs. Bayil faces ESE along Neftchi Gurban.
  const n=[.9368,.3499],a=[-123.25642,-2302.14383],pt=t=>[a[0]+t*.3499,a[1]-t*.9368];
  {
   const origin=pt(44.37),{B,F,p,sign,steps,doors,y}=local(origin,n,YR(...pt(44.37))+.015);
   const stone=M.bayilBronze;
   B(stone,1.3,14.4,-.14,.53,-.58,4.52);
   B(M.bayilTrim,1.3,14.46,.39,.09,1.16,1.36);
   for(let j=0;j<13;j++){
    const u=-5.4+j*1.12;
    B(M.metal,u,.024,.4,.05,1.34,4.25)
   }
   for(const u of [-3.45,3.44,6.65]){
    B(M.bayilTrim,u,1.68,.4,.11,1.34,4.21);
    B(M.pane,u,1.36,.5,.055,2.52,4.03);
    B(M.aquaticSilver,u,1.34,.555,.06,3.59,3.68);
    B(M.metal,u,1.04,.42,.07,.19,1.02);
    for(let j=-3;j<=3;j++)B(M.bayilTrim,u+.13*j,.028,.5,.04,.18,1.03)
   }
   for(const x of [-1.46,1.46,-5.7,8.36])B(stone,x,.34,.38,.27,1.24,4.43);
   doors(0,.64,1.86,1.32,2.79,2);
   B(stone,0,3.25,.25,1.55,-.25,1.32);
   steps(0,1.8,3.22,1.32,8,.316);
   B(stone,1.33,14.6,.38,.53,4.21,4.63);
   B(stone,0,3.63,.32,1.45,4.19,4.49);
   sign(0,0,1.78,4.26,3.55,.93);
   for(let i=0;i<32;i++)B(M.bulb,-5.6+i*.44,.054,.87,.058,4.08,4.2);
   for(const u of [3.23,6.71]){
    B(M.aquaticSilver,u,.85,.52,.33,.23,.87);
    B(M.metal,u-.1,.49,.86,.04,.31,.78)
   }
   B(M.flagDeck,5.55,7.35,.67,1.35,-.65,.12);
   for(let i=0;i<7;i++)B(M.hedge,2.32+i*.96,.58,1.06,.53,.1,.56);
   console.log('Bublik entrance',origin,y)
  }
  {
   const back=pt(71.3),origin=[back[0]+n[0]*5.85,back[1]+n[1]*5.85];
   const {B,F,p,sign,steps,doors,y}=local(origin,n);
   B(M.bayilStone,0,6.54,-5.81,5.73,-1.7,3.63);
   B(M.flagDeck,0,6.66,-5.88,6.21,-1.71,.41);
   B(M.metal,0,6.7,-5.86,6.16,3.54,3.78);
   doors(-.12,.15,2.05,.42,2.34,2);
   doors(-2.16,.19,1.89,.025,2.68,3);
   steps(-.11,.34,2.28,.42,3,.32,false);
   B(M.pane,2.01,2.04,-.05,.15,.45,2.64);
   B(M.aquaticSilver,2.23,2.15,.12,.65,-.3,1.07);
   B(M.metal,2.23,2.21,.1,.79,1.06,1.17);
   for(const x of [1.32,1.94,2.65])B(M.white,x,.52,.22,.46,1.18,1.47);
   for(let i=0;i<14;i++){
    const edge=j=>[.07+1.42*Math.sin(j*Math.PI/28),2.52+1.14*Math.cos(j*Math.PI/28)];
    F(M.aquaticGlass,[-3.29,...edge(i)],[3.29,...edge(i)],[3.29,...edge(i+1)],[-3.29,...edge(i+1)])
   }
   for(const x of [-3.24,3.24])B(M.aquaticSilver,x,.08,1.4,.08,-.32,2.58);
   sign(2,0,1.39,2.73,6.48,.64);sign(1,0,.25,3.98,6.57,1.12);sign(11,0,.34,3.65,6.66,.31);
   B(M.metal,0,.63,.24,.46,4.98,5.29);B(M.bulb,0,.49,.7,.04,5.04,5.22);
   fill([[[ -3.27,-5.8],[3.27,-5.8],[3.27,0],[-3.27,0]].map(t=>p(...t))],7);
   console.log('Real Market entrance',origin,y)
  }
 }

 function sabah(){
  // Longitudinal axis follows the residential parcel, rounded balconies look towards the sea.
  const n=[.8660254,.5],parcel=local([-661,-1504],n);
  const ends=[];
  for(const [i,id] of [1081613062,1081613059,1081613060,1081613061].entries()){
   mark2(id,(r,b,hi,lo,q)=>{
    const us=r.map(p=>(p[0]+661)*-.5+(p[1]+1504)*.8660254);
    const u0=Math.min(...us),u1=Math.max(...us),mid=(u0+u1)/2;
    const origin=parcel.p(mid,0),front=YR(...origin),f=local(origin,n,front),{p,B,sign,doors}=f;
    const roof=Math.max(hi+1,front+9.9),base=roof-front,w=(u1-u0)*.46,levels=i?16:13;
    const mass=(ring,m,l,h)=>solid({o:S.ccw(ring),h:[]},m,front+l,front+h,true,M.flagDeck);
    solid(q,M.bayilStone,lo-2,roof);
    // Glazed retail podium, with separate entrances along the lower pavement.
    B(M.pane,0,w*2,-9,9,lo-front-1,base);
    for(let k=0;k<3;k++)B(M.white,0,w*2,-.08,.64,base-k*3.35-.42,base-k*3.35);
    const bays=Math.ceil(w*2/3.5);
    for(let j=0;j<=bays;j++)B(M.aquaticSilver,-w+j*2*w/bays,.16,0,.24,-1,base);
    if(i===0||i===1){
     const x=i?1:0;doors(x,.53,6.1,.2,3.01,4);
     B(i?M.roofRed:M.metal,x,i?9:15,.53,.9,3.2,4.64);
     sign(i?3:4,x,1.46,3.28,i?4.3:12.4,1.29);
     f.steps(x,.57,6.5,.2,3,.38,false)
    }
    if(i===2)sign(5,0,.68,4.25,15,1.6);
    ends.push({u0:mid-w,u1:mid+w,roof});
    const edge=extra=>wave(w-.3,extra,(x,v)=>p(x,v-4.2));
    const core=edge(-1.9),rim=edge(.35),soffit=edge(.1),top=base+levels*3.12;
    mass(core,M.pane,base,top);
    for(let j=0;j<levels;j++){
     const y=base+3.12*j;
     mass(soffit,M.woodPanel,y-.1,y+.02);mass(rim,M.white,y,y+.3);
     for(let k=0;k<rim.length-3;k++){const a=rim[k],b=rim[k+1],A=h=>[a[0],front+h,a[1]],C=h=>[b[0],front+h,b[1]];face4(M.white,A(y+.3),C(y+.3),C(y+1.12),A(y+1.12),null,true)}
    }
    for(const s of [-1,1]){
     B(M.white,s*(w-1.2),2.2,-30.5,14,base,top+2.42);
     B(M.bayilTrim,s*w,.36,-27,4.3,base,top+1);
     for(let j=0;j<levels;j++)B(M.pane,s*w,.4,-21.5,4,base+3.12*j+.65,base+3.12*j+2.78)
    }
    mass(edge(.55),M.white,top,top+.87);
    B(M.pane,0,w*1.76,-28,20,top+.87,top+2.7);
    B(M.white,0,2*w,-31,26,top+2.65,top+3.3);
    console.log('Sabah',id,origin,w,lo,hi,front,top)
   })
  }
  for(let i=1;i<ends.length;i++){
   const a=ends[i],b=ends[i-1],w=b.u0-a.u1;
   if(w<.2)continue;
   const y=Math.min(a.roof,b.roof),u=a.u1+w/2;
   const {B}=local(parcel.p(u,0),n,y);
   B(M.pane,0,w+.12,-8,7.6,-6.6,-.32);
   for(const z of [-6.6,-3.3,-.4])B(M.white,0,w+.16,-8,8,z,z+.43)
  }
 }
 function park({props,trees,ribbon,clsAt,onRoad,jets}){
  const poly=polys(osm.find(e=>e.id===249204940))[0].o;
  const pos=[X(49.840148),Z(40.344106)],n=[.366,-.9306],f=local(pos,n),{p,B,sign,y}=f;
  // Dark tapered plinth and bronze portrait silhouette at the OSM memorial.
  B(M.flagDeck,0,4.4,-2.2,4.4,-.6,.18);
  B(M.metal,0,2.14,-1.07,2.14,.18,.55);
  B(M.pane,0,1.46,-.73,1.46,.55,2.65);
  B(M.metal,0,1.57,-.785,1.57,2.65,2.76);
  sign(10,0,.86,1.84,1.31,.27);
  lathe(...pos,[[.54,y+2.76],[.62,y+2.96],[.44,y+3.15],[.19,y+3.29],[.17,y+3.5]],M.bayilBronze,14);
  lathe(...p(0,.05),[[.08,y+3.34],[.23,y+3.49],[.266,y+3.8],[.19,y+3.99],[.01,y+4.04]],M.bayilBronze,14);
  B(M.bayilBronze,0,.12,.25,.11,3.56,3.69);
  const center=p(0,49),h=YR(...center);
  const circle=(r,c=center)=>Array.from({length:49},(_,j)=>[c[0]+r*Math.sin(Math.PI*j/24),c[1]+r*Math.cos(Math.PI*j/24)]);
  ribbon(circle(7.85),3.3,.175,M.scalePave,2);
  ribbon(circle(3.9,pos),2.45,.16,M.flagDeck,2);
  lathe(...center,[[.01,h-.65],[5.8,h-.65],[5.8,h+.35],[5.45,h+.49],[5.25,h+.3]],M.flagDeck,48);
  lathe(...center,[[.001,h+.27],[5.28,h+.27]],M.pool,48);
  for(let j=0;j<5;j++){
   const a=j*2*Math.PI/5,c=[center[0]+Math.cos(a)*2.65,center[1]+Math.sin(a)*2.65],H=j===0?2.45:1.75;
   lathe(...c,[[.75,h+.18],[.25,h+H*.48],[.2,h+H*.8],[1.35,h+H],[1.37,h+H+.12],[.01,h+H+.11]],M.aquaticSilver,18);
   jets.push([c[0],h+H+.1,c[1],j===0?1.5:1,.12]);for(let q=0;q<8;q++){const t=q*Math.PI/4;jets.push([c[0]+Math.cos(t)*1.3,h+H-.05,c[1]+Math.sin(t)*1.3,.06,.05])}
   const arch=Array.from({length:13},(_,i)=>[-.26,.26].map(t=>{
    const v=i/12,r=4.8*v;return[center[0]+Math.cos(a)*r-Math.sin(a)*t,h+.3+Math.sin(v*Math.PI)*1.3,center[1]+Math.sin(a)*r+Math.cos(a)*t]}));
   surface(M.aquaticSilver,arch,[3,1])
  }
  ribbon([p(0,7),p(0,39)],5.4,.15,M.flagDeck);ribbon([p(0,59),p(0,112)],5.4,.15,M.flagDeck);
  // big white letters with a red heart, as at the entrance of the park
  {const G={B:['11110','10001','10001','11110','10001','10001','11110'],A:['01110','10001','10001','11111','10001','10001','10001'],Y:['10001','10001','01010','00100','00100','00100','00100'],I:['1','1','1','1','1','1','1'],L:['10000','10000','10000','10000','10000','10000','11111'],H:['0110110','1111111','1111111','0111110','0011100','0001000','0000000']},s=.21,t=local(p(9.5,3),n.map(v=>-v));let u=-3.6;t.B(M.flagDeck,0,8.2,-.6,1.2,-.4,.16);for(const [c,m] of[['I',M.white],['H',M.brickRed],['B',M.white],['A',M.white],['Y',M.white],['I',M.white],['L',M.white]]){const g=G[c];g.forEach((row,j)=>[...row].forEach((q,i)=>{if(q==='1')t.B(m,u+(i+.5)*s,s+.01,-.18,.36,.16+(6-j)*s,.16+(7-j)*s+.01)}));u+=(g[0].length+1)*s}}
  const clear=([x,z])=>Math.hypot(x-center[0],z-center[1])<10||Math.hypot(x-pos[0],z-pos[1])<5.6;
  for(let i=trees.length-1;i>=0;i--)if(clear(trees[i])||inside(poly,...trees[i]))trees.splice(i,1);
  {const x=poly.map(q=>q[0]),z=poly.map(q=>q[1]);let s=7;const rnd=()=>(s=(s*16807)%2147483647)/2147483647;let count=0;for(let a=Math.min(...x);a<Math.max(...x);a+=6.4)for(let b=Math.min(...z);b<Math.max(...z);b+=6.4){const c=[a+rnd()*4,b+rnd()*4];const du=Math.abs((c[0]-pos[0])*f.d[0]+(c[1]-pos[1])*f.d[1]);if(!inside(poly,...c)||clear(c)||du<3.6||onRoad(...c)||clsAt(...c)===7||clsAt(...c)===4)continue;const k=rnd();props.push([k<.62?8:k<.86?0:9,c[0],YR(...c)-.08,c[1],.9+rnd()*.35,rnd()*6.28]);if(k>.93){const h=local(c,n);h.B(M.hedge,1.6,1.3,-.6,1.2,-.3,.75)}count++}console.log('Qafur Məmmədov park trees',count)}
  for(const s of [-1,1])for(let j=12;j<101;j+=9){
   const c=p(s*5.2,j);
   if(clear(c)||!inside(poly,...c)||onRoad(...c)||clsAt(...c)===7)continue;
   const b=local(c,n),A=b.B;
   A(M.hedge,0,1.35,-3.3,6.6,-.32,.37);
   A(M.flowers,0,.99,-3,6,.35,.52);
   const q=p(s*3.14,j);
   props.push([5,q[0],YR(...q)+.12,q[1],1,Math.atan2(-s*f.d[0],-s*f.d[1])]);
   if(j%2===0)props.push([4,c[0],YR(...c),c[1],.76,0])
  }
 }

 function hilton(r,y,low){
  const origin=[X(49.84958),Z(40.37211)],n=[.931,.365],{B,p}=local(origin,n,y);
  const mass=(o,m,a,b)=>solid({o:S.ccw(o),h:[]},m,y+a,y+b,true,M.flagDeck);
  mass(r,M.flagDeck,low-y-2,.1);
  mass(r,M.pane,.1,15.3);
  S.each(r,(a,b,e)=>{
   if(e.L<1)return;
   const k=Math.max(1,Math.round(e.L/3.5));
   for(let j=0;j<=k;j++)S.strip(M.govStone,a,e,j*e.L/k-.32,j*e.L/k+.32,-.17,.54,low-1,y+15.35);
   for(let j=1;j<=4;j++)S.strip(M.cornice,a,e,0,e.L,-.15,.62,y+j*3.84-.68,y+j*3.84+.12)
  });
  // Recessed glazing, actual spandrels, metal mullions, curved core, rooftop lightwell.
  for(const s of [-1,1]){
   const wing=[p(s*1,-9),p(s*40,-7.2),p(s*40,7.2),p(s*1,9)];
   mass(wing,M.pane,low-y-2,15.4);
   mass(wing,M.hiltonBlue,15.35,81.7);
   for(let j=0;j<=20;j++){
    const z=15.4+j*3.13;
    mass(S.ccw(wing).map(q=>q.map((v,k)=>origin[k]+(v-origin[k])*1.021)),M.aquaticSilver,z,z+.26)
   }
   for(let k=1;k<19;k++)for(const side of [-1,1]){
    const v=side*(9.04-k*.09);
    B(M.metal,s*(1+k*2.04),.073,v-.063,.125,15.55,78.2)
   }
   B(M.govStone,21*s,39.6,-7.78,15.56,78.4,81.42);
   for(let j=0;j<13;j++)for(const side of [-1,1])B(M.pane,s*(5+2.81*j),1.49,side*7.84-.12,.24,79.09,80.8);
   B(M.white,21*s,40,-8.34,16.68,81.42,82.04);
   B(M.metal,21*s,32,-6.7,13.4,82,84.8);
   B(M.white,21*s,32.6,-7,14,84.75,85.3)
  }
  lathe(...origin,[[10.9,low-2],[10.9,y+15],[11.3,y+77],[12.25,y+89],[.01,y+89]],M.aquaticGlass,48);
  for(let i=0;i<24;i++)lathe(...origin,[[11.4,y+15+3.1*i],[11.4,y+15.11+3.1*i]],M.metal,40);
  const entry=p(0,9),g=local(entry,n,y);
  for(const h of [5.1,10.4])lathe(...entry,[[.01,y+h],[9,y+h],[9,y+h+.66],[.01,y+h+.66]],M.cornice,36);
  lathe(...entry,[[8.5,y+5.73],[8.5,y+10.42]],M.aquaticGlass,36);
  for(const u of [-6.6,-4.7,4.7,6.6])lathe(...g.p(u,4.4),[[.43,low-1],[.43,y+5.25]],M.govStone,12);
  g.doors(0,2.4,8.6,.24,4.53,6);g.sign(6,0,8.71,6.13,8.3,1.56);
  g.B(M.flagDeck,0,15,0,7,low-y-2,.26);g.steps(0,7,14,.26,6,.37,false)
 }
 function entrance(r,y,mall){
  const faces=[];
  S.each(r,(a,b,e)=>{
   if(mall?e.L>=7&&e.L<19&&a[0]>630&&(e.n[1]<-.7||a[1]>1480&&e.n[0]>.7):e.L>30&&e.n[1]<-.7)
    faces.push({a,b,e})
  });
  for(const {a,b,e} of faces){
   const o=a.map((v,k)=>(v+b[k])/2),g=local(o,e.n,y),width=mall?Math.min(e.L-1.6,10.4):15;
   const ground=YR(...g.p(0,4.85))-y,h=Math.max(.31,ground+.91);
   g.B(M.flagDeck,0,width+1,-2.8,5.25,Math.min(-3,ground-1),h);
   g.steps(0,2.45,width+1,h,6,.395);
   g.doors(0,1.38,width-.62,h,3.55,mall?6:10);
   g.sign(mall?9:7,0,1.56,h+3.57,mall?4.4:5.52,.83);
   if(!mall){
    g.B(M.sandstone,0,width+2,-3.8,5.1,h+3.5,h+4.45);
    for(const s of [-1,1])g.B(M.sandstone,s*width/2,.67,-3.8,5.15,h,h+4.22)
   }
   console.log('Steps',mall?'mall':'metro',o,h-ground)
  }
 }
 return {shops,sabah,park,hilton,entrance,local,useWave:w=>{wave=w}}
}
