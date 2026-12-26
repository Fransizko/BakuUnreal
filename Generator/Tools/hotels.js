// JW Marriott Absheron, Hilton Baku and Sabah Residence as solid models.
// Plans from OSM; shapes read by eye from public photographs (Google Maps, Wikimedia Commons). Heights are estimates. No photograph is used as a texture.
module.exports=function({M,S,solid,boxAt,lathe,surface,grow,YR,local,mark2,frame,onRoad,records}){
 const T=Math.PI*2;
 // ---- JW Marriott Absheron: two round balcony towers joined by a glass wall under one roof slab
 function marriott(r,{cx,cz},y,low){
  y=low+.56;records.at(-1).y=y;const f=frame(r),um=(f.u0+f.u1)/2,vm=(f.v0+f.v1)/2,long=(f.u1-f.u0)>=(f.v1-f.v0),A=(a,b)=>long?f.at(um+a,vm+b):f.at(um+b,vm+a),HL=Math.max(f.u1-f.u0,f.v1-f.v0)/2,H=78;
  const mass=(o,m,a,b,d=M.flagDeck)=>solid({o:S.ccw(o),h:[]},m,y+a,y+b,true,d);
  // which long side looks at the avenue
  let side=1,best=99;for(const s of[-1,1])for(let k=6;k<90;k+=2)if(onRoad(...A(0,s*k))){if(k<best){best=k;side=s}break}
  const W=(a,b)=>A(a,b*side);mass(r,M.flagDeck,low-2-y,.05);
  // podium: stone frame, tall glass, deep canopy
  mass(r,M.pane,.05,10.4);S.each(r,(a,b,e)=>{if(e.L<4)return;const n=Math.max(1,Math.round(e.L/5.4));for(let i=0;i<=n;i++)S.strip(M.cornice,a,e,e.L*i/n-.45,e.L*i/n+.45,-.1,.5,y-.5,y+10.4);S.strip(M.cornice,a,e,0,e.L,-.1,.62,y+4.6,y+5.7);S.strip(M.cornice,a,e,0,e.L,-.1,.8,y+9.2,y+11.2)});mass(grow(r,.5),M.cornice,10.4,11.2);
  const R=Math.min(11.5,HL*.3),e=HL-R-1,D=8.2,F0=11.2,n=18,fh=(H-F0)/n;
  // round ends: dark glass drum with a pale balcony ring at every floor
  for(const s of[-1,1]){const c=W(s*e,0),q=s<0?R:R*.86;lathe(...c,[[q-1.5,y+F0],[q-1.5,y+H]],M.blueGlass,30);for(let k=0;k<n;k++){const h=y+F0+k*fh;lathe(...c,[[q-1.6,h],[q,h-.05],[q+.06,h+.2],[q+.06,h+1.05],[q-.16,h+1.05],[q-.16,h+.25],[q-1.6,h+.25]],M.cornice,34)}
   for(let k=0;k<10;k++){const a=k/10*T,d=[Math.cos(a),Math.sin(a)];boxAt(M.cornice,[c[0]+d[0]*(q-1.1),c[1]+d[1]*(q-1.1)],[-d[1],d[0]],d,-.13,.13,-.3,.5,y+F0,y+H)}lathe(...c,[[q-1.4,y+H],[q+1.6,y+H+.5],[q+1.7,y+H+1.4],[q-3,y+H+1.7],[.02,y+H+1.7]],M.white,34)}
  // glass wall between them, gently curved inwards on both sides
  const X0=-e+R*.55,X1=e-R*.45,curve=x=>{const t=(x-(X0+X1)/2)/((X1-X0)/2);return D-2.6*(1-t*t)};for(const s of[-1,1]){surface(M.blueGlass,[0,1].map(j=>[...Array(15)].map((_,i)=>{const x=X0+(X1-X0)*i/14,p=W(x,s*curve(x));return[p[0],y+F0+j*(H-F0-1),p[1]]})),[4,8]);
   for(let i=0;i<14;i++){const x0=X0+(X1-X0)*i/14,x1=X0+(X1-X0)*(i+1)/14,p=W(x0,s*curve(x0)),q=W(x1,s*curve(x1)),L=Math.hypot(q[0]-p[0],q[1]-p[1]),d=[(q[0]-p[0])/L,(q[1]-p[1])/L],m=W((x0+x1)/2,s*(curve((x0+x1)/2)+1));let nn=[d[1],-d[0]];if((m[0]-p[0])*nn[0]+(m[1]-p[1])*nn[1]<0)nn=nn.map(v=>-v);for(let k=0;k<=n;k++)boxAt(M.aquaticSilver,p,d,nn,0,L,-.05,.13,y+F0+k*fh-.22,y+F0+k*fh+.22);boxAt(M.metal,p,d,nn,-.05,.05,-.05,.2,y+F0,y+H-1)}
   for(const x of[X0,X1]){const p=W(x,s*(D+.1)),d=long?f.d:f.n;boxAt(M.cornice,p,d,[-d[1],d[0]],-.9,.9,-1.6,1.2,y+F0,y+H+1)}}
  mass([W(X0,-D),W(X1,-D),W(X1,D),W(X0,D)],M.pane,F0,F0+.1);mass([W(X0-4,-D-1.5),W(X1+4,-D-1.5),W(X1+4,D+1.5),W(X0-4,D+1.5)],M.white,H,H+1.5);mass([W(X0+6,-4),W(X1-6,-4),W(X1-6,4),W(X0+6,4)],M.metal,H+1.5,H+4.5);
  // names on the crown and at the door, porch
  const nr=W(0,1),n0=W(0,0),nv=[nr[0]-n0[0],nr[1]-n0[1]],g=local(W(0,curve(0)+.35),nv,y);g.sign(8,2,.1,H-6.4,15,2);
  const ex=W(0,long?(f.v1-f.v0)/2:(f.u1-f.u0)/2),p=local(ex,nv,y);p.B(M.cornice,0,17,-.5,6.5,4.7,5.6);for(const u of[-7.6,7.6])p.B(M.cornice,u,.7,5.2,.7,-.5,4.7);p.doors(0,.35,7,.1,3.6,6);p.sign(8,0,6.05,4.78,6,.74);
 }
 // ---- Hilton Baku: blue glass slab with cream floor lines, a glass prow narrowing downwards, round entrance hall and granite stairs
 function hilton(r,y,low,origin,n){
  const g=local(origin,n,y),{B,p}=g,mass=(o,m,a,b)=>solid({o:S.ccw(o),h:[]},m,y+a,y+b,true,M.flagDeck),P0=17,H=84,fh=3.72,HW=37,D=8.6;
  mass(r,M.cornice,low-y-2,.12);mass(r,M.blueGlass,.12,P0-.6);S.each(r,(a,b,e)=>{if(e.L<2)return;const k=Math.max(1,Math.round(e.L/4.4));for(let j=0;j<=k;j++)S.strip(M.cornice,a,e,j*e.L/k-.55,j*e.L/k+.55,-.2,.5,low-1,y+P0-.6);for(const [h,t] of[[4.2,1],[8.2,.7],[12.2,1.1]])S.strip(M.cornice,a,e,0,e.L,-.2,.62,y+h,y+h+t)});mass(grow(r,.6),M.cornice,P0-1.2,P0);
  mass([p(-HW,-D),p(HW,-D),p(HW,D),p(-HW,D)],M.blueGlass,P0,H);
  // cream lines at every floor and slim mullions, broken by the prow in the middle
  const cone=h=>.25+10.8*Math.pow(Math.max(0,(h-P0-1.5)/(H-P0-1.5)),.85);for(let h=P0;h<=H;h+=fh)for(const s of[-1,1]){const gap=h>P0+1?cone(h):0;for(const q of[-1,1]){const w=HW-gap;B(M.cornice,q*(gap+w/2),w,s>0?D-.05:-D-.45,.5,h-.3,h+.24)}}
  for(let u=-HW+2.05;u<HW;u+=2.05)for(const s of[-1,1])if(Math.abs(u)>10.9||s<0)B(M.metal,u,.09,s>0?D-.02:-D-.14,.16,P0,H);
  for(const s of[-1,1]){B(M.cornice,s*(HW+.2),1.1,-D-.6,2*D+1.2,P0-1,H+2.4);for(let h=P0+1.4;h<H-1;h+=fh)B(M.pane,s*(HW+.72),.12,-2.4,4.8,h,h+1.7)}
  const at=(a,R,h)=>{const q=p(R*Math.cos(a),D+R*Math.sin(a)*.62);return[q[0],y+h,q[1]]};surface(M.blueGlass,[...Array(21)].map((_,j)=>[...Array(17)].map((_,i)=>{const h=P0+1.5+(H-P0-1.5)*j/20;return at(i/16*Math.PI,cone(h),h)})),[7,14]);
  for(let h=P0+fh*2;h<=H;h+=fh)for(let i=0;i<14;i++){const a=at(i/14*Math.PI,cone(h)+.06,h),b=at((i+1)/14*Math.PI,cone(h)+.06,h),L=Math.hypot(b[0]-a[0],b[2]-a[2]);if(L<.05)continue;const d=[(b[0]-a[0])/L,(b[2]-a[2])/L];boxAt(M.metal,[a[0],a[2]],d,[-d[1],d[0]],0,L,-.05,.05,y+h-.05,y+h+.05)}
  // roof: overhanging cream slab, set-back floor, crown over the prow
  B(M.cornice,0,2*HW+2.4,-D-1.4,2*D+2.8,H,H+1);B(M.blueGlass,0,2*HW-12,-D+2,2*D-4,H+1,H+4.8);B(M.cornice,0,2*HW-10,-D+1.2,2*D-2.4,H+4.8,H+5.6);const cr=p(0,D);lathe(...cr,[[11.6,y+H-.2],[11.9,y+H+1.4],[10.8,y+H+1.5],[10.8,y+H+7],[11.8,y+H+7.2],[11.8,y+H+8.2],[.02,y+H+8.3]],M.cornice,40);lathe(...cr,[[10.95,y+H+1.7],[10.95,y+H+6.9]],M.blueGlass,40);
  // entrance hall
  const en=p(0,D+1.5),R=14;lathe(...en,[[R,y+5.2],[R+.35,y+5.3],[R+.35,y+7.7],[R,y+7.8]],M.cornice,44);lathe(...en,[[R-.3,y+7.7],[R-.3,y+11.6]],M.blueGlass,44);lathe(...en,[[R,y+11.5],[R+.5,y+11.7],[R+.5,y+13],[.02,y+13.1]],M.cornice,44);lathe(...en,[[.02,y+5.2],[R,y+5.2]],M.white,44);for(let i=0;i<=22;i++){const a=i/22*Math.PI,q=p((R-.2)*Math.cos(a),D+1.5+(R-.2)*Math.sin(a));lathe(...q,[[.06,y+7.8],[.06,y+11.5]],M.cornice,5)}
  const door=local(p(0,D+1.5),n,y),fl=.3;for(const u of[-9.4,-4.1,4.1,9.4]){const q=door.p(u,Math.sqrt(R*R-u*u)-1.1);lathe(...q,[[.95,y-1.5],[.95,y+.6],[.62,y+.8],[.56,y+4.7],[.85,y+5.2]],M.cornice,16)}mass([door.p(-13,0),door.p(13,0),door.p(11,9),door.p(4,13.4),door.p(-4,13.4),door.p(-11,9)],M.flagDeck,low-y-2,fl);door.doors(0,3.4,8,fl,3.9,6);
  door.sign(6,0,R+.55,5.55,9.6,1.75);
  // granite stairs down to the street with side walls
  const s0=13.2;let run=2,gr=0;for(let k=0;k<4;k++){gr=YR(...door.p(0,s0+run))-y;run=Math.max(1.2,(fl-gr)/.16*.33)}const N=Math.max(1,Math.round((fl-gr)/.16));for(let j=0;j<N;j++)door.B(M.sandstone,0,9.6,s0+j*run/N,run/N+.01,gr-1,fl-(fl-gr)*(j+1)/N+.16);for(const s of[-1,1])for(let j=0;j<N;j+=3)door.B(M.bayilTrim,s*5.4,1.1,s0+j*run/N,3*run/N+.02,gr-1.2,fl-(fl-gr)*j/N+.75);
 }
 // ---- Sabah Residence: thick white balcony waves over timber ceilings
 const wave=(w,extra,point)=>{const pts=[],N=32;for(let i=0;i<=N;i++){const t=i/N*2-1,x=t*(w+extra),edge=Math.pow(Math.abs(t),14),v=-2.5*Math.cos(T*t)*(1-edge)-6.5*edge;pts.push(point(x,v+extra))}return[...pts,point(w+extra,-24-extra),point(-w-extra,-24-extra)]};
 return{marriott,hilton,wave};
};
