// Ölçülər props.js-dəki mövcud oturacaq, dayanacaq və işıq dirəyinə görə, santimetrlə.
const fs=require('node:fs'), assert=require('node:assert/strict');
const rows=[];
function piece(kind,mat,x,y,z,w,d,h){
 assert([x,y,z,w,d,h].every(Number.isFinite)&&Math.min(w,d,h)>0);
 rows.push([kind,mat,x,y,z,w,d,h]);
}
for(const s of [-1,1]){
 const x=s*70;
 piece(0,0,x,0,3,9,53,5);
 piece(0,0,x,16,56,4,4,23);
 piece(0,0,x,-4,68,5,47,4);
 piece(0,1,x,-4,71,6,48,3);
 for(const y of [-18,21])piece(0,0,x,y,47.3,1.6,1.6,.7);
 for(const h of [60,73,86])piece(0,0,x,-25.6,h,1.65,.9,1.65);
 const p=210*s;
 piece(1,0,p,-51,235,6,109,6);
 piece(1,0,p,-50,21,5,107,5);
 piece(1,0,p,-50,129,4,4,213);
 for(const h of [105,116])piece(1,2,p,-50,h,4,99,3);
 for(const y of [-105,5])piece(1,0,p,y,6,14,14,8);
 piece(1,0,s*70,-105,130,5,6,222);
 piece(1,0,s*105,-20,247,5,178,4);
 piece(1,0,s*110,-72,25,5,38,47);
}
for(const h of [105,116])piece(1,2,0,-105,h,410,5,3);
piece(1,0,0,-105,22,420,6,5);
piece(1,0,0,74,253,440,5,13);
piece(1,2,0,77,252,432,2,3);
piece(2,0,0,0,5,36,36,10);
piece(2,0,0,0,74,22,22,6);
piece(2,0,0,0,116,18,18,5);
piece(2,0,0,0,748,14,14,12);
piece(2,0,0,150,769,22,62,5);
fs.writeFileSync('Baku/Source/Baku/UrbanFurniture.inl',rows.map(r=>'    {'+r.join(',')+'},').join('\n')+'\n');