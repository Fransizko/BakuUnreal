// Coordinates from Tools/data/osm.json. Shop projections use the surveyed POI, not the building centre.
// Fenestration and street furniture are reconstructions, not a cadastral survey.
const shops=new Map([
 ['n4622594289',452521000],['local-real-bayil',452521000],
 ['n10773252098',1082398728],['w1082398728',1082398728],['n12758903929',3983639]
]);
function draw({id,q,M,S,solid,hi,lo,rec,YR,onRoad}){
 const residence=id===1082398728;
 if(!residence&&![452521000,452521001,452521002].includes(id))return false;
 const retail=residence||id===452521000;
 const r=S.ccw(q.o),base=hi+.12,first=base+(retail?4.3:3.1),top=first+(residence?11:4)*3.17;
 console.log('Bayil block',id,lo,base,top);
 solid(q,M.bayilStone,lo-2,base);
 solid(q,id===452521000?M.bayilStone:retail?M.shop:M.facadeB,base,first);
 rec.shop=retail;rec.y=base;
 if(residence)rec.signY=first-.95;
 const skin=residence?M.govStone:M.bayilStone;
 S.each(r,(a,b,e)=>{
  const {L,n}=e,B=(m,u,v,y,h,d,o=0)=>S.strip(m,a,e,u,v,o,d,y,y+h);
  // Individual shop sills follow the street grade. The residential slab remains horizontal.
  if(id===452521000&&n[0]>.8&&L>12){
   const k=Math.round(L/4.1),step=L/k;
   for(let j=0;j<k;j++){
    const u=j*step,v=u+step,h=YR(...S.at(a,e,u+step/2,.55))+.13;
    B(M.bayilTrim,u,v,h-.54,first-h+.5,.13,-.12);
    if(first-h>5){
     B(M.bayilStone,u+.03,v-.03,h+4,first-h-4,.16,.12);
     B(M.pane,u+.46,v-.46,h+4.26,first-h-4.65,.185,.16)
    }
    B(M.pane,u+.19,v-.19,h,3.05,.205);
    for(const p of [u+.23,u+1.58,v-.23])B(M.metal,p-.04,p+.04,h,3.06,.27,.19);
    B(M.aquaticSilver,u+.14,v-.14,h+2.55,.08,.29);
    B(M.cornice,u+.1,v-.1,h+3.92,.13,.69,-.01);
    B(M.flagDeck,u+.09,v-.09,h-.55,.55,.73);
   }
  }
  const count=Math.max(1,Math.round(L/(residence?3.45:3.2))),w=L/count,holes=[];
  if(L>3)for(let i=0;i<count;i++){
   const u=(i+.5)*w,mid=S.at(a,e,u,1.35),wing=residence&&L>42;
   const centre=wing&&Math.abs(u-L/2)<2.1;
   const wide=residence&&(i===0||i===count-1);
   for(let j=0;j<(residence?11:4);j++){
    const y=first+j*3.17,arch=residence&&(j===7||j===10)&&!wide;
    const width=Math.min(w-.58,centre?2.45:wide?2.3:residence?1.76:1.56);
    holes.push({u,y:y+(residence?.24:.78),w:width,h:residence?2.63:1.76,depth:.19,frame:M.metal,rows:1,arch,rise:.55});
    if(centre)continue;
    const balcony=(wide||!residence&&i%3===1)&&L>10&&!onRoad(...mid);
    if(!balcony&&!residence)continue;
    const t=balcony?1.02:.23,x=u-width/2-.14,z=u+width/2+.14;
    B(M.cornice,x,z,y+.04,.16,t+.04,-.04);
    B(M.metal,x,z,y+1.09,.065,t+.03,t-.04);
    for(let k=0;k<=6;k++){const p=x+(z-x)*k/6;B(M.metal,p-.025,p+.025,y+.2,.9,t,t-.04)}
    if(balcony)for(const p of [x,z])B(M.metal,p-.035,p+.035,y+1.09,.065,t)
   }
   if(residence&&L>13&&i>0&&i<count-1)B(M.sandstone,u-w/2-.24,u-w/2+.24,first,top-first,.18);
   if(retail&&L>16)B(M.bayilTrim,u-w/2,u-w/2+.2,base,3.18,.11)
  }
  if(residence&&n[0]<-.8&&L>17){
   for(let j=0;j<3;j++){
    const u=L*(.27+.23*j);
    B(M.sandstone,u-.32,u+.32,first+7*3.17,4*3.17,.43);
   }
   B(M.cornice,L*.2,L*.8,top-.24,.52,.89);
   B(M.bayilTrim,L*.2,L*.8,first+7*3.17-.23,.33,.63)
  }
  S.panel(skin,a,b,first,top,holes);
  if(L>3)for(const y of residence?[first,first+8*3.17,top]:[first,top])B(M.cornice,0,L,y-.14,.19,.35)
 });
 solid(q,M.cornice,top,top+.34,true,M.zinc);
 if(residence)S.band(r,M.bayilTrim,top+.34,top+.59,.46);
 return true
}
function park({osm,line,polys,inside,YR,clsAt,onRoad,trees,props,M,ribbon,boxAt}){
 const ring=polys(osm.find(e=>e.id===366909781))[0].o;
 const paths=[366909786,626402135,626402136,1081622925,1377956448,626402137];
 let count=0;
 for(const id of paths){
  const l=line(osm.find(e=>e.id===id).geometry);
  ribbon(l,2.28,.128,M.scalePave,3);
  let run=6;
  for(let i=1;i<l.length;i++){
   const a=l[i-1],b=l[i],L=Math.hypot(b[0]-a[0],b[1]-a[1]),d=b.map((p,k)=>(p-a[k])/L),n=[d[1],-d[0]];
   for(;run<L;run+=10)for(const side of [-1,1]){
    const c=a.map((p,k)=>p+d[k]*run+n[k]*side*2.22),[x,z]=c;
    if(!inside(ring,x,z)||onRoad(x,z)||clsAt(x,z)===7||trees.some(t=>Math.hypot(x-t[0],z-t[1])<1.35))continue;
    const y=YR(x,z);
    if(side===1){props.push([4,x,y,z,.72,Math.atan2(-n[0],-n[1])]);continue}
    for(const u of [-.69,.69])boxAt(M.metal,c,d,n,u-.05,u+.05,-.24,.24,y-.46,y+.46);
    boxAt(M.trunk,c,d,n,-.94,.94,-.24,.24,y+.46,y+.55);
    boxAt(M.trunk,c,d,n,-.94,.94,-.26,-.19,y+.58,y+.96);count++
   }
   run-=L
  }
 }
 console.log('Bayil Park paths, benches',paths.length,count)
}
module.exports={draw,shops,park}
