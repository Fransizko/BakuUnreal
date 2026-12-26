// State Flag Square (Dövlət Bayrağı Meydanı): two-tier dark stone platform, three stairways, gate blocks,
// raised wall lettering and the 162 m pole. Plan from OSM (outline, steps, ramp, gate buildings); heights estimated from photos and shadows.
const fs=require('fs'),P=require('path');
module.exports=function({M,solid,chunk,vert,quad,tri,triangulate,YR,X,Z,UP,area,lathe,grow,face4,norm,cross,sub}){
 const len=v=>Math.hypot(v[0],v[1]),unit=v=>{const l=len(v)||1;return[v[0]/l,v[1]/l]};
 const C=[[438,-2271],[463,-2260],[475,-2258],[484,-2259],[493,-2263],[503,-2270],[509,-2279],[521,-2300],[537,-2332],[543,-2344],[569,-2391],[590,-2436],[595,-2449],[597,-2460],[596,-2470],[593,-2480],[589,-2489],[579,-2499],[536,-2523],[515,-2533],[492,-2546],[482,-2549],[474,-2550],[464,-2548],[449,-2542],[436,-2531],[391,-2438],[347,-2356],[346,-2347],[347,-2337],[351,-2325],[356,-2318],[362,-2312],[389,-2296]];
 const NB=[[389,-2296],[385,-2287],[385,-2282],[387,-2278],[391,-2273],[388,-2265],[387,-2261],[388,-2258],[389,-2254],[392,-2251],[395,-2248],[398,-2247],[402,-2246],[406,-2246],[410,-2247],[413,-2249],[417,-2252],[422,-2261],[426,-2260],[431,-2262],[435,-2266],[438,-2271],[434,-2276],[391,-2300]];
 const EB=[[569,-2391],[580,-2386],[583,-2382],[584,-2379],[583,-2375],[589,-2369],[591,-2367],[593,-2364],[594,-2358],[594,-2355],[593,-2352],[591,-2350],[590,-2347],[587,-2345],[585,-2343],[579,-2342],[576,-2342],[573,-2342],[566,-2346],[563,-2343],[559,-2341],[553,-2341],[543,-2344],[539,-2346],[565,-2393]];
 const SB=[[536,-2523],[537,-2528],[536,-2533],[526,-2539],[521,-2537],[518,-2536],[515,-2533],[514,-2529],[534,-2519]];
 const ccw=r=>area(r)<0?r.slice().reverse():r.slice();
 // cut a stairway out of a ring: p = inner end, d = outward direction, W = half width
 const notch=(ring,p,dir,W)=>{const r=ccw(ring),d=unit(dir),n=[-d[1],d[0]],N=r.length,st=q=>[(q[0]-p[0])*d[0]+(q[1]-p[1])*d[1],(q[0]-p[0])*n[0]+(q[1]-p[1])*n[1]];
  const hit=t=>{let b=null;for(let i=0;i<N;i++){const a=st(r[i]),c=st(r[(i+1)%N]);if((a[1]-t)*(c[1]-t)>0||a[1]===c[1])continue;const k=(t-a[1])/(c[1]-a[1]),s=a[0]+(c[0]-a[0])*k;if(s>0&&(!b||s>b.s))b={i,s}}if(!b)throw Error('stair does not meet the wall');return b};
  const lo=hit(-W),hi=hit(W),pt=(s,t)=>[p[0]+d[0]*s+n[0]*t,p[1]+d[1]*s+n[1]*t],o=[pt(lo.s,-W),pt(0,-W),pt(0,W),pt(hi.s,W)];for(let i=(hi.i+1)%N;;i=(i+1)%N){o.push(r[i]);if(i===lo.i)break}return o};
 let g=-1e9,b0=1e9;for(const q of[...C,...NB,...EB]){g=Math.max(g,YR(...q));b0=Math.min(b0,YR(...q))}g+=.15;const B=b0-2,H1=g+9,H2=g+15.5,HB=g+6.2,ST=M.flagStone,DK=M.flagDeck;
 const N1=[[398,-2247],[409,-2272]],N2=[[411,-2276],[417,-2292]],N3=[[421,-2301],[429,-2321]],E1=[[593,-2352],[566,-2364]],E2=[[558,-2367],[546,-2372]],E3=[[541,-2375],[515,-2386]],W1=[[379,-2444],[406,-2431]];
 const out=f=>[f[0][0]-f[1][0],f[0][1]-f[1][1]],SW=11.5,WW=6.5;
 const at=(f,y0,y1,y)=>{const t=(y-y0)/(y1-y0);return[f[0][0]+(f[1][0]-f[0][0])*t,f[0][1]+(f[1][1]-f[0][1])*t]};
 const wIn=at(W1,g,H2,H1+.4);
 const low=notch(notch(notch(C,N2[1],out(N2),SW),E2[1],out(E2),SW),wIn,out(W1),WW);solid({o:low,h:[]},ST,B,H1,false,DK);
 const top=notch(notch(notch(grow(ccw(C),-3.4),N3[1],out(N3),SW),E3[1],out(E3),SW),W1[1],out(W1),WW);solid({o:top,h:[]},ST,H1-.3,H2,false,DK);
 const nb=notch(NB,N1[1],out(N1),SW),eb=notch(EB,E1[1],out(E1),SW);solid({o:nb,h:[]},ST,B,HB,false,DK);solid({o:eb,h:[]},ST,B,HB,false,DK);solid({o:ccw(SB),h:[]},ST,B,HB,false,DK);
 // steps and landings
 const strip=(a,b,W,y0,y1)=>{const d=unit([b[0]-a[0],b[1]-a[1]]),n=[-d[1],d[0]];solid({o:ccw([[a[0]+n[0]*W,a[1]+n[1]*W],[a[0]-n[0]*W,a[1]-n[1]*W],[b[0]-n[0]*W,b[1]-n[1]*W],[b[0]+n[0]*W,b[1]+n[1]*W]]),h:[]},DK,y0,y1,false,DK)};
 const flight=(f,y0,y1,W,base)=>{const n=Math.round((y1-y0)/.165),q=t=>[f[0][0]+(f[1][0]-f[0][0])*t,f[0][1]+(f[1][1]-f[0][1])*t];for(let j=0;j<n;j++)strip(q(j/n),q((j+1)/n),W,base,y0+(y1-y0)*(j+1)/n)};
 for(const[a,b,c]of[[N1,N2,N3],[E1,E2,E3]]){flight(a,g,HB,SW-.02,B);strip(a[1],b[0],SW-.02,B,HB);flight(b,HB,H1,SW-.02,B);flight(c,H1,H2,SW-.02,H1-.3)}flight(W1,g,H2,WW-.02,B);
 // railings on the edges, left open where stairs and the ramp arrive
 const mouths=[N1[1],E1[1],N2[1],E2[1],wIn,N3[1],E3[1],W1[1]];const rail=(ring,y)=>{for(let i=0;i<ring.length;i++){const a=ring[i],b=ring[(i+1)%ring.length],L=len([b[0]-a[0],b[1]-a[1]]),m=[(a[0]+b[0])/2,(a[1]+b[1])/2];if(L<.6||mouths.some(p=>len([p[0]-m[0],p[1]-m[1]])<.6))continue;const d=unit([b[0]-a[0],b[1]-a[1]]),n=[-d[1],d[0]],box=(u0,u1,w,h0,h1)=>solid({o:ccw([[a[0]+d[0]*u0+n[0]*.25,a[1]+d[1]*u0+n[1]*.25],[a[0]+d[0]*u1+n[0]*.25,a[1]+d[1]*u1+n[1]*.25],[a[0]+d[0]*u1+n[0]*(.25+w),a[1]+d[1]*u1+n[1]*(.25+w)],[a[0]+d[0]*u0+n[0]*(.25+w),a[1]+d[1]*u0+n[1]*(.25+w)]]),h:[]},M.metal,h0,h1,false,M.metal);box(0,L,.07,y+1.02,y+1.1);box(0,L,.04,y+.5,y+.55);for(let u=0;u<L;u+=2.8)box(u,Math.min(L,u+.07),.07,y,y+1.02)}};
 rail(low,H1);rail(top,H2);rail(nb,HB);rail(eb,HB);
 // gate blocks: lower storey flush with the plan, upper wall set back 1.2 m and tied into the platform
 const gates=[[[586,-2401],[600,-2431],[590,-2436],[576,-2406]],[[533,-2295],[548,-2326],[537,-2332],[521,-2300]]].map(q=>{const[a,b,c,d]=q,e=unit([(a[0]+b[0]-c[0]-d[0])/2,(a[1]+b[1]-c[1]-d[1])/2]),al=unit([b[0]-a[0],b[1]-a[1]]);solid({o:ccw(q),h:[]},ST,B,H1,false,DK);const up=[[a[0]-e[0]*1.2+al[0]*.8,a[1]-e[1]*1.2+al[1]*.8],[b[0]-e[0]*1.2-al[0]*.8,b[1]-e[1]*1.2-al[1]*.8],[c[0]-e[0]*5-al[0]*.8,c[1]-e[1]*5-al[1]*.8],[d[0]-e[0]*5+al[0]*.8,d[1]-e[1]*5+al[1]*.8]];solid({o:ccw(up),h:[]},ST,H1-.2,H2+.03,false,DK);rail(ccw(q),H1);return{e,al,up,c:[(up[0][0]+up[1][0]+up[2][0]+up[3][0])/4,(up[0][1]+up[1][1]+up[2][1]+up[3][1])/4]}});
 // raised letters on the gate wall facing Crystal Hall
 {const G=gates[0],e=G.e,r=[-e[1],e[0]],O=[(G.up[0][0]+G.up[1][0])/2,(G.up[0][1]+G.up[1][1])/2],T=JSON.parse(fs.readFileSync(P.join(__dirname,'data/flag_letters.json'))),ins=(q,x,y)=>{let c=false;for(let i=0,j=q.length-1;i<q.length;j=i++)if((q[i][1]>y)!==(q[j][1]>y)&&x<(q[j][0]-q[i][0])*(y-q[i][1])/(q[j][1]-q[i][1])+q[i][0])c=!c;return c};
  T.forEach((l,row)=>{const s=1.95/66.2,xs=l.rings.flat().map(p=>p[0]),mid=(Math.min(...xs)+Math.max(...xs))/2,by=H1+(row?.85:3.55);const pos=(p,o)=>[O[0]+r[0]*(p[0]-mid)*s+e[0]*o,by+(p[1]+89.1)*s,O[1]+r[1]*(p[0]-mid)*s+e[1]*o];
   const rings=l.rings.filter(q=>q.length>2),A=q=>Math.abs(area(q)),depth=rings.map((q,i)=>rings.filter((w,j)=>j!==i&&A(w)>A(q)&&ins(w,...q[0])).length);
   rings.forEach((q,i)=>{const F=.42,K=chunk(M.white,...O);if(depth[i]%2===0){const holes=rings.filter((w,j)=>depth[j]===depth[i]+1&&ins(q,...w[0]));const t=triangulate(ccw(q),holes.map(h=>ccw(h).reverse()));for(const v of t.t)tri(K,...v.map(p=>vert(K,pos(p,F),[e[0],0,e[1]],[.1,.1])))}
    const c=ccw(q),sg=depth[i]%2?-1:1;for(let k=0;k<c.length;k++){const a=c[k],b=c[(k+1)%c.length],d=[b[0]-a[0],b[1]-a[1]],L=len(d);if(L<.01)continue;const nx=d[1]/L*sg,ny=-d[0]/L*sg,N=[r[0]*nx,ny,r[1]*nx];quad(K,vert(K,pos(a,.0),N,[0,0]),vert(K,pos(b,.0),N,[0,0]),vert(K,pos(b,F),N,[0,0]),vert(K,pos(a,F),N,[0,0]))}})})}
 // lattice masts over the gates
 const bar=(a,b,w)=>{const q=norm(sub(b,a)),s=norm(cross(q,Math.abs(q[1])>.9?[1,0,0]:UP)),t=norm(cross(q,s)),c=(p,i)=>p.map((v,k)=>v+(s[k]*(i%3?1:-1)+t[k]*(i<2?1:-1))*w/2),m=a.map((v,k)=>(v+b[k])/2);for(let i=0;i<4;i++)face4(M.white,c(a,i),c(b,i),c(b,(i+1)%4),c(a,(i+1)%4),m,true)};
 for(const G of gates){const w=t=>1.7*(1-t)+.35*t,pt=(i,t)=>{const s=w(t),u=i<2?-1:1,v=i%3?1:-1;return[G.c[0]+(G.al[0]*u+G.e[0]*v)*s,H2+27*t,G.c[1]+(G.al[1]*u+G.e[1]*v)*s]};for(let k=0;k<9;k++)for(let i=0;i<4;i++){bar(pt(i,k/9),pt(i,(k+1)/9),.16);bar(pt(i,k/9),pt((i+1)%4,(k+1)/9),.09);bar(pt(i,(k+1)/9),pt((i+1)%4,(k+1)/9),.09)}}
 // pole and flag
 const x=X(49.845112),z=Z(40.3443788),T=H2+162;lathe(x,z,[[26,H2-.1],[26,H2+.45],[25.6,H2+.5],[11,H2+2.4],[4.2,H2+3.1],[2.6,H2+3.5]],M.white,8);lathe(x,z,[[1.6,H2+3.2],[1.55,H2+45],[1.15,H2+110],[.65,T-1],[.9,T-.6],[.9,T-.1],[0,T]],M.white,18);
 const f=[];for(let j=0;j<=6;j++)f.push([...Array(29)].map((_,i)=>{const u=i/28,w=Math.sin(u*9)*3*u;return[x+.8+u*68,T-37+j/6*35-u*u*7+w*.25,z-u*14+w]}));const ch=chunk(M.flag,x,z);for(const s of[1,-1])for(let j=0;j<6;j++)for(let i=0;i<28;i++){const v=(a,b)=>vert(ch,f[a][b],[.3*s,0,s*.95],[s>0?b/28:b/28,a/6]);quad(ch,v(j,i),v(j,i+1),v(j+1,i+1),v(j+1,i))}
 console.log('Flag square',{ground:+g.toFixed(1),ledge:+H1.toFixed(1),deck:+H2.toFixed(1),poleTop:+T.toFixed(1)});return{H2};
};
