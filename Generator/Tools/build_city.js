// OSM + elevation -> Assets/Baku/Resources/{city.bytes,cityinfo.json,Textures/*.png}
// Run: node Tools/build_city.js     World: x=east, z=north, y=up, metres.
const fs=require('fs'),P=require('path'),png=require('./png');
const D=P.join(__dirname,'data'),WH=require('./where'),{RG,OUT,own,land}=WH;
let [S0,W0,N0,E0]=[40.322,49.809,40.382,49.8655];const LAT0=40.366,LON0=49.8395;
const KX=111320*Math.cos(LAT0*Math.PI/180),KZ=111132;
const X=l=>(l-LON0)*KX,Z=l=>(l-LAT0)*KZ,[minX,maxX,minZ,maxZ]=RG?[RG.i0-1,RG.i1+1,RG.j0-1,RG.j1+1].map(v=>v*240):[X(W0),X(E0),Z(S0),Z(N0)],SX=maxX-minX,SZ=maxZ-minZ;
if(RG)[S0,W0,N0,E0]=[LAT0+minZ/KZ,LON0+minX/KX,LAT0+maxZ/KZ,LON0+maxX/KX];
const HACP=require('./hacpark');
const M={ground:0,asphalt:1,paving:2,facadeA:3,facadeB:4,facadeC:5,facadeD:6,facadeE:7,stone:8,roof:9,glass:10,marking:11,trunk:12,leaves:13,flame:14,concrete:15,classic:16,shop:17,roofRed:18,white:19,metal:20,copper:21,panel:22,carpet:23,flag:24,tower:25,arcade:26,ribbed:27,house:28,towerW:29,towerB:30,railing:31,cornice:32,kerb:33,school:34,hotelA:35,yellow:36,hedge:37,ballast:38,names0:39,names1:40,names2:41,sandstone:42,mansard:43,names3:44,crystal:45,gold:46,qalaRibs:47,qalaBase:48,icherisheherWall:49,icherisheherSetts:50,nizami81:51,oldTownWalk:52,oldTownSetts:53,oldTownArch:54,oldTownDoor:55,puppetFront:56,governmentArch:57,governmentWindows:58,hiltonBlue:59,museumWindows:60,neftchilar:61,museumEntrance:62,museumFrieze:63,museumPaving:64,ulubeyTurf:65,ulubeyCourt:66,ulubeyGrass:67,aquaticGlass:68,aquaticSilver:69,bayilBronze:70,bayilStone:71,bayilTrim:72,flagStone:73,flagDeck:74,pane:75,plasterYellow:76,scalePave:77,flowers:78,mirror:79,pool:80,bulb:81,trim:82,govStone:83,zinc:84,blueGlass:85,brickRed:86,woodPanel:87,shopPaint:88,shopGlass:89,boards0:90,boards1:91,boards2:92,boards3:93,posters:94,shopGlow:95,lime:96,limeDet:97,flatN:98,plaster:99,travertine:100,skinBlue:101,skinClear:102,skinDark:103,sash:104,sheetPale:105,sheetDark:106,sheetSteel:107,sheetSand:108,sheetBlack:109,sheetWhite:110,slats:111,rustSlats:112,weave:113,mural:114,railGlass:115,uCream:116,uWhite:117,uBrown:118,uPink:119,uBlack:120,uGrey:121,uCeil:122,uPanel:123,uSlate:124,uSkyline:125,uTan:126,uGreen:127,uSteel:128,uIron:129,uMirror:130,uLamp:131,uMedal:132,uSign:133,uPoly:134,uGlass:135,uSlateD:136,uGranite:137,uRose:138,seatGrey:139,seatTeal:140,tartan:141,tartanOld:142,turf:143,membrane:144,membraneIn:145,cushion:146,roofIn:147,bandBlue:148,uSignBlue:149,lattice:150,diaGlass:151,hacWhite:152,hacSkin:153};
const bayil=require("./bayil");
const BOUGHT=require('./purchased');
const osm=JSON.parse(fs.readFileSync(P.join(WH.dir,'osm.json'))).elements;
const hash=n=>{n=Math.imul(n^(n>>>15),0x2c1b3c6d);n=Math.imul(n^(n>>>12),0x297a2d39);return((n^(n>>>15))>>>0)/4294967296};
let seed=1;const rnd=()=>hash(seed++);
const clamp=(v,a,b)=>v<a?a:v>b?b:v;
const line=g=>{const o=[];for(const p of g||[]){if(!p)continue;const q=[X(p.lon),Z(p.lat)],l=o[o.length-1];if(!l||Math.hypot(q[0]-l[0],q[1]-l[1])>.05)o.push(q)}return o};
const inB=(x,z,m=0)=>x>minX+m&&x<maxX-m&&z>minZ+m&&z<maxZ-m;
const area=r=>{let a=0;for(let i=0,j=r.length-1;i<r.length;j=i++)a+=r[j][0]*r[i][1]-r[i][0]*r[j][1];return a/2};
const inside=(r,x,z)=>{let c=false;for(let i=0,j=r.length-1;i<r.length;j=i++){const a=r[i],b=r[j];if(a[1]>z!==b[1]>z&&x<(b[0]-a[0])*(z-a[1])/(b[1]-a[1])+a[0])c=!c}return c};
const ring=g=>{const r=line(g);if(r.length>1&&Math.hypot(r[0][0]-r.at(-1)[0],r[0][1]-r.at(-1)[1])<.06)r.pop();return r};
function stitch(ways){const w=ways.map(line).filter(a=>a.length>1),out=[];const eq=(a,b)=>Math.hypot(a[0]-b[0],a[1]-b[1])<.1;
 while(w.length){let r=w.pop();for(let go=true;go&&!eq(r[0],r.at(-1));){go=false;for(let i=0;i<w.length;i++){let s=w[i];if(eq(s.at(-1),r.at(-1)))s=s.slice().reverse();if(eq(s[0],r.at(-1))){r=r.concat(s.slice(1));w.splice(i,1);go=true;break}}}
  if(eq(r[0],r.at(-1))){r.pop();if(r.length>2)out.push(r)}}return out}
function polys(e){if(!e.members&&!e.geometry||e.id===3987743)return[];if(e.type==='way'){const g=e.geometry;if(!g||g.length<4||g[0].lat!==g.at(-1).lat||g[0].lon!==g.at(-1).lon)return[];const r=ring(g);return r.length>2?[{o:r,h:[]}]:[]}
 const m=e.members.filter(m=>m.type==='way'&&m.geometry),O=stitch(m.filter(m=>m.role!=='inner').map(m=>m.geometry)),I=stitch(m.filter(m=>m.role==='inner').map(m=>m.geometry));
 return O.map(o=>({o,h:I.filter(i=>inside(o,i[0][0],i[0][1]))}))}

// ---------- triangulation (ear clipping, holes joined by bridges)
const cr=(a,b,c)=>(b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0]);
const cross=(a,b,c,d)=>cr(a,b,c)*cr(a,b,d)<0&&cr(c,d,a)*cr(c,d,b)<0;
const earcut=require('./vendor/earcut.cjs');
function triangulate(o,holes=[]){
 const rings=[o,...holes], points=rings.flat(), data=earcut.flatten(rings);
 const indices=earcut(data.vertices,data.holes,2),t=[];
 for(let i=0;i<indices.length;i+=3){
  const tri=[points[indices[i]],points[indices[i+1]],points[indices[i+2]]];
  if(cr(...tri)<0)tri.reverse();
  t.push(tri);
 }
 return {t,bad:!t.length};
}

// ---------- elevation, sea
const G=6,NX=Math.ceil(SX/G),NZ=Math.ceil(SZ/G),gx=SX/NX,gz=SZ/NZ;let H=new Float32Array((NX+1)*(NZ+1));
let TR=null;if(RG){const fd=fs.openSync(P.join(D,'full/terrain.bin'),'r'),hb=Buffer.alloc(256);fs.readSync(fd,hb,0,256,0);TR=JSON.parse(hb.toString('utf8').replace(/\0.*$/s,''));const W=TR.NX+1,i0=Math.round((minX-TR.minX)/6),j0=Math.round((minZ-TR.minZ)/6);for(let j=0;j<=NZ;j++){const b=Buffer.alloc((NX+1)*4);fs.readSync(fd,b,0,b.length,256+((j0+j)*W+i0)*4);H.set(new Float32Array(b.buffer,b.byteOffset,NX+1),j*(NX+1))}const base=256+W*(TR.NZ+1)*4;TR.sea=new Uint8Array(TR.SW*TR.SH);fs.readSync(fd,TR.sea,0,TR.sea.length,base);fs.closeSync(fd)}
if(!RG){const n=2**14*256,tiles={};for(const f of fs.readdirSync(P.join(D,'dem')))tiles[f.slice(0,-4)]=png.read(P.join(D,'dem',f));
 const px=(x,y)=>{const t=tiles[`${x>>8}-${y>>8}`];if(!t)throw Error('missing elevation tile '+(x>>8)+'-'+(y>>8));const i=((y&255)*256+(x&255))*t.c;return t.d[i]*256+t.d[i+1]+t.d[i+2]/256-32768};
 for(let j=0;j<=NZ;j++)for(let i=0;i<=NX;i++){const lo=LON0+(minX+i*gx)/KX,la=(LAT0+(minZ+j*gz)/KZ)*Math.PI/180;
  const fx=(lo+180)/360*n,fy=(1-Math.log(Math.tan(la)+1/Math.cos(la))/Math.PI)/2*n,x=Math.floor(fx),y=Math.floor(fy),a=fx-x,b=fy-y,q=(u,v)=>{try{return px(u,v)}catch{return px(x,y)}};
  H[j*(NX+1)+i]=(q(x,y)*(1-a)+q(x+1,y)*a)*(1-b)+(q(x,y+1)*(1-a)+q(x+1,y+1)*a)*b}
 for(let k=0;k<3;k++)for(const s of[1,NX+1]){const o=H.slice();for(let j=0;j<=NZ;j++)for(let i=0;i<=NX;i++){let t=0,c=0;for(let d=-5;d<=5;d++){const u=s===1?i+d:i,v=s===1?j:j+d;if(u<0||v<0||u>NX||v>NZ)continue;t+=H[v*(NX+1)+u];c++}o[j*(NX+1)+i]=t/c}H=o}}
// 1 m class map: 0 urban,1 grass,2 forest,3 plaza,4 water,5 sand/bare,6 road,7 building,8 sea,9 coast barrier
const RW=Math.ceil(SX),RH=Math.ceil(SZ),C=new Uint8Array(RW*RH);
function fill(rings,v){let lo=1e9,hi=-1e9;for(const r of rings)for(const p of r){lo=Math.min(lo,p[1]);hi=Math.max(hi,p[1])}lo=Math.max(0,Math.floor(lo-minZ));hi=Math.min(RH-1,Math.ceil(hi-minZ));
 for(let y=lo;y<=hi;y++){const z=minZ+y+.5,xs=[];for(const r of rings)for(let i=0,j=r.length-1;i<r.length;j=i++){const a=r[i],b=r[j];if(a[1]>z!==b[1]>z)xs.push((b[0]-a[0])*(z-a[1])/(b[1]-a[1])+a[0]-minX)}
  xs.sort((a,b)=>a-b);for(let k=0;k+1<xs.length;k+=2)for(let x=Math.max(0,Math.round(xs[k]));x<Math.min(RW,Math.round(xs[k+1]));x++)C[y*RW+x]=v}}
function stroke(l,w,v){for(let i=0;i+1<l.length;i++){const a=l[i],b=l[i+1],d=Math.hypot(b[0]-a[0],b[1]-a[1]),n=Math.max(1,Math.ceil(d*2)),r=Math.ceil(w);for(let k=0;k<=n;k++){const x=a[0]+(b[0]-a[0])*k/n-minX,y=a[1]+(b[1]-a[1])*k/n-minZ;if(x<-r||y<-r||x>RW+r||y>RH+r)continue;
  for(let q=Math.max(0,Math.floor(y-w));q<=Math.min(RH-1,y+w);q++)for(let p=Math.max(0,Math.floor(x-w));p<=Math.min(RW-1,x+w);p++)if((p-x)**2+(q-y)**2<=w*w)C[q*RW+p]=v}}}
for(const e of osm)if(e.tags?.natural==='coastline')stroke(line(e.geometry),1.5,9);
{let st=[3*RW+RW-4];if(RG){st=[];const g=(x,z)=>TR.sea[clamp(Math.floor((z-TR.minZ)/TR.S),0,TR.SH-1)*TR.SW+clamp(Math.floor((x-TR.minX)/TR.S),0,TR.SW-1)]===8;for(let y=2;y<RH;y+=9)for(let x=2;x<RW;x+=9){const X0=minX+x,Z0=minZ+y;if(g(X0,Z0)&&g(X0+9,Z0)&&g(X0-9,Z0)&&g(X0,Z0+9)&&g(X0,Z0-9))st.push(y*RW+x)}}else if(C[st[0]])throw Error('sea seed on coast');while(st.length){const i=st.pop();if(C[i])continue;C[i]=8;const x=i%RW;if(x)st.push(i-1);if(x<RW-1)st.push(i+1);if(i>=RW)st.push(i-RW);if(i<RW*(RH-1))st.push(i+RW)}}
const seaMask=C.map(v=>v===8?1:0);C.fill(0);const isSea=(x,z)=>seaMask[clamp(Math.floor(z-minZ),0,RH-1)*RW+clamp(Math.floor(x-minX),0,RW-1)]===1;
const seaH=[];for(let j=0;j<=NZ;j+=2)for(let i=0;i<=NX;i+=2)if(isSea(minX+i*gx,minZ+j*gz))seaH.push(H[j*(NX+1)+i]);seaH.sort((a,b)=>a-b);const SEA=RG?TR.SEA:seaH[seaH.length>>1];
if(!RG)for(let j=0;j<=NZ;j++)for(let i=0;i<=NX;i++){const k=j*(NX+1)+i;H[k]=isSea(minX+i*gx,minZ+j*gz)?-6:Math.max(H[k]-SEA,1.6)}
const Y=(x,z)=>{const u=clamp((x-minX)/gx,0,NX-1e-6),v=clamp((z-minZ)/gz,0,NZ-1e-6),i=u|0,j=v|0,a=u-i,b=v-j,k=j*(NX+1)+i,h00=H[k],h10=H[k+1],h01=H[k+NX+1],h11=H[k+NX+2];
 return a+b<1?h00+(h10-h00)*a+(h01-h00)*b:h11+(h01-h11)*(1-a)+(h10-h11)*(1-b)};
function split(l,step){const o=[l[0]];for(let i=0;i+1<l.length;i++){const a=l[i],b=l[i+1],n=Math.max(1,Math.ceil(Math.hypot(b[0]-a[0],b[1]-a[1])/step));for(let k=1;k<=n;k++)o.push([a[0]+(b[0]-a[0])*k/n,a[1]+(b[1]-a[1])*k/n])}return o}
const nrm=(l,i)=>{const d=(a,b)=>{const x=b[0]-a[0],z=b[1]-a[1],q=Math.hypot(x,z)||1;return[-z/q,x/q]},a=i?d(l[i-1],l[i]):null,b=i+1<l.length?d(l[i],l[i+1]):null;if(!a)return b;if(!b)return a;let x=a[0]+b[0],z=a[1]+b[1];const q=Math.hypot(x,z);if(q<.3)return b;x/=q;z/=q;const m=Math.min(1.6,1/Math.max(.2,x*a[0]+z*a[1]));return[x*m,z*m]};
const SHALLOW=RG?new Uint8Array(RW*RH):null; // sandy bottom by the beaches
const SHORE=RG?require('./beach')({osm,polys,line,split,nrm,H,NX,NZ,gx,gz,minX,minZ,isSea,inB,inside,dry:f=>{let n=0;for(let z=0;z<RH;z++)for(let x=0;x<RW;x++){const i=z*RW+x;if(seaMask[i]){const k=f(minX+x+.5,minZ+z+.5);if(k===2){seaMask[i]=0;C[i]=5;n++}else if(k)SHALLOW[i]=1}}return n}}):null;
if(land)require('./boulevard').level({osm,X,Z,polys,inside,H,NX,NZ,gx,gz,minX,minZ,at:Y});
let UP_=null;const YR=(x,z)=>Math.max(Y(x,z),1.5)+(UP_?UP_(x,z):0);const BR=RG?JSON.parse(fs.readFileSync(P.join(D,'full/bridges.json'))):{nodes:{},ways:[]},RAISED=new Set(BR.ways);const LOW=RG&&fs.existsSync(P.join(D,'full/lows.json'))?JSON.parse(fs.readFileSync(P.join(D,'full/lows.json'))):{nodes:{},ways:{},foot:[]},FOOTX=new Set(LOW.foot.flatMap(q=>q.ids));
if(process.env.GRADE_DUMP){fs.writeFileSync(process.env.GRADE_DUMP,Buffer.from(H.buffer));fs.writeFileSync(process.env.GRADE_DUMP+'.json',JSON.stringify({NX,NZ,gx,gz,minX,minZ}));process.exit(0)}
const PADS=land?require('./pads')({osm,polys}):[];if(RG){const L=JSON.parse(fs.readFileSync(P.join(D,'full/pads.json')));for(const p of PADS)p.level=L.find(q=>q.key===p.key)?.level;}else require('./grade')({osm,X,Z,H,NX,NZ,gx,gz,minX,minZ,Y,isSea,pads:PADS});if(!RG)fs.writeFileSync(P.join(D,'purchased/levels.json'),JSON.stringify(Object.fromEntries(PADS.map(p=>[p.key,+p.level.toFixed(2)]))));

// ---------- mesh chunks
let TINT=0; // colour variation index stored per vertex
const TILE=240,chunks=new Map();
let DUMP=false;const chunk=(m,x,z)=>{if(DUMP)return{m,p:[],n:[],u:[],i:[]};const a=Math.floor((x-minX)/TILE),b=Math.floor((z-minZ)/TILE),k=m+'_'+a+'_'+b;let c=chunks.get(k);if(!c)chunks.set(k,c={m,p:[],n:[],u:[],i:[],at:RG?[a+RG.i0-1,b+RG.j0-1]:null});return c};
const vert=(c,p,n,u)=>{(c.t||(c.t=[])).push(TINT);c.p.push(...p);c.n.push(...n);c.u.push(...u);return c.p.length/3-1};
const tri=(c,a,b,d)=>{const p=c.p,s=(i,k)=>p[i*3+k],e=[0,1,2].map(k=>s(b,k)-s(a,k)),f=[0,1,2].map(k=>s(d,k)-s(a,k));const nx=e[1]*f[2]-e[2]*f[1],ny=e[2]*f[0]-e[0]*f[2],nz=e[0]*f[1]-e[1]*f[0];
 const o=nx*c.n[a*3]+ny*c.n[a*3+1]+nz*c.n[a*3+2];o>=0?c.i.push(a,b,d):c.i.push(a,d,b)};
const quad=(c,a,b,d,e)=>{tri(c,a,b,d);tri(c,a,d,e)};
const UP=[0,1,0];

// ground
const GS=RG?40:75;for(let tj=0;tj<NZ;tj+=GS)for(let ti=0;ti<NX;ti+=GS){const c={m:M.ground,p:[],n:[],u:[],i:[],at:RG?[ti/40+RG.i0-1,tj/40+RG.j0-1]:null};chunks.set('g'+ti+'_'+tj,c);const nx=Math.min(GS,NX-ti),nz=Math.min(GS,NZ-tj);
 for(let j=0;j<=nz;j++)for(let i=0;i<=nx;i++){const a=ti+i,b=tj+j,h=(p,q)=>H[clamp(q,0,NZ)*(NX+1)+clamp(p,0,NX)],dx=(h(a-1,b)-h(a+1,b))/(2*gx),dz=(h(a,b-1)-h(a,b+1))/(2*gz),l=Math.hypot(dx,1,dz);vert(c,[minX+a*gx,h(a,b),minZ+b*gz],[dx/l,1/l,dz/l],[a/NX,b/NZ])}
 for(let j=0;j<nz;j++)for(let i=0;i<nx;i++){const k=j*(nx+1)+i;tri(c,k,k+1,k+nx+1);tri(c,k+nx+2,k+1,k+nx+1)}}

const FARUV=[.02,.5];
// distant land beyond the mapped area, so the inland edges do not end in sea
if(!RG){const far=(i,j,dx,dz)=>{const h=H[j*(NX+1)+i],x=minX+i*gx,z=minZ+j*gz;return[[x,h,z],[x+dx*5000,Math.max(h*.6,2),z+dz*5000],FARUV]};
 const edge=(n,at,dx,dz)=>{const c={m:M.ground,p:[],n:[],u:[],i:[]};chunks.set('far'+dx+'_'+dz,c);for(let k=0;k<n;k++){const p=far(...at(k),dx,dz),q=far(...at(k+1),dx,dz);if(p[0][1]<0||q[0][1]<0)continue;quad(c,vert(c,p[0],UP,p[2]),vert(c,q[0],UP,q[2]),vert(c,q[1],UP,q[2]),vert(c,p[1],UP,p[2]))}};
 edge(NZ,k=>[0,k],-1,0);edge(NX,k=>[k,NZ],0,1);edge(NX,k=>[k,0],0,-1);edge(NZ,k=>[NX,k],1,0);
 const c={m:M.ground,p:[],n:[],u:[],i:[]};chunks.set('farcorner',c);const h=H[NZ*(NX+1)],y=Math.max(h*.6,2);quad(c,vert(c,[minX,h,maxZ],UP,FARUV),vert(c,[minX-5000,y,maxZ],UP,FARUV),vert(c,[minX-5000,y,maxZ+5000],UP,FARUV),vert(c,[minX,y,maxZ+5000],UP,FARUV))}
// land cover
const cover=[[t=>t.landuse==='residential'||t.landuse==='commercial',0],[t=>t.landuse==='construction'||t.landuse==='brownfield'||t.natural==='sand'||t.natural==='beach'||t.natural==='bare_rock',5],[t=>t.leisure==='park'||t.leisure==='garden'||t.landuse==='grass'||t.landuse==='cemetery'||t.natural==='scrub'||t.natural==='grassland'||t.landuse==='meadow',1],[t=>t.landuse==='forest'||t.natural==='wood',2],[t=>t.leisure==='pitch',1],[t=>t.highway&&t.area==='yes',3],[t=>t.natural==='water',4],[t=>t.amenity==='parking'&&!/underground|multi/.test(t.parking||''),9]];
const woods=[];for(const[f,v]of cover)for(const e of osm)if(e.tags&&f(e.tags))for(const q of polys(e)){fill([q.o,...q.h],v);if(v===2||(v===1&&(e.tags.leisure==='park'||e.tags.leisure==='garden')))woods.push([q.o,v===2?110:260,q.h])}

const clsAt=(x,z)=>C[clamp(Math.floor(z-minZ),0,RH-1)*RW+clamp(Math.floor(x-minX),0,RW-1)];
// building heights estimated from satellite data (3D-GloBFP, CC BY 4.0), 1 m raster
const HR=new Float32Array(RW*RH);for(const[h,r]of JSON.parse(fs.readFileSync(P.join(WH.dir,'heights.json')))){const p=r.map(q=>[X(q[0]),Z(q[1])]);let lo=1e9,hi=-1e9;for(const q of p){lo=Math.min(lo,q[1]);hi=Math.max(hi,q[1])}for(let y=Math.max(0,Math.floor(lo-minZ));y<=Math.min(RH-1,hi-minZ);y++){const z=minZ+y+.5,xs=[];for(let i=0,j=p.length-1;i<p.length;j=i++)if(p[i][1]>z!==p[j][1]>z)xs.push((p[j][0]-p[i][0])*(z-p[i][1])/(p[j][1]-p[i][1])+p[i][0]-minX);xs.sort((a,b)=>a-b);for(let k=0;k+1<xs.length;k+=2)for(let x=Math.max(0,Math.round(xs[k]));x<Math.min(RW,Math.round(xs[k+1]));x++)HR[y*RW+x]=h}}
const OLDCITY=JSON.parse(fs.readFileSync(P.join(D,'oldcity.json'))).map(p=>[X(p[0]),Z(p[1])]);
function satH(o){let x0=1e9,x1=-1e9,z0=1e9,z1=-1e9;for(const p of o){x0=Math.min(x0,p[0]);x1=Math.max(x1,p[0]);z0=Math.min(z0,p[1]);z1=Math.max(z1,p[1])}const st=Math.max(1,Math.sqrt((x1-x0)*(z1-z0))/12),v=[];let n=0;for(let x=x0+st/2;x<x1;x+=st)for(let z=z0+st/2;z<z1;z+=st)if(inside(o,x,z)){n++;const h=HR[clamp(Math.floor(z-minZ),0,RH-1)*RW+clamp(Math.floor(x-minX),0,RW-1)];if(h>0)v.push(h)}if(!n||v.length<n*.3)return 0;v.sort((a,b)=>a-b);return v[v.length>>1]}
const calib=[];
const ROADM=new Uint8Array(RW*RH),ROADA=new Uint8Array(RW*RH),ROADO=new Uint8Array(RW*RH),ROADL=new Uint8Array(RW*RH);function strokeM(l,w,kind=0,lift=0){for(let i=0;i+1<l.length;i++){const a=l[i],b=l[i+1],d=Math.hypot(b[0]-a[0],b[1]-a[1]),n=Math.max(1,Math.ceil(d));for(let k=0;k<=n;k++){const x=a[0]+(b[0]-a[0])*k/n-minX,y=a[1]+(b[1]-a[1])*k/n-minZ,an=Math.round((Math.atan2(b[1]-a[1],b[0]-a[0])/(2*Math.PI)+1)*256)&255;for(let q=Math.max(0,Math.ceil(y-w));q<=Math.min(RH-1,y+w);q++)for(let p=Math.max(0,Math.ceil(x-w));p<=Math.min(RW-1,x+w);p++)if((p-x)**2+(q-y)**2<=w*w){const j=q*RW+p;ROADM[j]=1;if(kind>=ROADO[j]){ROADA[j]=an;ROADO[j]=kind;ROADL[j]=Math.round(lift*1000)}}}}}
const onRoad=(x,z)=>ROADM[clamp(Math.floor(z-minZ),0,RH-1)*RW+clamp(Math.floor(x-minX),0,RW-1)]===1;
const streets=[],zebras=[],walks=[],STEPS=[];
// roads
const RD={motorway:[16,.2],motorway_link:[6.5,.194],trunk:[14,.2],primary:[12,.196],secondary:[10,.192],tertiary:[8.5,.188],trunk_link:[6,.194],primary_link:[6,.19],secondary_link:[6,.186],tertiary_link:[5.5,.184],residential:[6.5,.18],unclassified:[6.5,.176],living_street:[5.5,.172],service:[4.2,.165],pedestrian:[5,.16],footway:[2.2,.09],path:[1.8,.08],steps:[2.6,.11],cycleway:[2,.1],track:[3,.08]};
const DRIVE=/^(motorway|trunk|primary|secondary|tertiary|residential|unclassified|living_street)(_link)?$/;
function ribbon(l,w,lift,m,uvs=4){l=split(l,5);const n=Math.max(1,Math.ceil(w/4));for(let i=0;i+1<l.length;i++){const mx=(l[i][0]+l[i+1][0])/2,mz=(l[i][1]+l[i+1][1])/2;if(!inB(mx,mz,2))continue;const c=chunk(m,mx,mz),row=q=>{const N=nrm(l,q),r=[];for(let k=0;k<=n;k++){const s=(k/n-.5)*w,x=l[q][0]+N[0]*s,z=l[q][1]+N[1]*s;r.push(vert(c,[x,YR(x,z)+lift,z],UP,[x/uvs,z/uvs]))}return r},a=row(i),b=row(i+1);for(let k=0;k<n;k++)quad(c,a[k],a[k+1],b[k+1],b[k])}}
function streetTile(m){return m===M.icherisheherSetts?2.45:m===M.oldTownSetts?1.95:m===M.oldTownWalk?1.2:4}
function disc(p,r,lift,m){const uv=streetTile(m);if(!inB(p[0],p[1],2))return;const c=chunk(m,p[0],p[1]),o=vert(c,[p[0],YR(p[0],p[1])+lift,p[1]],UP,[p[0]/uv,p[1]/uv]);let f,l;for(let k=0;k<12;k++){const x=p[0]+Math.cos(k*Math.PI/6)*r,z=p[1]+Math.sin(k*Math.PI/6)*r,v=vert(c,[x,YR(x,z)+lift,z],UP,[x/uv,z/uv]);k?tri(c,o,l,v):f=v;l=v}tri(c,o,l,f)}
const nodeId=[],nodes=[],nid=new Map(),edges=[];const node=(p,id)=>{const k=id??p.join(',');let i=nid.get(k);if(i===undefined){nid.set(k,i=nodes.length);nodes.push(p);nodeId.push(id)}return i};
function pavement(t,car){
 switch(t.surface){
  case 'asphalt':return M.asphalt;
  case 'sett':case 'cobblestone':return M.icherisheherSetts;
  case 'paving_stones':return M.paving;
  case 'concrete':case 'concrete:lanes':return M.concrete;
  case 'metal':return M.metal;
  case 'ground':case 'unpaved':return M.ballast;
  default:return car?M.asphalt:M.paving;
 }
}
// ---- roads: lane counts, junction-aware markings, exact crossings and signals
const byNode=new Map();for(const e of osm)if(e.type==='node')byNode.set(e.id,e);
const PASS=[],signals=[],arrows=[];// Keep the six arcs and main approaches. Exclude the two bypasses for the requested simplified Azneft junction.
const NODRAW=new Set([172744180,353603377,249204942]); // the ramp line drawn on the flag square: no vehicle access there
let roads=0,narrowed=0;const W_=[];
const WALLS=new Map();for(const e of osm){if(e.type==='node'||!e.tags?.building||e.tags.building==='no'||+e.tags.layer>0||e.tags.building==='roof')continue;for(const q of polys(e))for(let i=0;i<q.o.length;i++){const a=q.o[i],b=q.o[(i+1)%q.o.length],n=Math.max(1,Math.ceil(Math.hypot(b[0]-a[0],b[1]-a[1])/6));for(let k=0;k<n;k++){const s=[a[0]+(b[0]-a[0])*k/n,a[1]+(b[1]-a[1])*k/n,a[0]+(b[0]-a[0])*(k+1)/n,a[1]+(b[1]-a[1])*(k+1)/n],c=Math.floor(s[0]/20)+','+Math.floor(s[1]/20);(WALLS.get(c)||WALLS.set(c,[]).get(c)).push(s)}}}
function room(l){let m=1e9;for(const p of split(l,3)){const i=Math.floor(p[0]/20),j=Math.floor(p[1]/20);let d=1e9;for(let a=-1;a<2;a++)for(let b=-1;b<2;b++)for(const s of WALLS.get((i+a)+','+(j+b))||[]){const dx=s[2]-s[0],dz=s[3]-s[1],t=clamp(((p[0]-s[0])*dx+(p[1]-s[1])*dz)/(dx*dx+dz*dz||1),0,1);d=Math.min(d,Math.hypot(s[0]+dx*t-p[0],s[1]+dz*t-p[1]))}if(d>1.9&&d<m)m=d}return m}
for(const e of osm){const t=e.tags;if(e.type!=='way'||!t?.highway||t.area==='yes'||NODRAW.has(e.id))continue;const R=RD[t.highway];if(!R)continue;const drive=DRIVE.test(t.highway),car=drive||t.highway==='service',pass=t.tunnel==='building_passage'||!!t.tunnel&&t.tunnel!=='no'&&car&&!LOW.ways[e.id]&&!/^(motorway|trunk|primary|secondary|tertiary)/.test(t.highway);if(FOOTX.has(e.id))continue;if(!LOW.ways[e.id]){if(t.tunnel&&t.tunnel!=='no'&&!pass&&!/primary|secondary|tertiary/.test(t.highway))continue;if(+t.layer<0&&!drive)continue}
 const pts=[],ids=[];(e.geometry||[]).forEach((g,i)=>{const q=[X(g.lon),Z(g.lat)],l=pts[pts.length-1];if(l&&Math.hypot(q[0]-l[0],q[1]-l[1])<.05)return;pts.push(q);ids.push(e.nodes?.[i])});if(pts.length<2)continue;roads++;
 const one=t.oneway==='yes'||t.oneway==='-1'||(t.junction==='roundabout'||t.highway==='motorway')&&t.oneway!=='no',rev=t.oneway==='-1';let n=parseInt(t.lanes)||0,w;
 if(car){const lw=/motorway|trunk|primary/.test(t.highway)?3.4:/secondary|tertiary/.test(t.highway)?3.2:3;if(!n)n=/trunk|motorway/.test(t.highway)?3:/primary$|secondary$/.test(t.highway)?(one?3:4):t.highway==='tertiary'?2:/_link/.test(t.highway)?1:one?(t.highway==='residential'?1:2):2;w=num0(t.width)||(t.highway==='service'&&!t.lanes?(one?3.2:4.4):t.highway==='living_street'&&!t.lanes?(one?3.8:5.4):n===1?4.4:n*lw+(drive?.6:0));w=clamp(w,3,24);if(!pass){const free=2*(room(pts)-(drive?1:.5)),least=/motorway|trunk|primary/.test(t.highway)?w*.6:3.3;if(free<w){w=Math.max(least,free);n=Math.max(1,Math.min(n,Math.floor((w-.3)/2.5)));narrowed++}}}else w=num0(t.width)||R[0];
 if(rev){pts.reverse();ids.reverse()}
 const forward=one?n:n<=1?1:clamp(parseInt(t['lanes:forward'])||(n-parseInt(t['lanes:backward']))||Math.ceil(n/2),1,n-1);
 W_.push({e,t,forward,l:pts,ids,w,lift:R[1],n,one,drive,car,pass})}
console.log('roads narrowed to fit between buildings',narrowed);
const MEND=require('./mend');if(RG)console.log('roads through buildings',MEND.through(W_,osm,polys,{inside,area,split}));
// the profile of a raised road: flat on the bridge, eased down along its approaches
const ease=(h,top)=>{const t=clamp(h/top,0,1);return top*t*t*(3-2*t)};let raisedN=0;
function lifted(r){const K=[],top=RAISED.has(r.e.id);let c=0,mx=0;r.l.forEach((p,i)=>{if(i)c+=Math.hypot(p[0]-r.l[i-1][0],p[1]-r.l[i-1][1]);const h=BR.nodes[r.ids[i]]||0;mx=Math.max(mx,h);K.push([c,h])});if(mx<.05)return;raisedN++;const sl=/motorway|trunk|primary|secondary/.test(r.t.highway)?.055:.11,T=mx>6.3?11.4:6.2,top0=mx;
 r.up=(x,z)=>{let bd=1e9,s=0;for(let i=0;i+1<r.l.length;i++){const a=r.l[i],b=r.l[i+1],dx=b[0]-a[0],dz=b[1]-a[1],L2=dx*dx+dz*dz||1,t=clamp(((x-a[0])*dx+(z-a[1])*dz)/L2,0,1),d=(a[0]+dx*t-x)**2+(a[1]+dz*t-z)**2;if(d<bd){bd=d;s=K[i][0]+Math.sqrt(L2)*t}}if(top)return ease(top0,T);let h=0;for(const[k,e]of K)h=Math.max(h,e-sl*Math.abs(s-k));return ease(h,T)}}
if(RG)for(const r of W_)if(r.drive)lifted(r);
// a road that goes down: the depth between its nodes runs evenly
if(RG)for(const r of W_)if(r.car&&LOW.ways[r.e.id]){const K=[];let c=0,mx=0;r.l.forEach((p,i)=>{if(i)c+=Math.hypot(p[0]-r.l[i-1][0],p[1]-r.l[i-1][1]);const h=LOW.nodes[r.ids[i]]||0;mx=Math.max(mx,h);K.push([c,h])});if(mx<.05)continue;r.low=true;r.cov=LOW.ways[r.e.id]===1;r.up=(x,z)=>{let bd=1e9,h=0;for(let i=0;i+1<r.l.length;i++){const a=r.l[i],b=r.l[i+1],dx=b[0]-a[0],dz=b[1]-a[1],t=clamp(((x-a[0])*dx+(z-a[1])*dz)/(dx*dx+dz*dz||1),0,1),d=(a[0]+dx*t-x)**2+(a[1]+dz*t-z)**2;if(d<bd){bd=d;h=K[i][1]*(1-t)+K[i+1][1]*t}}return-h}}
console.log('raised roads and approaches',raisedN);
{const G=new Map(),ONE=W_.filter(r=>r.drive&&r.one&&!/roundabout|circular/.test(r.t.junction||''));for(const r of ONE)for(let i=0;i+1<r.l.length;i++){const a=r.l[i],b=r.l[i+1],L=Math.hypot(b[0]-a[0],b[1]-a[1]);if(L<.3)continue;const q={r,a,L,d:[(b[0]-a[0])/L,(b[1]-a[1])/L]},n=Math.ceil(L/15);for(let k=0;k<=n;k++){const c=Math.floor((a[0]+q.d[0]*L*k/n)/40)+','+Math.floor((a[1]+q.d[1]*L*k/n)/40);const S=G.get(c)||G.set(c,new Set()).get(c);S.add(q)}}
 let slim=0;for(const r of ONE){const f=[];for(const p of split(r.l,6)){const i=Math.floor(p[0]/40),j=Math.floor(p[1]/40);let best=1e9,o=null,near=r.l.reduce((m,a,k)=>{if(!k)return m;const b=r.l[k-1],dx=a[0]-b[0],dz=a[1]-b[1],t=clamp(((p[0]-b[0])*dx+(p[1]-b[1])*dz)/(dx*dx+dz*dz||1),0,1),d=Math.hypot(b[0]+dx*t-p[0],b[1]+dz*t-p[1]);return d<m[0]?[d,dx,dz]:m},[1e9]),L=Math.hypot(near[1],near[2])||1,d0=[near[1]/L,near[2]/L];for(let a=-1;a<2;a++)for(let b=-1;b<2;b++)for(const q of G.get((i+a)+','+(j+b))||[]){if(q.r===r||q.d[0]*d0[0]+q.d[1]*d0[1]>-.9)continue;const u=(p[0]-q.a[0])*q.d[0]+(p[1]-q.a[1])*q.d[1];if(u<0||u>q.L)continue;const e=Math.hypot(q.a[0]+q.d[0]*u-p[0],q.a[1]+q.d[1]*u-p[1]);if(e<best){best=e;o=q.r}}if(o&&best>4)f.push(best/(r.w/2+o.w/2+.4))}if(f.length<2)continue;f.sort((a,b)=>a-b);const k=f[Math.floor(f.length*.3)];if(k<1)r.slim=Math.max(3.4,r.w*k)}
 for(const r of ONE)if(r.slim){r.w=r.slim;r.n=Math.max(1,Math.min(r.n,Math.floor((r.w-.3)/2.45)));r.forward=r.n;slim++}console.log('one-way sides made narrower so that they do not overlap',slim)}
function num0(v){const x=parseFloat(v);return isFinite(x)&&x>1&&x<40?x:0}
const refs=new Map();for(const r of W_)if(r.drive)r.ids.forEach((id,i)=>{if(id===undefined)return;(refs.get(id)||refs.set(id,[]).get(id)).push([r,i])});
const armsOf=id=>(refs.get(id)||[]).reduce((s,[r,i])=>s+(i>0&&i<r.ids.length-1?2:1),0),isJ=id=>armsOf(id)>=3;
// round gentle bends, never moving a junction, crossing or signal node
const cum=l=>{const c=[0];for(let i=1;i<l.length;i++)c.push(c[i-1]+Math.hypot(l[i][0]-l[i-1][0],l[i][1]-l[i-1][1]));return c};
const atS=(l,c,q)=>{q=clamp(q,0,c.at(-1));let i=1;while(i<l.length-1&&c[i]<q)i++;const t=(q-c[i-1])/((c[i]-c[i-1])||1);return{p:[l[i-1][0]+(l[i][0]-l[i-1][0])*t,l[i-1][1]+(l[i][1]-l[i-1][1])*t],d:[(l[i][0]-l[i-1][0])/((c[i]-c[i-1])||1),(l[i][1]-l[i-1][1])/((c[i]-c[i-1])||1)]}};
const subL=(l,c,a,b)=>{const o=[atS(l,c,a).p];for(let i=0;i<l.length;i++)if(c[i]>a+.05&&c[i]<b-.05)o.push(l[i]);o.push(atS(l,c,b).p);return o};
const offL=(l,d)=>l.map((p,i)=>{const N=nrm(l,i);return[p[0]+N[0]*d,p[1]+N[1]*d]});// + is left of travel
const bar=(c,d,along,across,lift)=>{const n=[-d[1],d[0]],k=chunk(M.marking,c[0],c[1]),v=(p,q)=>{const x=c[0]+d[0]*p+n[0]*q,z=c[1]+d[1]*p+n[1]*q;return vert(k,[x,YR(x,z)+lift,z],UP,[0,0])};if(inB(c[0],c[1],4))quad(k,v(-along/2,-across/2),v(along/2,-across/2),v(along/2,across/2),v(-along/2,across/2))};
let zebraN=0,stopN=0;const zebraAt=[];const ROADE=new Uint8Array(RW*RH),LOWR=new Uint8Array(RW*RH);
for(const r of W_){r.g=r.l;UP_=r.up||null;if(r.car&&!r.low){const l=split(r.l,1.5),w=r.w/2+.4;for(const p of l){const h=r.up?Math.round(r.up(p[0],p[1])*10):0;for(let q=Math.max(0,Math.ceil(p[1]-minZ-w));q<=Math.min(RH-1,p[1]-minZ+w);q++)for(let k=Math.max(0,Math.ceil(p[0]-minX-w));k<=Math.min(RW-1,p[0]-minX+w);k++)if((k+minX-p[0])**2+(q+minZ-p[1])**2<=w*w){const j=q*RW+k;if(h>ROADE[j])ROADE[j]=h;if(h<4)LOWR[j]=1}}}const{t,g,w,lift,car,drive}=r;if(!r.cov)stroke(g,car?w/2+1.2:Math.max(.5,w/2-.5),6);let mat=pavement(t,car);
 if(mat===M.asphalt&&(t['name:az']||t.name)==='Neftçilər prospekti')mat=M.neftchilar;
 if(inside(OLDCITY,...g[g.length>>1])){
  if(mat===M.icherisheherSetts)mat=M.oldTownSetts;
  else if(mat===M.paving&&!car)mat=M.oldTownWalk;
 }
 if((!car||t.highway==='service')&&g.some(p=>HACP.inside(...p)))mat=M.hacWhite;
 ribbon(g,w,lift,mat,streetTile(mat));if(car&&!r.cov)strokeM(g,w/2,drive?(r.one?3:2):1,lift);if(r.pass&&car)PASS.push({l:g,hw:w/2+.7});
 if(t.footway==='crossing'||t.crossing&&t.highway==='footway'){if(t.crossing!=='unmarked'&&t.crossing!=='informal'&&t['crossing:markings']!=='no')zebras.push(g)}else if(!car&&t.highway!=='cycleway'){walks.push(g);if(RG&&t.highway==='steps'&&!r.low&&!r.up&&!r.cov){g.steps=true;STEPS.push([g,num0(t.width)||w])}}
 if(!drive||r.low){if(r.low)for(const p of[g[0],g.at(-1)])disc(p,w/2,lift,mat);continue}const sides=[1,-1].filter(sign=>{
  const side=sign===1?'left':'right',val=t['sidewalk:'+side]??t['sidewalk:both']??t.sidewalk;
  return !['no','separate','none',sign===1?'right':'left'].includes(val);
 });
 if(sides.length===2)ribbon(g,w+4,.06,M.paving);
 streets.push([g,w,lift,t.highway,sides,r.one,mat,r.up,r]);for(const p of[g[0],g.at(-1)])disc(p,w/2,lift,mat)}
UP_=null;
// where the surfaces of two streets overlap, no lane lines are painted
const OWN=new Uint16Array(RW*RH),OV=new Uint8Array(RW*RH);W_.forEach((r,id)=>{if(!r.drive||r.low||r.up&&RAISED.has(r.e.id))return;const c=cum(r.g),L=c.at(-1),e=Math.min(r.w/2,L*.4),l=subL(r.g,c,e,L-e),hw=r.w/2-.1;for(let i=0;i+1<l.length;i++){const a=l[i],b=l[i+1],d=Math.hypot(b[0]-a[0],b[1]-a[1]),n=Math.max(1,Math.ceil(d));for(let k=0;k<=n;k++){const x=a[0]+(b[0]-a[0])*k/n-minX,y=a[1]+(b[1]-a[1])*k/n-minZ;for(let q=Math.max(0,Math.ceil(y-hw));q<=Math.min(RH-1,y+hw);q++)for(let p=Math.max(0,Math.ceil(x-hw));p<=Math.min(RW-1,x+hw);p++)if((p-x)**2+(q-y)**2<=hw*hw){const j=q*RW+p;if(OWN[j]&&OWN[j]!==id+1)OV[j]=1;else OWN[j]=id+1}}}});
const lap=(x,z)=>OV[clamp(Math.floor(z-minZ),0,RH-1)*RW+clamp(Math.floor(x-minX),0,RW-1)]===1;
// graph for traffic (straight OSM vertices), then per-way markings
const eKey=new Map();
for(const r of W_){if(!r.drive)continue;const nm=r.t['name:az']||r.t.name||'';for(let i=0;i+1<r.l.length;i++){if(!inB(...r.l[i],15)||!inB(...r.l[i+1],15))continue;const a=node(r.l[i],r.ids[i]),b=node(r.l[i+1],r.ids[i+1]);if(a===b)continue;eKey.set(a+'_'+b,edges.length);edges.push([a,b,r.w,r.one?1:0,nm,r.n,r.forward,r]);if(!r.one){eKey.set(b+'_'+a,edges.length);edges.push([b,a,r.w,0,nm,r.n,Math.max(1,r.n-r.forward),r])}}}
const sigNodes=osm.filter(e=>e.type==='node'&&(e.tags?.highway==='traffic_signals'||e.tags?.crossing==='traffic_signals')).map(e=>[X(e.lon),Z(e.lat)]);// a light mapped on a junction stands on every bigger street that enters it; a light mapped on a street belongs to that street and its direction only
const SMALL=/^(residential|living_street|unclassified|service)/,sigHere=(id,dir)=>{const t=byNode.get(id)?.tags||{},d=t['traffic_signals:direction']||t.direction;return!(d==='forward'&&dir<0||d==='backward'&&dir>0)};
for(const r of W_){if(!r.car)continue;UP_=r.up||null;const{g,w,lift,n,one,t,drive}=r,c=cum(g),L=c.at(-1),my=lift+.022,where=p=>{let b=0,bd=1e9;for(let i=0;i<g.length;i++){const d=Math.hypot(g[i][0]-p[0],g[i][1]-p[1]);if(d<bd){bd=d;b=i}}return c[b]},cuts=[],stops=[];
 r.ids.forEach((id,i)=>{const N=byNode.get(id),h=N?.tags||{},q=where(r.l[i]);const J=drive&&isJ(id);let cut=0;if(J){cut=Math.max(...refs.get(id).filter(([o])=>o!==r).map(([o])=>o.w/2),w/3)+1.6;cuts.push([q-cut,q+cut])}
  const zeb=h.highway==='crossing'&&h.crossing!=='unmarked'&&h.crossing!=='informal'&&h['crossing:markings']!=='no';if(zeb&&L>5&&!J){cuts.push([q-3.4,q+3.4]);const P=atS(g,c,q),nn=[-P.d[1],P.d[0]];if(!zebraAt.some(p=>Math.hypot(p[0]-P.p[0],p[1]-P.p[1])<.5)){zebraAt.push(P.p);for(let u=-w/2+.35;u<w/2-.2;u+=1){bar([P.p[0]+nn[0]*(u+.25),P.p[1]+nn[1]*(u+.25)],P.d,3.4,.5,my+.003)}zebraN++}}
  const sig=h.highway==='traffic_signals'||h.crossing==='traffic_signals';const back=J?cut+.4:3.9;if(drive&&(sig||h.highway==='stop')){if(i>0)stops.push([q-back,1,sig,i]);if(!one&&i<r.ids.length-1)stops.push([q+back,-1,sig,i])}});
 const nf=r.forward,lw=(w-(drive?.6:0))/n,mid=one?w/2:n===1?0:-w/2+.3+nf*lw;
 for(const[q,dir,sig,i]of stops){if(q<.25||q>L-.25)continue;const P=atS(g,c,q),nn=[-P.d[1],P.d[0]],lo=one?-w/2+.3:dir>0?-w/2+.3:mid,hi=one?w/2-.3:dir>0?mid:w/2-.3,o=(lo+hi)/2;bar([P.p[0]+nn[0]*o,P.p[1]+nn[1]*o],P.d,.4,hi-lo-.1,my+.003);stopN++;
  if(sig&&(isJ(r.ids[i])?!SMALL.test(r.t.highway):sigHere(r.ids[i],dir))){const a=node(r.l[dir>0?i-1:i+1],r.ids[dir>0?i-1:i+1]),b=node(r.l[i],r.ids[i]),e=eKey.get(a+'_'+b);if(e===undefined)continue;const side=dir>0?-1:1,px=P.p[0]+nn[0]*side*(w/2+.55),pz=P.p[1]+nn[1]*side*(w/2+.55);if(signals.some(s=>Math.hypot(s.x-px,s.z-pz)<5&&Math.cos(s.h-Math.atan2(P.d[0]*dir,P.d[1]*dir))>.7))continue;signals.push({e,back:Math.abs(where(r.l[i])-q),x:px,z:pz,y:YR(px,pz)+lift+.1,h:Math.atan2(P.d[0]*dir,P.d[1]*dir)})}}
 if(!drive||w<5.6||t.highway==='living_street'||t.lane_markings==='no')continue;
 cuts.sort((a,b)=>a[0]-b[0]);let p=.4;const free=[];for(const[a,b]of cuts){if(a>p+2)free.push([p,a]);p=Math.max(p,b)}if(L-.4>p+2)free.push([p,L-.4]);
 const solid_=(a,b,o,wd)=>{if(b-a<.6)return;const n=Math.ceil((b-a)/3);let s0=null;for(let i=0;i<=n;i++){const q=a+(b-a)*(i+.5)/n,P=i<n?atS(g,c,q):null,bad=!P||lap(P.p[0]-P.d[1]*o,P.p[1]+P.d[0]*o);if(!bad&&s0===null)s0=a+(b-a)*i/n;if(bad&&s0!==null){const e=a+(b-a)*i/n;ribbon(offL(subL(g,c,s0,e),o),wd,my,M.marking);s0=null}}},dash=(a,b,o,on,off)=>{for(let q=a+off/2;q+on<b;q+=on+off)solid_(q,q+on,o,.13)};
 const big=/motorway|trunk|primary|secondary/.test(t.highway);
 for(const[a,b]of free){const appr=Math.min(16,(b-a)*.4);for(let k=1;k<n;k++){const o=-w/2+.3+k*lw,centre=!one&&k===nf;if(centre){if(n>=4){solid_(a,b,o-.14,.12);solid_(a,b,o+.14,.12)}else if(n>2||big)solid_(a,b,o,.13);else{dash(a,b-appr,o,3,5);solid_(b-appr,b,o,.13)}}else{const fwd=one||k<nf;if(fwd){dash(a,b-appr,o,3,6);solid_(b-appr,b,o,.13)}else{solid_(a,a+appr,o,.13);dash(a+appr,b,o,3,6)}}}
  if(big){solid_(a,b,-w/2+.28,.13);solid_(a,b,w/2-.28,.13)}
  for(const dir of one?[1]:[1,-1]){
   const tl=dir>0?t['turn:lanes']||t['turn:lanes:forward']:t['turn:lanes:backward'];
   if(!tl||b-a<16||(dir>0?L-b:a)>18)continue;
   tl.split('|').forEach((v,k)=>{
    if(!v||v==='none'||k>=(dir>0?nf:n-nf))return;
    const o=(one?w/2-.3:mid)-dir*(k+.5)*lw;
    for(const q of dir>0?[b-7,b-24]:[a+7,a+24]){
     if(q<a+4||q>b-4)continue;
     const P=atS(g,c,q),nn=[-P.d[1],P.d[0]];
     arrow([P.p[0]+nn[0]*o,P.p[1]+nn[1]*o],P.d.map(x=>x*dir),v,my+.003)
    }
   })
  }
 }
}
UP_=null;
function arrow(c,d,v,y){const n=[-d[1],d[0]],q=(a,b)=>[c[0]+d[0]*a+n[0]*b,c[1]+d[1]*a+n[1]*b],k=chunk(M.marking,c[0],c[1]),V=p=>vert(k,[p[0],YR(p[0],p[1])+y,p[1]],UP,[0,0]),T=(a,b,e)=>tri(k,V(q(...a)),V(q(...b)),V(q(...e))),Q=(a,b,e,f)=>quad(k,V(q(...a)),V(q(...b)),V(q(...e)),V(q(...f)));Q([-2,-.08],[.4,-.08],[.4,.08],[-2,.08]);if(/through|none|^$/.test(v)){Q([.4,-.08],[1,-.08],[1,.08],[.4,.08]);T([1,-.32],[1,.32],[2,0])}for(const[r,s]of[[/right/,-1],[/left/,1]])if(r.test(v)){Q([.2,0],[.5,0],[.5,s*.55],[.2,s*.55]);T([-.05,s*.55],[.75,s*.55],[.35,s*1.15])}}
// signal phases: streets that cross get opposite lights
{let id=0;for(const a of signals){if(a.c!==undefined)continue;a.c=id;a.p=0;const q=[a];while(q.length){const b=q.pop();for(const o of signals)if(o.c===undefined&&Math.hypot(o.x-b.x,o.z-b.z)<42){o.c=id;o.p=Math.abs(Math.cos(o.h-a.h))>.72?0:1;q.push(o)}}id++}console.log('signals',signals.length,'junction groups',id,'zebras',zebraN,'stop lines',stopN,'passages',PASS.length)}

// buildings
const bakuModel=fs.existsSync(P.join(__dirname,'bakuModel.js'))?require('./bakuModel')(undefined,(x,z)=>inB(x,z,-500)):null; // the file and its data are not in the public copy: the city is then built without them
const FL=[253081850,253081914,253082095],flames=[];const parts=osm.filter(e=>e.tags?.['building:part']).flatMap(e=>polys(e).map(q=>({e,q})));
const num=v=>{const n=parseFloat(v);return isFinite(n)?n:0};let nb=0,badTri=0,areaErr=0;const passDone=new Set();const OLD=[X(49.8345),Z(40.3662)];
const UV={[M.flagStone]:[0,2,8,4],[M.flagDeck]:[0,1.5,6,4],[M.railing]:[0,1,2,1],[M.governmentWindows]:[8,6.5,1,1],[M.qalaRibs]:[0,1,7.8,7.6],[M.qalaBase]:[0,1,2.4,2],[M.icherisheherWall]:[0,1,7,3.2],[M.nizami81]:[4.2,1,1,1],[M.shop]:[4,4.2,8,1],[M.arcade]:[3.2,6.6,4,2],[M.concrete]:[0,1,4,4],[M.cornice]:[0,1,4,4],[M.kerb]:[0,1,4,4],[M.white]:[0,2,8,4],[M.metal]:[0,2,8,4],[M.copper]:[0,2,8,4],[M.panel]:[0,3.3,12.8,4]};
function wall(m,r,y0,y1,out){const seat=SEAT&&out>0&&y0===SEAT.y0&&y1>SEAT.F+1&&m!==M.cornice&&m!==M.concrete?SEAT:null;if(seat)y0=seat.F-3.3*Math.ceil(Math.max(0,seat.F-seat.y0)/3.3);if(out<0&&m===M.nizami81)m=M.sandstone;const single=m===M.governmentArch||m===M.hiltonBlue;const[uw,uh,nx,ny]=UV[m]||[3.2,3.3,4,4];let u=0;const s=area(r)>0?1:-1,D=s*out;for(let i=0;i<r.length;i++){const a=r[i],b=r[(i+1)%r.length],d=Math.hypot(b[0]-a[0],b[1]-a[1]);if(d<.02)continue;if(single)u=.003;const n=[(b[1]-a[1])/d*s*out,0,-(b[0]-a[0])/d*s*out],c=chunk(m,r[0][0],r[0][1]),bays=single?.994:uw?Math.max(1,Math.round(d/uw))/nx:d/nx,vh=single?.994:m===M.nizami81?1:(y1-y0)/uh/ny,v1=single?.997:Math.ceil(vh*ny-.02)/ny,v0=v1-vh;
  const pc=(t0,t1,lo)=>{if(t1-t0<1e-4||lo>=y1-.02)return;const P=t=>[a[0]+(b[0]-a[0])*t,a[1]+(b[1]-a[1])*t],p=P(t0),q=P(t1),vl=v0+(v1-v0)*(lo-y0)/(y1-y0);quad(c,vert(c,[p[0],lo,p[1]],n,[(u+bays*t0)*D,vl]),vert(c,[q[0],lo,q[1]],n,[(u+bays*t1)*D,vl]),vert(c,[q[0],y1,q[1]],n,[(u+bays*t1)*D,v1]),vert(c,[p[0],y1,p[1]],n,[(u+bays*t0)*D,v1]))};
  if(seat){const [gl,gh]=steepest(a,b),floor=Math.max(y0,Math.min(seat.F-.15,seat.F-3.3*Math.max(0,Math.floor((seat.F-gh-.5)/3.3)))),pb=gl-1.2;if(pb<floor){const pm=m===M.stone?M.icherisheherWall:M.sandstone,pc2=chunk(pm,r[0][0],r[0][1]),V=(p,h)=>vert(pc2,[p[0],h,p[1]],n,[(p[0]*Math.abs(n[2])+p[1]*Math.abs(n[0]))/4,h/4]);quad(pc2,V(a,pb),V(b,pb),V(b,floor),V(a,floor));if(floor-gl>.8&&d>1.5){const o=.1,lp=chunk(M.cornice,r[0][0],r[0][1]),W=(p,h,k)=>vert(lp,[p[0]+n[0]*k,h,p[1]+n[2]*k],k?[n[0],0,n[2]]:UP,[h/4,0]);quad(lp,W(a,floor-.16,o),W(b,floor-.16,o),W(b,floor+.04,o),W(a,floor+.04,o))}}pc(0,1,floor);u+=bays;continue}
  let gap=null;if(d>2)for(const g of PASS){for(let k=0;k+1<g.l.length;k++){const e=g.l[k],f=g.l[k+1];if(Math.abs(e[0]-a[0])>120||Math.abs(e[1]-a[1])>120)continue;const L=Math.hypot(f[0]-e[0],f[1]-e[1])||1,ex=[(f[0]-e[0])/L*1.5,(f[1]-e[1])/L*1.5],E=[e[0]-ex[0],e[1]-ex[1]],G=[f[0]+ex[0],f[1]+ex[1]],k1=cr(E,G,a),k2=cr(E,G,b),k3=cr(a,b,E),k4=cr(a,b,G);if(k1*k2<0&&k3*k4<=0){const t=k1/(k1-k2),sn=Math.max(.35,Math.abs(((b[0]-a[0])*(G[1]-E[1])-(b[1]-a[1])*(G[0]-E[0]))/(d*(L+3)))),h=g.hw/sn/d;gap=[Math.max(0,t-h),Math.min(1,t+h),a[0]+(b[0]-a[0])*t,a[1]+(b[1]-a[1])*t];break}}if(gap)break}
  if(gap&&y0<YR(gap[2],gap[3])+4.6){pc(0,gap[0],y0);pc(gap[0],gap[1],Math.max(y0,YR(gap[2],gap[3])+4.6));pc(gap[1],1,y0)}else pc(0,1,y0);u+=bays}}
function solid(q,m,y0,y1,floor,deck=M.roof){wall(m,q.o,y0,y1,1,3.2,3.2);for(const h of q.h)wall(m,h,y0,y1,-1,3.2,3.2);const T=triangulate(q.o,q.h);badTri+=T.bad?1:0;const want=Math.abs(area(q.o))-q.h.reduce((s,h)=>s+Math.abs(area(h)),0),got=T.t.reduce((s,t)=>s+cr(...t)/2,0);if(Math.abs(want-got)>Math.max(1,want*.02)){areaErr++;if(areaErr<4)console.log('Area check',m,q.o[0],want,got)}
 const c=chunk(deck,q.o[0][0],q.o[0][1]),tile=deck===M.museumPaving?1.45:deck===M.flagDeck?6:16;for(const t of T.t){tri(c,...t.map(p=>vert(c,[p[0],y1,p[1]],UP,[p[0]/tile,p[1]/tile])));if(floor)tri(c,...t.map(p=>vert(c,[p[0],y0,p[1]],[0,-1,0],[p[0]/16,p[1]/16])))}}
// District styles: old town stone, oil-boom centre, Soviet blocks, new stone-clad towers, private houses.
const CENTRE=[X(49.8405),Z(40.3725)],GLASS=new Set([152192792,152193991,997697649,153131528,388388715,1067699501,1222835583,152617908]);
const small=t=>/^(house|detached|garage|garages|shed|hut|roof|kiosk)$/.test(t||'');
function cornice(r,y){const cc=area(r)<0?r.slice().reverse():r,n=cc.length,off=cc.map((p,i)=>{const a=cc[(i+n-1)%n],b=cc[(i+1)%n],u=[p[0]-a[0],p[1]-a[1]],v=[b[0]-p[0],b[1]-p[1]],l=Math.hypot(...u)||1,m=Math.hypot(...v)||1,n1=[u[1]/l,-u[0]/l],n2=[v[1]/m,-v[0]/m],q=[n1[0]+n2[0],n1[1]+n2[1]],d=Math.max(.5,(q[0]**2+q[1]**2)/2);return[p[0]+q[0]/d*.55,p[1]+q[1]/d*.55]});
 wall(M.cornice,off,y-.5,y,1);for(let i=0;i<n;i++){const a=off[i],b=off[(i+1)%n],c=cc[(i+1)%n],d=cc[i];for(const[h,N]of[[y,UP],[y-.5,[0,-1,0]]]){const ch=chunk(M.cornice,cc[0][0],cc[0][1]);quad(ch,vert(ch,[a[0],h,a[1]],N,[0,0]),vert(ch,[b[0],h,b[1]],N,[1,0]),vert(ch,[c[0],h,c[1]],N,[1,.1]),vert(ch,[d[0],h,d[1]],N,[0,.1]))}}}
function hip(r,y,h,m){let[a,b,c,d]=area(r)<0?r.slice().reverse():r;const L=(p,q)=>Math.hypot(q[0]-p[0],q[1]-p[1]);if(L(a,b)<L(b,c))[a,b,c,d]=[b,c,d,a];const mid=(p,q,t)=>[p[0]+(q[0]-p[0])*t,p[1]+(q[1]-p[1])*t],e1=mid(a,d,.5),e2=mid(b,c,.5),in_=Math.min(.42,L(b,c)/2/L(a,b)),p=mid(e1,e2,in_),q=mid(e2,e1,in_);
 const f=(...v)=>{const P=v.map(([k,hh])=>[k[0],y+hh,k[1]]),u=[P[1][0]-P[0][0],P[1][1]-P[0][1],P[1][2]-P[0][2]],w=[P[2][0]-P[0][0],P[2][1]-P[0][1],P[2][2]-P[0][2]];let n=[u[1]*w[2]-u[2]*w[1],u[2]*w[0]-u[0]*w[2],u[0]*w[1]-u[1]*w[0]];const l=Math.hypot(...n)||1;n=n.map(k=>k/l*(n[1]<0?-1:1));const ch=chunk(m,a[0],a[1]),id=P.map(k=>vert(ch,k,n,[k[0]/3,k[2]/3]));tri(ch,id[0],id[1],id[2]);if(id[3]!==undefined)tri(ch,id[0],id[2],id[3])};
 f([a,0],[b,0],[q,h],[p,h]);f([b,0],[c,0],[q,h]);f([c,0],[d,0],[p,h],[q,h]);f([d,0],[a,0],[p,h])}
const green=(x,z)=>{const c=C[clamp(Math.floor(z-minZ),0,RH-1)*RW+clamp(Math.floor(x-minX),0,RW-1)];return c>=1&&c<=3};const PAVILION=id=>id>=1413599163&&id<=1413599170;
const innerBayil=require('./innerBayil');
const SIGNS=JSON.parse(fs.readFileSync(P.join(WH.dir,'names.json'))).map(s=>({...s,p:s.cls==='fixed'?[0,0]:[X(s.lon),Z(s.lat)]}));
const zones=[];for(const e of osm){const t=e.tags;if(!t||e.type==='node'||t.building)continue;const k=/^(school|kindergarten|college|university|hospital|clinic)$/.exec(t.amenity||'');if(k)for(const q of polys(e))zones.push([k[1],q.o])}
const TOURS=[];const records=[];
function usage(q,t){const k=t.amenity||t.tourism||t.building||'';if(/school|kindergarten|college/.test(k))return'school';if(/university/.test(k))return'uni';if(/hospital|clinic/.test(k))return'health';if(/hotel/.test(k))return'hotel';if(/government|townhall|courthouse|police|public/.test(k))return'gov';let cx=0,cz=0;for(const p of q.o){cx+=p[0]/q.o.length;cz+=p[1]/q.o.length}for(const[z,r]of zones)if(inside(r,cx,cz))return/school|kinder|college/.test(z)?'school':z==='university'?'uni':'health';let shop=0,u='';const big=Math.abs(area(q.o))>300;for(const s of SIGNS){if(Math.abs(s.p[0]-cx)>90||Math.abs(s.p[1]-cz)>90)continue;if(!inside(q.o,...s.p)){if(!big||!/^(school|hospital|college)$/.test(s.kind)||!q.o.some((a,i)=>{const b=q.o[(i+1)%q.o.length],dx=b[0]-a[0],dz=b[1]-a[1],t=clamp(((s.p[0]-a[0])*dx+(s.p[1]-a[1])*dz)/(dx*dx+dz*dz||1),0,1);return Math.hypot(a[0]+dx*t-s.p[0],a[1]+dz*t-s.p[1])<9}))continue}if(/school|kindergarten|college/.test(s.kind))u=u||'school';else if(/^(hospital)$/.test(s.kind))u=u||'health';else if(s.kind==='hotel')u=u||'hotel';else if(/university/.test(s.kind))u=u||'uni';else if(/government|townhall|courthouse|police/.test(s.kind))u=u||'gov';else if(s.cls==='shop')shop++}return u||(shop?'shop':'')}
function raise(q,id,h0,t,park){TINT=1+(Math.abs(id)*2654435761%4294967296)/4294967296*13|0;const use=usage(q,t);if(use==='school'&&!h0&&Math.abs(area(q.o))>250){const sh=satH(q.o)*.74;h0=clamp(Math.round(sh/3.6),2,4)*3.6+1}
 const rec={o:q.o,id,use,shop:false,y:0,kind:t.building||'',mosque:/mosque/.test(t.building||'')||t.amenity==='place_of_worship'&&t.religion==='muslim'};records.push(rec);raise_(q,id,h0,t,park,use,rec);TINT=0}
// Image reference: Building_No-81.jpg. South frontage and short east return.
// Street elevations are estimates. Do not project shop windows into the courtyard.
function nizamiFront(q,base,top){
 const ring=q.o,s=area(ring)>0?1:-1;
 for(const r of [ring,...q.h])wall(M.sandstone,r,base-4,base,r===ring?1:-1);
 solid(q,M.nizami81,base,top);
 cornice(ring,top+.25);
 for(let i=0;i<ring.length;i++){
  const a=ring[i],b=ring[(i+1)%ring.length],L=Math.hypot(a[0]-b[0],a[1]-b[1]);
  if(L<20)continue;
  const d=[(b[0]-a[0])/L,(b[1]-a[1])/L],n=[d[1]*s,-d[0]*s];
  if(n[1]>-.8&&n[0]<.8)continue;
  const strip=(u,v,depth,h,t,m=M.cornice)=>boxAt(m,a,d,n,u,v,-.02,depth,base+h,base+h+t);
  for(const h of [3.04,3.3,7.38,13.61])strip(0,L,.16,h,.105);
  const bays=Math.max(1,Math.round(L/4.2))*2,step=L/bays;
  for(let j=0;j<bays;j++){
   const u=(j+.5)*step;
   if(j%4===0)strip(j*step-.12,j*step+.12,.11,.1,13.4);
   // Rows match the upper window sills in the rectified image.
   if(n[1]<-.8?j%4!==2:j!==2)continue;
   for(const h of (n[1]<-.8?[3.25,7.6,11.6]:[7.6,11.6])){
    const w=Math.min(1.28,step*.59);
    strip(u-w,u+w,1.02,h-.17,.17);
    boxAt(M.metal,a,d,n,u-w,u+w,.93,1,h+.89+base,h+.94+base);
    const bar=(p,v0,v1,y,t)=>boxAt(M.metal,a,d,n,p-.025,p+.025,v0,v1,base+y,base+y+t);
    for(const k of [-1,1])bar(u+k*w,0,1,h+.89,.05);
    for(let k=0;k<=12;k++)bar(u-w+2*w*k/12,.94,.99,h,.9);
   }
  }
 }
}
function maiden(q,bot,top){
 const r=q.o;
 wall(M.qalaBase,r,bot,top-16,1);
 wall(M.qalaRibs,r,top-16,top-1.9,1);
 solid(q,M.qalaBase,top-1.9,top);
 // The narrower upper rim and slit openings belong to the circular drum only.
 const circle=parts.find(p=>p.e.id===418164347)?.q.o;
 if(!circle)return;
 const centre=[0,1].map(i=>circle.reduce((v,p)=>v+p[i],0)/circle.length);
 for(const h of [top-1.98,top-.52]){
  const rim=circle.map(p=>p.map((v,i)=>centre[i]+(v-centre[i])*1.026));
  wall(M.qalaBase,rim,h,h+.24,1);
  for(let i=0;i<rim.length;i++){
   const j=(i+1)%rim.length;
   for(const [y,N] of [[h+.24,UP],[h,[0,-1,0]]]){
    const c=chunk(M.qalaBase,...centre);
    quad(c,...[rim[i],rim[j],circle[j],circle[i]].map(([x,z])=>vert(c,[x,y,z],N,[x/3,z/3])));
   }
  }
 }
 const s=area(r)>0?1:-1;
 for(let i=0;i<r.length;i++){
  const a=r[i],b=r[(i+1)%r.length],L=Math.hypot(b[0]-a[0],b[1]-a[1]);
  const d=[(b[0]-a[0])/L,(b[1]-a[1])/L],n=[s*d[1],-s*d[0]];
  if(n[1]>-.72||L>5)continue;
  const levels=n[0]>.55?[1.5,4,12]:n[0]>.05?[11,13.7,16.4]:[];
  for(const h of levels)boxAt(M.trunk,a,d,n,L/2-.13,L/2+.13,-.03,.045,top-h,top-h+1);
 }
}
let SEAT=null,DRESS=null,FRONTS=null,TOWERS=null,MORE=null;
const OWNSHAPE=(ids=>osm.filter(e=>e.type!=='node'&&ids.has(e.id)).flatMap(e=>polys(e).map(q=>({id:e.id,o:q.o}))))(new Set(require('./moremarks').ids));
// streets without cars, and squares, where houses show their front too
const WALK=new Set();for(const e of osm){const t=e.tags||{};if(e.type!=='way'||!e.geometry||t.building||!(t.highway==='pedestrian'||t.place==='square'||t.highway==='living_street'||t.highway==='footway'&&/küç|prosp/i.test(t.name||'')))continue;const l=e.geometry.filter(Boolean).map(g=>[X(g.lon),Z(g.lat)]);for(let i=0;i+1<l.length;i++){const L=Math.hypot(l[i+1][0]-l[i][0],l[i+1][1]-l[i][1]),n=Math.ceil(L/1.5)||1;for(let k=0;k<=n;k++)WALK.add(Math.floor((l[i][0]+(l[i+1][0]-l[i][0])*k/n)/2)+'_'+Math.floor((l[i][1]+(l[i+1][1]-l[i][1])*k/n)/2))}}
const onWalk=(x,z)=>WALK.has(Math.floor(x/2)+'_'+Math.floor(z/2));
const steepest=(a,b)=>{let l=1e9,h=-1e9;const n=Math.max(1,Math.ceil(Math.hypot(b[0]-a[0],b[1]-a[1])/3));for(let i=0;i<=n;i++){const v=YR(a[0]+(b[0]-a[0])*i/n,a[1]+(b[1]-a[1])*i/n);l=Math.min(l,v);h=Math.max(h,v)}return[l,h]};
function streetLevel(r,lo,hi){const s=area(r)>0?1:-1;let f=-1e9;for(let i=0;i<r.length;i++){const a=r[i],b=r[(i+1)%r.length],L=Math.hypot(b[0]-a[0],b[1]-a[1]);if(L<2)continue;const n=[(b[1]-a[1])/L*s,-(b[0]-a[0])/L*s];for(let j=0;j<=Math.ceil(L/6);j++){const t=j/Math.ceil(L/6),p=[a[0]+(b[0]-a[0])*t,a[1]+(b[1]-a[1])*t];for(let k=2;k<=13;k+=1.5)if(onRoad(p[0]+n[0]*k,p[1]+n[1]*k)){f=Math.max(f,YR(...p));break}}}return f>-1e8?f:Math.min(hi,lo+6)}
function raise_(q,id,h0,t,park,use,rec){try{return raise0(q,id,h0,t,park,use,rec)}finally{SEAT=null}}
function raise0(q,id,h0,t,park,use,rec){let cx=0,cz=0;for(const p of q.o){cx+=p[0];cz+=p[1]}cx/=q.o.length;cz/=q.o.length;const A=Math.abs(area(q.o)),f=hash(id),g=hash(id+7);let lo=1e9,hi=-1e9;for(const p of q.o){const y=YR(...p);lo=Math.min(lo,y);hi=Math.max(hi,y)}const F0=streetLevel(q.o,lo,hi),HI=hi;hi=F0;rec.y=hi;const mid=hi,mn=num(t.min_height)||num(t['building:min_level'])*3.2,dc=Math.hypot(cx-CENTRE[0],(cz-CENTRE[1])*1.25),old=inside(OLDCITY,cx,cz),centre=dc<1150;
 if(t.building==='carport'||t.building==='roof'){const o=area(q.o)<0?q.o.slice().reverse():q.o;let run=9;for(let i=0;i<o.length;i++){const a=o[i],b=o[(i+1)%o.length],L=Math.hypot(b[0]-a[0],b[1]-a[1]),d=[(b[0]-a[0])/(L||1),(b[1]-a[1])/(L||1)],n=[d[1],-d[0]];for(let s=0;s<L;s+=.5){run+=.5;if(run<6.5)continue;const p=[a[0]+d[0]*s-n[0]*.9,a[1]+d[1]*s-n[1]*.9];if(!inside(o,...p)||onRoad(...p))continue;run=0;boxAt(M.metal,p,d,n,-.13,.13,-.13,.13,YR(...p)-.4,mid+3.7)}}return solid(q,M.concrete,mid+3.6,mid+4.2,true)}
 const sat=h0?0:satH(q.o);if(h0&&!t['building:part']&&!t.height){const q0=satH(q.o);if(q0)calib.push([h0,q0])}
 let h=h0||(park||PAVILION(id)?3.8:old&&sat?Math.min(sat*.7,A<220?9.5:12.8):sat&&!small(t.building)?(A<250?Math.max(3.4,sat*.72-.6):Math.max(3.6,sat*.74)):old?(A<150?5+f*3:7+f*4):small(t.building)?3.2:centre?(A<70?4:A<220?6+Math.floor(f*2)*3.4:9+Math.floor(f*3)*3.6):A<60?3.1:A<220?(f<.6?3.4:6.6):A<600?(f<.5?6.6:9.8):f<.5?9.8:16.2);
 if(id===299418016||id===418164347)h=29.5;if(h<4&&(park||PAVILION(id)))return solid(q,M.house,lo-1.5,Math.max(mid+h,hi+2.6));if(!t.height&&h>4.5&&h<120&&!mn&&id!==299418016)h=Math.max(1,Math.round((h-.3)/3.3))*3.3+.3;const top=Math.max(mid+h,hi+2.6,mn?0:Math.min(HI+2.3,mid+h+8)),bot=mn?mid+mn:lo-1.5;rec.top=top;if(!mn&&id!==299418016&&id!==5761344&&hi-lo>.7){const K=Math.ceil((hi-lo+1.5)/3.3);SEAT={y0:bot,F:hi}}
 if(id>=1375055409&&id<=1375055416)return solid(q,M.concrete,bot,top,true);if(id===299418016){TINT=0;return maiden(q,bot,top)}
 if(id===5761344){
  // Photographed frontage includes the ground floor and three window rows.
  TINT=0;const sill=mid+.1;
  return nizamiFront(q,sill,Math.max(top,sill+14.4))
 }
 if(mn)return solid(q,M.concrete,bot,top,true);
 if(id===1082398728||[452521000,452521001,452521002].includes(id)){
  SEAT=null;TINT=0;
  if(innerBayil.draw({id,q,M,S:LMK.sites,solid,hi,lo,rec,YR,onRoad}))return
 }

 if(LMK.sites){MORE=MORE||require('./moremarks')({M,S:LMK.sites,solid,YR,onRoad:(x,z)=>onRoad(x,z),tint:t=>{TINT=t},chunk,vert,tri,quad,triangulate});if(MORE.has(id)){SEAT=null;const T0=TINT;MORE.draw({id,q,hi,lo,rec});TINT=T0;console.log('own model',id);return}}
 if((id===25402557||id===355441832)&&LMK.sites){SEAT=null;TINT=0;const k=require('./specials')({M,S:LMK.sites,solid,wall,YR,onRoad,area,tint:t=>{TINT=t}});if(k[id]({q,hi,lo,rec}))return}
 if(LMK.mansard&&!mn){FRONTS=FRONTS||require('./fronts').make({M,S:LMK.sites,YR,onRoad:(x,z)=>onRoad(x,z)||onWalk(x,z),mansard:LMK.mansard,lathe:LMK.lathe,dome:LMK.domeOf,triangulate,chunk,vert,tri,quad,UP,inside,hash,area,tint:t=>{TINT=t}});if(FRONTS.has(id)){SEAT=null;const T0=TINT;if(FRONTS.draw({q,id,h,hi,lo,rec,use}))return;TINT=T0}}
 if(bayil.draw({q,id,t,hi,lo,YR,rec,M,solid,entry,boxAt,cornice,area,onRoad,wall,roofbits,cx,cz,A,f}))return;
 if(SBR&&(id<900000000||id>900900000?require('./seabreeze').kind(id):1)){const keep=SEAT,T0=TINT;SEAT=null;TINT=0;if(id<900000000||id>900900000){const r=SBR.building({q,id,h,hi,lo,rec});if(r){rec.top=r;TINT=T0;return}}else{const v=SBR.villa(q,id);if(v){SBR.drawVilla(v,id,rec);TINT=T0;return}}SEAT=keep;TINT=T0}
 { const keep=SEAT;SEAT=null;const r=require('./resort')({q,id,A,h,hi,lo,cx,cz,M,solid,boxAt,chunk,vert,quad,tri,area,hip,inside}); if(r){rec.top=r;return}SEAT=keep }
 // Xüsusi modellər, keçidlər və hissələr ayrıca saxlanır.
 if(bakuModel&&!old&&!t['building:part']&&!t.min_height&&!GLASS.has(id)&&
    /^(yes|house|residential|apartments|detached|commercial|office)$/.test(t.building||'yes')&&
    !rec.mosque&&!use&&!t.historic&&t['building:material']!=='glass'&&t.amenity!=='place_of_worship'){
   const model=bakuModel.take(q,(x,z)=>onRoad(x,z)||onWalk(x,z));
   if(model){
     drawModel(model,rec,hi);
     return;
   }
 }
 if(t['building:material']==='glass')return solid(q,M.glass,bot,top);if(old&&h<32){rec.old=true;rec.top=top;return solid(q,M.stone,bot,top)}if(GLASS.has(id)||/office/.test(t.building||'')&&h>25)return solid(q,M.glass,bot,top);
 if(use==='school'&&A>200){solid(q,M.school,bot,top);roofbits(q.o,cx,cz,A,top,f,M.school);const pr=entry(q.o);if(pr)portico(pr,hi);return}
 if(use==='hotel'&&h>27){wall(M.cornice,q.o,bot,hi,1);wall(M.shop,q.o,hi,hi+4.2,1);solid(q,M.hotelA,hi+4.2,top);roofbits(q.o,cx,cz,A,top,f,M.hotelA);rec.shop=true;return}
 if(A<330&&h<8&&!centre){solid(q,g<.55?M.house:M.facadeC,bot,top);if(q.o.length===4&&!q.h.length&&A>35&&t['roof:shape']!=='flat'&&f+g<1.25)hip(q.o,top+.02,1.2+f*1.1,g<.5?M.roofRed:g<.8?M.metal:M.roof);return}
 if(/mosque/.test(t.building||'')||t.amenity==='place_of_worship'&&t.religion==='muslim')mosques.push([q.o,cx,cz,A,top]);
 if(centre&&!old&&h>5.5&&h<27&&A>110&&!mn&&!t['building:part']&&FRONTS){SEAT=null;const T0=TINT;if(FRONTS.draw({q,id,h,hi,lo,rec,use}))return;TINT=T0}
 if(!old&&!centre&&!mn&&h>11&&A>130&&LMK.sites&&!t['building:part']&&!/industrial|warehouse|retail|commercial|office|garage|hangar|train_station|stadium|sports|mosque|church/.test(t.building||'')&&use!=='gov'){const k=SEAT,T0=TINT;if(getTowers().draw({q,id,h,hi,bot,top,use,built:(x,z)=>clsAt(x,z)===7})){rec.shop=true;roofbits(q.o,cx,cz,A,top,f,M.tower);return}SEAT=k;TINT=T0}
 const m=h>33?(g<.4?M.tower:g<.64?M.towerB:g<.9?M.towerW:M.glass):centre&&h<27?(g<.6?M.classic:g<.8?M.facadeA:M.facadeE):h>13?(g<.42?M.facadeD:g<.72?M.facadeB:g<.86?M.towerB:M.tower):g<.5?M.facadeC:M.facadeE;
 if(A>90&&h>5.5&&hi-lo<3&&(use==='shop'||use==='hotel'||!use&&(centre?f<.22:h>13&&f<.12))){const fl=Math.max(top-hi<7?0:1,Math.round((top-hi-4.2)/3.3)),tp=hi+4.2+fl*3.3;rec.shop=true;if(!fl){wall(M.cornice,q.o,bot,hi,1);solid(q,M.shop,hi,tp);return}wall(M.cornice,q.o,bot,hi,1);wall(M.shop,q.o,hi,hi+4.2,1);solid(q,m,hi+4.2,tp);if(m===M.classic||m===M.facadeA){cornice(q.o,tp+.3);cornice(q.o,hi+4.3)}balconies(q.o,hi+4.2,fl,m,f);roofbits(q.o,cx,cz,A,tp+(m===M.classic||m===M.facadeA?.3:0),f,m)}
 else{solid(q,m,bot,top);if(!centre&&A>150&&h>8&&LMK.mansard&&[M.facadeB,M.facadeC,M.facadeD,M.facadeE].includes(m)){DRESS=DRESS||require('./dress')({M,S:LMK.sites,solid,YR,onRoad,mansard:LMK.mansard,triangulate,chunk,vert,tri,quad,UP,inside,hash,area});DRESS.block({q,id,top,hi,built:(x,z)=>clsAt(x,z)===7})}if(m===M.classic||m===M.facadeA)cornice(q.o,top+.3);if(A>170&&h>6)balconies(q.o,top-Math.floor((top-hi)/3.3)*3.3+(top-hi>6.6?3.3:0),Math.floor((top-hi)/3.3)-(top-hi>6.6?1:0),m,f);roofbits(q.o,cx,cz,A,top+(m===M.classic||m===M.facadeA?.3:0),f,m)}}
function boxAt(m,c,d,n,u0,u1,v0,v1,y0,y1){const p=(u,v)=>[c[0]+d[0]*u+n[0]*v,c[1]+d[1]*u+n[1]*v];solid({o:[p(u0,v0),p(u1,v0),p(u1,v1),p(u0,v1)],h:[]},m,y0,y1,true)}
let balc=0;function balconies(r,y0,fl,m,f){if(fl<1)return;const old=m===M.classic||m===M.facadeA||m===M.facadeE,twr=m===M.tower||m===M.towerB||m===M.towerW;if(!old&&!twr)return;const s=area(r)>0?1:-1;let left=old?22:40;for(let i=0;i<r.length;i++){const a=r[i],b=r[(i+1)%r.length],L=Math.hypot(b[0]-a[0],b[1]-a[1]);if(L<6)continue;const d=[(b[0]-a[0])/L,(b[1]-a[1])/L],n=[d[1]*s,-d[0]*s],k=Math.round(L/3.2),w=L/k,mx=(a[0]+b[0])/2+n[0]*2,mz=(a[1]+b[1])/2+n[1]*2;if(C[clamp(Math.floor(mz-minZ),0,RH-1)*RW+clamp(Math.floor(mx-minX),0,RW-1)]===7)continue;
  for(let q=0;q<fl&&left>0;q++)for(let j=0;j<k&&left>0;j++){const on=old?(j%3===(f*3|0)&&(q+(f*7|0))%2===0):((j+(f*4|0))%3===0&&fl>3&&q%1===0);if(!on)continue;left--;balc++;const y=y0+q*3.3+.12,hw=old?1.15:1.3,dp=old?.85:1.1,c=[a[0]+d[0]*w*(j+.5),a[1]+d[1]*w*(j+.5)];const P=(u,v,h)=>[c[0]+d[0]*u+n[0]*v,h,c[1]+d[1]*u+n[1]*v],ch=chunk(old?M.cornice:M.concrete,c[0],c[1]),Q=(cc,p,N,uv)=>quad(cc,...p.map((x,z)=>vert(cc,x,N,uv[z])));
   const u01=[[0,0],[1,0],[1,.3],[0,.3]];Q(ch,[P(-hw,0,y),P(hw,0,y),P(hw,dp,y),P(-hw,dp,y)],UP,u01);Q(ch,[P(-hw,0,y-.16),P(hw,0,y-.16),P(hw,dp,y-.16),P(-hw,dp,y-.16)],[0,-1,0],u01);Q(ch,[P(-hw,dp,y-.16),P(hw,dp,y-.16),P(hw,dp,y),P(-hw,dp,y)],[n[0],0,n[1]],u01);for(const e of[-1,1])Q(ch,[P(hw*e,0,y-.16),P(hw*e,dp,y-.16),P(hw*e,dp,y),P(hw*e,0,y)],[d[0]*e,0,d[1]*e],u01);
   const rl=chunk(M.railing,c[0],c[1]),e=dp-.04,g=hw-.04;Q(rl,[P(-g,e,y),P(g,e,y),P(g,e,y+1),P(-g,e,y+1)],[n[0],0,n[1]],[[0,0],[g,0],[g,1],[0,1]]);for(const z of[-1,1])Q(rl,[P(g*z,0,y),P(g*z,e,y),P(g*z,e,y+1),P(g*z,0,y+1)],[d[0]*z,0,d[1]*z],[[0,0],[e/2,0],[e/2,1],[0,1]])}}}
function roofbits(r,cx,cz,A,top,f,m){if(A<220)return;{const pm=m===M.classic||m===M.facadeA||m===M.facadeE?M.cornice:M.concrete;wall(pm,r,top,top+.6,1);wall(pm,r,top,top+.6,-1)}if(!inside(r,cx,cz))return;let L=0,d=[1,0];r.forEach((p,i)=>{const q=r[(i+1)%r.length],l=Math.hypot(q[0]-p[0],q[1]-p[1]);if(l>L){L=l;d=[(q[0]-p[0])/l,(q[1]-p[1])/l]}});const n=[-d[1],d[0]],ok=(u,v,k)=>[[-k,-k],[k,-k],[k,k],[-k,k]].every(([a,b])=>inside(r,cx+d[0]*(u+a)+n[0]*(v+b),cz+d[1]*(u+a)+n[1]*(v+b)));if(ok(0,0,3.2))boxAt(M.concrete,[cx,cz],d,n,-2.4,2.4,-1.8,1.8,top,top+2.7);for(let i=0;i<4;i++){const u=(hash(f*1e6+i|0)-.5)*L*.7,v=(hash(f*1e6+i+9|0)-.5)*10;if(Math.abs(u)<4&&Math.abs(v)<3.5||!ok(u,v,1.2))continue;i%2?boxAt(M.metal,[cx,cz],d,n,u-.8,u+.8,v-.5,v+.5,top,top+1.1):boxAt(M.white,[cx,cz],d,n,u-.5,u+.5,v-.5,v+.5,top+.4,top+1.5)}}
const mosques=[];

const LEVELS={152809510:PADS.find(p=>p.key==='government')?.level},LMK={levels:LEVELS,signs:land?SIGNS:JSON.parse(fs.readFileSync(P.join(D,'names.json'))).map(s=>({...s,p:s.cls==='fixed'?[0,0]:[X(s.lon),Z(s.lat)]}))},EXTRA=[];const HOME=land?osm:JSON.parse(fs.readFileSync(P.join(D,'osm.json'))).elements;DUMP=!land;const LM=require('./landmarks')(Object.assign(LMK,{M,chunk,vert,tri,quad,solid,wall,loft,Y,YR,area,inside,osm:HOME,polys,X,Z,UP,triangulate,fill:land?fill:()=>{},onRoad:(x,z)=>DUMP?((Math.floor(x)+Math.floor(z))&1)===1:onRoad(x,z),clsAt,cornice,boxAt,records:land?records:[],entry,extraProps:EXTRA,tint:t=>{TINT=t},propId:n=>JSON.parse(fs.readFileSync(P.join(D,'props.json'))).names.indexOf(n)}));DUMP=false;if(!land)EXTRA.length=0;
const CLEAR0=[];LM.push(...BOUGHT.gates);if(RG)LM.push(...require('./newmarks')({M,osm,polys,chunk,vert,quad,tri,YR,fill,solid,wall,boxAt,inB,line,ribbon,strokeM,offL,hash,inside,area,X,Z,onRoad,land,CLEAR:CLEAR0,triangulate}));
const PITS=[822375068,822375069,1413599163,1413599164,1413599165,1413599166,1413599167,1413599168,1413599169,1413599170];LM.push(...PITS); // temporary race buildings in front of Hökumət Evi are not built
const CLEAR=PITS.map(id=>osm.find(e=>e.id===id&&e.type==='way')).filter(Boolean).map(e=>polys(e)[0].o).concat(CLEAR0);
for(const id of BOUGHT.skip){const e=osm.find(e=>e.id===id&&e.type!=='node');if(!e||LM.includes(id))continue;if(e.tags.building)for(const q of polys(e)){fill([q.o,...q.h],7);if(e.tags.name)records.push({o:area(q.o)<0?q.o.slice().reverse():q.o,use:'landmark',shop:false,y:Math.max(...q.o.map(p=>YR(...p))),id})}LM.push(id)}
// Sea Breeze: seabreeze.js, seabreezePlan.js
const SBCTX={M,solid,chunk,vert,quad,tri,area,YR,Y,onRoad,clsAt,isSea,inB,hash,tint:t=>{TINT=t},records,lathe:LM.lathe,triangulate:(o,h)=>triangulate(o,h),props:EXTRA,ribbon,split,nrm,polys,osm,line,paint:(r,v)=>{let x0=1e9,x1=-1e9,z0=1e9,z1=-1e9;for(const p of r){x0=Math.min(x0,p[0]);x1=Math.max(x1,p[0]);z0=Math.min(z0,p[1]);z1=Math.max(z1,p[1])}for(let z=Math.floor(z0);z<=z1;z++)for(let x=Math.floor(x0);x<=x1;x++){if(!inB(x,z)||!inside(r,x+.5,z+.5))continue;const i=Math.floor(z-minZ)*RW+Math.floor(x-minX);if(v===7||C[i]!==6&&C[i]!==7&&C[i]!==8)C[i]=v}}},SBR=RG&&minX<13100&&maxX>7000&&maxZ>23000?require('./seabreeze').make(SBCTX):null,BVD=land?require('./boulevard'):null;
for(const e of osm){const t=e.tags;if(e.id===418164347||!t||!(t.building||t['building:part'])||t.building==='no'||LM.includes(e.id))continue;for(const q of polys(e)){let cx=0,cz=0;for(const p of q.o){cx+=p[0];cz+=p[1]}cx/=q.o.length;cz/=q.o.length;if(SBR&&!require('./seabreeze').kind(e.id)&&SBR.replaces(cx,cz,Math.abs(area(q.o))))continue;if(BVD&&BVD.ids.includes(e.id)){fill([q.o],7);continue}if(OWNSHAPE.some(w=>w.id!==e.id&&inside(w.o,cx,cz)))continue;if(!inB(cx,cz,10)||Math.abs(area(q.o))<6)continue;
  if(t['building:part']&&LM.some(id=>{const w=osm.find(k=>k.id===id);return w&&inside(polys(w)[0].o,cx,cz)}))continue;const park=green(cx,cz);fill([q.o,...q.h],7);
  if(FL.includes(e.id)){flames.push({r:q.o,h:num(t.height),cx,cz});continue}
  const lv=num(t['building:levels']);let h=num(t.height)||(lv?lv*3.3+1:0);if(!t['building:part']&&h>60&&parts.some(p=>p.e.id!==e.id&&num(p.e.tags.min_height)>0&&inside(q.o,p.q.o[0][0],p.q.o[0][1])))h=8;raise(q,e.id,h,t,park);nb++}}

if(SBR)SBR.buildings();
// Buildings seen only on satellite images (Overture / Microsoft), where OSM has none
// Satellite classifications can mistake the fenced playing surfaces for roofs.
const playPark=land?polys(osm.find(e=>e.id===1078885901))[0].o:[];
const bayilPitches=!land?[]:[1078885902,1078885903].map(id=>polys(osm.find(e=>e.id===id))[0].o);
let ml=0,mlSkipped=0,mlRoad=0,mlRoadOut=0;{const list=JSON.parse(fs.readFileSync(P.join(WH.dir,'overture_ml.json')));list.forEach((b,i)=>{const rs=b.r.map(r=>ring(r.map(p=>({lon:p[0],lat:p[1]})))).filter(r=>r.length>2);if(!rs.length)return;const o=rs[0],A=Math.abs(area(o));if(CLEAR.some(c=>o.some(p=>inside(c,...p))||c.some(p=>inside(o,...p))))return;if(A<14)return;const xs=o.map(p=>p[0]),zs=o.map(p=>p[1]),x0=Math.min(...xs),x1=Math.max(...xs),z0=Math.min(...zs),z1=Math.max(...zs);if(!inB(x0,z0,8)||!inB(x1,z1,8))return;
  let n=0,hit=0,road=0,sea=0,grass=0,court=0,play=0;const st=Math.max(1,Math.sqrt(A)/9);for(let x=x0;x<=x1;x+=st)for(let z=z0;z<=z1;z+=st)if(inside(o,x,z)){n++;if(x>-840&&x< -725&&z> -3540&&z< -3355&&bayilPitches.some(r=>inside(r,x,z)))court++;if(x>-840&&x< -710&&z> -3490&&z< -3380&&inside(playPark,x,z))play++;if(green(x,z))grass++;const c=C[Math.floor(z-minZ)*RW+Math.floor(x-minX)];if(c===7)hit++;else if(c===6)road++;if(isSea(x,z))sea++}if(play && play/n>.18){console.log("Excluded park overlap",i);mlSkipped++;return}if(court && (court/n>.08||court*st*st>12)){console.log("Excluded pitch overlap",i,court,n);mlSkipped++;return}if(!n||hit/n>.12||road/n>.3||sea/n>.1){mlSkipped++;return}
  // a satellite outline is never exact: a house whose corner reaches the carriageway is moved back, and left out when it cannot be
  if(RG&&!inside(OLDCITY,...o[0])){const near=(x,z)=>onRoad(x+.5,z+.5)||onRoad(x-.5,z+.5)||onRoad(x+.5,z-.5)||onRoad(x-.5,z-.5),taken=q=>{let c=0,k=0;for(let x=x0-5;x<=x1+5;x+=st)for(let z=z0-5;z<=z1+5;z+=st)if(inside(q,x,z)){k++;if(clsAt(x,z)===7)c++}return c/(k||1)>.04},on=q=>{let c=0,k=0;const T=Math.max(1,Math.sqrt(A)/14);for(let x=x0-4;x<=x1+4;x+=T)for(let z=z0-4;z<=z1+4;z+=T)if(inside(q,x,z)){k++;if(near(x,z))c++}for(let i=0;i<q.length;i++){const a=q[i],b2=q[(i+1)%q.length],L=Math.ceil(Math.hypot(b2[0]-a[0],b2[1]-a[1])/1.5);for(let j=0;j<L;j++)if(near(a[0]+(b2[0]-a[0])*j/L,a[1]+(b2[1]-a[1])*j/L))c++}return c};
   if(on(o)){mlRoad++;let best=null;for(const r of[1,2,3,4,5.5]){for(let a=0;a<16&&!best;a++){const dx=Math.cos(a*Math.PI/8)*r,dz=Math.sin(a*Math.PI/8)*r,q=o.map(p=>[p[0]+dx,p[1]+dz]);if(!on(q)&&!q.some(p=>clsAt(...p)===7)&&!taken(q))best=[dx,dz]}if(best)break}if(!best){const gx=xs.reduce((a,b)=>a+b,0)/xs.length,gz=zs.reduce((a,b)=>a+b,0)/zs.length,k=[.9,.8,.7,.6].find(k=>!on(o.map(p=>[gx+(p[0]-gx)*k,gz+(p[1]-gz)*k])));if(!k||A*k*k<14){mlRoadOut++;mlSkipped++;return}for(const r of rs)for(const p of r){p[0]=gx+(p[0]-gx)*k;p[1]=gz+(p[1]-gz)*k}best=[0,0]}for(const r of rs)for(const p of r){p[0]+=best[0];p[1]+=best[1]}}}
  fill(rs,7);raise({o,h:rs.slice(1)},900000001+i*7,b.h||(b.l?b.l*3.3+1:0),{},grass/n>.5);ml++})}
function getTowers(){return TOWERS=TOWERS||require('./towers')({M,S:LMK.sites,solid,chunk,vert,quad,YR,hash,area,onRoad,tint:t=>{TINT=t}})}
function drawModel(model,rec,hi){
  const {o,mat}=model;
  let low=Infinity;
  for(let i=0;i<o.length;i++)low=Math.min(low,steepest(o[i],o[(i+1)%o.length])[0]);
  const cap=hi+Math.max(2.6,model.height-.35);
  rec.o=o;rec.top=cap;
  // Yamacda pəncərə sıralarını küçədən başlat, aşağı hissəni daşla ört.
  SEAT=hi-low>.7?{y0:low-1.5,F:hi}:null;
  // flats of the ready made city keep their place and height, the walls get balconies, coloured bands and bays (towers.js); low houses of the old centre stay as they are
  if(RG&&LMK.sites&&mat!==0&&model.height>=(RG.id==='m11_m23'&&Math.hypot(o[0][0],o[0][1])<1700?27:11)&&Math.abs(area(o))>130){const T0=TINT;try{if(getTowers().draw({q:{o,h:model.h||[]},id:Math.abs(model.id)+7e8,h:model.height,hi,bot:low-1.5,top:cap,use:'',light:model.height<17,built:(x,z)=>clsAt(x,z)===7})){rec.shop=true;return}}finally{TINT=T0;SEAT=null}SEAT=hi-low>.7?{y0:low-1.5,F:hi}:null}
  try {
    solid(model,mat===7?M.tower:mat===6?M.facadeB:mat===0?M.stone:M.house,low-1.5,cap);
  } finally {SEAT=null}
}
if(bakuModel&&RG){
  const report=bakuModel.complete({inside,own,inB,
    occupied:(x,z)=>clsAt(x,z)===7,
    blocked:(x,z)=>onRoad(x,z)||onWalk(x,z)||isSea(x,z)||green(x,z)||clsAt(x,z)===6||
      inside(OLDCITY,x,z)||CLEAR.some(r=>inside(r,x,z))||OWNSHAPE.some(w=>inside(w.o,x,z)),
    draw(m){
      const ground=m.o.map(p=>YR(...p)),y=streetLevel(m.o,Math.min(...ground),Math.max(...ground));
      const rec={id:-m.id,o:m.o,use:'',kind:'yes',shop:false,mosque:false,y};
      fill([m.o,...m.h],7);records.push(rec);drawModel(m,rec,y);
    }});
  fs.writeFileSync(P.join(WH.dir,'bakuCoverage.json'),JSON.stringify(report));
}
if(bakuModel){
  console.log('Baku.glb matches',bakuModel.used,'/',bakuModel.count);
  if(RG) fs.writeFileSync(P.join(WH.dir,'bakuMatches.json'),JSON.stringify([...bakuModel.models()].filter(m=>m.used).map(m=>m.id)));
}
console.log('houses that reached the road',mlRoad,'left out',mlRoadOut,'of',ml);
for(const[r,cx,cz,A,top]of mosques){const k=Math.min(7,Math.sqrt(A)*.3),pr=[[k,0],[k,k*.35],[k*1.04,k*.5],[k*.96,k*.85],[k*.72,k*1.2],[k*.38,k*1.45],[.12,k*1.62],[.1,k*1.62+1.2]].map(([a,b])=>[a,top+b]);LM.lathe(cx,cz,pr,M.metal,20);const c=r.slice().sort((a,b)=>(b[0]-cx)**2+(b[1]-cz)**2-(a[0]-cx)**2-(a[1]-cz)**2),mr=A>140?.95:.6,mh=A>400?26:A>140?17:11;for(const p of A>400?[c[0],c.find(q=>Math.hypot(q[0]-c[0][0],q[1]-c[0][1])>8)||c[0]]:[c[0]]){const x=p[0]+(cx-p[0])*.08,z=p[1]+(cz-p[1])*.08,y=YR(x,z);LM.lathe(x,z,[[mr*1.2,y-1],[mr,y+3],[mr*.85,y+mh],[mr*1.5,y+mh+.4],[mr*1.5,y+mh+1.3],[mr*.7,y+mh+1.31],[mr*.65,y+mh+3.6],[mr*.75,y+mh+3.7],[.05,y+mh+6.2]],M.ribbed,12)}}
// İçərişəhər fortress wall with battlements (inland side of the Old City boundary)
{let len=0;const seaN=(x,z)=>{for(let k=0;k<16;k++)if(isSea(x+Math.cos(k*.3927)*300,z+Math.sin(k*.3927)*300))return true;return false},os=area(OLDCITY)>0?1:-1;for(const w of[{g:JSON.parse(fs.readFileSync(P.join(D,'citywall.json')))[0].g.map(p=>[X(p[0]),Z(p[1])]),h:5.5},{g:[...OLDCITY,OLDCITY[0]],h:8.5,outer:1}]){const l=split(w.g,6);for(let i=0;i+1<l.length;i++){const a=l[i],b=l[i+1],L=Math.hypot(b[0]-a[0],b[1]-a[1]);if(L<.3)continue;const mx=(a[0]+b[0])/2,mz=(a[1]+b[1])/2;if(onRoad(mx,mz)||onRoad(a[0],a[1])||!inB(mx,mz,5)||w.outer&&(((b[1]-a[1])*os-(b[0]-a[0])*os*-1*-1)/L>.35&&seaN(mx,mz)||clsAt(mx,mz)===7))continue;len+=L;const d=[(b[0]-a[0])/L,(b[1]-a[1])/L],n=[-d[1],d[0]],y=Math.min(YR(...a),YR(...b)),t=Math.max(YR(...a),YR(...b))+w.h;boxAt(M.icherisheherWall,[mx,mz],d,n,-L/2-.4,L/2+.4,-1.4,1.4,y-1.5,t);for(let u=-L/2+.6;u<L/2-.3;u+=1.9)for(const v of[-1,1])boxAt(M.icherisheherWall,[mx,mz],d,n,u,u+1,v*1.15-.22,v*1.15+.22,t,t+1.25);fill([[[mx-d[0]*L/2-n[0]*1.4,mz-d[1]*L/2-n[1]*1.4],[mx+d[0]*L/2-n[0]*1.4,mz+d[1]*L/2-n[1]*1.4],[mx+d[0]*L/2+n[0]*1.4,mz+d[1]*L/2+n[1]*1.4],[mx-d[0]*L/2+n[0]*1.4,mz-d[1]*L/2+n[1]*1.4]]],7)}}console.log('city wall m',len|0)}
// küçə pilləkənləri
if(STEPS.length){const S=require('./stairs')({split,YR,inB,isSea,clsAt,onRoad,chunk,vert,quad});for(const[g,w]of STEPS)S.draw(g,w,inside(OLDCITY,...g[g.length>>1])?M.oldTownWalk:M.kerb);console.log('street stairs',S.st.ways,'of',STEPS.length,'treads',S.st.treads)}
// raised pavements with kerbs, and the graph pedestrians use
const wn=[],we=[],props=EXTRA.slice();let kerb=0,lampN=0;
// street lamps: spaced over the whole network, so short streets get them too
const LAMPS=new Map(),lampAt=(p,gap,y,yaw)=>{const i=Math.floor(p[0]/30),j=Math.floor(p[1]/30);for(let a=-1;a<2;a++)for(let b=-1;b<2;b++)for(const q of LAMPS.get((i+a)+','+(j+b))||[])if(Math.hypot(q[0]-p[0],q[1]-p[1])<gap)return;const k=i+','+j;(LAMPS.get(k)||LAMPS.set(k,[]).get(k)).push(p);lampN++;props.push([4,p[0],y,p[1],1,yaw])};
// How far to the next street beyond this edge, when it runs alongside. Between the two directions of one street, or to a street closer than
// 5 m, there is no room for pavements: that strip is laid level with the road.
const beside=(p,N,s,w,d,one)=>{for(let o=.6;o<16;o+=.4){const x=p[0]+N[0]*s*(w/2+o),z=p[1]+N[1]*s*(w/2+o);if(!inB(x,z,3)||clsAt(x,z)===7||isSea(x,z))return null;const j=clamp(Math.floor(z-minZ+.5),0,RH-1)*RW+clamp(Math.floor(x-minX+.5),0,RW-1);if(!ROADM[j])continue;if(ROADE[j]>4)return null;const a=ROADA[j]/256*2*Math.PI,c=Math.cos(a)*d[0]+Math.sin(a)*d[1],pair=one&&ROADO[j]===3&&c<-.8;if(!pair&&(Math.abs(c)<.86||o>5))return null;return{gap:o,pair,own:ROADO[j]>1,lift:ROADL[j]/1000}}return null};
const SEGS=MEND.grid(W_,r=>RAISED.has(r.e.id)),RAMP=RG?MEND.grid(W_,r=>!r.low||r.cov,true):{over:()=>-9};
// a stone kerb along the strip between two directions; open at junctions and crossings
let medianN=0;const crossAt=new Set(zebraAt.map(p=>Math.floor(p[0]/6)+','+Math.floor(p[1]/6))),nearCross=(x,z)=>{for(let a=-1;a<2;a++)for(let b=-1;b<2;b++)if(crossAt.has(Math.floor(x/6+a)+','+Math.floor(z/6+b)))return true;return false};
let flat=0;const LEVEL=new Set();for(const[id,[l0,w,lift,hw,,one,mat,up,R_]]of streets.entries()){const l=split(l0,3);UP_=up||null;for(const s of[1,-1]){const B=l.map((p,i)=>{if(up&&up(...p)>.35)return null;const a=l[Math.max(0,i-1)],b=l[Math.min(l.length-1,i+1)],L=Math.hypot(b[0]-a[0],b[1]-a[1])||1;return beside(p,nrm(l,i),s,w,[(b[0]-a[0])/L,(b[1]-a[1])/L],one)});
 // short breaks in the row are closed, so that the strip does not fall into pieces
 for(let i=1;i+1<B.length;i++)if(!B[i]){let e=i;while(e<B.length&&!B[e])e++;if(e<B.length&&e-i<=3&&B[i-1])for(let k=i;k<e;k++)B[k]=B[i-1]}
 for(let i=0;i+1<l.length;i++){const a=B[i]||B[i+1],b=B[i+1]||B[i];if(!a)continue;LEVEL.add(id*2e5+i*2+(s>0?1:0));const reach=q=>q.own?q.gap/2+.25:q.gap+.4,end=q=>q.own?(lift+q.lift)/2:q.lift-.006,ra=reach(a),rb=reach(b),wide=Math.max(a.gap,b.gap),m=wide<1.7?mat:wide<6?M.paving:M.medianGrass??M.paving,uv=streetTile(m),n=Math.max(1,Math.ceil(Math.max(ra,rb)/2)),NA=nrm(l,i),NB=nrm(l,i+1),mx=(l[i][0]+l[i+1][0])/2,mz=(l[i][1]+l[i+1][1])/2;if(!inB(mx,mz,6))continue;if(RG&&[.5,1.5,ra].some(o=>RAMP.over(mx+(NA[0]+NB[0])/2*s*(w/2+o),mz+(NA[1]+NB[1])/2*s*(w/2+o))>-.3))continue;if(RG&&a.own&&b.own&&Math.min(a.gap,b.gap)>=1.7){const E=(p,N,o)=>[p[0]+N[0]*s*(w/2+o),p[1]+N[1]*s*(w/2+o)],pa=E(l[i],NA,.7),pb=E(l[i+1],NB,.7);if(![pa,pb].some(p=>SEGS.over(p[0],p[1],R_)>-.25||nearCross(...p))){medianN++;const kc=chunk(M.kerb,mx,mz),V=(p,N,o,h,n)=>{const q=E(p,N,o);return vert(kc,[q[0],YR(...q)+lift+h,q[1]],n,[(q[0]+q[1])/4,h+o])},f=[-(NA[0]+NB[0])/2*s,0,-(NA[1]+NB[1])/2*s],g=f.map(v=>-v);quad(kc,V(l[i],NA,.06,-.08,f),V(l[i+1],NB,.06,-.08,f),V(l[i+1],NB,.06,.14,f),V(l[i],NA,.06,.14,f));quad(kc,V(l[i],NA,.06,.14,UP),V(l[i+1],NB,.06,.14,UP),V(l[i+1],NB,.24,.14,UP),V(l[i],NA,.24,.14,UP));quad(kc,V(l[i],NA,.24,-.08,g),V(l[i+1],NB,.24,-.08,g),V(l[i+1],NB,.24,.14,g),V(l[i],NA,.24,.14,g))}}const c=chunk(m,mx,mz),row=(p,N,r,q)=>{const o=[];for(let k=0;k<=n;k++){const t=k/n,u=w/2-.12+(r+.12)*t,x=p[0]+N[0]*s*u,z=p[1]+N[1]*s*u;o.push(vert(c,[x,YR(x,z)+(lift-.004)*(1-t)+end(q)*t,z],UP,[x/uv,z/uv]))}return o},A=row(l[i],NA,ra,a),C=row(l[i+1],NB,rb,b);for(let k=0;k<n;k++)quad(c,A[k],A[k+1],C[k+1],C[k]);flat++}}}
UP_=null;console.log('level pieces between two directions',flat,'with kerbs',medianN);
// bridges and approaches: side walls or a deck with pillars, and a parapet on both sides
let decks=0,posts=0;const rAt=(R,x,z)=>R[clamp(Math.floor(z-minZ+.5),0,RH-1)*RW+clamp(Math.floor(x-minX+.5),0,RW-1)];for(const r of W_)if(r.up){const l=split(r.g,4),hw=r.w/2+.25,E=l.map(p=>r.up(...p)),gy=(x,z)=>Math.max(Y(x,z),1.5);let since=99;
 // where another road runs at the same height right beside this one there is no parapet but a level strip up to it; short gaps in that row are closed
 const side={};for(const s of[1,-1]){const q=[];for(let i=0;i+1<l.length;i++){const mx=(l[i][0]+l[i+1][0])/2,mz=(l[i][1]+l[i+1][1])/2,h=(E[i]+E[i+1])/2,N=nrm(l,i);let d=0;for(let o=.9;o<=4.6&&!d;o+=.5){const e=rAt(ROADE,mx+N[0]*s*(r.w/2+o),mz+N[1]*s*(r.w/2+o));if(e>2&&Math.abs(e/10-h)<1.3)d=o}q.push(d)}for(let i=1;i<q.length;i++)if(!q[i]&&q[i-1]){let e=i;while(e<q.length&&!q[e])e++;if(e<q.length&&e-i<=6)for(let k=i;k<e;k++)q[k]=q[i-1]}for(let i=0;i<q.length;){let e=i;while(e<q.length&&!!q[e]===!!q[i])e++;if(q[i]&&e-i<3&&i>0&&e<q.length)for(let k=i;k<e;k++)q[k]=0;i=e}side[s]=q}
 for(let i=0;i+1<l.length;i++){const a=l[i],b=l[i+1],mx=(a[0]+b[0])/2,mz=(a[1]+b[1])/2,h=(E[i]+E[i+1])/2;if(h<.35||!inB(mx,mz,6))continue;decks++;const NA=nrm(l,i),NB=nrm(l,i+1),c=chunk(M.concrete,mx,mz),deck=h>2.6,P=(p,N,o,y)=>[p[0]+N[0]*o,y,p[1]+N[1]*o],top=(p,N,o,e)=>gy(p[0]+N[0]*o,p[1]+N[1]*o)+e+r.lift;
 for(const s of[1,-1]){const n=[NA[0]*s,0,NA[1]*s],o=hw*s,ta=top(a,NA,o,E[i]),tb=top(b,NB,o,E[i+1]),ba=deck?ta-1.25:gy(a[0]+NA[0]*o,a[1]+NA[1]*o)-.4,bb=deck?tb-1.25:gy(b[0]+NB[0]*o,b[1]+NB[1]*o)-.4,open=side[s][i];quad(c,vert(c,P(a,NA,o,ba),n,[0,0]),vert(c,P(b,NB,o,bb),n,[1,0]),vert(c,P(b,NB,o,tb),n,[1,.5]),vert(c,P(a,NA,o,ta),n,[0,.5]));if(open){const f=o+s*(open/2+.35);quad(c,vert(c,P(a,NA,o-.3*s,ta-.006),UP,[0,0]),vert(c,P(b,NB,o-.3*s,tb-.006),UP,[1,0]),vert(c,P(b,NB,f,tb-.006),UP,[1,open/4]),vert(c,P(a,NA,f,ta-.006),UP,[0,open/4]));continue}const H=.92,I=o-.26*s,m=n.map(v=>-v);quad(c,vert(c,P(a,NA,o,ta),n,[0,0]),vert(c,P(b,NB,o,tb),n,[1,0]),vert(c,P(b,NB,o,tb+H),n,[1,.25]),vert(c,P(a,NA,o,ta+H),n,[0,.25]));quad(c,vert(c,P(a,NA,I,ta-.1),m,[0,0]),vert(c,P(b,NB,I,tb-.1),m,[1,0]),vert(c,P(b,NB,I,tb+H),m,[1,.25]),vert(c,P(a,NA,I,ta+H),m,[0,.25]));quad(c,vert(c,P(a,NA,I,ta+H),UP,[0,0]),vert(c,P(b,NB,I,tb+H),UP,[1,0]),vert(c,P(b,NB,o,tb+H),UP,[1,.1]),vert(c,P(a,NA,o,ta+H),UP,[0,.1]))}
 if(deck){const d=[0,-1,0],y=(p,N,o,e)=>top(p,N,o,e)-1.25;quad(c,vert(c,P(a,NA,-hw,y(a,NA,-hw,E[i])),d,[0,0]),vert(c,P(b,NB,-hw,y(b,NB,-hw,E[i+1])),d,[1,0]),vert(c,P(b,NB,hw,y(b,NB,hw,E[i+1])),d,[1,hw/2]),vert(c,P(a,NA,hw,y(a,NA,hw,E[i])),d,[0,hw/2]));since+=4;const D=[NA[1],-NA[0]],free=[-1,-.5,0,.5,1].every(k=>!rAt(LOWR,mx+NA[0]*k*r.w*.36,mz+NA[1]*k*r.w*.36));if(since>=26&&free){since=0;posts++;const y1=gy(mx,mz)+h+r.lift-1.2;boxAt(M.concrete,[mx,mz],D,NA,-.7,.7,-r.w*.3,r.w*.3,gy(mx,mz)-1,y1);boxAt(M.concrete,[mx,mz],D,NA,-.9,.9,-r.w*.46,r.w*.46,y1-.9,y1)}}}}
console.log('raised road pieces',decks,'pillars',posts);
for(const[id,[l0,w,lift,hw,sides,,,up,R_]]of streets.entries()){const l=split(l0,3);UP_=up||null;for(const s of sides){let prev=-1,acc=8;const pw=hw==='living_street'?1.2:/primary|motorway|trunk/.test(hw)?3.2:hw==='secondary'?2.8:2.2,P0=(i,o)=>{const N=nrm(l,i);return[l[i][0]+N[0]*s*(w/2+o),l[i][1]+N[1]*s*(w/2+o)]};const UPR=[],Qm=i=>{const q=[P0(i,.02),P0(i+1,.02),P0(i+1,pw),P0(i,pw)];return[q,[(q[0][0]+q[2][0])/2,(q[0][1]+q[2][1])/2]]};for(let i=0;i+1<l.length;i++){const [q,m]=Qm(i);UPR.push(!(up&&up(...m)>.35||rAt(ROADE,m[0],m[1])>4||LEVEL.has(id*2e5+i*2+(s>0?1:0))||!inB(m[0],m[1],6)||isSea(m[0],m[1])||clsAt(m[0],m[1])===7||q.some(p=>onRoad(p[0]+(m[0]-p[0])*.35,p[1]+(m[1]-p[1])*.35))||onRoad(m[0],m[1])||RG&&(q.some(p=>SEGS.over(p[0],p[1],R_)>.3)||[...q,m].some(p=>RAMP.over(p[0],p[1])>-.2))))}
 for(let i=0;i<UPR.length;){let e=i;while(e<UPR.length&&UPR[e]===UPR[i])e++;if(UPR[i]&&e-i<4&&(i>0||e<UPR.length))for(let k=i;k<e;k++)UPR[k]=0;i=e} // scraps under 12 m are not raised at all
 // Kəsişmədə səki bordürünü yolun səviyyəsinə endir.
 const RISE=i=>(i===0||UPR[i-1])&&(i>=UPR.length||UPR[i])&&
   ![.35,pw*.5,pw].some(o=>onRoad(...P0(i,o)))?.13:-.004;
 for(let i=0;i+1<l.length;i++){const [q,m]=Qm(i);if(!UPR[i]){prev=-1;continue}kerb++;
  const sidewalk=inside(OLDCITY,...m)?M.oldTownWalk:M.paving,tile=streetTile(sidewalk),top=lift+.13,ta=lift+RISE(i),tb=lift+RISE(i+1),c=chunk(sidewalk,m[0],m[1]),v=(p,h,N)=>vert(c,[p[0],YR(p[0],p[1])+h,p[1]],N,[p[0]/tile,p[1]/tile]);quad(c,v(q[0],ta,UP),v(q[1],tb,UP),v(q[2],tb,UP),v(q[3],ta,UP));const N=nrm(l,i),kn=[-N[0]*s,0,-N[1]*s],k=chunk(M.kerb,m[0],m[1]),kv=(p,h)=>vert(k,[p[0],YR(p[0],p[1])+h,p[1]],kn,[(p[0]+p[1])/4,h]);quad(k,kv(q[0],lift-.1),kv(q[1],lift-.1),kv(q[1],tb),kv(q[0],ta));const on=[N[0]*s,0,N[1]*s],ov=(p,h)=>vert(k,[p[0],YR(p[0],p[1])+h,p[1]],on,[(p[0]+p[1])/4,h]);quad(k,ov(q[3],0),ov(q[2],0),ov(q[2],tb),ov(q[3],ta));
  const A=P0(i,pw*.55),B=P0(i+1,pw*.55);if(prev<0){prev=wn.length;wn.push([A[0],YR(...A)+top,A[1]])}we.push([prev,wn.length]);prev=wn.length;wn.push([B[0],YR(...B)+top,B[1]]);
  acc+=3;{const p=P0(i,.45);if(clsAt(...p)!==7&&!onRoad(...p))lampAt(p,w>=12?25:/residential|living|unclassified/.test(hw)?29.5:27,YR(...p)+top,Math.atan2(-N[0]*s,-N[1]*s))}}}}
UP_=null;
for(const l0 of walks){const l=split(l0,7);let prev=-1;for(let i=0;i<l.length;i++){const p=l[i];if(!inB(p[0],p[1],6)||isSea(...p)||clsAt(...p)===7){prev=-1;continue}const j=wn.length;wn.push([p[0],YR(...p)+(l0.steps?.2:.1),p[1]]);if(prev>=0)we.push([prev,j]);prev=j;{const N=nrm(l,i),q=[p[0]+N[0]*1.9,p[1]+N[1]*1.9],c=clsAt(...q);if((c===1||c===2||c===3)&&!onRoad(...q))lampAt(q,c===3?34:29.9,YR(...q)+.05,Math.atan2(-N[0],-N[1]))}if(i%9===4&&hash(i*31+(p[0]|0))<.5&&clsAt(p[0],p[1])!==0&&i+1<l.length){const N=nrm(l,i),q=[p[0]+N[0]*1.7,p[1]+N[1]*1.7];if(clsAt(...q)>=1&&clsAt(...q)<=2)props.push([5,q[0],Y(...q),q[1],1,Math.atan2(-N[0],-N[1])])}}}
// join loose ends so walkers can go on or cross
{const deg=new Int32Array(wn.length);for(const[a,b]of we){deg[a]++;deg[b]++}const G2=new Map(),key=(x,z)=>Math.floor(x/12)+','+Math.floor(z/12);wn.forEach((p,i)=>{const k=key(p[0],p[2]);(G2.get(k)||G2.set(k,[]).get(k)).push(i)});let j=0;wn.forEach((p,i)=>{if(deg[i]!==1)return;const c=[];for(let a=-1;a<2;a++)for(let b=-1;b<2;b++)for(const q of G2.get(key(p[0]+a*12,p[2]+b*12))||[]){const d=Math.hypot(wn[q][0]-p[0],wn[q][2]-p[2]);if(q!==i&&d<15&&!we.some)0;if(q!==i&&d<15)c.push([d,q])}c.sort((a,b)=>a[0]-b[0]);let n=0;for(const[d,q]of c){if(we[we.length-1]&&n>=2)break;if(Math.abs(q-i)<6)continue;we.push([i,q]);n++;j++}});console.log('walk nodes',wn.length,'edges',we.length,'joins',j,'kerb pieces',kerb,'balconies',balc)}
for(const l of zebras){const a=l[0],b=l.at(-1),L=Math.hypot(b[0]-a[0],b[1]-a[1]);if(L<3||L>40)continue;const d=[(b[0]-a[0])/L,(b[1]-a[1])/L],m=[(a[0]+b[0])/2,(a[1]+b[1])/2];if(zebraAt.some(p=>Math.hypot(p[0]-m[0],p[1]-m[1])<L/2+2))continue;for(let u=.5;u<L-.4;u+=1){const c=[a[0]+d[0]*u,a[1]+d[1]*u];if(onRoad(...c))bar(c,[-d[1],d[0]],3.2,.5,.315)}}
// inside of street passages through buildings
for(const g of PASS){const l=split(g.l,3);for(let i=0;i+1<l.length;i++){const m=[(l[i][0]+l[i+1][0])/2,(l[i][1]+l[i+1][1])/2];if(clsAt(...m)!==7)continue;const c=chunk(M.cornice,m[0],m[1]),N1=nrm(l,i),N2=nrm(l,i+1),h=YR(...m)+4.6;for(const s of[1,-1]){const p=[l[i][0]+N1[0]*g.hw*s,l[i][1]+N1[1]*g.hw*s],q=[l[i+1][0]+N2[0]*g.hw*s,l[i+1][1]+N2[1]*g.hw*s],n=[-N1[0]*s,0,-N1[1]*s];quad(c,vert(c,[p[0],h-5.6,p[1]],n,[0,0]),vert(c,[q[0],h-5.6,q[1]],n,[.7,0]),vert(c,[q[0],h,q[1]],n,[.7,1.4]),vert(c,[p[0],h,p[1]],n,[0,1.4]))}const e=k=>[-1,1].map(s=>{const N=k===i?N1:N2;return[l[k][0]+N[0]*g.hw*s,h,l[k][1]+N[1]*g.hw*s]}),[p,q]=e(i),[r,t]=e(i+1),D=[0,-1,0];quad(c,vert(c,p,D,[0,0]),vert(c,q,D,[2,0]),vert(c,t,D,[2,1]),vert(c,r,D,[0,1]))}}
// fences, walls, hedges and railway tracks
const GATES=[];if(RG)require('./yards')({gates:GATES,M,W_,records,YR,onRoad,clsAt,inB,split,nrm,chunk,vert,quad,hash,area,tint:t=>{TINT=t},far:p=>Math.hypot(p[0]-CENTRE[0],(p[1]-CENTRE[1])*1.25)>1500});
let barr=0;for(const e of osm){const t=e.tags;if(e.type!=='way'||!t)continue;if(/^(fence|wall|retaining_wall|hedge)$/.test(t.barrier||'')&&!t.building){const l=split(line(e.geometry),5),HP=t.barrier!=='hedge'&&HACP.inside(...l[l.length>>1]),H=num(t.height)||HP&&1.15||(t.barrier==='hedge'?1.1:t.barrier==='fence'?1.7:2.3);for(let i=0;i+1<l.length;i++){const a=l[i],b=l[i+1],L=Math.hypot(b[0]-a[0],b[1]-a[1]),m=[(a[0]+b[0])/2,(a[1]+b[1])/2];if(L<.3||!inB(...m,5)||onRoad(...m)||clsAt(...m)===7)continue;barr++;const d=[(b[0]-a[0])/L,(b[1]-a[1])/L],n=[-d[1],d[0]];if(t.barrier==='fence'){const c=chunk(M.railing,...m),y=(p,k)=>[p[0],YR(...p)+k,p[1]];quad(c,vert(c,y(a,0),[n[0],0,n[1]],[0,0]),vert(c,y(b,0),[n[0],0,n[1]],[L/3,0]),vert(c,y(b,H),[n[0],0,n[1]],[L/3,1]),vert(c,y(a,H),[n[0],0,n[1]],[0,1]))}else{const y=YR(...m),k=t.barrier==='hedge'?.45:.16;boxAt(t.barrier==='hedge'?M.hedge:HP?M.hacWhite:M.sandstone,m,d,n,-L/2-.02,L/2+.02,-k,k,y-.6,y+H)}}}
 if(t.railway==='rail'&&t.tunnel!=='yes'){const l=line(e.geometry);ribbon(l,3.2,.1,M.ballast);for(const o of[-.76,.76])ribbon(offL(l,o),.09,.24,M.metal)}}
// surface car parks: bays and spaces for parked cars
const lots=[];for(const e of osm){const t=e.tags;if(t?.amenity!=='parking'||/underground|multi/.test(t.parking||''))continue;for(const q of polys(e)){const r=q.o;let L=0,d=[1,0];r.forEach((p,i)=>{const o=r[(i+1)%r.length],k=Math.hypot(o[0]-p[0],o[1]-p[1]);if(k>L){L=k;d=[(o[0]-p[0])/k,(o[1]-p[1])/k]}});const n=[-d[1],d[0]],U=r.map(p=>p[0]*d[0]+p[1]*d[1]),V=r.map(p=>p[0]*n[0]+p[1]*n[1]),u0=Math.min(...U),u1=Math.max(...U),v0=Math.min(...V),v1=Math.max(...V),at=(u,v)=>[u*d[0]+v*n[0],u*d[1]+v*n[1]];let row=0;for(let v=v0+2.7;v<v1-2;v+=row%2?5.2:11,row++)for(let u=u0+1.5;u<u1-1.2;u+=2.6){const p=at(u,v);if(![[0,0],[-1.2,-2.3],[1.2,2.3]].every(([a,b])=>inside(r,...at(u+a,v+b)))||onRoad(...p)||clsAt(...p)===7||!inB(...p,6))continue;bar(at(u-1.3,v),n,4.8,.1,.05);if(hash(p[0]*31+p[1]*17|0)<.55)lots.push([p[0],p[1],Math.atan2(n[0],n[1])*180/Math.PI+(hash(p[0]*7|0)<.5?180:0)])}}}
// bus shelters and lamps at their mapped places, signal posts
{const near=(x,z)=>{let b=null,bd=30;for(const[l,w]of streets)for(let i=0;i+1<l.length;i++){if(Math.abs(l[i][0]-x)>90||Math.abs(l[i][1]-z)>90)continue;const a=l[i],c=l[i+1],dx=c[0]-a[0],dz=c[1]-a[1],t=clamp(((x-a[0])*dx+(z-a[1])*dz)/(dx*dx+dz*dz||1),0,1),q=[a[0]+dx*t,a[1]+dz*t],d=Math.hypot(q[0]-x,q[1]-z);if(d<bd){bd=d;b=[q,w,d]}}return b};let sh=0;
 for(const e of osm){const t=e.tags;if(e.type!=='node'||!t)continue;const x=X(e.lon),z=Z(e.lat);if(!inB(x,z,8))continue;if(t.highway==='bus_stop'){const r=near(x,z);if(!r)continue;let d=[x-r[0][0],z-r[0][1]],k=Math.hypot(...d);if(k<.5)continue;d=[d[0]/k,d[1]/k];const o=Math.max(k,r[1]/2+1.9),p=[r[0][0]+d[0]*o,r[0][1]+d[1]*o];if(onRoad(...p)||clsAt(...p)===7)continue;sh++;props.push([7,p[0],YR(...p)+.2,p[1],1,Math.atan2(-d[0],-d[1])])}
  if(t.highway==='street_lamp'&&!onRoad(x,z)){const r=near(x,z);props.push([4,x,YR(x,z)+.1,z,1,r?Math.atan2(r[0][0]-x,r[0][1]-z):0])}}
 for(const g of signals)props.push([6,g.x,g.y,g.z,1,g.h]);console.log('barriers',barr,'parking bays with cars',lots.length,'bus shelters',sh)}
if(SBR)console.log('Sea Breeze palms',SBR.ground(props));
// quay along the coastline
// the quay follows the ground closely, otherwise the ground shows through it
function quayTop(l){const q=split(l,1.5),n=9,w=11;let was=null;for(let i=0;i<q.length;i++){const N=nrm(q,i),row=[];for(let k=0;k<=n;k++){const s=(k/n-.5)*w,x=q[i][0]+N[0]*s,z=q[i][1]+N[1]*s;row.push([x,YR(x,z)+.13,z])}if(was&&inB(q[i][0],q[i][1],3)){const c=chunk(M.paving,(q[i][0]+q[i-1][0])/2,(q[i][1]+q[i-1][1])/2),v=p=>vert(c,p,UP,[p[0]/4,p[2]/4]);for(let k=0;k<n;k++)quad(c,v(was[k]),v(was[k+1]),v(row[k+1]),v(row[k]))}was=row}}
const QUAYS=SHORE?SHORE.runs.filter(r=>r[0]==='quay').map(r=>r[1]):osm.filter(e=>e.tags?.natural==='coastline').map(e=>split(line(e.geometry),5));if(SBR)for(const r of SHORE.runs)if(r[0]==='rock')SBR.rocks(r[1]);
for(const l of QUAYS){if(l.length<2)continue;quayTop(l);for(let i=0;i+1<l.length;i++){const a=l[i],b=l[i+1];if(!inB((a[0]+b[0])/2,(a[1]+b[1])/2,2))continue;const na=nrm(l,i),nb2=nrm(l,i+1);for(const s of[-1,1]){const p=[a[0]+na[0]*5.5*s,a[1]+na[1]*5.5*s],q=[b[0]+nb2[0]*5.5*s,b[1]+nb2[1]*5.5*s];if(!isSea(...p)&&!isSea(...q))continue;const n=[na[0]*s,0,na[1]*s],c=chunk(M.concrete,p[0],p[1]),d=Math.hypot(q[0]-p[0],q[1]-p[1])/4;quad(c,vert(c,[p[0],-6,p[1]],n,[0,0]),vert(c,[q[0],-6,q[1]],n,[d,0]),vert(c,[q[0],YR(...q)+.07,q[1]],n,[d,2]),vert(c,[p[0],YR(...p)+.07,p[1]],n,[0,2]))}}}
// street-facing edge of a footprint
function entry(r){let best=null,bs=-1e9;const s=area(r)>0?1:-1;for(let i=0;i<r.length;i++){const a=r[i],b=r[(i+1)%r.length],L=Math.hypot(b[0]-a[0],b[1]-a[1]);if(L<5)continue;const d=[(b[0]-a[0])/L,(b[1]-a[1])/L],n=[d[1]*s,-d[0]*s],m=[(a[0]+b[0])/2,(a[1]+b[1])/2];let rd=60;for(let k=2;k<60;k+=2)if(onRoad(m[0]+n[0]*k,m[1]+n[1]*k)){rd=k;break}if(clsAt(m[0]+n[0]*1.5,m[1]+n[1]*1.5)===7)rd+=60;const sc=Math.min(L,40)-rd*1.1;if(sc>bs){bs=sc;best={a,b,d,n,m,L}}}return best}
function portico(e,y0){const w=Math.min(4.2,e.L*.3);for(const u of[-w,-w/3,w/3,w])boxAt(M.white,e.m,e.d,e.n,u-.28,u+.28,2.6,3.15,y0-1,y0+3.9);boxAt(M.cornice,e.m,e.d,e.n,-w-.7,w+.7,-.1,3.5,y0+3.9,y0+4.7);boxAt(M.concrete,e.m,e.d,e.n,-w-1,w+1,-.1,4.4,y0-1.2,y0+.16)}
// real names on the walls
{let put=0,skip=0;const SHOPS=require('./shops')({M,chunk,vert,quad,YR,onRoad,clsAt,props,hash,setTint:t=>{TINT=t}}),BR=require('./brands'),weight=s=>s.cls==='shop'?(BR.brand(s)?100:0)+BR.kind(s.kind).W:s.cls==='hotel'?60:50;const used=new Map(),segs=[];for(const r of records)r.o.forEach((a,i)=>{const b=r.o[(i+1)%r.o.length],L=Math.hypot(b[0]-a[0],b[1]-a[1]);if(L<2.2)return;const s=r.s||(r.s=area(r.o)>0?1:-1),d=[(b[0]-a[0])/L,(b[1]-a[1])/L];segs.push({r,a,b,L,d,n:[d[1]*s,-d[0]*s],s})});const G=new Map();segs.forEach(g=>{const m=[(g.a[0]+g.b[0])/2,(g.a[1]+g.b[1])/2],k=Math.floor(m[0]/60)+','+Math.floor(m[1]/60);(G.get(k)||G.set(k,[]).get(k)).push(g)});
 const roadD=g=>{if(g.rd!==undefined)return g.rd;const m=[(g.a[0]+g.b[0])/2+g.n[0]*1.4,(g.a[1]+g.b[1])/2+g.n[1]*1.4];if(clsAt(...m)===7)return g.rd=90;for(let k=2;k<40;k+=2)if(onRoad(m[0]+g.n[0]*k,m[1]+g.n[1]*k))return g.rd=k;return g.rd=40};
 const doors=[];
 function doorway(g,t,mat){
  const w=mat===M.oldTownDoor?.73:.87;
  if(!g.r.old||t<w||t>g.L-w)return;
  const x=g.a[0]+g.d[0]*t,z=g.a[1]+g.d[1]*t;
  if(doors.some(p=>Math.hypot(x-p[0],z-p[1])<1.9))return;
  const y=YR(x,z)+.07,H=Math.min(2.98,g.r.top-y-.18);
  if(H<2.3)return;
  const c=chunk(mat,x,z),v=(u,h)=>vert(c,[x+g.d[0]*u*w+g.n[0]*.052,y+H*h,z+g.d[1]*u*w+g.n[1]*.052],[g.n[0],0,g.n[1]],[(g.s*u+1)/2,h]);
  quad(c,v(-1,0),v(1,0),v(1,1),v(-1,1));doors.push([x,z]);
 }
 for(const e of osm)if(e.type==='node'&&e.tags?.entrance&&e.tags.entrance!=='no'){
  const x=X(e.lon),z=Z(e.lat);if(!inside(OLDCITY,x,z))continue;
  for(const g of segs)if(g.r.old){
   const dx=x-g.a[0],dz=z-g.a[1],t=dx*g.d[0]+dz*g.d[1];
   if(Math.abs(dx*g.n[0]+dz*g.n[1])<.6&&t>=0&&t<=g.L)doorway(g,t,M.oldTownDoor);
  }
 }
 const INMALL=[286020273,153131528,152991868,152193991,793956928].map(id=>osm.find(e=>e.id===id&&e.type!=='node')).filter(Boolean).map(e=>polys(e)[0].o); // the shops inside Port Baku and Crescent Mall have no boards on the outer walls
 for(const s of SIGNS.slice().sort((a,b)=>weight(b)-weight(a))){const cand=[];if(INMALL.some(r=>inside(r,...s.p)))continue;if(s.id==='n4622594289'||s.id==='local-real-bayil'||s.id==='n4485350291'||s.id==='n9896126923'||s.cls==='fixed'||!inB(s.p[0],s.p[1],10))continue;const kx=Math.floor(s.p[0]/60),kz=Math.floor(s.p[1]/60);let best=null,bs=1e9;const H0=s.id==='n12758903929'?1.22:s.id==='w1082398728'?.57:s.cls==='civic'?.95:s.cls==='hotel'?.9:.68;for(let x=-1;x<2;x++)for(let z=-1;z<2;z++)for(const g of G.get((kx+x)+','+(kz+z))||[]){const t=clamp((s.p[0]-g.a[0])*g.d[0]+(s.p[1]-g.a[1])*g.d[1],0,g.L),q=[g.a[0]+g.d[0]*t,g.a[1]+g.d[1]*t],ds=Math.hypot(q[0]-s.p[0],q[1]-s.p[1]);const anchor=innerBayil.shops.get(s.id)??bayil.anchors.get(s.id);
 if(anchor&&anchor!==g.r.id)continue;if(g.r.face&&g.n[0]*g.r.face[0]+g.n[1]*g.r.face[1]<.9)continue;
 if(ds>(anchor?80:s.area?45:22))continue;const owns=String(g.r.id)===s.id.slice(1)||inside(g.r.o,...s.p);
 if(s.id==='w1082398728'){
  if(g.L<5||g.L>6.5||g.n[0]>-.8)continue;
  best={g,t:g.L/2};bs=-1e6;continue
 }
 if(innerBayil.shops.has(s.id)&&g.L<6)continue;
 const sc=ds+roadD(g)*(innerBayil.shops.has(s.id)?.025:.55)+(g.L<4?6:0)-(owns?60:0);cand.push({g,t,sc});if(sc<bs){bs=sc;best={g,t}}}
  // The museum colonnade has no wall on its outer footprint. Keep its POIs on the map.
  if(best&&bayil.anchors.has(s.id)){
   const en=entry(best.g.r.o);
   const seg=en&&segs.find(z=>z.r===best.g.r&&z.a===en.a);
   if(seg)best={g:seg,t:seg.L/2}
  }
  if(best&&!bayil.anchors.has(s.id)&&s.id!=='w1082398728'&&SHOPS.place(s,cand.filter(c=>c.g.r.id!==25359715&&!c.g.r.photoEdges?.includes(c.g.a)).sort((a,b)=>a.sc-b.sc).slice(0,7),used)){put++;continue}
  if(!best||best.g.r.photoEdges?.includes(best.g.a)||best.g.r.id===25359715){skip++;continue}const{g}=best;let W=Math.min(s.w/64*H0,g.L-.3),H=W/(s.w/64);if(W<1.3){skip++;continue}let t=clamp(best.t,W/2+.1,g.L-W/2-.1),row=0;const iv=used.get(g)||used.set(g,[]).get(g);const hit=(t,r)=>iv.some(([a,b,q])=>q===r&&t-W/2<b&&t+W/2>a);search:for(row=0;row<3;row++)for(let k=0;k<24;k++){const u=t+(k%2?1:-1)*Math.ceil(k/2)*.8;if(u-W/2<0||u+W/2>g.L)continue;if(!hit(u,row)){t=u;break search}}if(row===3){skip++;continue}iv.push([t-W/2,t+W/2,row]);
  if(!row&&s.cls==='shop'&&inside(g.r.o,...s.p))doorway(g,t,/^(restaurant|bar|guest_house|hostel)$/.test(s.kind)?M.oldTownDoor:M.oldTownArch);
  if(innerBayil.shops.has(s.id))console.log('Shop',s.text,g.r.id,g.a,g.b,t);
  const c=[g.a[0]+g.d[0]*t,g.a[1]+g.d[1]*t],off=g.r.id===452521000?.36:g.r.signY?.75:g.r.dyp?1.2:g.r.shop&&!row?.2:.1,y=g.r.id===452521000?YR(c[0]+g.n[0]*.55,c[1]+g.n[1]*.55)+3.26:g.r.signY?g.r.signY+row*1.05+(s.id==='w1082398728'?.02:0):g.r.dyp?g.r.y+7.22:bayil.anchors.has(s.id)?(g.r.doorY??g.r.y)+3.52:(g.r.shop?g.r.y+3.06:Math.max(YR(c[0]+g.n[0],c[1]+g.n[1])+3,g.r.y+2.7))+row*1.05+(s.cls==='shop'?0:.5),D=g.s,ch=chunk(M['names'+s.at],c[0],c[1]),v=(u,h)=>{const sx=D>0?u:-u;return vert(ch,[c[0]+g.d[0]*u*W/2+g.n[0]*off,y+h*H,c[1]+g.d[1]*u*W/2+g.n[1]*off],[g.n[0],0,g.n[1]],[(s.x+(sx+1)/2*s.w)/4096,1-(s.y+64-h*64)/4096])};quad(ch,v(-1,0),v(1,0),v(1,1),v(-1,1));const e=[-1,1].map(u=>[c[0]+g.d[0]*u*W/2,c[1]+g.d[1]*u*W/2]);const k=chunk(M.concrete,c[0],c[1]);quad(k,...[[e[0],0],[e[1],0],[e[1],off],[e[0],off]].map(([p,o])=>vert(k,[p[0]+g.n[0]*o,y+H,p[1]+g.n[1]*o],UP,[0,0])));put++}
 console.log('old town doorways',doors.length);console.log('real name signs',put,'not placed',skip);if(RG)require('./doors')({M,records,shops:SHOPS.list,gates:GATES,YR,onRoad,clsAt,area,hash,chunk,vert,quad,tint:t=>{TINT=t},W:WH});console.log('shop fronts',JSON.stringify(SHOPS.save()));console.log('colours',require('./palette').save(OUT))}
// metro entrances away from station buildings
{const F=SIGNS.find(s=>s.kind==='metro');let n=0;for(const e of osm){if(e.type!=='node'||e.tags?.railway!=='subway_entrance')continue;const x=X(e.lon),z=Z(e.lat);if(!inB(x,z,12)||LM.metro.some(p=>Math.hypot(p[0]-x,p[1]-z)<p[2]))continue;let h=0,bd=1e9;for(let a=0;a<16;a++)for(let k=3;k<40;k+=1.5)if(onRoad(x+Math.sin(a*.3927)*k,z+Math.cos(a*.3927)*k)){if(k<bd){bd=k;h=a*.3927}break}const n0=[Math.sin(h),Math.cos(h)],d=[n0[1],-n0[0]],inW=clsAt(x,z)===7;let c=[x,z];if(inW)for(let k=0;k<25;k+=.5)if(clsAt(x+n0[0]*k,z+n0[1]*k)!==7){c=[x+n0[0]*(k+.4),z+n0[1]*(k+.4)];break}while(onRoad(c[0]+n0[0]*3,c[1]+n0[1]*3)&&!inW&&bd<6){c=[c[0]-n0[0],c[1]-n0[1]];bd++}const y=YR(...c);n++;
  const sign=(o,yb,W,H,dn)=>{const nn=[n0[0]*dn,n0[1]*dn],r=[-d[0]*dn,-d[1]*dn],k=chunk(M['names'+F.at],...c),v=(u,q)=>vert(k,[c[0]+n0[0]*o+r[0]*u*W/2*-1,yb+q*H,c[1]+n0[1]*o+r[1]*u*W/2*-1],[nn[0],0,nn[1]],[(F.x+(1-(u+1)/2)*F.w)/4096,1-(F.y+64-q*64)/4096]);quad(k,v(-1,0),v(1,0),v(1,1),v(-1,1))};
  if(inW){boxAt(M.sandstone,c,d,n0,-3.6,-2.5,-.3,.5,y-1,y+5);boxAt(M.sandstone,c,d,n0,2.5,3.6,-.3,.5,y-1,y+5);boxAt(M.cornice,c,d,n0,-3.9,3.9,-.3,.7,y+3.9,y+5.4);boxAt(M.glass,c,d,n0,-2.5,2.5,-.2,.12,y-.5,y+3.9);sign(.75,y+4.05,4.4,1.2,1)}
  /* free-standing entrances are put up by the game itself (BakuMetro.cpp), away from the stairs of the foot tunnels */}console.log('metro entrances',n)}
// TV tower shaft (OSM only maps the parts above 141 m)
function loft(rings,m,cap){const N=rings[0].length,c=chunk(m,rings[0][0][0],rings[0][0][2]),id=[];rings.forEach((r,j)=>r.forEach((p,i)=>{const a=r[(i+1)%N],b=r[(i+N-1)%N],u=rings[Math.min(j+1,rings.length-1)][i],d=rings[Math.max(j-1,0)][i],s=[a[0]-b[0],a[1]-b[1],a[2]-b[2]],v=[u[0]-d[0],u[1]-d[1],u[2]-d[2]];
  let n=[s[1]*v[2]-s[2]*v[1],s[2]*v[0]-s[0]*v[2],s[0]*v[1]-s[1]*v[0]];const q=Math.hypot(...n);let ox=0,oz=0;for(const k of r){ox+=k[0]/N;oz+=k[2]/N}n=q<1e-6?UP.slice():n.map(k=>k/q);if(n[0]*(p[0]-ox)+n[2]*(p[2]-oz)<0)n=n.map(k=>-k);id.push(vert(c,p,n,[i*.375,p[1]/52]));if(i===N-1)vert(c,r[0],c.n.slice((id[j*N])*3,(id[j*N])*3+3),[N*.375,p[1]/52])}));
 const base=id[0];for(let j=0;j+1<rings.length;j++)for(let i=0;i<N;i++){const k=base+j*(N+1)+i;quad(c,k,k+1,k+N+2,k+N+1)}}
if(land&&!BOUGHT.tvShaft){const p=parts.find(p=>p.e.id===1375055409);let x=0,z=0;for(const a of p.q.o){x+=a[0]/p.q.o.length;z+=a[1]/p.q.o.length}const y=Y(x,z),R=[];for(let j=0;j<=12;j++){const k=j/12,r=9-5*k+7*(1-k)**4;R.push([...Array(20)].map((_,i)=>[x+Math.cos(i*Math.PI/10)*r,y-2+k*146,z+Math.sin(i*Math.PI/10)*r]))}loft(R,M.concrete)}
// Flame Towers
// solid base under every purchased model, from the lowest ground up to its floor
for(const p of PADS)if(p.model){const o=area(p.ring)<0?p.ring.slice().reverse():p.ring;solid({o,h:[]},M.concrete,Math.min(...o.map(q=>YR(...q)))-2,p.level+.04,false,M.flagDeck)}
if(land&&!BOUGHT.flames){const gxm=flames.reduce((s,f)=>s+f.cx/3,0),gzm=flames.reduce((s,f)=>s+f.cz/3,0);for(const f of flames){let r=area(f.r)<0?f.r.slice().reverse():f.r,per=0;const L=r.map((p,i)=>{const q=r[(i+1)%r.length],d=Math.hypot(q[0]-p[0],q[1]-p[1]);per+=d;return d});const N=36,pts=[];for(let k=0;k<N;k++){let s=per*k/N,i=0;while(s>L[i])s-=L[i++];const a=r[i],b=r[(i+1)%r.length],t=s/L[i];pts.push([a[0]+(b[0]-a[0])*t,a[1]+(b[1]-a[1])*t])}
  const rad=Math.sqrt(area(r)/Math.PI),dx=f.cx-gxm,dz=f.cz-gzm,dl=Math.hypot(dx,dz),y0=Math.min(...pts.map(p=>Y(...p)))-1.5,R=[];for(let j=0;j<=44;j++){const t=j/44,s=Math.max(.012,(1+.32*Math.sin(Math.min(1,t/.62)*Math.PI*.5)*(1-t))*Math.pow(1-t**2.3,.85)),o=rad*.55*t**2.2;R.push(pts.map(p=>[f.cx+(p[0]-f.cx)*s+dx/dl*o,y0+t*f.h,f.cz+(p[1]-f.cz)*s+dz/dl*o]))}loft(R,M.flame)}}

// trees
const cls=(x,z)=>C[clamp(Math.floor(z-minZ),0,RH-1)*RW+clamp(Math.floor(x-minX),0,RW-1)];const trees=[];
const tree=(x,z,force)=>{if(!inB(x,z,5)||isSea(x,z)||SBR&&SBR.bare(x,z))return;const k=cls(x,z);if(k===7||k===4||(k===6&&!force))return;trees.push([x,z])};
for(const e of osm){if(e.type==='node'&&e.tags?.natural==='tree')tree(X(e.lon),Z(e.lat));if(e.tags?.natural==='tree_row'){for(const p of split(line(e.geometry),8))tree(...p)}}
const firstSynthetic=trees.length;
// crowns read from the open canopy height map (canopy.js). Only a mapped wood or park where that map shows nothing at all is planted as before
const CANOPY=[];for(const f of fs.readdirSync(P.join(__dirname,'data/full')).filter(f=>/^canopy_\d+\.bin$/.test(f))){const b=fs.readFileSync(P.join(__dirname,'data/full',f)),a=new Float32Array(b.buffer.slice(b.byteOffset,b.byteOffset+b.length));for(let k=0;k<a.length;k+=3)if(inB(a[k],a[k+1],5))CANOPY.push([a[k],a[k+1],a[k+2]])}
const taken=new Set(trees.map(p=>Math.floor(p[0]/4)+','+Math.floor(p[1]/4)));let real=0;for(const p of CANOPY){const k=Math.floor(p[0]/4)+','+Math.floor(p[1]/4);if(taken.has(k)||onRoad(p[0],p[1]))continue;taken.add(k);const n=trees.length;tree(p[0],p[1]);if(trees.length>n)real++}
console.log('real trees',real,'of',CANOPY.length,'mapped by hand',firstSynthetic);
for(const[r,den,holes]of woods){if(CANOPY.some(p=>inside(r,p[0],p[1])))continue;let a=1e9,b=-1e9,c=1e9,d=-1e9;for(const p of r){a=Math.min(a,p[0]);b=Math.max(b,p[0]);c=Math.min(c,p[1]);d=Math.max(d,p[1])}const n=Math.min(6000,(b-a)*(d-c)/den*1.6);for(let i=0;i<n;i++){const x=a+rnd()*(b-a),z=c+rnd()*(d-c);if(inside(r,x,z)&&!holes.some(h=>inside(h,x,z)))tree(x,z)}}
const planted=new Set();if(SBR){console.log('Sea Breeze plants',SBR.planting(tree),JSON.stringify(SBR.stats))}
const boulevard=land?polys(osm.find(e=>e.id===249016043))[0]:{o:[],h:[]};
const LANTERNS=[],DOORS=[],JETS=!land?[]:require('./plaza')({doors:DOORS,M,osm,polys,line,split,nrm,solid,chunk,vert,quad,tri,triangulate,YR,UP,lathe:LM.lathe,grow:LM.grow,face4:LM.face4,boxAt,inside,norm:LM.norm,cross:LM.cross,sub:LM.sub,onRoad,clsAt,isSea,props,lampAt,tree,ribbon,room,inB,ccw:r=>area(r)<0?r.slice().reverse():r.slice(),lanterns:LANTERNS,flame:PADS.find(p=>p.key==='flame')});
if(BVD)BVD.draw({tools:require('./seabreeze').make(SBCTX).tools,M,osm,X,Z,polys,line,split,nrm,YR,isSea,inB,onRoad,clsAt,paint:SBCTX.paint,props,jets:JETS,lathe:LM.lathe,hash,tint:SBCTX.tint,park:boulevard.o,inside});
for(let i=trees.length-1;i>0;i--){const j=Math.floor(rnd()*(i+1));[trees[i],trees[j]]=[trees[j],trees[i]]}trees.length=Math.min(trees.length,RG&&!land?24000:14000);
const seaNear=(x,z)=>{for(let k=0;k<8;k++)if(isSea(x+Math.cos(k*.785)*190,z+Math.sin(k*.785)*190))return true;return false};
let thinned=0;
for(let i=trees.length-1;i>=0;i--){
 const p=trees[i], [x,z]=p;
 if(planted.has(p)&&inside(boulevard.o,x,z)&&!boulevard.h.some(h=>inside(h,x,z))&&hash(Math.floor(x*13)*7919+Math.floor(z*17))<.58){trees.splice(i,1);thinned++}
}
console.log('Boulevard synthetic trees removed',thinned);
if(land)innerBayil.park({osm,line,polys,inside,YR,clsAt,onRoad,trees,props,M,ribbon,boxAt});
if(land)require('./ulubey')({osm,line,polys,inside,props,trees,onRoad,clsAt,YR,boxAt,M,chunk,vert,quad,tri,UP,ribbon,bar,hash});
// street trees on the pavements of the main streets in the centre
if(!CANOPY.length){let n=0;const used=new Set();for(const e of osm){const t=e.tags;if(e.type!=='way'||!/^(motorway|trunk|primary|secondary|tertiary)$/.test(t?.highway||'')||t.tunnel||t.bridge||!e.geometry||NODRAW.has(e.id))continue;const l=split(line(e.geometry),2);let c=0;for(let i=1;i+1<l.length;i++){c+=2;if(c%12)continue;const p=l[i];if(Math.hypot(p[0]-CENTRE[0],p[1]-CENTRE[1])>1700||!inB(...p,8))continue;const N=nrm(l,i);for(const s of[-1,1]){let o=2;while(o<22&&onRoad(p[0]+N[0]*o*s,p[1]+N[1]*o*s))o+=.5;if(o>=22)continue;o+=1.15;const q=[p[0]+N[0]*o*s,p[1]+N[1]*o*s],k=Math.floor(q[0]/6)+','+Math.floor(q[1]/6);if(used.has(k)||onRoad(...q)||isSea(...q)||clsAt(...q)===7||clsAt(p[0]+N[0]*(o+1.3)*s,p[1]+N[1]*(o+1.3)*s)===7||trees.some(t=>Math.abs(t[0]-q[0])<4&&Math.abs(t[1]-q[1])<4))continue;used.add(k);props.push([hash(e.id)<.55?9:0,q[0],YR(...q)-.05,q[1],.72+hash(n+3)*.25,hash(n)*6.28]);n++}}}console.log('Street trees',n)}
const PARKJETS=[];if(land)LMK.details.park({trees,props,ribbon,clsAt,onRoad,jets:PARKJETS});
if(land)bayil.park({osm,line,inside,polys,X,Z,YR,onRoad,clsAt,props,trees,boxAt,M});
for(const[x,z]of trees){if(onRoad(x,z))continue;const f=hash((x*13|0)*7919+(z*17|0)),k=cls(x,z),t=seaNear(x,z)?(f<.18?2:f<.52?8:f<.66?9:f<.74?3:0):k===2?(f<.46?8:f<.58?1:f<.7?3:f<.8?9:0):f<.24?8:f<.32?3:f<.48?9:0;props.push([t,x,Y(x,z)-.05,z,(t===2?.9:.75)+hash(x*91|0)*.55,hash(z*77|0)*6.28])}
if(bayil.street.length||bayil.facades.length){const T0=TINT;const SF=require('./streetFront')({M,chunk,vert,quad,tint:t=>{TINT=t}});let n=0;for(const q of bayil.street)n+=SF(q,false);for(const q of bayil.facades)n+=SF(q,true);TINT=T0;console.log('Yeni Seher fronts',bayil.street.length+bayil.facades.length,'triangles',n)}
// water tanks and dishes on the flat roofs, rubbish containers in the side streets
{const N=JSON.parse(fs.readFileSync(P.join(D,'props.json'))).names,I=k=>N.indexOf(k);let a=0,b=0,c=0;for(const r of records){if(!r.top||r.old||r.own||!r.id||/hotel|office|mosque|landmark|civic|school|uni|hea/.test(r.use||''))continue;const A=Math.abs(area(r.o)),y=r.top,h=y-(r.y||0);if(A<70||h<5||h>62)continue;let x0=1e9,x1=-1e9,z0=1e9,z1=-1e9;for(const p of r.o){x0=Math.min(x0,p[0]);x1=Math.max(x1,p[0]);z0=Math.min(z0,p[1]);z1=Math.max(z1,p[1])}const n=Math.min(7,1+Math.floor(A/190)),s0=Math.abs(r.id|0);for(let i=0;i<n;i++)for(let k=0;k<5;k++){const f=q=>hash(Math.imul(s0+i*131+k*17,7)+q),x=x0+(x1-x0)*f(1),z=z0+(z1-z0)*f(2);if(!inB(x,z,5)||![[0,0],[1.3,0],[-1.3,0],[0,1.3],[0,-1.3]].every(([u,v])=>inside(r.o,x+u,z+v)))continue;const t=f(3);props.push([t<.34?I('tank'):t<.55?I('tankBlue'):I('dish'),x,y+.02,z,.85+.4*f(4),f(5)*6.283]);t<.55?a++:b++;break}}
 let q=0;for(const e of osm){const t=e.tags||{};if(e.type!=='way'||!e.geometry||!/^(residential|service|living_street)$/.test(t.highway||''))continue;const l=split(line(e.geometry),3);for(let i=4;i+2<l.length;i+=1){if(++q%46)continue;const N2=nrm(l,i);for(const s of[1,-1]){let o=2;while(o<14&&onRoad(l[i][0]+N2[0]*o*s,l[i][1]+N2[1]*o*s))o+=.5;const x=l[i][0]+N2[0]*(o+1)*s,z=l[i][1]+N2[1]*(o+1)*s;if(o>=14||!inB(x,z,6)||onRoad(x,z)||isSea(x,z)||clsAt(x,z)===7||clsAt(x+N2[0]*1.4*s,z+N2[1]*1.4*s)===7)continue;const w=Math.atan2(-N2[0]*s,-N2[1]*s);for(const d of[-.8,.8])props.push([I('container'),x+N2[1]*d,YR(x+N2[1]*d,z-N2[0]*d),z-N2[0]*d,1,w]);c+=2;break}}}console.log('roof tanks',a,'dishes',b,'containers',c)}
// light crowns over the pedestrian part of Nizami street
{const id=JSON.parse(fs.readFileSync(P.join(D,'props.json'))).names.indexOf('chandelier');let n=0;for(const e of osm){const t=e.tags||{};if(e.type!=='way'||!e.geometry||t.highway!=='pedestrian'||t.area==='yes'||!/^Nizami küç/i.test(t['name:az']||t.name||''))continue;const l=split(line(e.geometry),2);for(let i=6;i+3<l.length;i+=11){const p=l[i];if(!inB(...p,10))continue;const N=nrm(l,i);props.push([id,p[0],YR(...p)+11.6,p[1],1,Math.atan2(-N[1],N[0])]);n++}}console.log('Nizami light crowns',n)}
if(RG){const q=MEND.props(props,JSON.parse(fs.readFileSync(P.join(D,'props.json'))).names,SEGS,{clsAt,YR});console.log('things taken off the road: moved',q.moved,'removed',q.gone)}
if(process.env.BAKU_AUDIT)require('./audit')({dir:process.env.BAKU_AUDIT,region:RG?RG.id:'city',records,W_,props,names:JSON.parse(fs.readFileSync(P.join(D,'props.json'))).names,own:RG?own:()=>true,YR,area,inside,split,nrm,onRoad});if(process.env.BAKU_AUDIT&&process.env.BAKU_AUDIT_ONLY)process.exit(0);
// ---------- textures
const tx=P.join(OUT,'Textures');fs.mkdirSync(tx,{recursive:true});
{const n=RG&&!land?4096:8192,o=new Uint8Array(n*n*3),col=[[158,150,136],[104,122,66],[84,104,54],[176,166,150],[70,116,128],[178,160,124],[140,134,124],[120,114,106],[96,104,92],[74,74,77]];
 const noise=new Float32Array(65*65).map((_,i)=>hash(i+99));const N=(x,y)=>{const i=x|0,j=y|0,a=x-i,b=y-j,g=(p,q)=>noise[(q%64)*65+p%64];return(g(i,j)*(1-a)+g(i+1,j)*a)*(1-b)+(g(i,j+1)*(1-a)+g(i+1,j+1)*a)*b};
 for(let y=0;y<n;y++)for(let x=0;x<n;x++){const wx=(x+.5)/n*RW|0,wy=(y+.5)/n*RH|0,s=seaMask[wy*RW+wx],c=col[s&&!(SHALLOW&&SHALLOW[wy*RW+wx])?8:s?5:C[wy*RW+wx]],k=.86+.16*N(x/94,y/94)+.1*N(x/14,y/14)+.05*hash(y*n+x),i=((n-1-y)*n+x)*3;for(let q=0;q<3;q++)o[i+q]=clamp(c[q]*k,0,255)}
 require('./ortho').importTiles(o,n,[S0,W0,N0,E0]);
 png.write(P.join(tx,'ground.png'),n,n,o)}
{const k=2,w=Math.floor(RW/k),h=Math.floor(RH/k),o=new Uint8Array(w*h*3),col=[[214,209,196],[176,203,140],[158,190,122],[222,214,196],[150,196,214],[232,220,178],[205,200,190],[156,148,136],[126,178,208],[240,238,232]];for(let y=0;y<h;y++)for(let x=0;x<w;x++){const i=((h-1-y)*k+(k>>1))*RW+x*k+(k>>1);let c=col[seaMask[i]?8:C[i]]||col[0];if(ROADM[i]===1)c=col[9];const s=(C[i]===7&&!seaMask[i]&&i>=RW&&C[i-RW]!==7)?.75:1;for(let q=0;q<3;q++)o[(y*w+x)*3+q]=c[q]*s}png.write(P.join(tx,'cityMap.png'),w,h,o);console.log('map',w,h)}
if(RG)HACP({M,chunk,vert,quad,tri,YR,clsAt,onRoad,inB});
if(RG)require('./districts')({RG,W_,props,names:JSON.parse(fs.readFileSync(P.join(D,'props.json'))).names,onRoad,clsAt,YR,inB,split,nrm,hash});
if(RG)require('./under')({out:P.join(OUT,'foot.json'),LOW,W_,M,chunks,chunk,vert,quad,tri,split,nrm,Y,inB,onRoad,clsAt,props,we,wn,lots,minX,minZ,RW,RH});
// ---------- output
const mine=c=>!RG||c.at&&c.at[0]>=RG.i0&&c.at[0]<RG.i1&&c.at[1]>=RG.j0&&c.at[1]<RG.j1;const list=[...chunks.values()].filter(c=>c.i.length&&mine(c)),bufs=[];const i32=(...a)=>bufs.push(Buffer.from(new Int32Array(a).buffer)),f32=a=>bufs.push(Buffer.from(new Float32Array(a).buffer));
i32(0x554b4142,2,list.length);const stat={};for(const c of list){i32(c.m,c.p.length/3,c.i.length);const nv=c.p.length/3,nb=new Int8Array(nv*4);for(let k=0;k<nv;k++)for(let q=0;q<3;q++)nb[k*4+q]=Math.round(clamp(c.n[k*3+q],-1,1)*127);for(let k=0;k<nv;k++)nb[k*4+3]=c.t[k];f32(c.p);bufs.push(Buffer.from(nb.buffer));f32(c.u);if(nv<=65535){const ix=new Uint16Array(c.i.length+(c.i.length&1));ix.set(c.i);bufs.push(Buffer.from(ix.buffer))}else bufs.push(Buffer.from(new Int32Array(c.i).buffer));const n=Object.keys(M)[c.m];stat[n]=(stat[n]||0)+c.i.length/3}
{const fd=fs.openSync(P.join(OUT,'city.bytes'),'w');for(const b of bufs)fs.writeSync(fd,b);fs.closeSync(fd)}if(RG)fs.writeFileSync(P.join(OUT,'tiles.json'),JSON.stringify(list.map(c=>c.at)));
if(RG){const q=props.filter(p=>own(p[1],p[3]));props.length=0;for(const p of q)props.push(p);const keep=wn.map(p=>own(p[0],p[2])),ix=new Int32Array(wn.length).fill(-1);let n=0;const wn2=[];wn.forEach((p,i)=>{if(keep[i]){ix[i]=n++;wn2.push(p)}});const we2=we.filter(([a,b])=>keep[a]&&keep[b]).map(([a,b])=>[ix[a],ix[b]]);wn.length=we.length=0;for(const p of wn2)wn.push(p);for(const p of we2)we.push(p)}
{const o=[];o.push(Buffer.from(new Int32Array([props.length]).buffer),Buffer.from(new Float32Array(props.flat()).buffer),Buffer.from(new Int32Array([wn.length]).buffer),Buffer.from(new Float32Array(wn.flat()).buffer),Buffer.from(new Int32Array([we.length]).buffer),Buffer.from(new Int32Array(we.flat()).buffer));fs.writeFileSync(P.join(OUT,'street.bytes'),Buffer.concat(o));const pc={};for(const p of props)pc[p[0]]=(pc[p[0]]||0)+1;console.log('props',pc);
if(!calib.length)calib.push([1,1]);const r=calib.map(([a,b])=>a/b).sort((a,b)=>a-b);console.log('levels/satellite height ratio',[.1,.25,.5,.75,.9].map(q=>r[r.length*q|0].toFixed(2)).join(' '),'n',r.length)}
const find=(re,...ex)=>{const e=osm.find(e=>e.tags&&re.test([e.tags.name,e.tags['name:az'],e.tags['name:en']].join('|')));if(!e)return null;const g=e.geometry||e.members?.flatMap(m=>m.geometry||[])||[e];let x=0,z=0;for(const p of g){x+=X(p.lon)/g.length;z+=Z(p.lat)/g.length}return[x,z]};
const near=(x,z)=>{let b,d=1e9;for(const e of edges){if(e[2]<6)continue;const a=nodes[e[0]],c=nodes[e[1]],q=Math.hypot((a[0]+c[0])/2-x,(a[1]+c[1])/2-z);if(q<d&&Math.hypot(a[0]-c[0],a[1]-c[1])>8){d=q;b=e}}const a=nodes[b[0]],c=nodes[b[1]];return[(a[0]+c[0])/2,(a[1]+c[1])/2,Math.atan2(c[0]-a[0],c[1]-a[1])*180/Math.PI]};
const at=id=>{const e=osm.find(e=>e.id===id);if(!e)return null;const g=e.geometry;let x=0,z=0;for(const p of g){x+=X(p.lon)/g.length;z+=Z(p.lat)/g.length}return[x,z]};
const osmNames=new Map(osm.filter(e=>e.tags?.name||e.tags?.['name:az']).map(e=>[e.id,e.tags['name:az']||e.tags.name]));
const FT=flames[0]||{cx:0,cz:0};const places=!land?[]:[['Alov Qüllələri',[FT.cx,FT.cz]],['Qız Qalası',[X(49.8372),Z(40.3661)]],[osmNames.get(299450008)||'Şirvanşahlar sarayı',at(299450008)],[osmNames.get(732972138)||'Dəniz Mall',at(732972138)],[osmNames.get(355136732)||'Su İdmanı Sarayı',at(355136732)],[osmNames.get(249204041)||'Bakı Kristal Zalı',at(249204041)],[osmNames.get(152301644)||'Dövlət Bayrağı Meydanı',at(152301644)],[osmNames.get(152192493)||'Park Bulvar',at(152192493)],[osmNames.get(188605211)||'28 Mall',at(188605211)],[osmNames.get(286020273)||'Port Baku Mall',at(286020273)],[osmNames.get(793956928)||'Crescent Mall',at(793956928)],[osmNames.get(383798607)||'Nizami Mall',at(383798607)],['AF Mall',[X(49.84162),Z(40.37644)]],[osmNames.get(253082269)||'Xalça Muzeyi',at(253082269)],[osmNames.get(152809510)||'Hökumət Evi',at(152809510)],[osmNames.get(25402557)||'Dəniz Vağzalı',at(25402557)],[osmNames.get(152190848)||'Filarmoniya',at(152190848)],[osmNames.get(152184311)||'Kukla Teatrı',at(152184311)],[osmNames.get(174900792)||'Təzəpir Məscidi',at(174900792)],['Teleqüllə',[X(49.8233),Z(40.3515)]],['Bayıl',[X(49.8325),Z(40.3445)]]].filter(p=>p[1]&&inB(...p[1],20));
const r2=v=>Math.round(v*100)/100;
console.log('street lamps',lampN);
fs.writeFileSync(P.join(OUT,'mapNames.json'),JSON.stringify(require('./map-names')(osm,{minX,minZ,maxX,maxZ})));
fs.writeFileSync(P.join(OUT,'cityinfo.json'),JSON.stringify({minX,minZ,maxX,maxZ,jets:JETS.concat(PARKJETS).map(j=>({x:r2(j[0]),y:r2(j[1]),z:r2(j[2]),h:j[3],r:j[4]})),doors:DOORS.map(d=>({...d,x:r2(d.x),y:r2(d.y),z:r2(d.z)})),lanterns:LANTERNS.map(p=>({x:r2(p[0]),y:r2(p[1]),z:r2(p[2])})),street:bayil.street,facades:bayil.facades,bayilFronts:bayil.fronts,places:places.map(([name,p])=>{const n=near(...p);return{name,x:r2(n[0]),y:r2(YR(n[0],n[1])),z:r2(n[1]),heading:r2(n[2])}}),own:RG?nodes.map(p=>own(p[0],p[1])?1:0):undefined,nodes:nodes.map((p,i)=>({x:r2(p[0]),y:r2(YR(...p)+.25+ease(BR.nodes[nodeId[i]]||0,(BR.nodes[nodeId[i]]||0)>6.3?11.4:6.2)-(LOW.nodes[nodeId[i]]||0)),z:r2(p[1])})),edges:edges.map(e=>({a:e[0],b:e[1],w:r2(e[2]),one:e[3],name:e[4],lanes:e[5],directionLanes:e[6],speedKmh:Number(e[7].t.maxspeed)||0,way:e[7].e.id,surface:e[7].t.surface||""})),signals:signals.map(g=>({edge:g.e,back:r2(g.back),x:r2(g.x),y:r2(g.y),z:r2(g.z),heading:r2(g.h*180/Math.PI),group:g.c,phase:g.p})),lots:lots.map(l=>({x:r2(l[0]),z:r2(l[1]),yaw:r2(l[2])}))}));
let hm=0;for(const h of H)hm=Math.max(hm,h);
if(DRESS)console.log('Dressed houses',DRESS.st);if(FRONTS)console.log('Fronts',FRONTS.st);if(TOWERS)console.log('Blocks of flats',TOWERS.st);
console.log({ml,mlSkipped,SX,SZ,SEA,maxGround:hm,flameGround:Y(FT.cx,FT.cz),seaShare:seaMask.reduce((a,b)=>a+b,0)/seaMask.length,roads,nb,badTri,areaErr,trees:trees.length,chunks:list.length,nodes:nodes.length,edges:edges.length,MB:fs.statSync(P.join(OUT,'city.bytes')).size/1e6,places:places.map(p=>p[0]).join(', ')});console.log(stat);console.log('Bayil',JSON.stringify(bayil.stats));
