// Software render of city.bytes with Unity's culling rule. node preview.js out.png ex ey ez tx ty tz [fov]
const fs=require('fs'),P=require('path'),png=require('./png'),R=P.join(__dirname,'../Assets/Baku/Resources');
const[out,ex,ey,ez,tx,ty,tz,fov=60]=process.argv.slice(2).map((v,i)=>i?+v:v),W=1000,H=600,b=fs.readFileSync(P.join(R,'city.bytes'));
const mt=[...fs.readFileSync(P.join(__dirname,'build_city.js'),'utf8').match(/const M=\{([^}]*)\}/)[1].matchAll(/(\w+):(\d+)/g)];const names=[];for(const[,n,i]of mt)names[i]=n;
const flat={blueGlass:[40,86,140],brickRed:[140,64,48],woodPanel:[112,70,42],zinc:[112,128,146],govStone:[205,184,146],pane:[38,50,62],plasterYellow:[222,178,96],scalePave:[158,156,150],flowers:[190,70,110],mirror:[190,200,210],pool:[70,140,165],bulb:[255,235,190],trim:[40,42,44],flagStone:[74,75,76],flagDeck:[158,157,154],ulubeyTurf:[43,109,79],ulubeyCourt:[145,65,61],ulubeyGrass:[119,137,75],aquaticGlass:[44,84,100],aquaticSilver:[194,201,205],bayilBronze:[103,88,73],bayilStone:[207,193,164],bayilTrim:[127,118,107],asphalt:[62,62,64],paving:[176,164,146],marking:[235,235,230],hedge:[60,90,40],ballast:[110,104,96],sandstone:[196,172,130]};const T=names.map(n=>{if(!n)return{w:1,h:1,c:3,d:[255,0,255]};if(flat[n])return{w:1,h:1,c:3,d:flat[n]};try{return png.read(P.join(R,'Textures',n+'.png'))}catch{return{w:1,h:1,c:3,d:[200,180,150]}}});
const img=new Uint8Array(W*H*3),zb=new Float32Array(W*H);const nz=v=>{const l=Math.hypot(...v);return v.map(a=>a/l)},cx=(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]],dt=(a,b)=>a[0]*b[0]+a[1]*b[1]+a[2]*b[2];
const F=nz([tx-ex,ty-ey,tz-ez]),RR=nz(cx([0,1,0],F)),U=cx(F,RR),f=H/2/Math.tan(fov*Math.PI/360),L=nz([.5,.7,-.45]);
for(let i=0;i<W*H;i++){const y=(i/W|0),d=[0,1,2].map(k=>F[k]*f+RR[k]*(i%W-W/2)+U[k]*(H/2-y));const t=d[1]<0?-ey/d[1]:0;let c=[150+y*.1,185+y*.06,222];if(t>0&&t<9000){c=[58,98,118];zb[i]=1/(t*f)}img.set(c,i*3)}
let o=12;const n=b.readInt32LE(8);for(let q=0;q<n;q++){const m=b.readInt32LE(o),nv=b.readInt32LE(o+4),ni=b.readInt32LE(o+8);o+=12;const fa=(k)=>{const a=new Float32Array(b.buffer.slice(b.byteOffset+o,b.byteOffset+o+nv*k*4));o+=nv*k*4;return a};const p=fa(3),nb=new Int8Array(b.buffer.slice(b.byteOffset+o,b.byteOffset+o+nv*4));o+=nv*4;const N=new Float32Array((nv+2)*3);for(let i=0;i<nv;i++)for(let e=0;e<3;e++)N[i*3+e]=nb[i*4+e]/127;const u=new Float32Array((nv+2)*2);u.set(fa(2));let ix;if(nv<=65535){ix=new Uint16Array(b.buffer.slice(b.byteOffset+o,b.byteOffset+o+ni*2));o+=(ni+1>>1)*4}else{ix=new Int32Array(b.buffer.slice(b.byteOffset+o,b.byteOffset+o+ni*4));o+=ni*4}const t=T[m];
 for(let i=0;i<ni;i+=3){const poly=[0,1,2].map(k=>{const j=ix[i+k]*3,d=[p[j]-ex,p[j+1]-ey,p[j+2]-ez],z=dt(d,F);return[W/2+dt(d,RR)/z*f,H/2-dt(d,U)/z*f,1/z,z,ix[i+k],dt(d,RR)*f,dt(d,U)*f]});if(poly.every(a=>a[3]<.15))continue;
 // Clip straddling triangles in camera space before projecting.
 let clipped=poly;
 if(poly.some(a=>a[3]<.15)){
  clipped=[];let j=nv;
  for(let k=0;k<3;k++){
   const a=poly[k],b=poly[(k+1)%3];
   if(a[3]>=.15)clipped.push(a);
   if((a[3]<.15)===(b[3]<.15))continue;
   const t=(.15-a[3])/(b[3]-a[3]);
   for(const [array,n] of [[u,2],[N,3]])for(let c=0;c<n;c++)
    array[j*n+c]=(1-t)*array[a[4]*n+c]+t*array[b[4]*n+c];
   const project=k=>((1-t)*a[5+k]+t*b[5+k])/.15;
   clipped.push([W/2+project(0),H/2-project(1),1/.15,.15,j++]);
  }
 }
 for(let fan=2;fan<clipped.length;fan++){
 const v=[clipped[0],clipped[fan-1],clipped[fan]];
 const A=(v[1][0]-v[0][0])*(v[2][1]-v[0][1])-(v[1][1]-v[0][1])*(v[2][0]-v[0][0]);if(A<=0)continue;
  const x0=Math.max(0,Math.ceil(Math.min(v[0][0],v[1][0],v[2][0]))),x1=Math.min(W-1,Math.max(v[0][0],v[1][0],v[2][0])),y0=Math.max(0,Math.ceil(Math.min(v[0][1],v[1][1],v[2][1]))),y1=Math.min(H-1,Math.max(v[0][1],v[1][1],v[2][1]));
  for(let y=y0;y<=y1;y++)for(let x=x0;x<=x1;x++){const a=((v[1][0]-x)*(v[2][1]-y)-(v[1][1]-y)*(v[2][0]-x))/A,c=((v[2][0]-x)*(v[0][1]-y)-(v[2][1]-y)*(v[0][0]-x))/A,d=1-a-c;if(a<0||c<0||d<0)continue;const w=a*v[0][2]+c*v[1][2]+d*v[2][2],k=y*W+x;if(w<=zb[k])continue;if(names[m]==='railing'&&((u[v[0][4]*2]*8)%1+1)%1>.5&&false)continue;zb[k]=w;const g=[a*v[0][2]/w,c*v[1][2]/w,d*v[2][2]/w];let s=0,r=0,l=0;for(let e=0;e<3;e++){const j=v[e][4];s+=u[j*2]*g[e];r+=u[j*2+1]*g[e];l+=(N[j*3]*L[0]+N[j*3+1]*L[1]+N[j*3+2]*L[2])*g[e]}
   const X=Math.min(t.w-1,(s-Math.floor(s))*t.w|0),Y=Math.min(t.h-1,(1-(r-Math.floor(r)))*t.h|0),h=(Y*t.w+X)*t.c,q=.5+.62*Math.max(0,l),fog=Math.min(.7,1/w/6000);for(let e=0;e<3;e++)img[k*3+e]=Math.min(255,t.d[h+e]*q)*(1-fog)+[178,202,224][e]*fog}}}
}
png.write(out,W,H,img);
