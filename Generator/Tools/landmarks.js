// Hand-shaped models of well-known buildings. Footprints and positions come from OSM; shapes are simplified by eye from photos.
const BOUGHT=require('./purchased');
module.exports=function(k){
const{M,chunk,vert,tri,quad,solid,wall,loft,Y,YR,area,inside,osm,polys,X,Z,UP,triangulate,fill,onRoad,clsAt,cornice,boxAt,records,entry}=k;
const byId=id=>{const e=osm.find(e=>e.id===id&&e.type==='way');return e?polys(e)[0].o:null};
const box=r=>{const x=r.map(p=>p[0]),z=r.map(p=>p[1]);return{cx:(Math.min(...x)+Math.max(...x))/2,cz:(Math.min(...z)+Math.max(...z))/2}};
const base=r=>Math.min(...r.map(p=>YR(...p)));
const sub=(a,b)=>[a[0]-b[0],a[1]-b[1],a[2]-b[2]],cross=(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]],norm=v=>{const l=Math.hypot(...v)||1;return v.map(q=>q/l)};
// flat triangle; out = a point the face should look away from; both = visible from both sides
function face(m,a,b,c,from,both,uv=6){let n=norm(cross(sub(b,a),sub(c,a)));if(from&&n[0]*(a[0]-from[0])+n[1]*(a[1]-from[1])+n[2]*(a[2]-from[2])<0)n=n.map(v=>-v);const u=p=>[(p[0]*.8+p[2]*.6)/uv,p[1]/uv+(Math.abs(n[1])>.8?(p[2]*.8-p[0]*.6)/uv:0)];
 for(const s of both?[1,-1]:[1]){const N=n.map(v=>v*s),ch=chunk(m,a[0],a[2]);tri(ch,vert(ch,a,N,u(a)),vert(ch,b,N,u(b)),vert(ch,c,N,u(c)))}}
const face4=(m,a,b,c,d,from,both,uv)=>{face(m,a,b,c,from,both,uv);face(m,a,c,d,from,both,uv)};
// smooth grid surface g[j][i] of points, visible from both sides
function surface(mat,g,uv=[8,8]){const J=g.length,I=g[0].length;const N=g.map((r,j)=>r.map((p,i)=>norm(cross(sub(g[Math.min(j+1,J-1)][i],g[Math.max(j-1,0)][i]),sub(r[Math.min(i+1,I-1)],r[Math.max(i-1,0)])))));
 const x=g[J>>1][I>>1][0],z=g[J>>1][I>>1][2];for(let j=0;j+1<J;j++)for(let i=0;i+1<I;i++){const m=typeof mat==='function'?mat(j/(J-1),i/(I-1)):mat;if(m===null)continue;const c=chunk(m,x,z);for(const s of[1,-1]){const v=(a,b)=>vert(c,g[a][b],N[a][b].map(q=>q*s),[b/(I-1)*uv[0],a/(J-1)*uv[1]]);quad(c,v(j,i),v(j,i+1),v(j+1,i+1),v(j+1,i))}}}
const lathe=(x,z,prof,m,n=24,a0=0,a1=Math.PI*2)=>surface(m,prof.map(([r,y])=>[...Array(n+1)].map((_,i)=>{const a=a0+(a1-a0)*i/n;return[x+Math.cos(a)*r,y,z+Math.sin(a)*r]})),[n/2,prof.length]);
const scale=(r,s,c=box(r))=>r.map(p=>[c.cx+(p[0]-c.cx)*s,c.cz+(p[1]-c.cz)*s]);
// oriented frame from the longest edge
function frame(r){let b=0,d=[1,0];r.forEach((p,i)=>{const q=r[(i+1)%r.length],l=Math.hypot(q[0]-p[0],q[1]-p[1]);if(l>b){b=l;d=[(q[0]-p[0])/l,(q[1]-p[1])/l]}});const n=[-d[1],d[0]];const u=r.map(p=>p[0]*d[0]+p[1]*d[1]),v=r.map(p=>p[0]*n[0]+p[1]*n[1]);const f={u0:Math.min(...u),u1:Math.max(...u),v0:Math.min(...v),v1:Math.max(...v),d,n};f.at=(a,b)=>[a*d[0]+b*n[0],a*d[1]+b*n[1]];return f}
const rect=(f,u0,u1,v0,v1)=>[f.at(u0,v0),f.at(u1,v0),f.at(u1,v1),f.at(u0,v1)];
const slab=(r,m,y0,y1)=>solid({o:r,h:[]},m,y0,y1,true);
const done=[];const mark=(id,fn)=>{const r=byId(id);if(!r){console.log('landmark missing',id);return}fill([r],7);records.push({o:r,use:'landmark',shop:false,y:Math.max(...r.map(p=>YR(...p)))});if(!BOUGHT.ids.has(id))fn(r,box(r),base(r));done.push(id)};

// Dəniz Mall: podium, eight white shells over glass arches, glass tower with copper flames
mark(732972138,(r,{cx,cz},y)=>{solid({o:scale(r,.97),h:[]},M.concrete,y-7,y+.8);wall(M.shop,scale(r,.97),y+.8,y+Math.max(5,6),1);solid({o:scale(r,1),h:[]},M.panel,y+6,y+12,true);
 const pol=r.map(p=>[Math.atan2(p[1]-cz,p[0]-cx),Math.hypot(p[0]-cx,p[1]-cz)]),far=pol.reduce((a,b)=>b[1]>a[1]?b:a);const PI=Math.PI,half=PI/8,at=(th,rad,lat,h)=>[cx+Math.cos(th)*rad-Math.sin(th)*lat,y+h,cz+Math.sin(th)*rad+Math.cos(th)*lat];
 const notch=54,tip=87,crest=q=>36+9*Math.sin(Math.min(1,q/72)*PI/2)-(q>72?(q-72)*.28:0),wid=q=>q<notch?q*Math.tan(half):(notch*Math.tan(half))*Math.pow(Math.max(0,1-((q-notch)/(tip-notch))**1.7),.75)+.4,low=q=>q<notch?25-3*q/notch:22+(crest(q)-22)*Math.pow((q-notch)/(tip-notch),1.25);
 const sh=(q,t)=>low(q)+(crest(q)-low(q))*(1-Math.abs(t)**1.9);
 for(let i=0;i<8;i++){const th=far[0]+i*PI/4,g=[];for(let j=0;j<=20;j++){const q=8+(tip-8)*j/20;g.push([...Array(17)].map((_,a)=>{const t=a/8-1;return at(th,q,t*wid(q),sh(q,t))}))}surface(M.white,g,[6,8]);
  const G=[],top=62;for(let j=0;j<=8;j++){const s=j/8;G.push([...Array(15)].map((_,a)=>{const t=(a/7-1)*.98,q=52+(top-52)*s;return at(th,q,t*(19+(wid(top)-19)*s),12+(sh(top,t)-12.2)*s)}))}surface(M.glass,G,[3,3]);
  for(const s of[-1,1]){const a=at(th,52,s*18.6,12),b=at(th,top,s*wid(top)*.98,sh(top,.98)),n=at(th+s*half,56,0,12),m=at(th+s*half,57,0,22.4);face4(M.white,a,b,m,n,null,true)}}
 lathe(cx,cz,[[12,y+30],[13.5,y+40],[13.5,y+48],[12,y+55],[8.5,y+61],[4,y+65],[3.6,y+69]],M.glass,28);for(let i=0;i<4;i++){const a=i*PI/2+.4;surface(M.copper,[...Array(9)].map((_,j)=>{const s=j/8,h=36+22*s,R=14.6-3.2*s**2.2,w=.62*Math.pow(1-s,.7)+.02,sh=s*.5;return[...Array(7)].map((_,b)=>{const u=a+sh+(b/3-1)*w;return[cx+Math.cos(u)*R,y+h,cz+Math.sin(u)*R]})}))}});

// Su İdmanı Sarayı: oval podium, glass drum, silver shell roof with a dark skylight band
mark(355136732,(r,{cx,cz},y)=>{const f=frame(r);let ang=0,L=0;for(const p of r){const d=Math.hypot(p[0]-cx,p[1]-cz);if(d>L){L=d;ang=Math.atan2(p[1]-cz,p[0]-cx)}}// Fit the long axis to all surveyed vertices, not one corner of the oval.
 let xx=0,xz=0,zz=0;
 for(const [x,z] of r){xx+=(x-cx)**2;zz+=(z-cz)**2;xz+=(x-cx)*(z-cz)}
 ang=.5*Math.atan2(2*xz,xx-zz);
 const c=Math.cos(ang),s=Math.sin(ang);
 L=Math.max(...r.map(([x,z])=>Math.abs((x-cx)*c+(z-cz)*s)));
 const W=Math.max(...r.map(([x,z])=>Math.abs((z-cz)*c-(x-cx)*s))),at=(u,v,h)=>[cx+u*c-v*s,y+h,cz+u*s+v*c];
 const ov=(k,h)=>[...Array(145)].map((_,i)=>{const a=i/144*Math.PI*2;return at(Math.cos(a)*L*k,Math.sin(a)*W*k,typeof h==='function'?h(a):h)});
 // The long elevation is fully glazed. The two ends of the shell descend to the podium.
 const edge=a=>5.8+17.9*Math.sin(a)**2-1.8*Math.cos(a);
 const ring=(q,h)=>ov(q,h).slice(0,-1).map(p=>[p[0],p[2]]);
 solid({o:ring(.936,0),h:[]},M.aquaticGlass,y-2,y+3.9,true);
 surface(M.aquaticSilver,[ov(.934,3.55),ov(1.015,3.58),ov(1.015,4.04),ov(.96,4.1)]);
 surface(M.aquaticGlass,[ov(.954,4),ov(.968,a=>edge(a))],[20,3]);
 for(let i=0;i<216;i++){
  const a=i*Math.PI/108,pt=(q,b,h)=>at(Math.cos(b)*L*q,Math.sin(b)*W*q,h);
  surface(M.aquaticSilver,[.956,.971].map((q,j)=>[-.00096,.00096].map(w=>pt(q,a+w,j?edge(a):4))),[1,1]);
  if(i%3===0)surface(M.white,[.937,.94].map((q,j)=>[-.003,.003].map(w=>pt(q,a+w,j?3.6:0))),[1,1])
 }
 for(const h of [.25,.5,.75])surface(M.bayilTrim,[0,.055].map(b=>ov(.956+.014*h,a=>4+(edge(a)-4)*h+b)));
 // Continuous swept rim, longitudinal roof glazing and metal seams.
 surface(M.white,[ov(.967,edge),ov(1.012,a=>edge(a)-.35),ov(1.024,a=>edge(a)+1.1),ov(1.016,a=>edge(a)+1.9)]);
 const roof=(u,v)=>at(L*1.016*u,W*1.016*v,7.7+17.9*(1-u*u)-1.8*u+5.3*(1-u*u-v*v));
 const R=[];
 for(let j=0;j<=100;j++){
  const u=-.99998+1.99996*j/100,w=Math.sqrt(1-u*u);
  R.push(Array.from({length:65},(_,i)=>roof(u,w*(i/32-1))))
 }
 surface((j,i)=>Math.abs(i-.5)<.092&&j>.035&&j<.965?M.aquaticGlass:M.aquaticSilver,R,[25,12]);
 for(let j=5;j<100;j+=5)surface(M.white,[R[j].map(([x,h,z])=>[x,h+.07,z]),R[j].map(([x,h,z])=>[x+c*.14,h+.07,z+s*.14])]);
 for(const side of [-1,1]){
  for(let j=0;j<8;j++){
   const strip=[-1,1].map(v=>Array.from({length:10},(_,i)=>{
    const a=side*Math.PI/2+(i-4.5)*.045;
    const q=1.015+.006*(j+v*.5);
    return at(Math.cos(a)*L*q,Math.sin(a)*W*q,.93-.115*j)
   }));
   surface(M.cornice,strip)
  }
 }
});

// Kristal Zal: ring of folded triangular crystals
mark(249204041,(r,{cx,cz},y)=>{let per=0;const c=area(r)<0?r.slice().reverse():r,L=c.map((p,i)=>{const q=c[(i+1)%c.length],d=Math.hypot(q[0]-p[0],q[1]-p[1]);per+=d;return d}),N=2*Math.round(per/22),P=[];for(let k=0;k<N;k++){let s=per*k/N,i=0;while(s>L[i])s-=L[i++];const a=c[i],b=c[(i+1)%c.length],t=s/L[i];P.push([a[0]+(b[0]-a[0])*t,a[1]+(b[1]-a[1])*t])}
 const o=(p,d,h)=>{const l=Math.hypot(p[0]-cx,p[1]-cz);return[p[0]+(p[0]-cx)/l*d,y+h,p[1]+(p[1]-cz)/l*d]},from=[cx,y+10,cz];
 solid({o:scale(c,.93),h:[]},M.glass,y-1,y+19);for(let i=0;i<N;i+=2){const a=P[i],m=P[i+1],b=P[(i+2)%N],A=o(a,-3,1),B=o(b,-3,1),K=o(m,6,12),Q=o(a,0,17),W=o(b,0,17),T=o(m,1,25);face(M.crystal,A,B,K,from,true);face(M.metal,A,K,Q,from,true);face(M.metal,B,K,W,from,true);face(M.crystal,Q,K,T,from,true);face(M.white,W,K,T,from,true);
 for(const [p,q] of [[A,K],[B,K],[Q,K],[W,K],[K,T],[Q,T],[W,T]]){
  const d=norm(sub(q,p)),v=norm(cross(d,[0,1,0])),h=norm(cross(d,v));
  const section=p=>[0,1,2,3,4].map(j=>p.map((x,k)=>x+.17*(v[k]*Math.cos(j*Math.PI/2)+h[k]*Math.sin(j*Math.PI/2))));
  surface(M.white,[section(p),section(q)],[1,3])
 }const I=o(m,-14,21);face(M.white,Q,T,I,from,true);face(M.white,W,T,I,from,true)}});

// Dövlət Bayrağı Meydanı: low platform, 191 m pole, 70 x 35 m flag
mark(152301644,()=>{}); // plot only; the shape is built by flagsquare.js below

// Park Bulvar: white bands, curved end, glass atrium
mark(152192493,()=>{});

// Port Baku Mall: glazed ground floors under a wide flat canopy
mark(286020273,(r,{cx,cz},y)=>{solid({o:scale(r,.95),h:[]},M.concrete,y-1.5,y+.8);wall(M.shop,scale(r,.95),y+.8,y+Math.max(5,5),1);solid({o:scale(r,.95),h:[]},M.glass,y+5,y+10);solid({o:scale(r,1.05),h:[]},M.panel,y+10,y+12.5,true)});

// 28 Mall: beige stone, tall glazed bays, corner tower, copper-framed entrance
// The stone shopping centre is built with the other surveyed outlines below.

// Crescent Mall: bronze ribbed panels above a glazed ground floor
mark(793956928,(r,c,y)=>{solid({o:scale(r,.985),h:[]},M.concrete,y-1.5,y+.8);wall(M.shop,scale(r,.985),y+.8,y+Math.max(5,5.5),1);solid({o:r,h:[]},M.panel,y+5.5,y+22,true);solid({o:scale(r,.7),h:[]},M.glass,y+22,y+25)});

// Crescent Hotel: standing ring, open at the bottom
mark(901738189,(r,{cx,cz},y)=>{const f=frame(r),um=(f.u0+f.u1)/2,vm=(f.v0+f.v1)/2,H=166;solid({o:r,h:[]},M.white,y-7,y+7);const T=Math.min(17,(f.v1-f.v0)*.24),R=H/2+4,cy=y+H-R,n=56,out=[],inn=[];for(let i=0;i<=n;i++){const a=-Math.PI*.5+.52+(2*Math.PI-1.04)*i/n;out.push([Math.cos(a)*R,Math.sin(a)*R]);inn.push([Math.cos(a)*R*.56,Math.sin(a)*R*.56-13])}
 const p=(q,s)=>{const w=f.at(um+q[0],vm+s*T);return[w[0],Math.max(y,cy+q[1]),w[1]]};for(let i=0;i<n;i++){for(const s of[-1,1]){const fr=f.at(um,vm);const from=[fr[0],cy,fr[1]];face4(M.flame,p(out[i],s),p(out[i+1],s),p(inn[i+1],s),p(inn[i],s),null,true,8)}face4(M.metal,p(out[i],-1),p(out[i+1],-1),p(out[i+1],1),p(out[i],1),null,true);face4(M.metal,p(inn[i],-1),p(inn[i+1],-1),p(inn[i+1],1),p(inn[i],1),null,true)}});

// Xalça Muzeyi: a rolled carpet on a glazed base
mark(253082269,(r,{cx,cz},y)=>{solid({o:r,h:[]},M.concrete,y-1.5,y+.8);wall(M.shop,r,y+.8,y+Math.max(5,4.5),1);const f=frame(r),v=(f.v1-f.v0),u0=f.u0+4,u1=f.u1-4;let vm=f.v0+v*.3;const c=f.at((u0+u1)/2,vm);if(!inside(r,c[0],c[1]))vm=f.v1-v*.3;const g=[];for(let j=0;j<=40;j++){const s=j/40,a=-Math.PI/2+s*Math.PI*2.75,q=1-.5*Math.max(0,(s-.62)/.38);g.push([u0,u1].map(u=>{const p=f.at(u,vm+Math.cos(a)*13.5*q);return[p[0],y+4+11.5+Math.sin(a)*11.5*q,p[1]]}))}
 const ch=chunk(M.carpet,cx,cz);let len=0;for(let j=0;j<40;j++){const a=g[j],b=g[j+1],d=Math.hypot(...sub(b[0],a[0]));const m=(j+.5)/40,an=-Math.PI/2+m*Math.PI*2.75,n=[f.n[0]*Math.cos(an),Math.sin(an),f.n[1]*Math.cos(an)];for(const s of[1,-1]){const N=n.map(q=>q*s);quad(ch,vert(ch,a[0],N,[0,len/24]),vert(ch,a[1],N,[(u1-u0)/36,len/24]),vert(ch,b[1],N,[(u1-u0)/36,(len+d)/24]),vert(ch,b[0],N,[0,(len+d)/24]))}len+=d}
 for(const u of[u0+.6,u1-.6]){const o=f.at(u,vm),O=[o[0],y+15.5,o[1]];for(let i=0;i<24;i++){const P=a=>{const p=f.at(u,vm+Math.cos(a)*12.8);return[p[0],y+15.5+Math.sin(a)*10.8,p[1]]};face(M.glass,O,P(i*Math.PI/12),P((i+1)*Math.PI/12),null,true)}}});

// Hökumət Evi: stone arcades with raised corner blocks


// Qız Qalası keeps its OSM outline but gets ribbed stone. Paraşüt Qülləsi
{const x=X(49.8440045),z=Z(40.3685653),y=YR(x,z);lathe(x,z,[[4,y],[2.4,y+12],[1.6,y+60],[5,y+62],[5,y+65],[.6,y+66],[.3,y+75]],M.metal,8)}
// Bakı Gözü: 60 m Ferris wheel with 30 cabins, parallel to the shore
if(!BOUGHT.wheel){const x=X(49.837584),z=Z(40.354717),y=YR(x,z),R=27,cy=y+32,d=[.25,.97],n=[-.97,.25];const p=(a,r,o=0)=>[x+d[0]*Math.cos(a)*r+n[0]*o,cy+Math.sin(a)*r,z+d[1]*Math.cos(a)*r+n[1]*o];
 const bar=(a,b,w)=>{const q=norm(sub(b,a)),s=norm(cross(q,Math.abs(q[1])>.9?[1,0,0]:UP)),t=norm(cross(q,s)),c=(P,i)=>P.map((v,k)=>v+(s[k]*(i%3?1:-1)+t[k]*(i<2?1:-1))*w/2),m=a.map((v,k)=>(v+b[k])/2);for(let i=0;i<4;i++)face4(M.white,c(a,i),c(b,i),c(b,(i+1)%4),c(a,(i+1)%4),m,true)};
 for(let i=0;i<30;i++){const a=i*Math.PI/15,b=a+Math.PI/15;for(const o of[-1.2,1.2]){bar(p(a,R,o),p(b,R,o),.35);if(i%2===0)bar(p(a,1.2,o),p(a,R,o),.16)}bar(p(a,R,-1.2),p(a,R,1.2),.2);const c=p(a,R+1.4);lathe(c[0],c[2],[[.2,c[1]-1.3],[1.1,c[1]-.9],[1.2,c[1]+.6],[.3,c[1]+1.3]],M.glass,8)}
 for(const o of[-1,1])for(const s of[-13,13])bar([x+n[0]*o*2,cy,z+n[1]*o*2],[x+d[0]*s+n[0]*o*6,y,z+d[1]*s+n[1]*o*6],1.1);bar(p(0,0,-2.6),p(0,0,2.6),2.2)}
// ===== second set, shaped after photographs of each building =====
const metro=[];const anyId=id=>osm.find(e=>e.id===id&&e.type!=='node'&&e.tags?.building);const holds=(lat,lon)=>{const x=X(lon),z=Z(lat);let b=null,bd=1e9;for(const e of osm){if(e.type==='node'||!e.tags?.building||e.tags['building:part'])continue;for(const q of polys(e)){if(Math.abs(q.o[0][0]-x)>160||Math.abs(q.o[0][1]-z)>160)continue;if(inside(q.o,x,z))return{id:e.id,q};for(const p of q.o){const d=Math.hypot(p[0]-x,p[1]-z);if(d<bd&&d<18){bd=d;b={id:e.id,q}}}}}return b};
function mark2(f,fn){const h=typeof f==='number'?(e=>e&&{id:f,q:polys(e)[0]})(anyId(f)):holds(...f);if(!h||!h.q){console.log('landmark missing',JSON.stringify(f));return}const r=area(h.q.o)<0?h.q.o.slice().reverse():h.q.o;fill([r],7);const y=base(r),top=Math.max(...r.map(p=>YR(...p)));records.push({o:r,use:'landmark',shop:false,y:top,id:h.id});if(!BOUGHT.ids.has(h.id))fn(r,box(r),top,y,h.q);done.push(h.id)}
const plinth=(r,y0,y1)=>wall(M.cornice,r,y0-1.5,y1,1);
// smooth offset of a polygon (positive = outwards)
const grow=(r,k)=>{const n=r.length;return r.map((p,i)=>{const a=r[(i+n-1)%n],b=r[(i+1)%n],u=[p[0]-a[0],p[1]-a[1]],v=[b[0]-p[0],b[1]-p[1]],l=Math.hypot(...u)||1,m=Math.hypot(...v)||1,q=[u[1]/l+v[1]/m,-u[0]/l-v[0]/m],d=Math.max(.6,(q[0]**2+q[1]**2)/2);return[p[0]+q[0]/d*k,p[1]+q[1]/d*k]})};
const SITES=k.sites=require('./sites')({M,solid,chunk,vert,quad,tri,triangulate,YR,UP,area,lathe,grow,face,face4,boxAt,surface,norm,cross,sub,box,frame,inside,byId}),LEVEL=id=>k.levels?.[id];
{const r=byId(152192493),y=r.map(p=>YR(...p)).sort((a,b)=>a-b);SITES.parkBulvar(r,y[Math.floor(y.length*.75)],y[0])}
require('./flagsquare')({M,solid,chunk,vert,quad,tri,triangulate,YR,X,Z,UP,area,lathe,grow,face4,norm,cross,sub});
const mansard=(r,y,h,k,mat=M.mansard)=>{const t=grow(r,-k),n=r.length;for(let i=0;i<n;i++){const j=(i+1)%n,a=[r[i][0],y,r[i][1]],b=[r[j][0],y,r[j][1]],c=[t[j][0],y+h,t[j][1]],d=[t[i][0],y+h,t[i][1]];face4(mat,a,b,c,d,[box(r).cx,y-20,box(r).cz],false,4)}const T=triangulate(t,[]);for(const q of T.t)face(M.roof,...q.map(p=>[p[0],y+h,p[1]]),[t[0][0],y-50,t[0][1]],false,16)};
const dome=(x,z,r,y,m,k=1.15,n=20)=>lathe(x,z,[[r*1.05,y-.4],[r*1.05,y],[r,y+.2],[r*1.02,y+r*.3*k],[r*.93,y+r*.6*k],[r*.7,y+r*.9*k],[r*.36,y+r*1.13*k],[.12,y+r*1.28*k],[.08,y+r*1.28*k+r*.4]],m,n);
require('./avenue')({M,S:SITES,solid,chunk,vert,quad,tri,triangulate,YR,UP,lathe,grow,face4,boxAt,inside,onRoad,mansard,dome,props:k.extraProps,clsAt,mark2,byId});
const merlons=(r,y,m,step=1.6,h=1.1,w=.8,pin=false)=>r.forEach((a,i)=>{const b=r[(i+1)%r.length],L=Math.hypot(b[0]-a[0],b[1]-a[1]);if(L<1.2)return;const d=[(b[0]-a[0])/L,(b[1]-a[1])/L],n=[d[1],-d[0]],k=Math.max(1,Math.round(L/step));for(let j=0;j<k;j++){const c=[a[0]+d[0]*(j+.5)*L/k,a[1]+d[1]*(j+.5)*L/k];if(pin)lathe(c[0],c[1],[[w*.5,y-.3],[w*.45,y+h*.45],[w*.62,y+h*.5],[.05,y+h*1.4]],m,6);else boxAt(m,c,d,n,-w/2,w/2,-.45,.05,y-.1,y+h)}});
const street=(r,x0,z0)=>{// corner points of the oriented box, nearest to the road first
 const f=frame(r),c=rect(f,f.u0,f.u1,f.v0,f.v1);const rd=p=>{for(let k=0;k<70;k+=2)for(let a=0;a<12;a++)if(onRoad(p[0]+Math.cos(a*.5236)*k,p[1]+Math.sin(a*.5236)*k))return k;return 70};return{f,c:c.map((p,i)=>({p,d:rd(p)+(clsAt(p[0],p[1])===7?0:0)})).sort((a,b)=>a.d-b.d).map(q=>q.p)}};
const columns=(r,y,h,rad,step,m)=>{r.forEach((a,i)=>{const b=r[(i+1)%r.length],L=Math.hypot(b[0]-a[0],b[1]-a[1]),k=Math.max(1,Math.round(L/step));for(let j=0;j<k;j++){const x=a[0]+(b[0]-a[0])*j/k,z=a[1]+(b[1]-a[1])*j/k;lathe(x,z,[[rad*1.35,y],[rad*1.35,y+.35],[rad,y+.5],[rad*.86,y+h-.9],[rad*1.3,y+h-.45],[rad*1.4,y+h]],m,10)}})};

const detail=k.details=require('./streetModels')({...k,SITES,face4,lathe,mark2,byId,done,frame,surface});k.mansard=mansard;k.lathe=lathe;k.domeOf=dome;
k.hotels=require('./hotels')({M,S:SITES,solid,boxAt,lathe,surface,grow,YR,local:detail.local,mark2,frame,onRoad,records});detail.useWave(k.hotels.wave);
require('./icons')({M,S:SITES,solid,boxAt,lathe,surface,grow,YR,onRoad,mark2,dome,triangulate,chunk,vert,tri,quad,osm,X,Z,props:k.extraProps});
require('./civic')({M,S:SITES,solid,boxAt,lathe,grow,YR,onRoad,mark2,mansard,dome,triangulate,chunk,vert,tri,quad,records,istiq:osm.filter(e=>e.type==='way'&&e.tags?.highway&&/stiqlaliyy/.test(e.tags.name||'')&&e.geometry).flatMap(e=>e.geometry.filter(Boolean).map(p=>[X(p.lon),Z(p.lat)]))});
// JW Marriott Absheron: two stone drums around a concave glass wall, open crown on top
mark2(153128834,(r,b,y,low)=>k.hotels.marriott(r,b,y,low));
// Hilton: two blue glass slabs meeting at a taller round core, stone podium
mark2(152192792,(r,b,y,low)=>{records.at(-1).y=low+.32;k.hotels.hilton(r,low+.32,low,[X(49.84958),Z(40.37211)],[.931,.365])});
// Four Seasons: Beaux-Arts stone, arcaded base, blue-green mansard, domed corner turret
mark2(152190583,(r,{cx,cz},y)=>{plinth(r,y,y);solid({o:r,h:[]},M.arcade,y,y+6.6);cornice(r,y+7);solid({o:r,h:[]},M.facadeA,y+7,y+7+3.3*5);cornice(r,y+24);solid({o:r,h:[]},M.classic,y+24,y+27.3);cornice(r,y+27.9);mansard(r,y+27.9,5,2.2);const s=street(r).c;const n=r.slice().sort((a,b)=>Math.hypot(a[0]-s[0][0],a[1]-s[0][1])-Math.hypot(b[0]-s[0][0],b[1]-s[0][1]))[0];lathe(n[0],n[1],[[6,y-1],[6,y+29]],M.facadeA,20);lathe(n[0],n[1],[[6.6,y+29],[6.6,y+30],[5.4,y+30]],M.cornice,20);dome(n[0],n[1],5.3,y+30.2,M.mansard,1.25);for(const q of s.slice(1,3))dome(q[0]+(cx-q[0])*.12,q[1]+(cz-q[1])*.12,3,y+29.5,M.mansard,1.3)});
// Philharmonic: yellow walls, white arcades, twin domed towers
mark2(152190848,(r,_,y,y0)=>SITES.philharmonic(r,y+.1,y0));
// Opera and Ballet theatre: heavy stone front, two ribbed domes, tall arch between them
// built in civic.js
// Ismailiyya: Venetian Gothic palace with pinnacles
// built in civic.js
// Modern station, separate from the old railway museum.
const local=require('./bakuDetails')({SITES,M,solid,boxAt,face,face4,byId,mark2,done,YR,area,metro,records,grow,norm,cross,sub,UP});
local.station();local.mall();detail.entrance(byId(188605211),records.at(-1).y,true);
detail.shops();detail.sabah();
// 28 May metro: sloping stone wedge flying out over the entrance
mark2(299627012,(r,{cx,cz},y,y0)=>{detail.entrance(r,y0+.2,false);const f=frame(r);metro.push([cx,cz,60]);const c=rect(f,f.u0,f.u1,f.v0,f.v1);let far=c[0],bd=-1;for(const p of c){let k=0;while(k<60&&!onRoad(p[0]+(p[0]-cx)/40*k,p[1]+(p[1]-cz)/40*k))k++;if(k>bd){bd=k;far=p}}const ax=[far[0]-cx,far[1]-cz],al=Math.hypot(...ax),d=[ax[0]/al,ax[1]/al],hh=p=>6.5+9.5*Math.max(0,((p[0]-cx)*d[0]+(p[1]-cz)*d[1])/al*.5+.5)**1.5;const core=grow(r,-3.5),out=grow(r,2.2).map(p=>{const t=((p[0]-cx)*d[0]+(p[1]-cz)*d[1])/al;return t>.55?[p[0]+d[0]*9*(t-.55)/.45,p[1]+d[1]*9*(t-.55)/.45]:p}),n=r.length,o=[cx,y,cz];for(let i=0;i<n;i++){const j=(i+1)%n,A=core[i],B=core[j],U=out[i],V=out[j],a=hh(U),b=hh(V);face4(M.glass,[A[0],y0-1,A[1]],[B[0],y0-1,B[1]],[B[0],y+hh(B)-1,B[1]],[A[0],y+hh(A)-1,A[1]],o,true,12.8);face4(M.sandstone,[U[0],y+a-1.1,U[1]],[V[0],y+b-1.1,V[1]],[V[0],y+b+1.1,V[1]],[U[0],y+a+1.1,U[1]],o,true);face4(M.sandstone,[A[0],y+hh(A)-3,A[1]],[B[0],y+hh(B)-3,B[1]],[V[0],y+b-1.1,V[1]],[U[0],y+a-1.1,U[1]],null,true)}for(const t of triangulate(out,[]).t)face(M.cornice,...t.map(p=>[p[0],y+hh(p)+1.1,p[1]]),[cx,-99,cz],false,8)});
// İçərişəhər metro: faceted white glass crystal beside a dark canopy
local.pyramid();
// Museum Centre: colonnade on all four sides, stepped base, heavy attic
function facadePhoto(m,a,b,low,high){
 const L=Math.hypot(b[0]-a[0],b[1]-a[1]),n=[(b[1]-a[1])/L,0,(a[0]-b[0])/L],c=chunk(m,...a);
 const v=(p,y,u,w)=>vert(c,[p[0]+.06*n[0],y,p[1]+.06*n[2]],n,[u,w]);
 quad(c,v(a,low,.003,.003),v(b,low,.997,.003),v(b,high,.997,.997),v(a,high,.003,.997))
}
mark2(152809510,(r,_,y,y0)=>SITES.government(byId(152809510),LEVEL(152809510)??y,y0));
mark2(152184311,(r,_,y,y0)=>SITES.puppet(r,y,y0));
mark2(25359715,(r,{cx,cz},y,y0)=>{// Nine shallow risers within the existing footprint of the podium.
 for(let j=0;j<9;j++){
  const edge=grow(r,2.4-.3*j),top=y+(j+1)/6;
  solid({o:edge,h:[]},M.sandstone,j?top-1/6:y0-1.5,top,true,M.museumPaving)
 }
 const plaza=byId(448194661),c=chunk(M.museumPaving,cx,cz);
 // Subdivide the mapped plaza to follow the terrain without moving its boundary.
 function pave(a,b,d){
  const mid=(p,q)=>[(p[0]+q[0])/2,(p[1]+q[1])/2];
  const lengths=[a,b,d].map((p,i)=>Math.hypot(p[0]-[b,d,a][i][0],p[1]-[b,d,a][i][1]));
  if(Math.max(...lengths)>4){
   const ab=mid(a,b),bd=mid(b,d),da=mid(d,a);
   pave(a,ab,da);pave(ab,b,bd);pave(da,bd,d);pave(ab,bd,da);return
  }
  tri(c,...[a,b,d].map(([x,z])=>vert(c,[x,YR(x,z)+.085,z],UP,[(x*.977-z*.213)/1.45,(x*.213+z*.977)/1.45])))
 }
 for(const t of triangulate(plaza).t)pave(...t);
 const inner=grow(r,-4.5);slab(inner,M.sandstone,y+1.5,y+17);
 inner.forEach((a,i)=>{
  const b=inner[(i+1)%inner.length],L=Math.hypot(b[0]-a[0],b[1]-a[1]),n=L>46?9:6;
  const at=t=>a.map((x,k)=>x+(b[k]-x)*t/n);
  const front=n===9&&b[0]>a[0];
  for(let j=0;j<n;j++){
   const door=front&&j>=3&&j<=5;
   facadePhoto(door?M.museumEntrance:M.museumWindows,at(j+.12),at(j+.88),y+1.51,y+17)
  }
  const end=r[(i+1)%r.length];
  if(n===9)facadePhoto(M.museumFrieze,r[i],end,y+17,y+20.5);
  if(front)for(const u of [.15,.85]){
   const x=r[i][0]+u*(end[0]-r[i][0])+1.4,z=r[i][1]+u*(end[1]-r[i][1])-2.2;
   lathe(x,z,[[.43,y],[.43,y+.7],[.23,y+1],[.16,y+5.2],[.32,y+5.4]],M.metal,12);
   for(const t of [-1,0,1]){
    const h=y+(t?5.55:6.5),X=x+t*.76,Z=z+t*.48;
    if(t){
     const arm=[[-.095,-.095],[.095,-.095],[.095,.095],[-.095,.095]];
     loft([[x,z],[X,Z]].map(([a,b])=>arm.map(([w,v])=>[a-.54*w,y+5.24+v,b+.84*w])),M.metal,true)
    }
    lathe(X,Z,[[.11,y+5.15],[.14,h],[.28,h+.12]],M.metal,10);
    lathe(X,Z,[[.21,h+.12],[.4,h+.34],[.36,h+.72],[.05,h+.92]],M.white,12)
   }
  }
 });
 lathe(cx,cz,[[8,y+23.4],[7.8,y+25],[6,y+27],[3,y+28],[.01,y+28.5]],M.metal);
 columns(grow(r,-.9),y+1.5,15.5,1,5.1,M.cornice);solid({o:r,h:[]},M.cornice,y+17,y+20.5,true);cornice(r,y+21);solid({o:grow(r,-6),h:[]},M.sandstone,y+21,y+23.4)});
// Heydər Əliyev Palace: tall slender colonnade over glass
mark2(211468839,(r,b,y,y0)=>{solid({o:grow(r,1.5),h:[]},M.concrete,y0-1.5,y+1);solid({o:grow(r,-4),h:[]},M.glass,y+1,y+17);columns(grow(r,-.8),y+1,16,.55,5,M.white);solid({o:r,h:[]},M.white,y+17,y+20.5,true);solid({o:grow(r,-9),h:[]},M.sandstone,y+20.5,y+26)});
// Təzəpir mosque: stone cube, gilded dome, two minarets
mark2(174900792,(r,{cx,cz},y)=>{solid({o:r,h:[]},M.arcade,y-1.5,y+6.6);solid({o:r,h:[]},M.sandstone,y+6.6,y+12.5);cornice(r,y+13);merlons(r,y+13.1,M.cornice,1.6,1,.7,true);lathe(cx,cz,[[9.2,y+13],[9.2,y+16.5],[9.6,y+16.8]],M.arcade,24);dome(cx,cz,9,y+17,M.gold,1.05,28);for(const q of street(r).c.slice(0,2)){const x=q[0]+(cx-q[0])*.06,z=q[1]+(cz-q[1])*.06;lathe(x,z,[[2.2,y-1.5],[2,y+13],[1.6,y+13.5],[1.4,y+30],[2.3,y+30.8],[2.3,y+32],[1.3,y+32.05],[1.2,y+37],[1.6,y+37.2],[.1,y+41.5]],M.sandstone,14)}});
// Presidential office: plain fallback, normally replaced by the purchased model
mark2(152302601,(r,b,y,y0)=>{const H=39;solid({o:grow(r,1),h:[]},M.concrete,y0-1.5,y+1);solid({o:r,h:[]},M.towerW,y+1,y+H);solid({o:grow(r,.5),h:[]},M.white,y+H,y+H+1.6,true)});
// Milli Məclis: finned stone podium, round glass dome over the chamber, two 12-storey slabs. Outlines from OSM, checked against aerial imagery; heights estimated from storeys and photos.
{let floor=0;
mark2(152321342,(r,{cx,cz},y,y0)=>{floor=y;const Y1=y+1.2,FT=y+10.6,RT=y+14;
 solid({o:grow(r,.9),h:[]},M.concrete,y0-1.5,Y1,true);solid({o:grow(r,-2.2),h:[]},M.glass,Y1,FT);
 // thin stone fins around the whole podium, paired with a dark band behind them
 r.forEach((a,i)=>{const b=r[(i+1)%r.length],L=Math.hypot(b[0]-a[0],b[1]-a[1]);if(L<6)return;const d=[(b[0]-a[0])/L,(b[1]-a[1])/L],n=[d[1],-d[0]],k=Math.round(L/1.9);for(let j=0;j<=k;j++){const c=[a[0]+d[0]*L*j/k,a[1]+d[1]*L*j/k];boxAt(M.white,c,d,n,-.17,.17,-1.7,-.25,Y1,FT)}});
 solid({o:grow(r,.35),h:[]},M.white,FT,RT,true);solid({o:grow(r,.55),h:[]},M.cornice,RT-.45,RT,true);solid({o:grow(r,-1.2),h:[]},M.concrete,RT,RT+.25,true);
 // round chamber: drum and shallow blue glass dome
 const dome=byId(152322101),q=box(dome),R=18.9;lathe(q.cx,q.cz,[[R+.5,RT],[R+.5,RT+1.5],[R,RT+1.55]],M.white,40);lathe(q.cx,q.cz,[[R,RT+1.5],[R*.93,RT+3],[R*.78,RT+4.6],[R*.55,RT+5.9],[R*.28,RT+6.6],[.05,RT+6.8]],M.aquaticGlass,40);
 for(let i=0;i<20;i++){const t=i*Math.PI/10,d=[Math.cos(t),Math.sin(t)],n=[-d[1],d[0]];const P=[[R,RT+1.5],[R*.93,RT+3],[R*.78,RT+4.6],[R*.55,RT+5.9],[R*.28,RT+6.6]];for(let j=0;j+1<P.length;j++){const p=(e,w)=>[q.cx+d[0]*e[0]+n[0]*w,e[1]+.06,q.cz+d[1]*e[0]+n[1]*w];face4(M.white,p(P[j],-.09),p(P[j],.09),p(P[j+1],.09),p(P[j+1],-.09),null,true)}}
 // entrance front towards the Flame Towers square: wide steps, doors, roof flag
 const A=[-1202.8,-831.6],B=[-1151.9,-897.6];let e=0,bd=1e9;r.forEach((p,i)=>{const w=r[(i+1)%r.length],m=[(p[0]+w[0])/2,(p[1]+w[1])/2],k=Math.hypot(m[0]-(A[0]+B[0])/2,m[1]-(A[1]+B[1])/2);if(k<bd){bd=k;e=i}});const a=r[e],b=r[(e+1)%r.length],L=Math.hypot(b[0]-a[0],b[1]-a[1]),d=[(b[0]-a[0])/L,(b[1]-a[1])/L],n=[d[1],-d[0]],c=[(a[0]+b[0])/2,(a[1]+b[1])/2];
 const g=YR(c[0]+n[0]*8,c[1]+n[1]*8),st=Math.max(3,Math.min(26,Math.ceil((Y1-g)/.17)));for(let j=0;j<st;j++)boxAt(M.cornice,c,d,n,-21,21,.5,1.2+(j+1)*.32,g-1,Y1-j*(Y1-g)/st-.02);
 for(let j=-3;j<=3;j++)boxAt(M.metal,c,d,n,j*3.2-.07,j*3.2+.07,-2.1,-1.95,Y1,Y1+3.4);
 boxAt(M.metal,c,d,n,-.09,.09,-6.1,-5.9,RT,RT+11);{const F=(u,h)=>[c[0]-n[0]*6+d[0]*u,RT+h,c[1]-n[1]*6+d[1]*u],ch=chunk(M.flag,c[0],c[1]);for(const w of[1,-1]){const N=[n[0]*w,0,n[1]*w],v=(u,h,x,t)=>vert(ch,F(u,h),N,[x,t]);quad(ch,v(.1,8.4,0,0),v(4.9,8.4,1,0),v(4.9,10.8,1,1),v(.1,10.8,0,1))}}
 records[records.length-1].signY=y+12;records[records.length-1].face=n;records[records.length-1].id=152322101});
done.push(152322101);
for(const id of[152321249,299232551])mark2(id,(r,b,y,y0)=>{const g=Math.min(floor,y),T=g+47,f=frame(r),n=12,h=(T-g-3)/n;
 solid({o:grow(r,-.7),h:[]},M.glass,y0-1.5,T+.6);for(let i=0;i<=n;i++)solid({o:grow(r,-.42),h:[]},M.white,g+2+i*h-.75,g+2+i*h+.2,true);
 const um=(f.u0+f.u1)/2,vm=(f.v0+f.v1)/2,w=f.u1-f.u0,k=Math.round(w/1.55);
 // vertical stone ribs on the long sides, solid end walls split by a glazed slot
 for(const s of[f.v0,f.v1]){const o=s===f.v0?-1:1;for(let i=0;i<=k;i++){const u=f.u0+.2+(w-.4)*i/k;boxAt(M.white,[0,0],f.d,f.n,u-.19,u+.19,Math.min(s-o*.75,s+o*.12),Math.max(s-o*.75,s+o*.12),g-1,T)}}
 for(const s of[f.u0,f.u1]){const o=s===f.u0?-1:1,x0=Math.min(s-o*.8,s+o*.15),x1=Math.max(s-o*.8,s+o*.15);for(const[p,q]of[[f.v0-.1,vm-1.25],[vm+1.25,f.v1+.1]])boxAt(M.white,[0,0],f.d,f.n,x0,x1,p,q,g-1,T)}
 solid({o:grow(r,.2),h:[]},M.white,T+.6,T+3.4,true);solid({o:grow(r,-3),h:[]},M.concrete,T+3.4,T+5.6,true)});}
// Drama theatre: glazed front under a deep stone attic
mark2(174900796,(r,b,y,y0)=>{solid({o:grow(r,1.5),h:[]},M.concrete,y0-1.5,y+.8);solid({o:grow(r,-2.5),h:[]},M.glass,y+.8,y+12);columns(grow(r,-.6),y+.8,11.2,.4,4.6,M.white);solid({o:r,h:[]},M.sandstone,y+12,y+18,true);solid({o:grow(r,-10),h:[]},M.concrete,y+18,y+25)});
// Səadət Sarayı: Gothic mansion with a corner tower
mark2(387070885,(r,b,y)=>{solid({o:r,h:[]},M.arcade,y-1.5,y+6.6);solid({o:r,h:[]},M.classic,y+6.6,y+13.2);cornice(r,y+13.7);merlons(r,y+13.8,M.cornice,1.6,1.4,.7,true);const q=street(r).c[0],x=q[0]+(b.cx-q[0])*.15,z=q[1]+(b.cz-q[1])*.15;lathe(x,z,[[2.6,y-1],[2.6,y+19],[3,y+19.4],[.15,y+28]],M.sandstone,10)});
// Nizami museum: ground floor, tall niches, open parapet
mark2([40.36989,49.83635],(r,b,y)=>{solid({o:r,h:[]},M.school,y-1.5,y+4.4);cornice(r,y+4.8);solid({o:r,h:[]},M.arcade,y+4.8,y+11.4);solid({o:r,h:[]},M.sandstone,y+11.4,y+13.4);cornice(r,y+13.9);merlons(r,y+14,M.white,1.1,1.5,.3)});
done.metro=metro;
Object.assign(done,{grow,face4,norm,cross,sub});done.lathe=lathe;return done};
