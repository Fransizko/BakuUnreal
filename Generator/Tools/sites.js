// Real 3D fronts (arches, window reveals, columns, balustrades) for buildings the player walks up to.
// Outlines from OSM; proportions measured by eye on openly licensed photographs. Heights are estimates.
module.exports=function(k){const {M,solid,chunk,vert,quad,tri,triangulate,YR,UP,area,lathe,grow,face4,boxAt,surface,norm,cross,sub,box,frame,inside}=k;
 const len=(a,b)=>Math.hypot(b[0]-a[0],b[1]-a[1]),ccw=r=>area(r)<0?r.slice().reverse():r.slice();
 const edge=(a,b)=>{const L=len(a,b),d=[(b[0]-a[0])/L,(b[1]-a[1])/L];return{L,d,n:[d[1],-d[0]]}};
 const outline=h=>{const u0=h.u-h.w/2,u1=h.u+h.w/2,y1=h.y+h.h;if(!h.arch)return[[u0,h.y],[u1,h.y],[u1,y1],[u0,y1]];const r=h.w/2,s=h.rise??r,c=y1-s,o=[[u0,h.y],[u1,h.y]];for(let i=0;i<=10;i++){const t=i/10*Math.PI;o.push([h.u+Math.cos(t)*r,c+Math.sin(t)*s])}return o};
 // a wall with real openings; a->b runs counter-clockwise around the building
 function panel(m,a,b,y0,y1,holes=[],{uv=4,off=0}={}){const {L,d,n}=edge(a,b);if(L<.05||y1-y0<.05)return;const N=[n[0],0,n[1]],P=(u,y,o)=>[a[0]+d[0]*u+n[0]*o,y,a[1]+d[1]*u+n[1]*o];holes=holes.filter(h=>h.u-h.w/2>.12&&h.u+h.w/2<L-.12&&h.y>=y0+.02&&h.y+h.h<y1-.05);
  const c=chunk(m,a[0],a[1]),T=triangulate([[0,y0],[L,y0],[L,y1],[0,y1]],holes.map(h=>outline(h).reverse()));for(const t of T.t)tri(c,...t.map(p=>vert(c,P(p[0],p[1],off),N,[p[0]/uv,p[1]/uv])));
  for(const h of holes){const o=outline(h),D=h.depth??.35,rm=h.reveal??m,rc=chunk(rm,a[0],a[1]);for(let i=0;i<o.length;i++){const p=o[i],q=o[(i+1)%o.length],l=Math.hypot(q[0]-p[0],q[1]-p[1]);if(l<.01)continue;const nx=-(q[1]-p[1])/l,ny=(q[0]-p[0])/l,R=[d[0]*nx,ny,d[1]*nx];quad(rc,vert(rc,P(p[0],p[1],off),R,[0,0]),vert(rc,P(q[0],q[1],off),R,[l/uv,0]),vert(rc,P(q[0],q[1],off-D),R,[l/uv,D/uv]),vert(rc,P(p[0],p[1],off-D),R,[0,D/uv]))}
   if(h.back!==null){const bm=h.back??M.pane,bc=chunk(bm,a[0],a[1]),wx=Math.max(1,Math.round(h.w/2)),wy=Math.max(1,Math.round(h.h/2.8)),k0=Math.abs(Math.round((a[0]+h.u)*3.7+(a[1]+h.y)*5.3))%16;for(const t of triangulate(o,[]).t)tri(bc,...t.map(p=>vert(bc,P(p[0],p[1],off-D),N,[((k0&3)+((p[0]-h.u)/h.w+.5)*wx)/4,((k0>>2)+(p[1]-h.y)/h.h*wy)/4])))}
   const f=h.frame;if(f!==undefined&&f!==null){const B=(u0,u1,v0,v1)=>boxAt(f,a,d,n,u0,u1,off-D,off-D+.09,v0,v1),t=.07,tp=h.arch?h.y+h.h-(h.rise??h.w/2):h.y+h.h;B(h.u-h.w/2,h.u-h.w/2+t,h.y,tp);B(h.u+h.w/2-t,h.u+h.w/2,h.y,tp);B(h.u-t/2,h.u+t/2,h.y,h.y+h.h-.05);for(let i=0;i<=(h.rows??2);i++){const y=h.y+(tp-h.y)*i/(h.rows??2);B(h.u-h.w/2,h.u+h.w/2,y,Math.min(y+t,h.y+h.h))}}
   if(h.sill!==undefined)boxAt(h.sill,a,d,n,h.u-h.w/2-.18,h.u+h.w/2+.18,off,off+.22,h.y-.18,h.y)}}
 const band=(r,m,y0,y1,o)=>solid({o:grow(r,o),h:[]},m,y0,y1,true,m);
 const each=(r,fn)=>{const q=ccw(r);q.forEach((a,i)=>{const b=q[(i+1)%q.length];fn(a,b,edge(a,b),i)})};
 const strip=(m,a,e,u0,u1,o0,o1,y0,y1)=>boxAt(m,a,e.d,e.n,u0,u1,o0,o1,y0,y1);
 // balustrade with posts between two points
 function rail(m,a,b,y,{h=1,step=3.2,post=.42,finial=true,bal=.34}={}){const e=edge(a,b),k=Math.max(1,Math.round(e.L/step));strip(m,a,e,0,e.L,-.22,.12,y,y+.14);strip(m,a,e,0,e.L,-.24,.14,y+h-.16,y+h);for(let i=0;i<=k;i++){const u=e.L*i/k;strip(m,a,e,u-post/2,u+post/2,-.3,.2,y,y+h+.1);if(finial){const p=[a[0]+e.d[0]*u-e.n[0]*.05,a[1]+e.d[1]*u-e.n[1]*.05];lathe(p[0],p[1],[[.2,y+h+.1],[.27,y+h+.26],[.2,y+h+.44],[.03,y+h+.58]],m,8)}if(i<k){const w=e.L/k,q=Math.max(1,Math.floor((w-post)/bal));for(let j=0;j<q;j++){const v=u+post/2+(w-post)*(j+.5)/q;strip(m,a,e,v-.07,v+.07,-.12,.02,y+.14,y+h-.16)}}}}
 const column=(m,x,z,y0,y1,r)=>lathe(x,z,[[r*1.45,y0],[r*1.45,y0+.25],[r*1.1,y0+.4],[r,y0+.6],[r*.86,y1-.8],[r*1.05,y1-.6],[r*1.4,y1-.25],[r*1.5,y1]],m,12);
 const at=(a,e,u,o)=>[a[0]+e.d[0]*u+e.n[0]*o,a[1]+e.d[1]*u+e.n[1]*o];

 // ---------------- Hökumət Evi
 function government(r,y,y0){const ST=M.govStone,CO=M.cornice,WD=M.trunk;solid({o:grow(ccw(r),2.4),h:[]},CO,y0-2,y+.55,false,M.flagDeck);solid({o:grow(ccw(r),1.2),h:[]},CO,y+.4,y+1.1,false,M.flagDeck);const Y=y+1.1;
  // ground storey: deep arcade
  each(r,(a,b,e)=>{const n=Math.max(1,Math.round((e.L-1)/4.6)),h=[];if(e.L>3.5)for(let i=0;i<n;i++){const u=e.L*(i+.5)/n;h.push({u,w:Math.min(2.7,e.L/n-1.3),y:Y+.05,h:7.3,arch:1,depth:1.3,frame:WD,rows:3});h.push({u,w:1.5,y:Y+8,h:1.35,depth:.4,frame:WD,rows:1})}panel(ST,a,b,y0-1,Y+10.4,h);for(let i=0;i<=n;i++){const u=Math.min(e.L-.3,Math.max(.3,e.L*i/n));strip(ST,a,e,u-.42,u+.42,0,.32,Y,Y+9.6)}});
  band(ccw(r),CO,Y+9.9,Y+10.7,.75);band(ccw(r),CO,Y+7.75,Y+7.95,.18);
  const TW=[[0,1,25],[6,7,5],[11,12,10],[20,21,19]].map(([i,j,l])=>{const p=k.byId(152809510),a=p[i],b=p[j],d=p[l];return ccw([a,b,[b[0]+d[0]-a[0],b[1]+d[1]-a[1]],d])});
  const B0=Y+10.7,B1=Y+37;const near=p=>TW.some(t=>inside(grow(t,.6),p[0],p[1]));
  // wings: five storeys of real windows between pilasters
  each(r,(a,b,e)=>{const m=[(a[0]+b[0])/2,(a[1]+b[1])/2];if(near(m)&&near(at(a,e,.4,-.4))&&near(at(a,e,e.L-.4,-.4)))return;const n=Math.max(1,Math.round(e.L/3.9)),h=[];for(let i=0;i<n;i++)for(let f=0;f<5;f++){const u=e.L*(i+.5)/n;if(near(at(a,e,u,-.5)))continue;h.push({u,w:1.55,y:B0+1.2+f*5.15,h:f===4?2.2:2.9,arch:f===0||f===4?1:0,depth:.42,frame:WD,sill:CO})}panel(ST,a,b,B0,B1,h);for(let i=0;i<=n;i+=1){const u=Math.min(e.L-.2,Math.max(.2,e.L*i/n));if(near(at(a,e,u,-.5)))continue;strip(ST,a,e,u-.26,u+.26,0,.24,B0,B1-1.2)}});
  {const T=triangulate(ccw(r),[]);const c=chunk(M.roof,r[0][0],r[0][1]);for(const t of T.t)tri(c,...t.map(p=>vert(c,[p[0],B1,p[1]],UP,[p[0]/16,p[1]/16])))}
  band(ccw(r),CO,B0+20.2,B0+20.55,.32);band(ccw(r),CO,B1-1.1,B1-.75,.45);band(ccw(r),CO,B1-.35,B1+.35,.95);
  each(grow(ccw(r),.4),(a,b,e)=>{const k2=Math.max(1,Math.round(e.L/2.3));for(let i=0;i<k2;i++){const q=at(a,e,e.L*(i+.5)/k2,-.35);if(near(q))continue;lathe(q[0],q[1],[[.34,B1+.35],[.3,B1+1.5],[.42,B1+1.6],[.05,B1+2.9]],ST,6)}if(!near(at(a,e,e.L/2,-.35)))strip(ST,a,e,0,e.L,-.5,-.2,B1+.35,B1+1.2)});
  // four towers with two tiers of loggias
  for(const t of TW){const H=B0+42;solid({o:grow(t,-3.2),h:[]},ST,B0,H-.5,false,M.roof);
   each(t,(a,b,e)=>{const c=e.L/2,s=e.L*.32,h=[];for(const [y,hh,sh] of [[B0+1.5,14.2,8.6],[B0+19.6,13.6,8.2]]){h.push({u:c,w:e.L*.27,y,h:hh,arch:1,depth:2.7,back:M.pane});for(const q of[-1,1]){h.push({u:c+q*s,w:e.L*.125,y,h:sh,arch:1,depth:2.7,back:M.pane});h.push({u:c+q*s,w:1.35,y:y+sh+1.5,h:1.35,arch:1,rise:.675,depth:.5,frame:WD,rows:1})}}for(let i=0;i<5;i++)h.push({u:c+(i-2)*e.L*.13,w:1.15,y:B0+36.2,h:2.5,arch:1,depth:.5,frame:WD,rows:1});panel(ST,a,b,B0,H,h);
    for(const [y,hh] of [[B0+1.5,14.2],[B0+19.6,13.6]]){const W=e.L*.27;for(const q of[-.5,.5]){const p=at(a,e,c+q*W*.62,-1.1);column(CO,p[0],p[1],y,y+hh-W/2-.2,.34)}const A=at(a,e,c-W/2,-.35),Bp=at(a,e,c+W/2,-.35);rail(CO,A,Bp,y,{h:1.05,step:9,finial:false});for(const f of[4.6,9])strip(CO,a,e,c-W/2,c+W/2,-2.6,-2.2,y+f,y+f+.4);for(const q of[-1,1])strip(ST,a,e,c+q*(e.L*.215)-.32,c+q*(e.L*.215)+.32,0,.36,y-1,y+hh+.8)}
    for(const u of[.55,e.L-.55])strip(ST,a,e,u-.55,u+.55,0,.42,B0,H-1)});
   for(const [y,o] of [[B0+17.3,.55],[B0+18,.8],[B0+34.9,.6],[B0+40.6,.7]])band(t,CO,y,y+.5,o);band(t,CO,H-.4,H+.5,1.25);
   each(grow(t,.7),(a,b,e)=>{const q=Math.round(e.L/1.5);strip(ST,a,e,0,e.L,-.5,-.1,H+.5,H+1.3);for(let i=1;i<q;i++){const p=at(a,e,e.L*i/q,-.3);lathe(p[0],p[1],[[.3,H+1.3],[.27,H+2],[.04,H+3]],ST,6)}});
   for(const p of grow(t,.2))lathe(p[0],p[1],[[1.05,H+.5],[.95,H+2.6],[1.2,H+2.8],[.72,H+3.3],[.62,H+5.2],[.8,H+5.4],[.06,H+9.6]],ST,8)}
  // broad steps on the sea side court
  const p=k.byId(152809510),a=p[18],b=p[13],e=edge(a,b);for(let j=0;j<7;j++)boxAt(M.flagDeck,a,e.d,[-e.n[0],-e.n[1]],2,e.L-2,-20,2.6+j*.42,y0-2,Y-.16*(j+1));
 }

 // ---------------- Kukla Teatrı
 function puppet(r,y,y0){const YW=M.plasterYellow,W=M.white,Y=y+.35,H=Y+8.9;const q=ccw(r);let fi=0,bd=-1e9;q.forEach((a,i)=>{const b=q[(i+1)%q.length],e=edge(a,b),s=e.L>20?-e.n[0]*.57+e.n[1]*.82:-9;if(s>bd){bd=s;fi=i}});
  solid({o:grow(q,.35),h:[]},M.sandstone,y0-1.5,Y+1.35,false,M.sandstone);
  const orn=(a,e,u,y,s=1)=>{const p=at(a,e,u,.12);for(const [rx,ry,o] of [[.62*s,.86*s,.10],[.4*s,.6*s,.2]]){const c=chunk(o>.15?YW:W,p[0],p[1]),N=[e.n[0],0,e.n[1]],ce=vert(c,[p[0]+e.n[0]*o,y,p[1]+e.n[1]*o],N,[.5,.5]);let f,l;for(let i=0;i<=18;i++){const t=i/18*Math.PI*2,v=vert(c,[p[0]+e.n[0]*o+e.d[0]*Math.cos(t)*rx,y+Math.sin(t)*ry,p[1]+e.n[1]*o+e.d[1]*Math.cos(t)*rx],N,[.5,.5]);if(i)tri(c,ce,l,v);l=v}}};
  const pil=(a,e,u,w=.72)=>{strip(W,a,e,u-w/2-.1,u+w/2+.1,0,.3,Y+1.35,Y+1.75);strip(W,a,e,u-w/2,u+w/2,0,.2,Y+1.75,Y+7);strip(W,a,e,u-w/2-.12,u+w/2+.12,0,.34,Y+7,Y+7.35);for(const s of[-1,1])strip(W,a,e,u+s*(w/2-.06)-.09,u+s*(w/2-.06)+.09,.2,.34,Y+6.6,Y+7)};
  const win=(a,e,u,h)=>{h.push({u,w:1.25,y:Y+1.55,h:3.55,depth:.32,frame:M.trunk,rows:2,reveal:W});for(const s of[-1,1])strip(W,a,e,u+s*.95-.27,u+s*.95+.27,0,.12,Y+1.5,Y+6.75);strip(W,a,e,u-1.22,u+1.22,0,.14,Y+5.15,Y+6.55);strip(W,a,e,u-1.35,u+1.35,0,.3,Y+6.55,Y+6.75);orn(a,e,u,Y+5.95,.8)};
  q.forEach((a,i)=>{const b=q[(i+1)%q.length],e=edge(a,b),h=[];if(i===fi){const F=x=>(x-80)/1340*e.L;for(const x of[215,427,1277])win(a,e,F(x),h);panel(YW,a,b,Y+1.35,Y+7.4,h);for(const x of[97,338,508,1180,1370])pil(a,e,F(x));
     // projecting centre with the portal
     const u0=F(585),u1=F(1110),A=at(a,e,u0,.75),B=at(a,e,u1,.75),ce=edge(A,B),G=x=>F(x)-u0,ch=[];for(const x of[680,1010]){ch.push({u:G(x),w:.95,y:Y+1.55,h:3.55,depth:.32,frame:M.trunk,rows:2,reveal:W});for(const s of[-1,1])strip(W,A,ce,G(x)+s*.72-.2,G(x)+s*.72+.2,0,.12,Y+1.5,Y+6.75);orn(A,ce,G(x),Y+6.05,.72)}
     ch.push({u:G(845),w:1.95,y:Y+.05,h:4.2,depth:.55,back:M.trunk,reveal:W,frame:M.trunk,rows:4});panel(YW,A,B,Y+.02,Y+7.4,ch);solid({o:ccw([at(a,e,u0,-.3),at(a,e,u1,-.3),B,A]),h:[]},YW,Y+7.3,Y+7.45);for(const [p1,p2] of [[at(a,e,u0,0),A],[B,at(a,e,u1,0)]])panel(YW,p1,p2,Y+.02,Y+7.4,[]);
     {const c=G(845);for(let j=0;j<16;j++){const t0=j/16*Math.PI,t1=(j+1)/16*Math.PI,R0=1.12,R1=1.85,cy=Y+4.95,K=chunk(W,A[0],A[1]),N=[ce.n[0],0,ce.n[1]],P=(t,R)=>{const w=at(A,ce,c+Math.cos(t)*R,.16);return[w[0],cy+Math.sin(t)*R*.98,w[1]]};quad(K,vert(K,P(t0,R0),N,[0,0]),vert(K,P(t0,R1),N,[0,1]),vert(K,P(t1,R1),N,[1,1]),vert(K,P(t1,R0),N,[1,0]))}for(const s of[-1,1])strip(W,A,ce,c+s*1.48-.37,c+s*1.48+.37,0,.17,Y+.05,Y+4.95);strip(W,A,ce,c-1.12,c+1.12,0,.1,Y+4.25,Y+5.4);orn(A,ce,c,Y+5.35,1.05)}
     for(const x of[622,740,945,1073])pil(A,ce,G(x),.7);for(let j=0;j<6;j++)strip(M.sandstone,A,ce,G(845)-2.4-j*.12,G(845)+2.4+j*.12,.02,.35+j*.33,y0-1.2,Y+.03-j*.16);
     // entablature, parapet and lamps of the centre
     const cr=ccw([at(a,e,u0-.1,-6),at(a,e,u1+.1,-6),at(a,e,u1+.1,.85),at(a,e,u0-.1,.85)]);solid({o:cr,h:[]},YW,Y+7.4,H+.25,false,M.roof);band(cr,W,Y+7.4,Y+7.75,.12);band(cr,W,H-.35,H+.3,.6);for(let j=0;j<22;j++)strip(W,A,ce,ce.L*(j+.5)/22-.13,ce.L*(j+.5)/22+.13,.1,.55,H-.65,H-.35);rail(W,at(A,ce,.1,.3),at(A,ce,ce.L-.1,.3),H+.3,{h:1.15,step:2.6});
     const pc=[(cr[0][0]+cr[1][0]+cr[2][0]+cr[3][0])/4,(cr[0][1]+cr[1][1]+cr[2][1]+cr[3][1])/4];for(let j=0;j<4;j++)k.face(M.mansard,[cr[j][0],H+.3,cr[j][1]],[cr[(j+1)%4][0],H+.3,cr[(j+1)%4][1]],[pc[0],H+3.1,pc[1]],[pc[0],H-9,pc[1]],true,4);
     // two zinc domes with needles
     for(const x of[455,1235]){const p=at(a,e,F(x),-4.4);lathe(p[0],p[1],[[2.15,H+.2],[2.15,H+1.1],[2.05,H+1.15],[1.98,H+2],[1.7,H+3],[1.2,H+3.9],[.72,H+4.4],[.7,H+5],[.92,H+5.1],[.86,H+5.35],[.5,H+5.75],[.3,H+6.3],[.12,H+6.8],[.02,H+10]],M.metal,24)}
   }else{const n=Math.floor((e.L-1.6)/3.9);if(e.L>4.4)for(let j=0;j<n;j++)win(a,e,e.L*(j+.5)/n,h);panel(YW,a,b,Y+1.35,Y+7.4,h);if(e.L>4.4)for(let j=0;j<=n;j++)pil(a,e,Math.min(e.L-.45,Math.max(.45,e.L*j/n)))}});
  solid({o:q,h:[]},YW,Y+7.35,H,false,M.roof);band(q,W,Y+7.4,Y+7.75,.14);band(q,W,H-.35,H+.15,.62);each(grow(q,.12),(a,b,e,i)=>{const n=Math.round(e.L/1.15);for(let j=0;j<n;j++)strip(W,a,e,e.L*(j+.5)/n-.12,e.L*(j+.5)/n+.12,0,.4,H-.62,H-.35);if(e.L>1.5)rail(W,a,b,H+.15,{h:1.1,step:3})});
 }

 // ---------------- Filarmoniya
 function philharmonic(r,F,y0){const YW=M.plasterYellow,W=M.white,main=ccw([[-684,-169],[-624,-203],[-651,-254],[-700,-230],[-694,-219],[-687,-190]]),T=F+10.6;
  const low=(a,b)=>{let l=1e9,h=-1e9;for(let i=0;i<=8;i++){const v=YR(a[0]+(b[0]-a[0])*i/8,a[1]+(b[1]-a[1])*i/8);l=Math.min(l,v);h=Math.max(h,v)}return[l,h]};
  each(main,(a,b,e)=>{const [l,g]=low(a,b),n=Math.max(1,Math.round(e.L/4.1)),h=[];for(let i=0;i<n;i++){const u=e.L*(i+.5)/n;h.push({u,w:1.45,y:F+6,h:3,arch:1,depth:.35,frame:M.trunk,rows:2,reveal:W,sill:W});h.push({u,w:1.4,y:F+1,h:3.1,depth:.35,frame:M.trunk,rows:2,reveal:W,sill:W});const p=at(a,e,u,0),gy=YR(p[0],p[1]);if(gy<F-4.4)h.push({u,w:1.3,y:F-3.5,h:2.3,arch:1,rise:.3,depth:.35,frame:M.trunk,rows:1,reveal:W});if(gy<F-7.6)h.push({u,w:1.2,y:F-6.6,h:1.7,depth:.35,frame:M.trunk,rows:1,reveal:W})}
   panel(YW,a,b,l-1.5,T,h);for(let i=0;i<=n;i++){const u=Math.min(e.L-.35,Math.max(.35,e.L*i/n));strip(W,a,e,u-.3,u+.3,0,.16,F+.3,T-.8)}strip(W,a,e,0,e.L,0,.3,F-.1,F+.25);strip(W,a,e,0,e.L,0,.22,F+4.95,F+5.3);strip(M.sandstone,a,e,0,e.L,0,.2,l-1.5,Math.min(l+.9,F-.1));for(let i=0;i<n;i++){const u=e.L*(i+.5)/n;strip(W,a,e,u-.95,u+.95,0,.2,F+9.1,F+9.25)}
   if(e.L>45)// timber gallery on the long fronts
    {const c=e.L*.5,wd=M.trunk;for(let i=0;i<9;i++){const u=c-10+i*2.5;strip(wd,a,e,u-.1,u+.1,.9,1.05,F+5.2,F+9.2)}strip(wd,a,e,c-10.2,c+10.2,.0,1.15,F+5,F+5.25);strip(wd,a,e,c-10.2,c+10.2,.85,1.1,F+6.1,F+6.25);strip(wd,a,e,c-10.4,c+10.4,0,1.45,F+9.2,F+9.4);for(let i=0;i<40;i++)strip(wd,a,e,c-10+i*.5,c-10+i*.5+.06,.93,1.0,F+5.25,F+6.1)}});
  {const t=triangulate(main,[]),c=chunk(M.roof,main[0][0],main[0][1]);for(const q of t.t)tri(c,...q.map(p=>vert(c,[p[0],T,p[1]],UP,[p[0]/16,p[1]/16])))}
  band(main,W,T-.75,T-.45,.3);band(main,W,T-.25,T+.2,.65);each(grow(main,.2),(a,b)=>rail(W,a,b,T+.2,{h:.95,step:3.6}));
  // low ribbed dome over the hall
  const mc=[main.reduce((s,p)=>s+p[0],0)/main.length+6,main.reduce((s,p)=>s+p[1],0)/main.length+2];lathe(mc[0],mc[1],[[10.4,T],[10.4,T+1.8],[10.9,T+2],[10.2,T+2.4],[8.6,T+4],[6,T+5.3],[2.6,T+6.1],[2.4,T+7.4],[2.7,T+7.6],[.2,T+8.9]],M.bayilBronze,16);for(let i=0;i<16;i++){const t=i*Math.PI/8,p=[mc[0]+Math.cos(t)*10.5,mc[1]+Math.sin(t)*10.5];lathe(p[0],p[1],[[.24,T],[.24,T+2]],W,6)}
  // twin towers: yellow shafts, white open belfries, small domes
  for(const [x,z] of [[-688,-222],[-680.5,-177]]){const d=[.866,-.5],n=[.5,.866],s=2.9,sq=s=>ccw([[-1,-1],[1,-1],[1,1],[-1,1]].map(([u,v])=>[x+d[0]*u*s+n[0]*v*s,z+d[1]*u*s+n[1]*v*s])),t=sq(s);each(t,(a,b,e)=>{panel(YW,a,b,F-1,F+16.5,[{u:e.L/2,w:1.5,y:F+11.6,h:3.2,arch:1,depth:.4,frame:M.trunk,reveal:W,sill:W},{u:e.L/2,w:1.4,y:F+6.2,h:2.8,arch:1,depth:.35,frame:M.trunk,reveal:W}]);for(const u of[.35,e.L-.35])strip(W,a,e,u-.35,u+.35,0,.15,F,F+16)});solid({o:t,h:[]},YW,F+16.3,F+16.6);band(t,W,F+10.7,F+11.05,.25);band(t,W,F+16.1,F+16.8,.6);each(grow(t,.25),(a,b)=>rail(W,a,b,F+16.8,{h:.9,step:2.6}));
   const u=sq(1.75);each(u,(a,b,e)=>{panel(W,a,b,F+16.8,F+22.4,[{u:e.L/2,w:1.55,y:F+18,h:3.4,arch:1,depth:.45,back:null}]);panel(W,b,a,F+16.8,F+22.4,[{u:e.L/2,w:1.55,y:F+18,h:3.4,arch:1,depth:.02,back:null}],{off:.45})});band(u,W,F+22.2,F+22.7,.45);lathe(x,z,[[1.35,F+22.7],[1.35,F+24.4],[1.7,F+24.6],[1.55,F+25],[1.3,F+25.8],[.75,F+26.6],[.25,F+27],[.2,F+27.6],[.32,F+27.8],[.03,F+29.4]],W,16)}
  // garden rotunda and the little corner pavilion
  const round=(cx,cz,R,H,bays,dome)=>{const p=[...Array(bays)].map((_,i)=>[cx+Math.cos(i/bays*Math.PI*2)*R,cz+Math.sin(i/bays*Math.PI*2)*R]);each(p,(a,b,e)=>{const h=R>8?[{u:e.L/2,w:e.L*.46,y:F+.3,h:H*.56,depth:.3,back:M.trunk,frame:M.trunk,rows:3,reveal:W},{u:e.L/2,w:1.5,y:F+H*.7,h:1.1,arch:1,rise:.55,depth:.3,frame:W,rows:1,reveal:W}]:[{u:e.L/2,w:e.L*.5,y:F+1,h:H*.6,arch:1,depth:.25,frame:M.trunk,reveal:W}];const [l]=low(a,b);panel(YW,a,b,l-1.2,F+H,h);strip(W,a,e,-.3,.3,-.1,.22,F-.1,F+H-.4)});solid({o:ccw(p),h:[]},YW,F+H-.1,F+H,false,M.roof);band(ccw(p),W,F+H-.45,F+H+.25,.55);lathe(cx,cz,dome.map(([q,h])=>[q*R,F+H+h]),M.bayilBronze,bays*2)};
  round(-689.5,-205,13.6,6.6,16,[[1,.25],[.94,1],[.78,2],[.55,2.8],[.33,3.2],[.3,4.2],[.36,4.4],[.18,5.2],[.02,6.6]]);round(-699,-171,4.7,4.8,10,[[1.04,.25],[.95,1.1],[.7,2],[.35,2.6],[.05,3.4]]);
 }

 // ---------------- Park Bulvar
 function parkBulvar(r,F,y0){F=y0+.38;const W=M.white,G=M.glass,q=ccw(r),f=frame(q);solid({o:grow(q,.4),h:[]},M.flagDeck,y0-2,F+.35,false,M.flagDeck);
  // white ribbons over recessed glazing
  for(let i=0;i<5;i++){const y=F+.35+i*4.8,o=i===0?-3.2:-1.7-(i===4?2.4:0);solid({o:grow(q,o),h:[]},i===0?M.shop:G,y,y+4.8-(i<4?1.5:.8));solid({o:grow(q,i===4?-1.6:i===0?.7:.15),h:[]},W,y+4.8-1.5,y+4.8,true,i===4?M.roof:M.flagDeck);if(i<4)each(grow(q,.05),(a,b,e)=>{if(e.L>2.5){strip(M.metal,a,e,0,e.L,-.12,-.05,y+5.75,y+5.82);const n=Math.round(e.L/3);for(let j=0;j<=n;j++)strip(M.metal,a,e,e.L*j/n-.03,e.L*j/n+.03,-.12,-.05,y+4.8,y+5.8)}})}
  each(grow(q,-3.2),(a,b,e)=>{const n=Math.round(e.L/7);for(let j=0;j<n;j++){const p=at(a,e,e.L*(j+.5)/n,2.4);lathe(p[0],p[1],[[.42,F+.35],[.42,F+3.7]],W,12)}});
  // Both oval glass entrances are on the SHORT ends. The large glazed bay faces the avenue.
  const um=(f.u0+f.u1)/2,vm=(f.v0+f.v1)/2,half=(f.u1-f.u0)/2;
  const P=(u,v,h)=>{const p=f.at(um+u,vm+v);return [p[0],F+h,p[1]]};
  const rib=(a,b,w,m=W)=>{
   const v=norm(sub(b,a)),x=norm(cross(v,Math.abs(v[1])>.94?[1,0,0]:UP)),z=cross(v,x);
   const p=(a,i)=>a.map((t,k)=>t+w*.5*((i%3?1:-1)*x[k]+(i<2?1:-1)*z[k]));
   for(let i=0;i<4;i++)face4(m,p(a,i),p(b,i),p(b,(i+1)%4),p(a,(i+1)%4),null,true)
  };
  const grid=(J,N,fn)=>Array.from({length:J+1},(_,j)=>Array.from({length:N+1},(_,i)=>fn(j/J,i/N)));
  for(const s of [-1,1]){
   const u=s*(half-6);
   const g=grid(14,20,(t,a)=>{
    const angle=(a-.5)*Math.PI,rad=Math.sqrt(1-((t-.34)/.68)**2);
    return P(u+s*14*rad*Math.cos(angle),14*rad*Math.sin(angle),.35+31*t)
   });
   surface((t,a)=>(Math.floor(t*14)+Math.floor(a*20))%4?M.aquaticGlass:M.pane,g,[6,8]);
   for(let j=0;j<14;j++)for(let i=0;i<=20;i+=1)if((i+j)%2===0)
    for(const k of [-1,1])if(g[j+1][i+k])rib(g[j][i],g[j+1][i+k],.13,M.metal);
   const cap=P(u,0,31.75);
   for(let i=0;i<20;i++)face4(M.aquaticGlass,g[14][i],g[14][i+1],cap,P(u,0,31.7),null,true);
   const center=f.at(um+u+s*12,vm),d=f.n,n=f.d.map(x=>x*s);
   const B=(m,x,w,a,b,l,h)=>boxAt(m,center,d,n,x-w/2,x+w/2,a,b,F+l,F+h);
   B(M.flagDeck,0,14,-7,4,y0-F-1,.38);
   for(let j=0;j<24;j++){
    const v=4+j*.34,top=.36-j*.155,ground=YR(center[0]+v*n[0],center[1]+v*n[1])-F;
    if(top<ground-.18)break;
    B(M.flagDeck,0,14.1,v-.025,v+.34,ground-.5,top)
   }
   // Splayed opaque horizontal panels to each side of the projecting glass hall.
   for(const sign of [-1,1]){
    const Q=(a,h)=>P(u+s*(2.3-a*.8),sign*(10+a*(17+.24*h)),h);
    for(let j=0;j<4;j++){
     const low=3.5+j*4,high=low+3.57;
     face4(W,Q(0,low),Q(1,low),Q(1,high),Q(0,high),null,true);
     rib(Q(0,high),Q(1,high),.21);
     rib(Q(1,low),Q(1,high),.22);
     if(j<3)face4(M.pane,Q(0,high),Q(1,high),Q(1,high+.43),Q(0,high+.43),null,true)
    }
    const hood=(t,a)=>P(u+s*(4.1-20*t),sign*(8+25*a),25.5+1.7*Math.sin(a*Math.PI)-2.2*a+1.2*t);
    surface(M.aquaticSilver,grid(6,16,hood),[4,6]);
    for(let i=0;i<16;i++)rib(hood(0,i/16),hood(0,(i+1)/16),.55)
   }
   B(M.pane,0,10,-1,1.85,.38,4.7);
   B(W,0,12,-2,4,4.65,5);
   for(let i=-3;i<=3;i++)B(M.aquaticSilver,i*1.62,.16,1.84,2,.38,4.65)
  }
  // Two rolled silver shells around the central glazed gallery.
  for(const s of [-1,1]){
   const shell=(t,a)=>P(s*(21+(half-23)*t),-31+62*a,28.2-3.7*t*t+2*Math.sin(a*Math.PI));
   surface(M.aquaticSilver,grid(24,12,shell),[9,7]);
   for(let i=0;i<24;i++)for(const a of [0,1])rib(shell(i/24,a),shell((i+1)/24,a),.55);
   const c=f.at(um+s*22,vm+31);
   boxAt(W,c,f.d,f.n,-2.8,2.8,-5,2,F+.2,F+28.8)
  }
  for(const s of [-1,1]){
   const q=P(s*21,32,0);
   boxAt(M.flagDeck,[q[0],q[2]],f.d,f.n,-4,4,-3,2,y0-1,F+.23)
  }
  const front=(t,a)=>P(43*(a-.5),32+3*Math.sin(a*Math.PI),.4+26.7*t);
  surface(M.aquaticGlass,grid(10,26,front),[12,8]);
  for(let i=0;i<=26;i++)rib(front(0,i/26),front(1,i/26),.11,M.metal);
  for(const t of [0,.22,.45,.73,1])for(let i=0;i<26;i++)rib(front(t,i/26),front(t,(i+1)/26),t===.45?.88:.34);
  console.log('Park Bulvar axes',f.d,f.n,half,vm-f.v0);
 }
 return{panel,rail,column,band,each,edge,at,strip,ccw,government,puppet,philharmonic,parkBulvar};
};
