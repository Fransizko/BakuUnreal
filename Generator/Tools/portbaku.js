// Port Baku: the mall with its three stepped residences, the second building with Tower 1, the stone office slab behind it, Tower 2.
// Outlines and places: OpenStreetMap (ODbL). Shapes, storeys and colours by eye from photographs on the pages of Port Baku Mall, azerbaijan.travel, Commons ("Port Baku Mall and Residence.jpg", "Entrata centro commerciale Port Baku"), Broadway Malyan / Foreman Roberts, NW Construction, Chapman Taylor, Timothy Soar.
// Read off the photographs: the mall is 17 m high, a storey of flats 3.3 m, the residences 109 m (32 storeys), Tower 1 120 m. Tower 2 and the depth of the steps are estimated.
exports.ids=[286020273,153131528,152991868,152193991,459044160,997697649];
exports.make=(K,T)=>{const{M,C,hash,tint,lathe,wallAll,quayY}=K,{PI,UP,DOWN,face,axes,muv,pl,bx,box,puv,storey,rail,balcony,way,band,shelf,post,poly,shapes,word,ringShape,tube,skin,plant,size}=T;
 const O=[1650.7,1154.6],E=[.9688,.248],S=[.248,-.9688],H=3.3,POD=17.2,SOF=15.5,ST=M.travertine;
 // ------------------------------------------------ one residence: U0..U1 across, tower from V0 to V1, steps down to the front at VF
 const wing=(y,U0,U1,V0,V1,VF)=>{const A=axes(O,E,S,y+POD),W=U1-U0,DP=1.75,L=(VF-V1-12.7)/5,sides=[A.wall('w',U0,VF,-1),A.wall('e',U1,VF,-1)],rnd=(a,b)=>hash(Math.round(U0*7)+a*131+b*17);
  const seg=(f,a,b)=>[a,b];
  // ---- the front block: seven storeys, balconies round both corners, a steel band that turns down as a pier
  {const s=A.wall('s',VF,U0),n=7,x=k=>k*W;for(let k=0;k<n;k++){pl(s,M.sash,.2,W-.2,k*H,k*H+3,0,{uv:puv(W,k,rnd(k,1)*4,1.5)});pl(s,ST,0,W,k*H+3,k*H+H);bx(s,ST,-.02,.2,-.1,.02,k*H,k*H+3,'f');bx(s,ST,W-.2,W+.02,-.1,.02,k*H,k*H+3,'f')}
   for(let k=1;k<n;k++){const h=k*H,steel=k===n-2,m=steel?M.sheetSteel:ST,full=k>=n-2,d=steel?DP+.25:DP;
    const parts=full?[[-d,W+d,'g']]:[[-d,x(.33),'g'],[x(.33),x(.47),'s'],[x(.73),W+d,'g']];
    for(const[a,b,kd]of parts){const top=kd==='s'?h+1.12:h+.44;bx(s,m,a,b,0,d,h-.4,top,'fb'+(a<0?'l':'')+(b>W?'r':'')+(kd==='s'?'':'t'));if(kd==='s'){pl({...s,N:s.N.map(v=>-v)},ST,a,b,h,top,d-.16);face(ST,[s.P(a,d-.16,top),s.P(b,d-.16,top),s.P(b,d,top),s.P(a,d,top)],UP)}else rail(s,a,b,top,0,d,'',.66)}
    for(const f of sides){bx(f,m,-.02,5.6,0,d,h-.4,h+.44,'fbtr');rail(f,-d,5.6,h+.44,0,d,'r',.66)}}
   // the plain stone panel, level with the balcony edges, one row of windows
   {const P=.0,a0=x(.47),a1=x(.73),top=(n-2)*H-.42,g={...s,P:(a,d,h)=>s.P(a,d+DP,h)};for(let k=0;k<n-2;k++){const h=k*H,h1=Math.min(top,h+H);storey(g,ST,a0,a1,h,h1-h,[[a0+W*.05,a0+W*.05+1.5]],.9,2.2,k)}bx(s,ST,a0,a1,0,DP,0,top,'lr')}
   // stone lid over the top storey
   box(A,ST,U0-1,U1+1,VF-12.8,VF+1,n*H-.15,n*H+.95,'nsewb');poly(A,M.concrete,[[U0-1,VF-12.8],[U1+1,VF-12.8],[U1+1,VF+1],[U0-1,VF+1]],n*H+.95);
   for(const f of sides){for(let k=0;k<n;k++){pl(f,M.sash,.2,5.4,k*H,k*H+3,0,{uv:puv(5.2,k,rnd(k,2)*4)});pl(f,ST,0,5.6,k*H+3,k*H+H);pl(f,ST,0,.2,k*H,k*H+3);storey(f,ST,5.4,12.75,k*H,H,[[7.1,8],[10.4,11.5]],.5,2.5,k)}
    bx(f,M.sheetSteel,5.6,6.4,0,DP+.3,-.1,(n-2)*H-.4,'flr')}}
  // ---- five steps up to the tower: glass houses of two storeys, by turns under a steel pergola and under a stone rim
  const NF=[8,10,12,14,16];let prev=7*H+.95;for(let i=0;i<5;i++){const n=NF[i],a0=12.7+i*L,a1=a0+L,P=i%2===0,vf=VF-a0,vb=VF-a1,top=n*H;
   {const s=A.wall('s',vf,U0);pl(s,M.sash,.15,W-.15,prev,top-.3,0,{uv:muv(M.sash,0,W,prev,top-.3)});for(const a of[0,W-.15])pl(s,P?M.sheetSteel:ST,a,a+.15,prev,top-.3)}
   box(A,P?M.sheetSteel:ST,U0-(P?.5:.2),U1+(P?.5:.2),vb,vf+(P?1.1:.35),top-.3,top+(P?.3:.75),'nsewb');poly(A,M.travertine,[[U0,vb],[U1,vb],[U1,vf],[U0,vf]],top+.32);
   if(!P||1){const s=A.wall('s',vf+.1,U0);rail(s,.2,W-.2,top+(P?.3:.75)-.3,0,.1)}
   if(i%2)for(const u of[U0+3,U1-3])box(A,M.sheetBlack,u-.9,u+.9,vb+2,vb+3,top+.3,top+1,'nsewt'),plant('cypress',A,u,vb+2.5,top+.9,.32);
   for(const f of sides){const B=(p)=>a0+L*p;
    if(P){const g0=B(.02),g1=B(.55),r1=B(.94);for(let k=0;k<n-2;k++)storey(f,ST,B(0),B(.57),k*H,H,[[B(.07),B(.07)+2.3],[B(.31),B(.31)+2.3],[B(.5),B(.5)+.9]],.12,2.5,k+i);
     for(let k=1;k<n-1;k++)balcony(f,g0,g1,k*H,1.7,'s');
     pl(f,M.sash,B(0),B(.57),(n-2)*H,top-.3,.06,{uv:muv(M.sash,0,L*.57,0,2*H)});bx(f,M.sheetSteel,B(.55),B(.57),0,.1,(n-2)*H,top-.3,'f');
     for(let k=0;k<n;k++){storey(f,ST,B(.57),B(1),k*H,H,[[B(.6),B(.6)+2.4],[B(.8),B(.8)+1.6]],.12,2.5,k+3);if(k)balcony(f,B(.6),r1,k*H,1.7,'g')}
     bx(f,M.sheetSteel,B(.94),B(.94)+.75,1.45,2.25,-.1,top+.3,'flri');bx(f,M.sheetSteel,B(0)-1,B(.94)+.75,1.75,2.25,top-.3,top+.3,'fibt');bx(f,M.sheetSteel,B(0)-1,B(0)-.6,.4,1.8,top-.3,top+.3,'lrbt');for(let a=B(.05);a<B(.93);a+=1.35)bx(f,M.sheetSteel,a,a+.3,.45,1.8,top-.2,top+.2,'lrbt')}
    else{for(let k=0;k<n-2;k++){storey(f,ST,B(0),B(1),k*H,H,[[B(.05),B(.05)+2.4],[B(.33),B(.33)+2.2],[B(.56),B(.56)+2.2],[B(.88),B(.88)+.9]],k%1?0:.12,2.5,k+i);if(k){balcony(f,B(0),B(.28),k*H,1.7,'g','l');balcony(f,B(.28),B(.77),k*H,1.7,'s')}}
     pl(f,M.sash,B(.04),B(.8),(n-2)*H+.1,top-.3,.05,{uv:muv(M.sash,0,L*.76,0,2*H)});pl(f,ST,B(0),B(.04),(n-2)*H,top-.3);for(let k=n-2;k<n;k++)storey(f,ST,B(.8),B(1),k*H,k===n-1?H-.3:H,[[B(.88),B(.88)+.9]],.5,2.4,k);balcony(f,B(0),B(.28),(n-2)*H,1.7,'g','lr');
     tube(M.sheetSteel,f.P(B(.835),.12,0),f.P(B(.835),.12,top),.07,.07,6)}}
   prev=top+.75}
  // ---- the tower
  {const n=25,s=A.wall('s',V1,U0),nn=A.wall('n',V0,U0),x=k=>k*W,TD=V1-V0,tops=n*H,sd=[A.wall('w',U0,V1,-1),A.wall('e',U1,V1,-1)],low=14;
   for(let k=low;k<n;k++){const h=k*H;pl(s,M.sash,0,W,h,h+3,0,{uv:puv(W,k,rnd(k,5)*4,1.5)});pl(s,ST,0,W,h+3,h+H);
    for(const[a,b,kd]of[[-DP,x(.37),'g'],[x(.37),x(.6),'s'],[x(.72),W+DP,'g']]){const tp=kd==='s'?h+1.12:h+.44;bx(s,ST,a,b,0,DP,h-.4,tp,'fb'+(a<0?'l':'')+(b>W?'r':'')+(kd==='s'?'':'t'));if(kd==='s'){pl({...s,N:s.N.map(v=>-v)},ST,a,b,h,tp,DP-.16);face(ST,[s.P(a,DP-.16,tp),s.P(b,DP-.16,tp),s.P(b,DP,tp),s.P(a,DP,tp)],UP)}else rail(s,a,b,tp,0,DP,'',.66)}
    for(const f of sd){bx(f,ST,-.02,6,0,DP,h-.4,h+.44,'fbtr');rail(f,-DP,6,h+.44,0,DP,'r',.66);pl(f,M.sash,0,5.8,h,h+3,0,{uv:puv(5.8,k,rnd(k,6)*4)});pl(f,ST,0,5.8,h+3,h+H)}}
   bx(s,ST,x(.6),x(.72),0,DP+.12,low*H,tops+.9,'flrt');bx(s,ST,-1,x(.6),0,DP-.1,tops-.4,tops+.9,'fbl');bx(s,ST,x(.72),W+1,0,DP-.1,tops-.4,tops+.9,'fbr');
   for(const f of sd){const a1=TD-14.6;for(let k=0;k<n;k++){const h=k*H,j=(rnd(k>>1,9)*2|0)*.75;storey(f,ST,k<low?0:5.8,a1,h,H,k<low?[[2,2.95],[8.2+j,9.15+j],[11.6+j,12.55+j],[15+j,15.95+j]].filter(c=>c[1]<a1-.2):[[8.2+j,9.15+j],[11.6+j,12.55+j],[15+j,15.95+j]].filter(c=>c[1]<a1-.2),.45,2.45,k);
     storey(f,ST,a1,TD,h,H,[[a1+1.4,a1+4],[a1+5.4,a1+7],[a1+8.6,a1+11.2]],.12,2.5,k+2);if(k)balcony(f,a1+.8,TD-.9,h,1.75,'g');if(k>n-5)balcony(f,a1-4.6,a1-.1,h,1.7,'s')}
    bx(f,M.sheetSteel,a1,a1+.8,1.5,2.35,-.1,tops+4.5,'flri');bx(f,M.sheetSteel,-DP,a1+.8,1.85,2.35,tops+3.9,tops+4.5,'fibt');for(let a=-1.2;a<a1;a+=1.45)bx(f,M.sheetSteel,a,a+.3,.1,1.9,tops+4,tops+4.4,'lrbt')}
   // behind, towards the town: two rows of windows over small stone boxes, balconies on the last five storeys
   for(let k=0;k<n;k++){const h=k*H;storey(nn,ST,0,W,h,H,[[x(.24),x(.24)+1.8],[x(.74),x(.74)+2]],.95,2.3,k+1);if(k<n-5){bx(nn,ST,x(.74)+1.5,x(.74)+3.5,0,.55,h+.2,h+.95,'flrtb')}else if(k){balcony(nn,-1.6,x(.4),h,1.6,'g');balcony(nn,x(.62),W+1.6,h,1.6,'g')}}
   bx(nn,ST,x(.46),x(.57),0,.35,(n-6)*H,tops+3.9,'flrt');
   // the glass crown, a steel plate, one more glass storey and the winged roof
   const cr=(u0,u1,v0,v1,h0,h1)=>box(A,M.sash,u0,u1,v0,v1,h0,h1,'nsew');cr(U0+.3,U1-.3,V0+.4,V1-.4,tops,tops+3.95);poly(A,M.travertine,[[U0-1,V0],[U1+1,V0],[U1+1,V1+DP],[U0-1,V1+DP]],tops+.2);rail(s,-.9,x(.6),tops+.9,0,DP-.15);rail(s,x(.72),W+.9,tops+.9,0,DP-.15);
   box(A,M.sheetSteel,U0-1.9,U1+1.9,V0-.7,V1+2.1,tops+3.9,tops+4.5,'nsewtb');const q=tops+4.5,rf=t=>t<.58?1.8+3.6*((.58-t)/.58):1.8+2.1*((t-.58)/.42),R0=U0-2.4,RW=W+4.8,rv=[V0-1.2,V1+2.6];
   for(const[v,o]of[[V1-3.2,'s'],[V0+3,'n']]){const f=A.wall(o,v);for(let i=0;i<14;i++){const u=U0+2.4+(W-4.8)*i/14,w=U0+2.4+(W-4.8)*(i+1)/14,ha=q+rf((u-R0)/RW)-.3,hb=q+rf((w-R0)/RW)-.3;face(M.sash,[f.P(u,0,q),f.P(w,0,q),f.P(w,0,hb),f.P(u,0,ha)],f.N,[[u/5.6,0],[w/5.6,0],[w/5.6,(hb-q)/6.6],[u/5.6,(ha-q)/6.6]])}}
   for(const f of[A.wall('w',U0+2.4),A.wall('e',U1-2.4)])pl(f,M.sash,V0+3,V1-3.2,q,q+rf(f.N[0]*A.E[0]+f.N[2]*A.E[2]<0?.17:.83)-.3);
   rail(A.wall('s',V1+1.9,U0),-1.7,W+1.7,q-.1,0,.1);
   {const n2=20,top=[],bot=[];for(let i=0;i<=n2;i++){const t=i/n2,u=R0+RW*t,h=q+rf(t);top.push([u,h+.12]);bot.push([u,h-.3])}for(let i=0;i<n2;i++){const g=(a,b,up)=>face(M.sheetSteel,[A.P(a[0],rv[0],a[1]),A.P(b[0],rv[0],b[1]),A.P(b[0],rv[1],b[1]),A.P(a[0],rv[1],a[1])],[0,up,0],[[a[0]/6,0],[b[0]/6,0],[b[0]/6,6],[a[0]/6,6]]);g(top[i],top[i+1],1);g(bot[i],bot[i+1],-1);for(const[v,s2]of[[rv[0],-1],[rv[1],1]])face(M.sheetSteel,[A.P(top[i][0],v,top[i][1]),A.P(top[i+1][0],v,top[i+1][1]),A.P(bot[i+1][0],v,bot[i+1][1]),A.P(bot[i][0],v,bot[i][1])],A.S.map(z=>z*s2))}for(const[i,s2]of[[0,-1],[n2,1]])face(M.sheetSteel,[A.P(top[i][0],rv[0],top[i][1]),A.P(top[i][0],rv[1],top[i][1]),A.P(bot[i][0],rv[1],bot[i][1]),A.P(bot[i][0],rv[0],bot[i][1])],A.E.map(z=>z*s2))}}};

 // ------------------------------------------------ the mall
 const RIM=[[-.3,124],[-2.6,131],[-4.6,139],[-5,147.5],[-3,157],[2,165.5],[10,174.5],[19,184],[30,192.6],[42,199.2],[56,204.2],[71,207.4],[86,208.6],[99,208.2],[110,206.2],[120.5,202.2],[130.5,197.4],[139.5,192.4],[146,186],[148.6,178],[148,168.5],[145.6,159],[143.3,150]];
 const mall=(y)=>{const A=axes(O,E,S,y),rim=way(A,RIM,-1,1.4);
  // the roof over the street: a thin edge, a hollow underside, a garden on top
  {const prof=[[.55,17.42],[0,17.42],[0,17.02],[-.3,16.8],[-1.6,16.35],[-3.4,15.9],[-5.2,15.62],[-6.6,SOF]],n=Math.round(rim.L/1.6),g=prof.map(([d,h])=>[...Array(n+1)].map((_,i)=>{const s=rim.L*i/n;return rim.P(s,d>0?-d:d,h)}));const mid=A.P(71,120,17);
   for(let j=0;j+1<prof.length;j++){const flat=j===0,row=[g[j],g[j+1]];const c0=rim.P(rim.L/2,-30,j>1?30:-60);const m=M.sheetPale;tint(0);const ids=[];for(let i=0;i<=n;i++){ids.push(i)}
    for(let i=0;i<n;i++){const P=[g[j][i],g[j][i+1],g[j+1][i+1],g[j+1][i]],N=rim.N(rim.L*(i+.5)/n),o=j===0?UP:j===1?N:[N[0]*.5,-1,N[2]*.5];const a=rim.L*i/n/6,b=rim.L*(i+1)/n/6,u0=j*.31,u1=(j+1)*.31;face(m,P,o,[[a,u0],[b,u0],[b,u1],[a,u1]])}}
   const inner=[];for(let i=0;i<=n;i++)inner.push(rim.plan(rim.L*i/n,-6.6));
   poly(A,M.sheetPale,[...inner,[143,140],[0,120]],SOF,-1);const outer=[];for(let i=0;i<=n;i++)outer.push(rim.plan(rim.L*i/n,-.5));poly(A,M.travertine,[...outer,[143,0],[0,0]],POD);
   // glass rail on the edge
   for(let s=1;s<rim.L-1;s+=1.5)post(rim,M.shopPaint,s,.05,-.62,-.56,17.4,18.4,'flr',C.light);band(rim,M.railGlass,.5,rim.L-.5,17.5,18.32,-.58,{step:1.5});band(rim,M.railGlass,.5,rim.L-.5,17.5,18.32,-.62,{step:1.5,back:1});band(rim,M.shopPaint,.5,rim.L-.5,18.36,18.44,-.54,{t:C.light,step:1.5});shelf(rim,M.shopPaint,.5,rim.L-.5,-.64,-.54,18.44,1,C.light)}
  // small lamps under the roof, and a round skylight over each way in
  for(let s=6;s<rim.L-4;s+=4.2)for(const d of[-3,-6.2]){const p=rim.plan(s,d);disc(A,p[0],p[1],.16,(d<-6?SOF:15.98)-.02,-1,M.shopGlow,C.warm)}
  for(const[u,v]of[[14.2,166.4],[121.2,190.6]]){disc(A,u,v,2.5,SOF-.05,-1,M.shopGlow,C.white,28);const r=ringShape(2.45,3.1,0,PI*2,28);for(let i=0;i<28;i++){const a=i/28*2*PI,b=(i+1)/28*2*PI,q=(a,r,h)=>A.P(u+Math.cos(a)*r,v+Math.sin(a)*r,h);face(M.sheetPale,[q(a,2.45,SOF-.05),q(b,2.45,SOF-.05),q(b,3.2,SOF-.12),q(a,3.2,SOF-.12)],DOWN);face(M.sheetPale,[q(a,3.2,SOF-.12),q(b,3.2,SOF-.12),q(b,3.4,SOF+.02),q(a,3.4,SOF+.02)],[Math.cos(a),-1,Math.sin(a)])}}
  // forked columns
  const fork=(u,v,du,dv)=>{const b=A.P(u,v,0),t=A.P(u,v,10.2),l=Math.hypot(du,dv),x=du/l,z=dv/l;tube(M.sheetWhite,b,t,.66,.62,20);tube(M.sheetWhite,A.P(u,v,gr(u,v)-.5),b,.66,.66,20);tube(M.sheetSteel,A.P(u,v,gr(u,v)-.2),A.P(u,v,gr(u,v)+.12),.8,.8,18);for(const[k,q]of[[-1,0],[1,0],[0,1]]){const e=k?A.P(u+x*3.5*k,v+z*3.5*k,SOF+.2):A.P(u-z*2.2*Math.sign(q),v+x*2.2*Math.sign(q),SOF+.2);tube(M.sheetWhite,A.P(u,v,9.7),e,.52,.4,14)}};
  const gr=(u,v)=>{const q=A.P(u,v,0);return Math.min(0,(K.YR?K.YR(q[0],q[2]):y)-y)};fork(12.6,160.4,1,2.6);fork(17.4,171.8,1,2.6);fork(118,196.2,.72,-.69);fork(125.6,188.6,.72,-.69);

  // ---- three storeys of glass between stone piers, a band of stone and bronze blades over them: the streets on both sides and the back
  const street=(f,L,gate)=>{pl(f,M.travertine,0,L,-3.5,.35);const n=Math.round(L/8.6),w=L/n;pl(f,M.sheetBlack,0,L,10.2,SOF+1.7);for(let i=0;i<n;i++){const a=i*w,b=a+w,shut=gate&&gate.includes(i);bx(f,ST,a-.45,a+.45,0,.45,-.2,10.25,'flr');if(shut){pl(f,M.slats,a+.45,b-.45,.3,4.6);bx(f,ST,a+.45,b-.45,0,.25,4.6,10.2,'fb')}else{pl(f,M.shopGlass,a+.45,b-.45,.35,4.1,0,{uv:shopUV(hash(i*7+Math.round(L))*5|0,w-.9)});bx(f,M.sheetSteel,a+.45,b-.45,-.02,.28,4.1,4.75,'fb');pl(f,M.skinClear,a+.45,b-.45,4.75,10.2,0,{uv:muv(M.skinClear,0,w-.9,0,5.45*1.5)})}}bx(f,ST,L-.45,L+.45,0,.45,-.2,10.25,'flr');
   bx(f,M.sheetSteel,0,L,0,.5,10.2,10.6,'fbt');let a=.2,i=0;while(a<L-.6){const q=hash(i*13+Math.round(L*3)),wd=.28+.34*hash(i*5+1),br=q<.36;bx(f,br?M.shopPaint:ST,a,a+wd,.02,.25+.3*hash(i*3+2),10.6,16.45,'flrb',br?C.brown:0);a+=wd+.22+.3*hash(i*11);i++}bx(f,M.sheetPale,0,L,-.3,.6,16.45,17.35,'fbt');rail(f,0,L,17.3,0,.35)};
  const w=A.wall('w',0,137,-1),e=A.wall('e',143,168,-1),nb=A.wall('n',0,0);street(w,137);street(e,168);street(nb,143,[3,4,8,11,12]);

  // ---- the west corner: black lacquer with crossed bands
  const lat=(p,s0,s1,h0,h1,m,t,dir)=>{for(let k=-6;k<30;k++){const c=k*3.1;for(const o of[0,.75]){const pts=[];const n=18;for(let i=0;i<=n;i++){const h=h0+(h1-h0)*i/n,s=s0+c+o+(dir>0?1:-1)*(h-h0)*1.05+(dir>0?0:(h1-h0)*1.05);pts.push([s,h])}for(let i=0;i<n;i++){const[sa,ha]=pts[i],[sb,hb]=pts[i+1];if(Math.min(sa,sb)<s0+.1||Math.max(sa,sb)>s1-.35)continue;const g=o?.12:.3;face(m,[p.P(sa,.1,ha),p.P(sa+g,.1,ha),p.P(sb+g,.1,hb),p.P(sb,.1,hb)],p.N((sa+sb)/2),null,t)}}}};
  const bw=way(A,[[0,137],[.3,143],[1.6,148.6],[5,153],[10.5,155.8],[16,156.6],[21.5,156]],-1);band(bw,M.sheetBlack,0,bw.L,-1,10.4);band(bw,M.sheetSteel,0,bw.L,10.4,SOF+.1,-.02);shelf(bw,M.sheetBlack,0,bw.L,-.1,.35,10.4,1);band(bw,M.sheetBlack,0,bw.L,10.1,10.4,.35);lat(bw,.3,bw.L-.2,.4,10,M.shopPaint,C.grey,1);lat(bw,.3,bw.L-.2,.4,10,M.shopPaint,C.grey,-1);
  for(const s of[4.5,11.4]){post(bw,M.shopPaint,s,2.9,0,.3,.7,4.5,'flrtb',C.black);poster(bw.frame(s),1.25,.9,4.3,.32,s|0)}word(bw,'burberry',8,6.7,1.05,.32,M.shopGlow,C.white);{const f=bw.frame(18);bx(f,M.sheetBlack,-2.1,2.1,0,.7,0,4.9,'flrtb');pl(f,M.shopGlass,-1.7,1.7,.05,3.5,.72,{uv:shopUV(5,3.4)});word(f,'burberry',0,3.95,.36,.75,M.shopGlow,C.white,.03)}
  // ---- the two ways in: glass from floor to roof with the golden sun
  const entry=(f,L)=>{pl(f,M.skinClear,0,L,3.5,SOF);const n=Math.round(L/1.55);for(let i=0;i<=n;i++)bx(f,M.shopPaint,L*i/n-.04,L*i/n+.04,0,.16,0,SOF,'flr',C.light);for(const h of[3.4,6.6,9.6,12.6])bx(f,M.shopPaint,0,L,0,.12,h,h+.09,'ftb',C.light);bx(f,M.sheetSteel,0,L,-.1,.45,3.15,3.62,'ftb');pl(f,M.shopGlass,0,L,0,3.15,0,{uv:shopUV(13,L)});
   const c=f.P(L/2,.9,0);lathe(c[0],c[2],[[1.95,c[1]+.02],[1.95,c[1]+2.75]],M.skinClear,20);lathe(c[0],c[2],[[2.02,c[1]+2.75],[2.02,c[1]+3.2],[0,c[1]+3.2]],M.sheetSteel,20);for(let i=0;i<8;i++){const a=i*PI/4;tube(M.shopPaint,[c[0]+Math.cos(a)*1.97,c[1],c[2]+Math.sin(a)*1.97],[c[0]+Math.cos(a)*1.97,c[1]+2.8,c[2]+Math.sin(a)*1.97],.045,.045,5,C.light)}
   const rays=[];for(let i=0;i<18;i++){const a=i/18*2*PI,l=i%2?1:.8,q=[],b=[];for(let k=0;k<=8;k++){const t=k/8,r=.26+t*l*.95,an=a+.42*Math.sin(t*3.2)*t,wd=.075*(1-t)*(.6+Math.sin(t*3.1));q.push([Math.cos(an)*r-Math.sin(an)*wd,Math.sin(an)*r+Math.cos(an)*wd]);b.unshift([Math.cos(an)*r+Math.sin(an)*wd,Math.sin(an)*r-Math.cos(an)*wd])}rays.push([[...q,...b]])}rays.push([ringShape(.1,.24,0,PI*2,16)]);shapes(f,rays,L/2,10.9,1.9,.22,M.shopGlow,C.goldLight,.04);word(f,'port',L/2,7.35,1.15,.22,M.shopGlow,C.goldLight,.05);word(f,'portmall',L/2,5.9,.72,.22,M.shopGlow,C.goldLight,.05)};
  {const q=A.line([21.5,156],[25,169.5],-1);entry(q,q.L);const r=A.line([112.2,190.2],[119,181.2],-1);entry(r,r.L)}

  // ---- the long front between them
  const fr=way(A,[[25,169.5],[23.2,174.5],[23.6,180.2],[27.8,185.4],[39.8,192.9],[54.5,199],[71.7,202.7],[86.5,203.9],[98.8,203.4],[107.6,200.9],[112.3,197],[113.2,193.4],[112.2,190.2]],-1),FL=fr.L,sR=44;
  // the painted wall, and glass with curtains over it
  band(fr,M.sheetBlack,0,sR,-1,.4,.02);band(fr,M.mural,1.5,sR,.4,10.2,0,{fit:1});band(fr,M.skinDark,0,1.5,.4,10.2);band(fr,M.skinClear,0,sR,10.4,SOF+.1);for(let s=0;s<sR;s+=2.9)post(fr,M.shopPaint,s,.09,0,.14,.3,SOF,'flr',C.black);band(fr,M.sheetSteel,0,sR,10.15,10.45,.12);shelf(fr,M.sheetSteel,0,sR,0,.12,10.45,1);word(fr,'ralph',sR*.5,3.9,1.75,.34,M.shopGlow,C.white,.2);
  // a terrace of cafes over a closed wall: grey weave, white stone, silver blades, bronze
  const tr=[[sR,56,'weave'],[56,70,'sheetWhite'],[70,78,'blades'],[78,87,'rust']];band(fr,M.sheetSteel,sR,87,-1,.35,.03);for(const[a,b,k]of tr){band(fr,M[k==='blades'||k==='rust'?'sheetSteel':k],a,b,.35,k==='rust'?SOF:9);if(k==='blades'){for(let s=a+.2;s<b;s+=.42)post(fr,M.sheetWhite,s,.16,0,.4,3.6,9.4,'flr');band(fr,M.shopGlass,a,b,.3,3.5,.06,{fit:.92});word(fr,'dolce',(a+b)/2,6.4,.52,.5,M.shopGlow,C.white)}if(k==='rust'){for(let s=a+.6;s<b;s+=1.2)band(fr,s%2.4<1.2?M.sheetDark:M.shopPaint,s,s+1.16,.4,10.3,.08,{t:s%2.4<1.2?0:C.brown})}}
  shelf(fr,M.travertine,sR,78,-5.6,.2,9,1);band(fr,M.sheetWhite,sR,78,8.75,9.12,.22);band(fr,M.railGlass,sR,78,9.12,10.1,.12);band(fr,M.shopPaint,sR,78,10.1,10.18,.14,{t:C.light});band(fr,M.skinDark,sR,78,9,SOF,-5.4);for(let s=sR+2.2;s<78;s+=5.6){const a=fr.plan(s,-.6);tube(M.sheetPale,A.P(a[0],a[1],9),A.P(a[0],a[1],SOF),.42,.42,14)}for(const s of[50,62])word(fr,'cafe',s,12.6,.6,-5.2,M.shopGlow,C.white,.05);for(let s=sR+3;s<77;s+=3.4)plant(s%2?'cafeset':'cafeset2',A,...fr.plan(s,-2.6),9);
  // black drum with steel blades at the east end
  band(fr,M.sheetBlack,87,FL,-1,.3,.03);band(fr,M.shopGlass,87,FL,.3,3.6,0,{fit:.92});for(let s=87;s<FL;s+=2.6)post(fr,M.shopPaint,s,.1,0,.12,.3,3.6,'flr',C.black);band(fr,M.sheetBlack,87,FL,3.6,10.5);let q=0;for(let s=87.2;s<FL-.1;s+=.46,q++)post(fr,q%2?M.sheetSteel:M.shopPaint,s,.2,0,.42,3.7,10.3,'flrb',q%2?0:C.black);band(fr,M.sheetSteel,87,FL,3.5,3.75,.45);band(fr,M.sheetBlack,87,FL,10.3,SOF+.1,-.1);shelf(fr,M.sheetBlack,87,FL,-.2,.45,10.32,1);word(fr,'dolce',FL-13.5,6.4,1.02,.55,M.shopGlow,C.white,.1);

  // ---- the east corner: three storeys of pale green glass, two bright bands, thin rods in front
  const em=way(A,[[119,181.2],[125.4,184.9],[131.9,188.4],[137.4,188.7],[141.4,186],[143,181],[143,174],[143,168]],-1);band(em,M.sheetSteel,0,em.L,-1,.3,.03);band(em,M.skinClear,0,em.L,.3,SOF+.1);for(let s=0;s<em.L;s+=2.05)post(em,M.shopPaint,s,.08,0,.14,.3,SOF,'flr',C.light);for(const h of[4.7,9.9]){band(em,M.sheetWhite,0,em.L,h,h+.85,.2);shelf(em,M.sheetWhite,0,em.L,0,.2,h+.85,1);shelf(em,M.sheetWhite,0,em.L,0,.2,h,-1)}
  for(let i=0;i<120;i++){const s=1+hash(i*3+5)*(em.L-2),h=2.5+hash(i*7+1)*10.5,l=.8+hash(i*5)*2.6;if(hash(i*11)<.7)post(em,M.shopPaint,s,.05,.42,.47,h,Math.min(SOF-.2,h+l),'flr',i%5?C.light:C.gold);else post(em,M.shopPaint,s,l,.42,.47,h,h+.05,'ftb',C.light)}
  {const f=em.frame(17);const g=T.reads(f.N,f.D),up={N:f.N,D:DOWN,y:f.y,P:(a,d,h)=>f.P(-g*h,d,8.6-a)};word(up,'emporium',0,-.5,1,.6,M.shopGlow,C.white,.08);bx(f,M.sheetBlack,-6.4,-2.6,0,.6,0,3.9,'flrt');pl(f,M.shopGlass,-6.1,-2.9,.05,3.4,.62,{uv:shopUV(5,3.2)})}

  // ---- in front of the east way in: a turquoise pillar in a basin and a low glass wall over water
  {const g0=gr(128,196);const f0=A.line([127,197.5],[131,193.7],-1),f={...f0,P:(a,d,h)=>f0.P(a,d,h+g0)};const p=(a,d,h)=>f.P(a,d,h);lathe(...((c)=>[c[0],c[2],[[3.3,c[1]-.3],[3.3,c[1]+.55],[2.95,c[1]+.6],[2.95,c[1]+.4],[0,c[1]+.4]]])(p(0,3,0)),M.sheetBlack,24);bx(f,M.pool,-1,1,2.7,3.3,.4,7,'flrti');bx(f,M.sheetWhite,-1.06,1.06,2.66,3.34,7,7.12,'flrti');disc(A,...plan(A,p(0,3,0)),2.9,.46+g0,1,M.pool,0,20);
   const g1=A.line([134,197.6],[147,189.6],-1),g2=gr(140,194),g={...g1,P:(a,d,h)=>g1.P(a,d,h+g2)};bx(g,M.sheetBlack,0,g.L,0,1.6,-.4,.35,'flrti');bx(g,M.pool,.1,g.L-.1,1.35,1.5,.35,1.65,'flrti');face(M.pool,[g.P(.1,.1,.37),g.P(g.L-.1,.1,.37),g.P(g.L-.1,1.35,.37),g.P(.1,1.35,.37)],UP)}

  // ---- the garden between the houses
  for(const[a,b]of[[28.5,51.5],[87,106.5]]){for(let v=50;v<150;v+=20){box(A,M.sheetWhite,a+3,b-3,v,v+9,POD-.1,POD+.55,'nsew');poly(A,M.hedge,[[a+3.2,v+.2],[b-3.2,v+.2],[b-3.2,v+8.8],[a+3.2,v+8.8]],POD+.62);plant('broadleaf',A,a+6,v+4,POD+.5,.6);plant('olive',A,b-6,v+5,POD+.5,.8)}}
  for(let s=8;s<rim.L-6;s+=1){const k=hash(s*17);if(s%14<9)hedge(A,rim,s,s+1,-3.6,-1.9,POD,POD+.85);if(s%14===11){const p=rim.plan(s,-5);plant(k<.45?'cypress':k<.7?'pine':'broadleaf',A,p[0],p[1],POD,k<.45?.85+k*.6:.5)}}
  for(const[u,v]of[[14,152],[40,188],[58,194],[74,197],[92,198],[108,193],[128,184]])plant('cypress',A,u,v,POD,1+hash(u)*.35)};
 const plan=(A,p)=>{const x=p[0]-O[0],z=p[2]-O[1];return[x*E[0]+z*E[1],x*S[0]+z*S[1]]};
 const disc=(A,u,v,r,h,up,m,t,n=10)=>{const c=[];for(let i=0;i<n;i++)c.push([u+Math.cos(i/n*2*PI)*r,v+Math.sin(i/n*2*PI)*r]);poly(A,m,c,h,up,[],t)};
 const shopUV=(kind,w)=>{const W=Math.min(30,Math.max(1,Math.round(w)))+.04;return[[0,0],[1,0],[1,1],[0,1]].map(([x,q])=>[kind+.04+x*.92,W+q*.92])};
 const poster=(f,w,h0,h1,d,k)=>{const x=(k*.171)%.75,a=Math.min(.95,(2*w)/(h1-h0)*.14);if(k%3===1){pl(f,M.shopPaint,-w,w,h0,h1,d,{t:[C.brown,C.rust,C.greyDark][k%4%3]});return}pl(f,M.mural,-w,w,h0,h1,d,{uv:[[x,k%2?.4:.03],[x+a,k%2?.4:.03],[x+a,k%2?1:.63],[x,k%2?1:.63]]})};
 const hedge=(A,p,a,b,d0,d1,h0,h1)=>{band(p,M.hedge,a,b,h0,h1,d1);shelf(p,M.hedge,a,b,d0,d1,h1,1);band(p,M.hedge,a,b,h0,h1,d0,{back:1});for(const s of[a,b]){const N=p.D(s).map(v=>v*(s===a?-1:1));face(M.hedge,[p.P(s,d0,h0),p.P(s,d1,h0),p.P(s,d1,h1),p.P(s,d0,h1)],N)}};

 return{wing,mall,axes0:y=>axes(O,E,S,y),disc,shopUV,poster,hedge,plan,O,E,S,H,POD}};
