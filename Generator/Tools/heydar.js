// Heydər Əliyev Mərkəzi. OSM konturu və foto üzrə təxmini dam profili.
module.exports=({o,YR,M,chunk,vert,quad,tri})=>{
 const PK=o.reduce((a,b)=>a[1]>b[1]?a:b),eN=[.738,-.675],eW=[-.675,-.738];
 const n=o.length,idx=p=>o.reduce((b,q,i)=>Math.hypot(q[0]-p[0],q[1]-p[1])<Math.hypot(o[b][0]-p[0],o[b][1]-p[1])?i:b,0);
 const ss=t=>t<=0?0:t>=1?1:t*t*(3-2*t);
 const bell=(x,w)=>Math.exp(-((x/w)**2));
 const local=(x,z)=>[eN,eW].map(d=>(x-PK[0])*d[0]+(z-PK[1])*d[1]);
 const seg=(x,z,i)=>{const a=o[i],b=o[(i+1)%n],dx=b[0]-a[0],dz=b[1]-a[1],t=Math.max(0,Math.min(1,((x-a[0])*dx+(z-a[1])*dz)/(dx*dx+dz*dz||1))),p=[a[0]+dx*t,a[1]+dz*t];return[Math.hypot(p[0]-x,p[1]-z),p]};
 const ins=(x,z)=>{let c=false;for(let i=0,j=n-1;i<n;j=i++)if((o[i][1]>z)!==(o[j][1]>z)&&x<(o[j][0]-o[i][0])*(z-o[i][1])/(o[j][1]-o[i][1])+o[i][0])c=!c;return c};
 const world=(p,q)=>[0,1].map(i=>PK[i]+(p*eN[i]+q*eW[i])/(eN[0]**2+eN[1]**2));
 // Daxili həyətin ucu girişə tərəf daralır.
 const courtPoint=a=>{
   const t=Math.sin(a);
   return world(32-6*t+17*Math.cos(a)*(1-.38*t),116+30*t);
 };
 const court=(x,z)=>{
   const [p,q]=local(x,z),t=(q-116)/30;
   if(Math.abs(t)>1.08)return null;
   const u=(p-32+6*t)/(17*(1-.38*t));
   if(u*u+t*t>=1)return null;
   return courtPoint(Math.atan2(t,u));
 };
 // Qatların başlanğıcı uzun şərq kənarında, hər biri ayrı radiusla.
 const grooves=[30,61,92].map(d=>[103+.423*d,148-.906*d]);
 function channel(p,q){
   let depth=0;
   for(const [a,b] of grooves){
     const r=(a-p)/57;
     if(r<0||r>1)continue;
     const width=1.75*(1-r)+.55;
     const distance=q-b-12*r+12*r*r;
     depth=Math.max(depth,3.4*ss((1-r)*1.5)*ss(r*8)*bell(distance,width));
   }
   return depth;
 }
 // Damı parkdan girişə doğru üç en kəsiyi ilə birləşdiririk.
 const high=(x,z)=>{
   const [p,q]=local(x,z);
   const peak=56*bell(q,51)*(.10+.90*bell(p,36));
   const rear=13+peak+5*bell(p-112,42)+4*bell(q-84,44);
   // İki tağ arasında örtüyün özü meydana qədər enir.
   const dip=16.9*bell(p-28,16)*ss((q-117)/54);
   const hall=17+23*bell(p-64,p<64?20:14)-dip;
   const t=ss((q-88)/84)*(1-ss((p-77)/26));
   return rear*(1-t)+hall*t+4.2*bell(p-116,34)*bell(q-76,62);
 };
 const S=.68,x0=Math.min(...o.map(p=>p[0]))-S,x1=Math.max(...o.map(p=>p[0]))+S,z0=Math.min(...o.map(p=>p[1]))-S,z1=Math.max(...o.map(p=>p[1]))+S,W=Math.ceil((x1-x0)/S),H=Math.ceil((z1-z0)/S),g=[];
 for(let j=0;j<=H;j++){g.push([]);for(let i=0;i<=W;i++){let x=x0+i*S,z=z0+j*S,in0=ins(x,z);const inner=court(x,z);
 if(inner){
   if(Math.hypot(inner[0]-x,inner[1]-z)>3*S){g[j].push(null);continue}
   [x,z]=inner;in0=false;
 }else if(!in0){let b=[1e9,[x,z]];for(let k=0;k<n;k++){const c=seg(x,z,k);if(c[0]<b[0])b=c}if(b[0]<S*1.5){x=b[1][0];z=b[1][1]}else{g[j].push(null);continue}}const h=high(x,z);g[j].push({p:[x,YR(x,z)+h,z],in0,h})}}
 // creases between the sides are rounded; the open edges and the ground line stay where they are
 for(let j=0;j<=H;j++)for(let i=0;i<=W;i++){const c=g[j][i];if(!c)continue;let r=1e9;for(let k=0;k<n;k++)r=Math.min(r,seg(c.p[0],c.p[2],k)[0]);const [p,q]=local(c.p[0],c.p[2]);
 if(p<56&&q>78&&q<151)r=Math.min(r,Math.abs(Math.hypot((p-32+6*(q-116)/30)/(17*(1-.38*(q-116)/30)),(q-116)/30)-1)*12);
 c.k=!c.in0?0:Math.min(1,Math.max(0,(r-1)/9))}
 for(let t=0;t<56;t++){const N=[];for(let j=0;j<=H;j++)for(let i=0;i<=W;i++){const c=g[j][i];if(!c||!c.k)continue;let a=0,b=0;for(const q of[g[j][i-1],g[j][i+1],g[j-1]?.[i],g[j+1]?.[i]])if(q){a+=q.h;b++}N.push([c,c.h+(a/b-c.h)*.7*c.k])}for(const[c,h]of N)c.h=h}
 for(const R of g)for(const c of R)if(c){
   c.slot=channel(...local(c.p[0],c.p[2]));
   c.p[1]=YR(c.p[0],c.p[2])+c.h-c.slot;
 }
 // smooth normals from the finished surface
 const V=(a,b)=>a.map((v,i)=>v-b[i]),X=(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]],U=v=>{const l=Math.hypot(...v)||1;return v.map(q=>q/l)};
 for(let j=0;j<=H;j++)for(let i=0;i<=W;i++){const c=g[j][i];if(!c)continue;const G=(a,b)=>g[a]?.[b]?.p,l=G(j,i-1)||c.p,r=G(j,i+1)||c.p,u=G(j-1,i)||c.p,d=G(j+1,i)||c.p;let m=X(V(d,u),V(r,l));if(m[1]<0)m=m.map(v=>-v);c.n=Math.hypot(...m)<1e-5?[0,1,0]:U(m)}
 let tris=0;
 // Şüşə ilə ağ panelin sərhədini üçbucağın içində kəsirik.
 // Sərhəddə hər iki material eyni nöqtədən istifadə edir.
 function roofFace(face,m){
   const c=chunk(m,face[0].p[0],face[0].p[2]);
   const ids=face.map(v=>vert(c,v.p,v.n,[v.p[0]/4,v.p[2]/4]));
   for(let i=2;i<ids.length;i++){tri(c,ids[0],ids[i-1],ids[i]);tris++}
 }
 function splitRoof(face){
   const white=[],glass=[];
   for(let i=0;i<3;i++){
     const a=face[i],b=face[(i+1)%3];
     (a.slot>1.4?glass:white).push(a);
     if((a.slot>1.4)===(b.slot>1.4))continue;
     const t=(1.4-a.slot)/(b.slot-a.slot);
     const mix=(x,y)=>x.map((v,k)=>v+(y[k]-v)*t);
     const point={p:mix(a.p,b.p),n:U(mix(a.n,b.n))};
     white.push(point);glass.push(point);
   }
   if(white.length)roofFace(white,M.white);
   if(glass.length)roofFace(glass,M.glass);
 }
 for(let j=0;j<H;j++)for(let i=0;i<W;i++){
   const q=[g[j][i],g[j][i+1],g[j+1][i+1],g[j+1][i]];
   if(q.some(v=>!v)||!q.some(v=>v.in0))continue;
   if(q.every(v=>v.slot<=1.4))roofFace(q,M.white);
   else{splitRoof([q[0],q[1],q[2]]);splitRoof([q[0],q[2],q[3]])}
 }
 // the open sides: glass with a fine grid, the thick edge of the skin above it
 const pane=(m,a,b,ya,yb,Ya,Yb,N,off)=>{const c=chunk(m,a[0],a[1]),P=(p,h)=>[p[0]+N[0]*off,h,p[1]+N[2]*off];if(Ya-ya<.03&&Yb-yb<.03)return;quad(c,vert(c,P(a,ya),N,[0,ya/4]),vert(c,P(b,yb),N,[.4,yb/4]),vert(c,P(b,Yb),N,[.4,Yb/4]),vert(c,P(a,Ya),N,[0,Ya/4]));tris+=2};
 const sgn=o.reduce((s,p,i)=>{const q=o[(i+1)%n];return s+p[0]*q[1]-q[0]*p[1]},0)>0?1:-1;
 // Kontur boyunca bərabər addımlı şüşə fasad və örtüyün kəsikləri.
 const end=o[idx([2271,3311])];
 const step=local(...o[(idx(end)+1)%n])[1]>140?1:-1;
 const edge=[{p:end,s:0}];
 for(let i=idx(end);i!==idx(PK);){
   const a=o[i];
   i=(i+step+n)%n;
   const b=o[i],l=Math.hypot(...V(b,a)),count=Math.ceil(l/.48),start=edge.at(-1).s;
   for(let j=1;j<=count;j++)edge.push({p:a.map((v,k)=>v+(b[k]-v)*j/count),s:start+l*j/count});
 }
 const nearest=xy=>edge.reduce((a,b)=>Math.hypot(...V(a.p,xy))<Math.hypot(...V(b.p,xy))?a:b).s;
 const turn=nearest([2331,3261]),back=nearest([2363,3323]),first=nearest([2363,3261]),lastFold=nearest([2470,3358]);
 function skin(rows,panels=false){
   for(let i=0;i<rows.length;i++){
     const row=rows[i],before=rows[Math.max(0,i-1)],after=rows[Math.min(i+1,rows.length-1)];
     row.normals=row.map((v,k)=>{
       const tangent=V(after[k],before[k]),down=V(row[Math.min(k+1,row.length-1)],row[Math.max(0,k-1)]);
       return U(X(tangent,down)).map(x=>x*step*sgn);
     });
     if(!i)continue;
     const c=chunk(M.white,row[0][0],row[0][2]);
     const indices=(r,u)=>r.map((v,k)=>vert(c,v,r.normals[k],[u/8,k/6]));
     const a=indices(before,i-1),b=indices(row,i);
     for(let k=1;k<row.length;k++){quad(c,a[k-1],a[k],b[k],b[k-1]);tris+=2}
     if(panels){
       const join=(p,q,l,r,d)=>{
         const m=chunk(M.metal,p[0],p[2]);
         const point=(x,N,w)=>vert(m,x.map((v,j)=>v+.018*N[j]+w*d[j]),N,[w,0]);
         quad(m,point(p,l,-.014),point(q,r,-.014),point(q,r,.014),point(p,l,.014));tris+=2;
       };
       for(let k=1;k<row.length;k++){
         if(i%4===0)join(row[k-1],row[k],row.normals[k-1],row.normals[k],U(V(row[k],before[k])));
         if(k%3===0)join(before[k],row[k],before.normals[k],row.normals[k],U(V(row[k],row[k-1])));
       }
     }
   }
 }
 // Həyətin şüşəsi, metal profilləri və daxili haşiyə.
 for(let i=0;i<240;i++){
   const a=courtPoint(i*Math.PI/120),b=courtPoint((i+1)*Math.PI/120);
   const d=U(V(b,a)),N=[d[1],0,-d[0]];
   const ya=YR(...a),yb=YR(...b),ha=ya+high(...a),hb=yb+high(...b);
   pane(M.glass,a,b,ya-1,yb-1,ha,hb,N,0);
   pane(M.white,a,b,ha-1,hb-1,ha+.12,hb+.12,N,.04);
   if(i%3===0)pane(M.metal,a,a.map((v,j)=>v+.1*d[j]),ya-.5,ya-.5,ha-1,ha-1,N,.09);
   for(let h=2.8;h<Math.min(ha-ya,hb-yb)-1;h+=2.8)
     pane(M.metal,a,b,ya+h,yb+h,ya+h+.09,yb+h+.09,N,.08);
 }
 const lip=[],sill=[];
 for(let i=0;i<edge.length;i++){
   const {p,s}=edge[i],y=YR(...p),h=high(...p),[u,v]=local(...p);
   const d=U(V(edge[Math.min(edge.length-1,i+6)].p,edge[Math.max(0,i-6)].p));
   const N=[d[1]*step*sgn,0,-d[0]*step*sgn];
   const at=(off,z)=>[p[0]+N[0]*off,y+z,p[1]+N[2]*off];
   Object.assign(edge[i],{y,h,at});
   if(i){
     const a=edge[i-1];
     pane(M.glass,a.p,p,a.y-1,y-1,a.y+a.h,y+h,N,0);
     for(let f=2.8;f<Math.min(a.h,h)-.2;f+=2.8)
       pane(M.metal,a.p,p,a.y+f,y+f,a.y+f+.08,y+f+.08,N,.09);
     if(i%4===0)pane(M.metal,p,p.map((x,k)=>x+d[k]*.11),y-.7,y-.7,y+h-.5,y+h-.5,N,.13);
   }
   // Girişin kiçik və böyük tağları ortada bir nöqtədə yerə toxunur.
   let low=h-1.65,depth=2.3;
   if(s>=first&&s<=lastFold)depth=.6;
   if(s<back){
     const wrap=ss((s-turn+8)/12)*(1-ss((s-back+17)/17));
     const drape=Math.max(-.5,h-1.25)*(1-bell(s,5));
     low=drape*(1-wrap)+Math.min(h-2,6.1)*wrap;
     depth=2.8+4.8*wrap+2*bell(u-29,16);
     if(u>=37&&s<turn+13){
       const ledge=[];
       for(let k=0;k<=12;k++){
         const angle=k*Math.PI/12;
         ledge.push(at(-.4+3.8*Math.sin(angle)**.42,6.8+1.05*Math.cos(angle)));
       }
       sill.push(ledge);
     }
   }
   const row=[];
   for(let k=0;k<=20;k++){
     const a=Math.PI*k/20;
     row.push(at(-.32+(depth+.32)*Math.sin(a)**.58,low+(h-low)*(.5+.5*Math.cos(a))));
   }
   lip.push(row);
 }
 skin(lip.filter((_,i)=>edge[i].s<=first));
 skin(lip.filter((_,i)=>edge[i].s>=lastFold));
 skin(sill);
 // Alınlıqları örtüyün ucuna qədər bağlayırıq.
 for(const strip of [lip,sill]){
   for(const side of [0,strip.length-1]){
     const row=strip[side],N=U(V(row[0],strip[side===0?1:side-1][0]));
     const c=chunk(M.white,row[0][0],row[0][2]);
     const points=row.map(v=>vert(c,v,N,[v[0]/4,v[1]/4]));
     for(let k=2;k<row.length;k++){tri(c,points[0],points[k-1],points[k]);tris++}
   }
 }
 // Dörd qıvrım şüşənin qarşısında S şəkilli kəsiklərlə damdan meydana enir.
 for(let fold=0;fold<4;fold++){
   const stops=[first,first+30,first+61,first+92,lastFold];
   const pitch=stops[fold+1]-stops[fold],rows=[];
   for(let i=0;i<=80;i++){
     const t=i/80,arch=Math.sin(Math.PI*t)**.26,row=[];
     for(let k=0;k<=48;k++){
       const f=k/48;
       // Üfüqi dam, çıxıntı, içəri çəkilmiş bel və meydançaya keçid.
       const bez=(a,b,c,d,v)=>a*(1-v)**3+3*b*v*(1-v)**2+3*c*v*v*(1-v)+d*v**3;
       const part=Math.min(2,Math.floor(3*f)),v=f*3-part;
       const reach=[bez(0,7,13,13,v),bez(13,13,5,5,v),bez(5,5,12,18,v)][part];
       const level=[bez(1,1,.89,.74,v),bez(.74,.53,.32,.15,v),bez(.15,.03,0,0,v)][part];
       const shift=6.2*Math.sin(Math.PI*2*f)*ss(f*4);
       const gap=.047*ss(f*5);
       const s=stops[fold]+pitch*(gap+(1-2*gap)*t)+shift;
       let j=1;
       while(j<edge.length-1&&edge[j].s<s)j++;
       const a=edge[j-1],b=edge[j],r=(s-a.s)/(b.s-a.s);
       const off=-.16+arch*reach;
       const point=e=>{
         const p=e.at(off,e.h*level);
         p[1]+=(YR(p[0],p[2])-e.y-.55)*ss((f-.64)/.36);
         return p;
       };
       const x=point(a),z=point(b);
       row.push(x.map((v,l)=>v+(z[l]-v)*r));
     }
     rows.push(row);
   }
   skin(rows,true);
 }
 // Küçə fasadının şaquli kəsikləri. Kənarları içəri qatlanan ağ
 // örtüklə şüşə eyni konturdan başlayır. Aşağı tağ ayrıca əyridir.
 const length=Math.hypot(...V(end,PK));
 const along=U(V(end,PK)),out=[along[1],0,-along[0]];
 const path=[end];
 for(let i=idx(end);i!==idx(PK);){i=(i-step+n)%n;path.unshift(o[i])}
 const rows=[],steps=Math.ceil(length/.48);
 for(let i=0;i<=steps;i++){
   const u=i/steps*length;
   let j=1;
   while(j<path.length-1&&Math.hypot(...V(path[j],PK))<u)j++;
   const a=path[j-1],b=path[j],f=(u-Math.hypot(...V(a,PK)))/Math.hypot(...V(b,a));
   const pt=a.map((v,k)=>v+(b[k]-v)*f),y=YR(...pt),h=Math.max(.1,high(...pt));
   const low=Math.min(.65*h,5.4*Math.max(0,1-((u-104)/47)**2)**1.85);
   const size=Math.min(1,(h-low)/14),depth=size*(5+3*ss((u-90)/60));
   const at=(d,z)=>[pt[0]+out[0]*d,y+z,pt[1]+out[2]*d];
   const profile=[];
   for(let k=0;k<=32;k++){
     const t=k/32,angle=Math.PI*t;
     const z=low+(h-low)*(.5+.5*Math.cos(angle));
     const groove=[17,34,51].reduce((v,x)=>v+bell(u-x-1.6*Math.cos(angle),1.65),0);
     const d=(depth-3.7*groove)*Math.sin(angle)**.49*(1+.18*Math.cos(angle));
     profile.push(at(d,z));
   }
   rows.push({profile,pt,y,low});
 }
 const last=rows.length-1;
 for(let i=0;i<=last;i++){
   const {profile,pt,y,low}=rows[i],prev=rows[Math.max(0,i-1)],next=rows[Math.min(last,i+1)];
   const c=chunk(M.white,...pt);
   rows[i].normals=[];
   const edge=profile.map((p,k)=>{
     const tangent=V(next.profile[k],prev.profile[k]);
     const down=V(profile[Math.min(32,k+1)],profile[Math.max(0,k-1)]);
     const normal=k===0?[0,1,0]:k===32?[0,-1,0]:U(X(tangent,down));
     rows[i].normals.push(normal);
     return vert(c,p,normal,[i*.12,k*.45]);
   });
   if(i){
     // Panel tikişləri səthin əyriliyini izləyir.
     const seam=(a,b,na,nb,dir)=>{
       const m=chunk(M.metal,...pt);
       const point=(p,N,s)=>vert(m,p.map((v,k)=>v+.022*N[k]+s*dir[k]),N,[s,0]);
       quad(m,point(a,na,-.016),point(b,nb,-.016),point(b,nb,.016),point(a,na,.016));
       tris+=2;
     };
     for(let k=0;k<32;k++){
       const v=prev.profile[k],w=prev.profile[k+1];
       const l=prev.normals[k],r=prev.normals[k+1];
       if(i%6===0)seam(v,w,l,r,[along[0],0,along[1]]);
       if(k>0&&k%2===0)seam(v,profile[k],l,rows[i].normals[k],U(V(w,v)));
       quad(c,vert(c,v,l,[(i-1)*.12,k*.45]),edge[k],edge[k+1],vert(c,w,r,[(i-1)*.12,(k+1)*.45]));
       tris+=2;
     }
     if(low>0||prev.low>0){
       pane(M.glass,prev.pt,pt,prev.y-1,y-1,prev.y+prev.low+.12,y+low+.12,out,0);
       for(let z=2.6;z<Math.min(low,prev.low);z+=2.6)
         pane(M.metal,prev.pt,pt,prev.y+z,y+z,prev.y+z+.09,y+z+.09,out,.08);
       if(i%4===0)pane(M.metal,pt,pt.map((v,k)=>v+along[k]*.11),y-.5,y-.5,y+low,y+low,out,.1);
     }
   }
   if(i===0||i===last){
     const sign=i===0?-1:1,N=[along[0]*sign,0,along[1]*sign];
     for(let k=0;k<32;k++){
       const p=profile[k],q=profile[k+1];
       const cap=(v,d)=>vert(c,d?v:[pt[0],v[1],pt[1]],N,[d,v[1]/4]);
       quad(c,cap(p,0),cap(p,1),cap(q,1),cap(q,0));tris+=2;
     }
   }
 }
 return tris};
