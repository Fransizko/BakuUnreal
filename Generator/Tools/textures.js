// Facade and prop textures: albedo (alpha = smoothness) + normal map from relief. node textures.js [name ...]
const fs=require('fs'),P=require('path'),png=require('./png');const OUT=P.join(__dirname,'../Assets/Baku/Resources/Textures');
const hash=n=>{n=Math.imul(n^(n>>>15),0x2c1b3c6d);n=Math.imul(n^(n>>>12),0x297a2d39);return((n^(n>>>15))>>>0)/4294967296},h2=(a,b,c=0)=>hash((a*73856093)^(b*19349663)^(c*83492791));
const cl=(v,a,b)=>v<a?a:v>b?b:v,mix=(a,b,t)=>a.map((v,i)=>v+(b[i]-v)*t),mul=(c,k)=>c.map(v=>v*k);
// tileable value noise, period p cells
const vn=(x,y,p,s)=>{const i=Math.floor(x),j=Math.floor(y),f=x-i,g=y-j,u=f*f*(3-2*f),v=g*g*(3-2*g),w=q=>((q%p)+p)%p,a=h2(w(i),w(j),s),b=h2(w(i+1),w(j),s),c=h2(w(i),w(j+1),s),d=h2(w(i+1),w(j+1),s);return(a+(b-a)*u)*(1-v)+(c+(d-c)*u)*v};
const fbm=(x,y,s)=>vn(x*8,y*8,8,s)*.5+vn(x*24,y*24,24,s+1)*.3+vn(x*80,y*80,80,s+2)*.2;
// f(x,y in 0..1, bottom-up) -> {c,h (metres),s}
function make(name,W,H,mx,my,f,{ao=1,alpha}={}){const n=W*H,C=new Float32Array(n*3),R=new Float32Array(n),Sm=new Float32Array(n);for(let y=0;y<H;y++)for(let x=0;x<W;x++){const q=f((x+.5)/W,1-(y+.5)/H,x,y),i=y*W+x;C.set(q.c,i*3);R[i]=q.h||0;Sm[i]=q.s??.1}
 const at=(x,y)=>R[((y%H)+H)%H*W+((x%W)+W)%W],px=W/mx,py=H/my,A=new Uint8Array(n*4),N=new Uint8Array(n*3),r1=Math.round(py*.06),r2=Math.round(py*.16),q1=Math.round(px*.06);
 for(let y=0;y<H;y++)for(let x=0;x<W;x++){const i=y*W+x,h=R[i];let k=1;if(ao){const o=Math.max(0,at(x,y-r1)-h)*1.5+Math.max(0,at(x,y-r2)-h)*1.3+Math.max(0,at(x-q1,y)-h)*.7+Math.max(0,at(x+q1,y)-h)*.7;k=1-Math.min(.62,o*ao)}
  for(let c=0;c<3;c++)A[i*4+c]=cl(C[i*3+c]*k,0,255);A[i*4+3]=cl((alpha?alpha(x,y,Sm[i]):Sm[i])*255,0,255);
  const dx=cl((at(x+1,y)-at(x-1,y))*px*.5,-1.6,1.6),dy=cl((at(x,y+1)-at(x,y-1))*py*.5,-1.6,1.6),l=Math.hypot(dx,dy,1);N[i*3]=(-dx/l*.5+.5)*255;N[i*3+1]=(dy/l*.5+.5)*255;N[i*3+2]=(1/l*.5+.5)*255}
 png.write(P.join(OUT,name+'.png'),W,H,A,4);png.write(P.join(OUT,name+'_n.png'),W,H,N,3);console.log(name)}
const BW=3.2,FH=3.3;
function wallTex(o,X,Y,sx,sy){let c=o.wall,h=0;const n=fbm(sx,sy,o.seed);c=mul(c,.88+.24*n);
 if(o.block){const[bw,bh,j,d]=o.block,r=Math.floor(Y/bh),x=X+(r%2)*bw/2,cx=Math.floor(x/bw),fx=x-cx*bw,fy=Y-r*bh,e=Math.min(fx,bw-fx,fy,bh-fy);c=mul(c,.9+.2*h2(cx%(Math.round(BW*4/bw)),r,o.seed));if(e<j){c=mul(c,.72);h-=d}else h-=d*Math.max(0,1-(e-j)/.02)}
 h+=(vn(sx*220,sy*220,220,o.seed+9)-.5)*.006;return[c,h]}
function facade(name,o){o={seed:name.length*31+name.charCodeAt(name.length-1),w:1.15,y0:.8,y1:2.6,sur:.14,frame:[232,228,218],...o};const R=o.res||2048;
 make(name,R,R,BW*4,FH*4,(sx,sy)=>{const X=sx*BW*4,Y=sy*FH*4,bi=Math.floor(X/BW),fi=Math.floor(Y/FH),u=X-bi*BW-BW/2,v=Y-fi*FH,au=Math.abs(u),k=h2(bi,fi,o.seed),k2=h2(bi,fi,o.seed+5);let[c,h]=wallTex(o,X,Y,sx,sy),s=.12;const st=o.stone||mul(o.wall,1.08);
  // damp streaks under sills
  c=mul(c,1-.1*vn(sx*60,sy*4,60,o.seed+3)*(v<o.y0?1:.4));
  if(o.pil&&au>BW/2-o.pil){c=mul(st,.96+.08*fbm(sx,sy,3));h+=.06;if(BW/2-au<.012)h-=.03}
  if(o.band&&v>FH-o.band){c=mul(st,.95);h+=.05+.05*Math.min(1,(v-(FH-o.band))/(o.band*.6));if(o.dent&&v<FH-o.band*.45&&((X/.16)%1)<.5)h-=.05}
  const typ=o.kinds?o.kinds[(o.byFloor?fi:bi+fi*3)%o.kinds.length]:o;const w=(typ.w??o.w)/2,y0=typ.y0??o.y0,y1=typ.y1??o.y1,arch=typ.arch??o.arch,sur=typ.sur??o.sur;
  const inside=(m)=>{if(v<y0-m||au>w+m)return false;if(arch){const t=y1-w;return v<=t?true:u*u+(v-t)**2<(w+m)**2}return v<y1+m};
  if(sur&&inside(sur)&&v>y0-.02){c=mul(st,.98);h=Math.max(h,.05);if(o.key&&au<.13&&v>y1-.03){h=.1;c=mul(st,1.05)}}
  if(o.ped&&fi%2===1&&v>y1+sur&&v<y1+sur+.34&&au<(w+.25)*(1-(v-y1-sur)/.36)){h=.12;c=mul(st,1.04)}
  if(o.sill&&v<y0&&v>y0-.12&&au<w+.2){h=.13;c=mul(st,1.05)}
  if(o.apron&&v<y0-.12&&v>.25&&au<w){h+=.02+(((u+w)/.17)%1<.55?.045:0);c=mul(st,.96)}
  if(o.loggia&&typ.log){if(v<1.05&&v>.05&&au<BW/2-.12){c=mul(o.log||o.wall,.96);h=.1;if(v>.95)h=.14}}
  if(inside(0)&&v>y0){const fr=.075,vm=o.mull??1,edge=au>w-fr||v<y0+fr||(arch?(v>y1-w&&u*u+(v-(y1-w))**2>(w-fr)**2):v>y1-fr),mid=vm===1?au<.035:vm===2?Math.min(Math.abs(u-w*.33),Math.abs(u+w*.33))<.035:false,tr=o.trans&&Math.abs(v-(y0+(y1-y0)*.72))<.035;
   const fc=k2<.25&&o.frame2?o.frame2:o.frame;if(edge||mid||tr){c=fc.slice();h=-.12;s=.35}else{h=-.17;s=.93;const t=(v-y0)/(y1-y0),cur=k>.62&&au>w*(.35+.4*k2),lit=k>.9;c=lit?[150,126,86]:cur?mul([168,162,150],.55+.2*Math.sin(u*60)):mix([22,28,36],[70,86,100],t*.8);if(o.bars&&fi===0&&(((u*7.7)%1+1)%1<.12||((v*3)%1)<.07)){c=[40,38,36];h=-.05;s=.3}}}
  // air conditioners
  if(o.ac&&k2>1-o.ac&&fi>0){const ax=u-(w+.05)*(k>.5?1:-1)*.55,ay=v-.42;if(Math.abs(ax)<.42&&Math.abs(ay)<.29){h=.3;c=mul([218,216,208],.93+.08*vn(sx*90,sy*90,90,4));s=.3;const d=Math.hypot(ax-.1,ay);if(d<.22){c=(d*28%1)<.45?[70,70,70]:[190,188,182];h=.27}}}
  return{c,h,s}})}
const LIME=[206,186,148];
const T={
 classic:()=>facade('classic',{wall:LIME,stone:[222,204,168],block:[.8,.41,.014,.03],pil:.0,band:.3,dent:1,key:1,sill:1,sur:.17,w:1.1,y0:.7,y1:2.65,kinds:[{arch:0},{arch:1,y1:2.8},{arch:0},{arch:0}],byFloor:1,mull:1,trans:1,frame:[120,92,64],frame2:[236,232,224],ac:.12,ped:1}),
 facadeA:()=>facade('facadeA',{wall:[214,196,160],stone:[230,214,182],block:[1.07,.55,.006,.008],pil:.22,band:.34,dent:1,key:1,sill:1,apron:1,sur:.13,w:1.15,y0:.85,y1:2.7,kinds:[{arch:1},{arch:0},{arch:0},{arch:1}],byFloor:1,trans:1,frame:[238,234,226],ac:.1}),
 facadeE:()=>facade('facadeE',{wall:[222,204,172],stone:[236,224,198],band:.16,sill:1,sur:.12,w:1.25,y0:.85,y1:2.45,frame:[236,234,228],frame2:[110,84,60],ac:.3}),
 facadeB:()=>facade('facadeB',{wall:[196,184,160],log:[176,164,142],block:[3.2,3.3,.015,.02],w:1.5,y0:.9,y1:2.4,sur:0,sill:1,loggia:1,kinds:[{},{w:2.7,y0:1.08,y1:2.85,log:1},{},{w:2.7,y0:1.08,y1:2.85,log:1},{}],mull:2,frame:[232,230,224],frame2:[128,100,74],ac:.34}),
 facadeD:()=>facade('facadeD',{wall:[204,186,152],stone:[214,198,166],block:[.4,.2,.006,.006],w:1.45,y0:.9,y1:2.4,sur:.06,sill:1,band:.12,loggia:1,log:[190,172,140],kinds:[{},{},{w:2.5,y0:1.08,y1:2.8,log:1}],mull:1,frame:[234,232,226],frame2:[120,92,66],ac:.36}),
 facadeC:()=>facade('facadeC',{wall:[220,212,196],stone:[232,226,212],w:1.4,y0:.9,y1:2.35,sur:.1,sill:1,mull:1,frame:[240,240,238],frame2:[104,72,48],ac:.3,bars:1,res:1024}),
 house:()=>facade('house',{wall:[208,194,170],stone:[220,208,186],block:[.4,.2,.007,.006],w:1.15,y0:1,y1:2.25,sur:.08,sill:1,mull:1,frame:[230,228,222],frame2:[96,66,44],bars:1,ac:.22,res:1024}),
 tower:()=>facade('tower',{wall:[214,198,170],stone:[196,176,144],pil:.24,band:.2,w:1.7,y0:.55,y1:2.7,sur:.1,sill:1,kinds:[{},{w:2.3,y0:.25,y1:2.85},{},{w:1.2,y0:.7}],mull:2,frame:[74,66,58],ac:.05}),
 towerW:()=>facade('towerW',{wall:[226,226,222],stone:[190,194,198],pil:.16,band:.3,w:2.5,y0:.4,y1:2.85,sur:0,mull:2,frame:[84,92,100],ac:.03}),
 towerB:()=>facade('towerB',{wall:[186,138,92],stone:[224,206,172],pil:.3,band:.24,w:1.6,y0:.7,y1:2.6,sur:.12,sill:1,kinds:[{},{w:2.2,y0:.3,y1:2.8}],mull:2,frame:[232,226,214],ac:.12}),
 stone:()=>{const o={wall:[202,176,130],block:[.46,.24,.012,.022],seed:77};make('stone',2048,2048,12.8,13.2,(sx,sy)=>{const X=sx*12.8,Y=sy*13.2,bi=Math.floor(X/3.2),fi=Math.floor(Y/3.3),u=X-bi*3.2-1.6,v=Y-fi*3.3;let[c,h]=wallTex(o,X,Y,sx,sy);c=mul(c,.86+.3*vn(sx*18,sy*14,18,5));let s=.08;const k=h2(bi,fi,8);if(k>.42){const w=.38+.12*k,a=Math.abs(u),t=2.1,arch=v>t?u*u+(v-t)**2<w*w:a<w,m=v>t?u*u+(v-t)**2<(w+.14)**2:a<w+.14;if(m&&v>.95){c=[218,196,152];h=.05;if(arch&&v>1.05){h=-.2;if(k>.7&&(a%.16<.03||v%.16<.03)){c=[92,64,42];h=-.1}else{c=[34,30,28];s=.5}}}if(k>.86&&v>.7&&v<.95&&a<.8){c=[104,72,46];h=.25}}return{c,h,s}})},
 ribbed:()=>make('ribbed',1024,1024,12.8,13.2,(sx,sy)=>{const X=sx*12.8,Y=sy*13.2,r=Math.floor(Y/.33),f=Y/.33-r,k=h2(Math.floor((X+(r%2)*.3)/.64),r,3);let c=mul([188,158,114],.84+.26*k);c=mul(c,.86+.28*fbm(sx,sy,6));return{c:f<.28?mul(c,.8):c,h:(f<.28?-.09:0)+(k-.5)*.02,s:.07}}),
 arcade:()=>make('arcade',1024,1024,12.8,13.2,(sx,sy)=>{const X=sx*12.8,Y=sy*13.2,bi=Math.floor(X/3.2),u=X-bi*3.2-1.6,v=Y%6.6,a=Math.abs(u);let[c,h]=wallTex({wall:LIME,block:[.8,.41,.01,.012],seed:4},X,Y,sx,sy);const t=4.4,w=1.12,q=v>t?u*u+(v-t)**2:0,op=v>t?q<w*w:a<w,ring=v>t?q<(w+.2)**2:a<w+.2;let s=.1;if(ring){c=[224,206,170];h=.08}if(op){const k=h2(bi,Math.floor(Y/6.6),6),fr=a<.045||Math.abs(a-.62)<.03||Math.abs(v-3.1)<.05||Math.abs(v-1.05)<.04||v<.55||(v>t?q>(w-.09)**2:a>w-.09);if(fr){h=-.2;c=k>.35?[112,84,58]:[214,206,190];s=.35}else{h=-.27;s=.93;const z=cl(v/5.4,0,1);c=k>.8?[150,128,90]:mix([30,36,44],[84,98,110],z*.8)}}if(v>6.1){c=[226,208,172];h=.12}return{c,h,s}}),
 shop:()=>{const sg=png.read(P.join(__dirname,'data/signs/signs.png'));make('shop',4096,512,32,4.2,(sx,sy)=>{const X=sx*32,v=sy*4.2,b=Math.floor(X/4),u=X-b*4-2,a=Math.abs(u),id=(b*5+3)%16;let c=mul([204,186,152],.9+.2*fbm(sx*2,sy*.5,2)),h=0,s=.15;if(a>1.72){h=.07;if((v/.45)%1<.05){h=.03;c=mul(c,.75)}}else if(v>3.05&&v<3.75&&a<1.62){c=mul([[62,60,58],[92,34,34],[196,186,166],[40,58,78],[74,56,42],[58,74,60]][id%6],.92+.1*fbm(sx*2,sy,5));h=.16;s=.4}else if(v<.35){c=[96,90,82];h=.03;s=.4}else if(v<2.95){const door=h2(b,1,2)>.5?u>.5&&u<1.4:u<-.5&&u>-1.4,e=[1.62,.5,-.5,1.4,-1.4].some(q=>Math.abs(u-q)<.035)||a>1.58||v>2.88||v<.42;if(e){c=[52,50,48];h=-.05;s=.5}else{h=-.12;s=.94;const g=h2(b,Math.floor((u+2)/.34),Math.floor(v/.42)),bg=mix([72,62,48],[188,164,118],cl((v-.4)/2.4,0,1)*.75);c=door?mul(bg,.7):v<2&&g>.35?mix(bg,[h2(b,g*99|0)*200+30,h2(b,g*77|0)*160+30,h2(b,g*55|0)*160+30],.45):bg}}else c=mul(c,.95);return{c,h,s}})},
 glass:()=>make('glass',1024,1024,12.8,13.2,(sx,sy,x,y)=>{const X=sx*8,Y=sy*4,i=Math.floor(X),j=Math.floor(Y),fx=X-i,fy=Y-j,m=fx<.035||fy<.03,sp=fy>.03&&fy<.24;return m?{c:[120,128,134],h:.05,s:.6}:{c:sp?mul([44,62,76],.9+.2*h2(i,j,1)):mul([54,78,96],.72+.5*h2(i,j,3)),h:0,s:.96}}),
 flame:()=>make('flame',1024,1024,8,52,(sx,sy)=>{const X=sx*16,Y=sy*16,i=Math.floor(X),j=Math.floor(Y),m=X-i<.05||Y-j<.06;return m?{c:[96,106,114],h:.04,s:.6}:{c:mul([64,92,116],.82+.32*h2(i,j,3)),h:0,s:.96}}),
 concrete:()=>make('concrete',512,512,4,4,(x,y)=>({c:mul([158,152,142],.84+.3*fbm(x,y,3)),h:(vn(x*60,y*60,60,5)-.5)*.004,s:.14})),
 cornice:()=>make('cornice',512,512,4,4,(x,y)=>{const e=(x*4)%1<.012;return{c:mul([208,190,154],(e?.75:1)*(.86+.26*fbm(x,y,7))),h:e?-.01:(vn(x*50,y*50,50,5)-.5)*.004,s:.12}}),
 kerb:()=>make('kerb',256,256,4,4,(x,y)=>{const e=(x*4)%1<.02;return{c:mul([148,144,136],(e?.55:1)*(.85+.3*fbm(x,y,7))),h:e?-.01:0,s:.2}}),
 white:()=>make('white',512,512,8,8,(x,y)=>{const e=(x*4)%1<.012||(y*4)%1<.012;return{c:e?[196,198,198]:mul([236,237,236],.97+.05*fbm(x,y,2)),h:e?-.01:0,s:.45}}),
 metal:()=>make('metal',512,512,8,8,(x,y)=>{const e=(x*8)%1<.05;return{c:e?[150,152,156]:mul([190,192,196],.95+.08*fbm(x,y,2)),h:e?.04:0,s:.6}}),
 copper:()=>make('copper',512,512,8,8,(x,y)=>{const e=(y*8)%1<.05;return{c:mul([190,100,46],(e?.7:1)*(.9+.2*fbm(x,y,2))),h:e?.03:0,s:.6}}),
 panel:()=>make('panel',1024,1024,12.8,13.2,(x,y)=>{const f=(x*32)%1,g=f<.18,k=h2(Math.floor(x*32),Math.floor(y*3),7);return{c:mul([124,96,72],(g?.6:.82+.28*k)),h:g?-.09:0,s:.4}}),
 roofRed:()=>make('roofRed',512,512,3,3,(x,y)=>{const w=Math.sin(x*Math.PI*2*12)*.5+.5,r=(y*7)%1;return{c:mul([148,66,46],(.72+.3*w)*(r<.06?.7:1)*(.86+.28*fbm(x,y,4))),h:w*.03+(r<.06?-.015:0),s:.25}}),
 roofFlat:()=>make('roof',1024,1024,16,16,(x,y)=>{const p=fbm(x,y,8),e=(y*16)%1<.03;return{c:mul(mix([134,128,120],[104,98,92],p),(e?.8:1)*(.9+.2*vn(x*200,y*200,200,1))),h:e?.012:0,s:.15}}),
 carpet:()=>{const f=(x,y,r)=>{const u=x&511,v=y&511,d=Math.min(u,511-u,v,511-v),dx=Math.abs(u-256),dz=Math.abs(v-256),D=dx+dz,q=((u>>3)+(v>>3))%2;let c=[142,34,34];if(d<14)c=[34,34,62];else if(d<22)c=[216,190,138];else if(d<62)c=((u+v)>>4)%3?[36,48,92]:[210,176,112];else if(d<70)c=[216,190,138];else if(D<52)c=[214,184,124];else if(D<92)c=[30,44,84];else if(D<104)c=[216,190,138];else if(D<168)c=q?[156,40,36]:[176,86,46];else if((dx%72<18)&&(dz%72<18))c=[206,172,108];return c.map(k=>k*(.9+.14*r))};make('carpet',1024,1024,8,8,(a,b,x,y)=>({c:f(x,y,h2(x,y)),h:h2(x>>1,y>>1)*.01,s:.1}))},
 school:()=>facade('school',{wall:[222,208,178],stone:[236,226,204],band:.22,w:2.25,y0:.85,y1:2.75,sur:.09,sill:1,pil:.2,mull:2,trans:1,frame:[240,240,238],frame2:[236,236,234],ac:.05,res:1024}),
 hotelA:()=>facade('hotelA',{wall:[214,200,174],stone:[230,220,198],pil:.14,band:.3,w:2.2,y0:.35,y1:2.85,sur:0,mull:2,frame:[70,64,58],ac:0,res:1024}),
 yellow:()=>facade('yellow',{wall:[226,186,96],stone:[244,238,222],pil:.2,band:.3,dent:1,key:1,sill:1,sur:.18,w:1.3,y0:.6,y1:2.85,arch:1,trans:1,frame:[120,88,60],ac:0,res:1024}),
 // pale Absheron limestone of the centre: 4 m of wall; the second is for mouldings
 limeStone:()=>make('limeStone',1024,1024,4,4,(sx,sy)=>{const[c,h]=wallTex({wall:[222,208,180],block:[.8,.4,.005,.006],seed:21},sx*4,sy*4,sx,sy);const f=fbm(sx*1.0,sy*1.0,33);return{c:mix(mul(c,.95+.1*f),[216,202,174],.55),h,s:.08}}),
 limeDetail:()=>make('limeDetail',512,512,4,4,(sx,sy)=>{const f=fbm(sx,sy,41);return{c:mul([228,215,188],.95+.1*f),h:(f-.5)*.004,s:.1}}),
 // plain plaster with ordinary windows: the colour comes from the house
 flatN:()=>facade('flatN',{wall:[238,235,228],stone:[244,242,236],w:1.5,y0:.85,y1:2.4,sur:.05,sill:1,kinds:[{},{w:1.35},{w:2.0,y0:.3,y1:2.5},{w:1.5}],mull:2,frame:[240,240,238],frame2:[120,92,66],ac:.22}),
 sandstone:()=>make('sandstone',1024,1024,12.8,13.2,(sx,sy)=>{const[c,h]=wallTex({wall:[208,188,150],block:[.8,.41,.008,.012],seed:12},sx*12.8,sy*13.2,sx,sy);return{c,h,s:.1}}),
 mansard:()=>make('mansard',512,512,4,4,(x,y)=>{const e=(x*8)%1<.07,r=(y*4)%1<.03;return{c:mul([96,142,140],(e?.75:1)*(r?.8:1)*(.84+.3*fbm(x,y,3))),h:e?.03:0,s:.45}}),
 crystal:()=>make('crystal',512,512,4,4,(x,y)=>{const a=(x*3+y*3)%1,b=((x*3-y*3)%1+1)%1,c=(y*6)%1,e=a<.05||b<.05||c<.05;return{c:e?[236,240,242]:mul([168,196,212],.9+.2*h2((x*3+y*3)|0,(x*3-y*3+9)|0,3)),h:e?.03:0,s:e?.4:.93}}),
 gold:()=>make('gold',512,512,8,8,(x,y)=>{const a=(x*12+y*8)%1,b=((x*12-y*8)%1+1)%1,e=a<.1||b<.1;return{c:mul([198,154,72],(e?.7:1)*(.88+.24*fbm(x,y,2))),h:e?-.02:0,s:.55}}),
 hedge:()=>make('hedge',512,512,2,2,(x,y)=>{const n=vn(x*30,y*30,30,3),m=vn(x*70,y*70,70,4);return{c:mul([62,88,36],.45+.8*n*.6+.5*m),h:n*.05+m*.03,s:.1}}),
 ballast:()=>make('ballast',512,512,4,4,(x,y)=>{const n=vn(x*60,y*60,60,3),m=vn(x*24,y*24,24,4);return{c:mul([122,114,104],.5+.6*n+.3*m),h:n*.04,s:.08}}),
 railing:()=>make('railing',512,256,2,1,(x,y)=>{const f=(x*16)%1,g=(x*4)%1-.5,on=y>.93||y<.06||Math.abs(f-.5)<.09||Math.abs(Math.hypot(g*1.0,(y-.5)*1)-.2)<.028;return{c:[34,33,32],h:on?.02:0,s:on?1:0}},{ao:0}),
 leafcard:()=>{const W=1024,L=[];for(let i=0;i<420;i++){const a=h2(i,1)*6.283,r=Math.sqrt(h2(i,2))*.43;L.push([.5+Math.cos(a)*r,.5+Math.sin(a)*r,h2(i,3)*3.14,.018+.018*h2(i,4),h2(i,5)])}const G=Array.from({length:32*32},()=>[]);L.forEach((l,k)=>{for(let j=-2;j<=2;j++)for(let i=-2;i<=2;i++){const x=(l[0]*32|0)+i,y=(l[1]*32|0)+j;if(x>=0&&y>=0&&x<32&&y<32)G[y*32+x].push(k)}});make('leafcard',W,W,1,1,(x,y)=>{let b=null;for(const k of G[(y*32|0)*32+(x*32|0)]){const l=L[k],dx=x-l[0],dy=y-l[1],c=Math.cos(l[2]),s=Math.sin(l[2]),u=dx*c+dy*s,v=-dx*s+dy*c,q=(u/(l[3]*1.9))**2+(v/l[3])**2;if(q<1&&(!b||k>b[0]))b=[k,l[4],v/l[3]]}return b?{c:mul(mix([62,88,34],[104,126,52],b[1]),Math.abs(b[2])<.08?1.2:.9+.12*b[2]),h:0,s:1}:{c:[78,102,42],h:0,s:0}},{ao:0})},
 palmcard:()=>make('palmcard',512,1024,1,2,(x,y)=>{const t=y,u=Math.abs(x-.5)*2,w=Math.sin(Math.min(1,t*1.15+.05)*Math.PI)**.6*.95,sl=((t*34+u*7)%1);const on=u<.035||(u<w&&sl<.62);return{c:u<.035?[132,126,70]:mul([84,112,48],.8+.4*h2(Math.floor(t*34+u*7),1)),h:0,s:on?1:0}},{ao:0}),
 pinecard:()=>make('pinecard',512,512,1,1,(x,y)=>{const u=x-.5,v=y-.1,a=Math.atan2(u,v),r=Math.hypot(u,v),k=Math.floor((a+1.6)*42),on=r<.4+.45*h2(k,2)&&Math.abs(((a+1.6)*42)%1-.5)<.34&&Math.abs(a)<1.35;return{c:mul([48,72,40],.7+.6*h2(k,3)),h:0,s:on?1:0}},{ao:0}),
 bark:()=>make('bark',256,512,1,2,(x,y)=>{const n=vn(x*16,y*6,16,3)*.7+vn(x*48,y*24,48,4)*.3;return{c:mul([112,96,78],.5+.8*n),h:n*.03,s:.08}}),
 wave:()=>make('wave',512,512,14,14,(x,y)=>({c:[128,128,128],h:(vn(x*6,y*6,6,1)*.5+vn(x*14,y*14,14,2)*.3+vn(x*34,y*34,34,3)*.14)*1.1,s:1}),{ao:0}),
 grille:()=>make('checker',256,64,4,1,(x,y)=>((Math.floor(x*16)+Math.floor(y*2))%2?{c:[244,196,30],s:.7}:{c:[24,20,26],s:.7}),{ao:0}),
 signs:()=>{for(const f of['plate','taxisign','sign'])fs.copyFileSync(P.join(__dirname,'data/signs',f+'.png'),P.join(OUT,f+'.png'))},
};
if(require.main===module){const a=process.argv.slice(2);for(const n of a.length?a:Object.keys(T))T[n]()}
module.exports=T;
