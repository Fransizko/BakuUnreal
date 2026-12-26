// Real shop fronts: a glazed front with an interior behind it, a board, a door with steps, canopy and the things that stand outside.
// Local axes of a front: u to the viewer's right along the wall, v out of the wall, h above the shop floor.
const fs=require('fs'),P=require('path'),pal=require('./palette'),br=require('./brands');const W=require('./where'),D=P.join(__dirname,'data');
module.exports=({M,chunk,vert,quad,YR,onRoad,clsAt,props,hash,setTint})=>{
 const boards=JSON.parse(fs.readFileSync(P.join(W.dir,'boards.json'))),pj=JSON.parse(fs.readFileSync(P.join(D,'props.json'))),pid=n=>{const i=pj.names.indexOf(n);if(i<0)throw Error('prop '+n);return i};
 const st={fronts:0,entrances:0,chains:0,narrow:0,outside:0},list=[];
 const frame=(g,t)=>{const r=[g.d[0]*g.s,g.d[1]*g.s],n=g.n,c=[g.a[0]+g.d[0]*t,g.a[1]+g.d[1]*t];const at=(u,v)=>[c[0]+r[0]*u+n[0]*v,c[1]+r[1]*u+n[1]*v];return{r,n,c,at,yaw:Math.atan2(n[0],n[1])}};
 // painted box without its back; colour from the shared list
 const painter=(f,y0)=>{const p=(u,v,h)=>{const q=f.at(u,v);return[q[0],y0+h,q[1]]},N=[f.n[0],0,f.n[1]],R=[f.r[0],0,f.r[1]],L=R.map(x=>-x);
  const face=(m,col,pts,n,uv)=>{setTint(16+pal.index(col));const c=chunk(m,f.c[0],f.c[1]);quad(c,...pts.map((q,i)=>vert(c,p(...q),n,uv?uv[i]:[q[0],q[2]])));setTint(0)};
  const box=(col,u0,u1,v0,v1,h0,h1,m=M.shopPaint,open=0)=>{if(u1-u0<.004||h1-h0<.004)return;face(m,col,[[u0,v1,h0],[u1,v1,h0],[u1,v1,h1],[u0,v1,h1]],N);face(m,col,[[u0,v0,h0],[u0,v1,h0],[u0,v1,h1],[u0,v0,h1]],L);face(m,col,[[u1,v0,h0],[u1,v1,h0],[u1,v1,h1],[u1,v0,h1]],R);if(!(open&1))face(m,col,[[u0,v0,h1],[u1,v0,h1],[u1,v1,h1],[u0,v1,h1]],[0,1,0]);if(!(open&2))face(m,col,[[u0,v0,h0],[u1,v0,h0],[u1,v1,h0],[u0,v1,h0]],[0,-1,0])};
  return{p,face,box,N}};
 const board=(pt,b,u0,u1,v,h0,h1)=>{const c=boards.cells[b.cell],w=u1-u0,H=h1-h0,k=Math.min(1,w/H/8),s=Math.min(w,H*8)/2,m=(u0+u1)/2,x0=c.x+512*(1-k)+3,x1=c.x+512*(1+k)-3;if(k<.72){const hh=w/8*1.02,mid=(h0+h1)/2;return pt.face(M['boards'+c.at],'#ffffff',[[u0,v,mid-hh/2],[u1,v,mid-hh/2],[u1,v,mid+hh/2],[u0,v,mid+hh/2]],pt.N,[[c.x+3,125],[c.x+1021,125],[c.x+1021,3],[c.x+3,3]].map(([x,y])=>[x/8192,1-(c.y+y)/8192]))}
  // the lettering keeps its shape: the cell is shown whole when the board is long enough, otherwise its middle
  const full=k>=1,X0=full?c.x+3:c.x+3,X1=c.x+1021,S=full?s:w/2,hh=full?H:w/8;const mid=(h0+h1)/2;pt.face(M['boards'+c.at],'#ffffff',[[m-S,v,mid-hh/2],[m+S,v,mid-hh/2],[m+S,v,mid+hh/2],[m-S,v,mid+hh/2]],pt.N,[[X0,c.y+125],[X1,c.y+125],[X1,c.y+3],[X0,c.y+3]].map(([x,y])=>[x/8192,1-y/8192]))};
 const poster=(pt,i,u,v,h,w)=>{const x=i%4*256,y=(i>>2)*384,H=w*1.5;pt.box('#e9e9e6',u-w/2-.03,u+w/2+.03,v-.012,v,h-.03,h+H+.03);pt.face(M.posters,'#ffffff',[[u-w/2,v+.004,h],[u+w/2,v+.004,h],[u+w/2,v+.004,h+H],[u-w/2,v+.004,h+H]],pt.N,[[x+2,y+382],[x+254,y+382],[x+254,y+2],[x+2,y+2]].map(([a,b])=>[a/1024,1-b/1536]))};
 const put=(f,name,u,v,turn=0,scale=1,y)=>{const q=f.at(u,v);props.push([pid(name),q[0],y??YR(...q),q[1],scale,f.yaw+turn]);st.outside++};
 const free=(f,u,v,r=.5)=>[[0,0],[r,0],[-r,0],[0,r]].every(([a,b])=>{const q=f.at(u+a,v+b);return!onRoad(...q)&&clsAt(...q)!==7&&Math.abs(YR(...q)-YR(...f.at(u,.6)))<.45});
 const steps=(pt,f,u0,u1,v,floor,col='#b9b2a4')=>{let low=1e9;for(const u of[u0,u1])low=Math.min(low,YR(...f.at(u,v+.4)));const drop=floor-low,n=Math.max(0,Math.ceil((drop-.04)/.17));for(let i=0;i<n&&i<9;i++)pt.box(col,u0-.12,u1+.12,v-.02+i*.3,v+.3+i*.3,-drop-.4,-(i+.0)*drop/n-(i?0:.012));return n};
 // ---- a shop
 function front(s,g,t,W,row,top){
  const b=boards.shops[s.id],B=br.brand(s),K=br.kind(s.kind),o={style:'board',...K,...(B||{})},f=frame(g,t),old=!!g.r.old,h=hash(Math.imul(s.id.length*7919+(s.p[0]*10|0),31)+(s.p[1]*10|0)),seed=Math.floor(h*16);
  let hi=-1e9,lo=1e9;for(const u of[-W/2,-W/4,0,W/4,W/2]){const y=YR(...f.at(u,.7));hi=Math.max(hi,y);lo=Math.min(lo,y)}const floor=hi+.1,H=Math.min(3.75,top-floor-.1);const Hf=old?.5:Math.min(.92,H*.25),Hg=H-Hf;if(Hg<2.1)return false;
  const pt=painter(f,floor),bg=b.bg,panel=o.panel||(o.style==='warm'?['#4a3424','#2f3b35','#5a2c26','#2b2d30','#6a4a2f'][seed%5]:['#3b3e42','#8b8f93','#d8d6cf','#5a5248','#2c3036','#a79f90'][seed%6]),dark=o.style==='warm'?'#2b1d14':'#23262a',D_=old?.12:.34,portal=o.style==='portal'&&!old,pier=portal?Math.min(.75,W*.09):.2,cat=o.cat??K.cat,acc=portal||B?bg:panel;
  pt.box(portal?panel:'#6e6a63',-W/2,W/2,0,D_,lo-floor-.6,.12,M.shopPaint,2);                       // plinth
  for(const k of[-1,1])pt.box(panel,k<0?-W/2:W/2-pier,k<0?-W/2+pier:W/2,0,D_,.12,Hg);             // side piers
  const a=-W/2+pier,z=W/2-pier,iw=z-a,dw=Math.min(iw*.8,iw>5?1.9:1.1),slots=Math.max(1,Math.round((iw-dw)/1.75)),left=iw<3.2?0:iw>8?Math.floor(slots/2):seed%2?0:slots,bw=(iw-dw)/slots,du=a+left*bw+dw/2;
  // the glass: u and v carry the kind of interior, a seed and the size of the room, see SHOP in surfaces.py
  {const q=[[0,0],[1,0],[1,1],[0,1]].map(([x,y])=>[cat+.04+x*.92,Math.min(30,Math.max(1,Math.round(iw)))+.04+y*.92]);pt.face(M.shopGlass,acc,[[a,D_-.09,.12],[z,D_-.09,.12],[z,D_-.09,Hg],[a,D_-.09,Hg]],pt.N,q)}
  pt.box(dark,a,z,D_-.1,D_-.02,Hg-.1,Hg);pt.box(dark,a,du-dw/2,D_-.1,D_-.02,.12,.24);pt.box(dark,du+dw/2,z,D_-.1,D_-.02,.12,.24);if(Hg>2.7)pt.box(dark,a,z,D_-.1,D_-.03,2.28,2.34);
  for(let i=0;i<=left;i++){const u=a+i*bw;pt.box(dark,u-.03,u+.03,D_-.1,D_-.01,.12,Hg)}for(let i=0;i<=slots-left;i++){const u=du+dw/2+i*bw;pt.box(dark,u-.03,u+.03,D_-.1,D_-.01,.12,Hg)}
  {const n=dw>1.5?2:1;for(let i=0;i<=n;i++){const u=du-dw/2+dw*i/n;pt.box(dark,u-.045,u+.045,D_-.1,D_+.015,.03,2.28)}pt.box(dark,du-dw/2,du+dw/2,D_-.1,D_+.01,.03,.2);for(const k of n===2?[-.1,.1]:[dw*.32])pt.box('#c9ccd0',du+k-.015,du+k+.015,D_+.02,D_+.06,.8,1.45)}
  steps(pt,f,du-dw/2-.15,du+dw/2+.15,D_,floor);
  // board
  const bd=old?.08:.16;pt.box(portal?panel:bg,-W/2-(portal?0:.04),W/2+(portal?0:.04),0,D_+bd,Hg,H);if(o.stripe)pt.box(o.stripe,-W/2-.04,W/2+.04,0,D_+bd+.02,Hg-.02,Hg+.09);
  if(B&&!old){const[w1,h1]=pj.letters[B.id],k=Math.min((Hf*(o.sub?.86:.7))/h1,W*.8/w1);put(f,'L_'+B.id,0,D_+bd+.01,0,k,floor+Hg+(o.stripe?.05:0)+Hf/2);st.outside--;st.chains++}else board(pt,b,-W/2+.05,W/2-.05,D_+bd+.012,Hg+.03,H-.03);
  if(!old)pt.box('#fff1d6',-W/2+.15,W/2-.15,D_+bd-.09,D_+bd-.03,Hg-.03,Hg,M.shopGlow);           // strip light under the board
  if(portal&&W>8)for(const k of[-1,1])pt.box(panel,k<0?-W/2-.02:W/2-pier*.4,k<0?-W/2+pier*.4:W/2+.02,0,D_+.12,.0,H+.12);
  // canopy, awning, projecting cross
  if(o.canopy){const u0=du-dw/2-.9,u1=du+dw/2+.9,h0=Hg-.12;pt.box('#2b2d30',u0,u1,D_,D_+1.25,h0,h0+.05);for(let i=0;i<=5;i++)pt.box('#2b2d30',u0+(u1-u0)*i/5-.02,u0+(u1-u0)*i/5+.02,D_,D_+1.25,h0+.05,h0+.13)}
  else if(o.awning&&!B&&!old&&(seed%3)){const cs=o.style==='warm'?[['#7a1f2b','#7a1f2b'],['#23392f','#23392f'],['#7a1f2b','#efe6d4'],['#2b2d30','#2b2d30'],['#b5542a','#efe6d4']][seed%5]:['#2f6f3a','#efe6d4'],n=Math.max(3,Math.round(W/.55)),v1=D_+1.25,h1=Hg-.06,h2=Hg-.52;for(let i=0;i<n;i++){const u0=-W/2+W*i/n,u1=-W/2+W*(i+1)/n,c=cs[i%2],nn=[f.n[0]*.35,.93,f.n[1]*.35];pt.face(M.shopPaint,c,[[u0,D_,h1],[u1,D_,h1],[u1,v1,h2],[u0,v1,h2]],nn);pt.face(M.shopPaint,c,[[u0,D_,h1-.02],[u1,D_,h1-.02],[u1,v1,h2-.02],[u0,v1,h2-.02]],nn.map(x=>-x));pt.face(M.shopPaint,c,[[u0,v1,h2-.2],[u1,v1,h2-.2],[u1,v1,h2],[u0,v1,h2]],pt.N)}}
  if(o.cross&&!old){const u=W/2-.25,v=D_+.75,y=Hg-.35;pt.box('#2b2d30',u-.02,u+.02,D_,v,y+.28,y+.32);for(const[x0,x1,y0,y1]of[[-.13,.13,-.38,.38],[-.38,.38,-.13,.13]]){const q=(a,b)=>[u,v-.02+a,y+b];for(const k of[-1,1])pt.face(M.shopGlow,'#19c25a',[[u+k*.05,v+x0,y+y0],[u+k*.05,v+x1,y+y0],[u+k*.05,v+x1,y+y1],[u+k*.05,v+x0,y+y1]],[f.r[0]*k,0,f.r[1]*k]);pt.box('#19c25a',u-.05,u+.05,v+x0,v+x1,y+y0,y+y1,M.shopGlow)}}
  // posters on the glass or the piers
  if(o.posters&&!old)for(let i=0;i<slots;i++)if(hash(seed*31+i*7+(s.p[0]|0))<(B?.5:.3)){const u=(i<left?a+(i+.5)*bw:du+dw/2+(i-left+.5)*bw);poster(pt,(seed+i*5)%16,u,D_-.03,.45,Math.min(.8,bw*.5))}
  if(portal&&o.atm){for(let i=0;i<Math.min(2,Math.floor(slots/2));i++){const u=(i?z-.55:a+.55);if(Math.abs(u-du)>dw/2+.55){put(f,/1d3f94|2a55bd|0f6aa8/.test(bg)?'atmBlue':'atmRed',u,D_+.02,0,1,floor+.04);st.outside--}}}else if(o.atm&&!old&&iw>5){const u=du>0?a+.5:z-.5;put(f,/^#(1d3f94|2a55bd|0f6aa8|143c78|1b)/.test(bg)?'atmBlue':'atmRed',u,D_-.02,0,1,floor+.04)}
  // the pavement in front
  const sideU=k=>k*(W/2-.45);
  if(o.tables&&h>.18){const n=Math.min(o.tables+(W>8?1:0),4),m=seed%2?'cafeset':'cafeset2';for(let i=0;i<n;i++){const u=-W/2+W*(i+.5)/n;if(Math.abs(u-du)<dw/2+.5||!free(f,u,D_+1.75,.9))continue;put(f,m,u,D_+1.75,hash(i+seed)*1.2);if(i%2===0&&h>.4&&!o.awning)put(f,seed%2?'parasol':'parasol2',u,D_+1.75)}}
  if(o.style==='warm'||K.cat===4&&seed%2)for(const k of[-1,1])if(Math.abs(sideU(k)-du)>dw/2+.35&&free(f,sideU(k),D_+.45,.2))put(f,seed%3?'pot':'planter',sideU(k),D_+.42,0,.8+hash(seed+k+9)*.25);
  if(o.crates&&!B){const u=du>0?du-dw/2-1.15:du+dw/2+1.15;if(Math.abs(u)<W/2-.6&&free(f,u,D_+.75,.6))put(f,'crates',u,D_+.68)}
  if(o.flowers)for(const k of[-1,1])if(free(f,k*(W/2-.9),D_+.7,.5)&&Math.abs(k*(W/2-.9)-du)>dw/2+.8)put(f,'flowerstand',k*(W/2-.9),D_+.62);
  if((o.bin||B)&&free(f,du+dw/2+.5,D_+.5,.2))put(f,'bin',du+dw/2+.5,D_+.42);
  if(!B&&(K.cat===1||K.cat===9||K.cat===7)&&seed%2&&free(f,du-dw/2-.7,D_+1,.3))put(f,'aboard',du-dw/2-.7,D_+.95,hash(seed)*.5);
  if(!old&&h>.62&&g.r.top-floor>H+1.2){put(f,'acunit',(seed%2?1:-1)*(W/2-.7),.02,0,1,floor+H+.35);st.outside--}
  st.fronts++;list.push({id:s.id,t:s.text,kind:s.kind,brand:B?.id||null,x:+f.c[0].toFixed(2),y:+floor.toFixed(2),z:+f.c[1].toFixed(2),nx:+f.n[0].toFixed(3),nz:+f.n[1].toFixed(3),W:+W.toFixed(1),cat,door:f.at(du,D_+.1).map(v=>+v.toFixed(2)),bg,fg:b.fg});return true}
 // ---- a hotel or an office: a proper entrance instead of a name on the wall
 function entrance(s,g,t,W,top){
  const b=boards.shops[s.id],f=frame(g,t),hotel=s.cls==='hotel',seed=Math.floor(hash((s.p[0]*10|0)*31+(s.p[1]*10|0))*16);let hi=-1e9,lo=1e9;for(const u of[-W/2,0,W/2]){const y=YR(...f.at(u,.7));hi=Math.max(hi,y);lo=Math.min(lo,y)}const floor=hi+.16,Hd=Math.min(2.9,top-floor-1.1);if(Hd<2.2)return false;
  const pt=painter(f,floor),stone=['#d9cfb8','#cdc2a8','#e2dccb','#b7ab95'][seed%4],dark=hotel?'#2a2420':'#3a3330',dw=hotel?2.6:2;
  pt.box(stone,-W/2,W/2,0,.3,lo-floor-.6,.03,M.shopPaint,2);for(const k of[-1,1])pt.box(stone,k<0?-W/2:dw/2,k<0?-dw/2:W/2,0,.3,.03,Hd);
  {const q=[[0,0],[1,0],[1,1],[0,1]].map(([x,y])=>[13+.04+x*.92,Math.max(1,Math.round(dw))+.04+y*.92]);pt.face(M.shopGlass,b.bg,[[-dw/2,.2,.03],[dw/2,.2,.03],[dw/2,.2,Hd],[-dw/2,.2,Hd]],pt.N,q)}
  for(const u of[-dw/2,0,dw/2])pt.box(dark,u-.05,u+.05,.18,.3,.03,Hd);for(const h of[.03,2.2,Hd-.08])pt.box(dark,-dw/2,dw/2,.18,.29,h,h+.1);for(const u of[-.12,.12])pt.box(hotel?'#c9a34e':'#c9ccd0',u-.018,u+.018,.31,.35,.75,1.5);
  pt.box(b.bg,-W/2,W/2,0,.42,Hd,Hd+.78);board(pt,b,-W/2+.04,W/2-.04,.435,Hd+.05,Hd+.73);pt.box(stone,-W/2-.1,W/2+.1,0,.5,Hd+.78,Hd+.9);
  steps(pt,f,-W/2+.1,W/2-.1,.3,floor,stone);
  const out=hotel?2:1.1;pt.box(dark,-W/2+.2,W/2-.2,.42,.42+out,Hd-.02,Hd+.12);pt.box('#fff1d6',-W/2+.5,W/2-.5,.6,.42+out-.2,Hd-.04,Hd-.02,M.shopGlow);
  if(hotel){if(free(f,W/2-.4,out+.2,.2)&&free(f,-W/2+.4,out+.2,.2))for(const k of[-1,1])pt.box('#c9a34e',k*(W/2-.4)-.05,k*(W/2-.4)+.05,out+.2,out+.3,-1.2,Hd);for(const k of[-1,1])if(free(f,k*(dw/2+.6),.75,.2))put(f,'pot',k*(dw/2+.55),.72)}
  if(/government|diplomatic|townhall|police|courthouse|school|university|college|post_office/.test(s.kind)&&free(f,W/2+.8,.9,.2))put(f,'flagpole',W/2+.8,.8,Math.PI/2);
  st.entrances++;list.push({id:s.id,t:s.text,kind:s.kind,brand:null,x:+f.c[0].toFixed(2),y:+floor.toFixed(2),z:+f.c[1].toFixed(2),nx:+f.n[0].toFixed(3),nz:+f.n[1].toFixed(3),W,cat:13,door:f.at(0,.4).map(v=>+v.toFixed(2)),bg:b.bg,fg:b.fg});return true}
 // looks for a free stretch of wall near the real address, nearest walls first
 function place(s,cands,used){
  if(!boards.shops[s.id])return false;const shop=s.cls==='shop',B=br.brand(s),K=br.kind(s.kind),want=shop?(B?.W||K.W):s.cls==='hotel'?5.4:4.4,min=shop?2.7:3.6;
  const why={};const no=k=>{why[k]=(why[k]||0)+1};for(const{g,t}of cands){const top=g.r.top??0;if(!top)no('notop');const iv=used.get(g)||used.set(g,[]).get(g),L=g.L-.3;if(L<min){no('short');continue}const lim=g.r.old?Math.min(want,3.4):want;
   for(const k of[1,.82,.66,.5,.38]){let W=Math.min(lim*k,L);if(W<min)break;const hit=u=>iv.some(([a,b,q])=>q===0&&u-W/2-.15<b&&u+W/2+.15>a);const c=Math.min(Math.max(t,W/2+.15),g.L-W/2-.15);
    for(let i=0;i<30;i++){const u=c+(i%2?1:-1)*Math.ceil(i/2)*.7;if(u-W/2<.1||u+W/2>g.L-.1||hit(u)){no('busy');continue}let a=1e9,z=-1e9;const f=frame(g,u);for(const e of[-W/2,0,W/2]){const y=YR(...f.at(e,.7));a=Math.min(a,y);z=Math.max(z,y)}if(z-a>(W>6?1.5:.95)){no('slope');continue}if([-W/2+.3,0,W/2-.3].some(e=>clsAt(...f.at(e,1.1))===7)){no('inside');continue}
     if(shop?front(s,g,u,W,0,top):entrance(s,g,u,W,top)){iv.push([u-W/2,u+W/2,0]);if(k<.6)st.narrow++;return true}no('height')}}}
  const m=cands.length?Object.entries(why).sort((a,b)=>b[1]-a[1])[0]?.[0]||'none':'nowall';st.why=st.why||{};st.why[m]=(st.why[m]||0)+1;(st.miss=st.miss||[]).push([s.text,s.kind,Math.round(s.p[0]),Math.round(s.p[1]),JSON.stringify(why)].join(' '));return false}
 return{place,stats:st,list,save:()=>{fs.writeFileSync(P.join(W.dir,'fronts.json'),JSON.stringify(list.filter(f=>W.own(f.x,f.z))));fs.writeFileSync(P.join(W.dir,'fronts_missing.txt'),(st.miss||[]).join('\n'));delete st.miss;return st}}};
