// Level building plots. ring in metres (x east, z north); edge = width of the bank back to the natural slope.
// model:true = a purchased model stands here and gets a solid base (outline from data/purchased/rings.json).
const fs=require('fs'),P=require('path');
module.exports=({osm,polys})=>{const f=P.join(__dirname,'data/purchased/rings.json'),R=fs.existsSync(f)?JSON.parse(fs.readFileSync(f)):{};const out=Object.entries(R).map(([key,ring])=>({key,ring,edge:key==='flame'?12:9,model:true,...(key==='flame'?{y:110.45}:{})}));
 if(R.flame)out.push({key:'flamebump',before:true,y:110.45,edge:75,ring:R.flame.map(p=>[-1109+(p[0]+1109)*1.35,-678+(p[1]+678)*1.35])}); // the elevation data contains the towers themselves
 // Hökumət Evi stands on a level terrace
 for(const [key,id] of [['government',152809510],['marriott',153128834],['metro28',299627012],['hilton',152192792],['station',3983639],['mall28',188605211],['parkBulvar',152192493]]){const e=osm.find(e=>e.id===id&&e.type!=='node');if(e)out.push({key,ring:polys(e)[0].o,edge:9})}
 // State Flag Square: the elevation data contains the platform itself, so the plaza is reset to its real level (about 4 m above the sea)
 {const c=[472,-2402];out.push({key:'flagsquare',before:true,y:4,edge:70,ring:[[438,-2271],[484,-2259],[509,-2279],[543,-2344],[590,-2436],[597,-2460],[589,-2489],[579,-2499],[492,-2546],[449,-2542],[391,-2438],[347,-2356],[351,-2325],[389,-2296]].map(q=>{const d=Math.hypot(q[0]-c[0],q[1]-c[1]);return[c[0]+(q[0]-c[0])*(1+26/d),c[1]+(q[1]-c[1])*(1+26/d)]})})}
 return out};
