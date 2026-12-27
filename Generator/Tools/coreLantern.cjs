// Mərkəzdəki mövcud dirəklərə iki fənərli çuqun gövdə qurur.
// Yerli koordinatlar santimetrlədir. +Y yolun mərkəzinə yönəlir.
const fs=require('node:fs'), parts=[];
const add=(k,x,y,z,d,w,h,pitch=0)=>parts.push([k,x,y,z,d,w,h,pitch]);
function shaft(x,z,d,h){add(0,x,0,z,d,d,h)}
function ball(x,z,d){add(1,x,0,z,d,d,d)}
function bar(x,z,X,Z,d){
 add(2,(x+X)/2,0,(z+Z)/2,Math.hypot(X-x,Z-z),d,d,Math.atan2(Z-z,X-x)*180/Math.PI);
}
shaft(0,13,44,34);
shaft(0,49,33,53);
shaft(0,87,26,33);
shaft(0,360,15,540);
for(const [z,d,h] of [[8,52,8],[31,40,7],[75,36,8],[103,30,6],[115,22,12],[573,21,7],[613,24,10],[636,26,12],[663,13,53]])shaft(0,z,d,h);
ball(0,697,20);
for(const sign of [-1,1]){
 const arc=[[0,582],[26,588],[50,604],[69,628],[87,639],[107,639]];
 for(let i=1;i<arc.length;i++)bar(sign*arc[i-1][0],arc[i-1][1],sign*arc[i][0],arc[i][1],6);
 bar(0,616,sign*65,622,4);
 const x=sign*105;
 shaft(x,645,29,8);
 shaft(x,651,41,5);
 add(3,x,0,684,33,33,63);
 for(const a of [-1,1]) for(const b of [-1,1])add(2,x+a*16,b*16,684,3,3,65);
 shaft(x,717,54,6);
 add(4,x,0,730,54,54,24);
 ball(x,747,9);
}
const rows=parts.map(r=>'    {'+r.map(n=>Number(n.toFixed(4))).join(',')+'},');
fs.writeFileSync('Baku/Source/Baku/CoreLantern.inl','// Generator/Tools/coreLantern.cjs\n'+rows.join('\n')+'\n');
