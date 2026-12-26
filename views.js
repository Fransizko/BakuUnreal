// Makes camera places in front of shops: node views.js <list name> <text or id>...
const BAKU=require('path').resolve(__dirname,'.').replace(/\\/g,'/');   // project folder
const fs=require('fs');const L=JSON.parse(fs.readFileSync(BAKU+'/Export/Data/fronts.json'));const [,,out,...q]=process.argv;const rows=[];
for(const a of q){const [t,near]=a.split('@');let c=L.filter(s=>s.t.toLowerCase().includes(t.toLowerCase())||s.id===t||s.brand===t);if(near){const [x,z]=near.split(':').map(Number);c.sort((p,r)=>Math.hypot(p.x-x,p.z-z)-Math.hypot(r.x-x,r.z-z))}const s=c[0];if(!s){console.log('not found',a);continue}const rx=-s.nz,rz=s.nx,d=Math.max(6.5,s.W*.82);rows.push([`${rows.length+1}_${s.t.replace(/[^\p{L}\d]+/gu,'_').slice(0,18)}`,(s.x+s.nx*d+rx*2.6).toFixed(2),(s.y+1.62).toFixed(2),(s.z+s.nz*d+rz*2.6).toFixed(2),s.x,(s.y+1.95).toFixed(2),s.z].join(','));console.log(s.t,s.kind,s.x,s.z,'n',s.nx,s.nz,'W',s.W)}
fs.writeFileSync(BAKU+'/Shots/'+out+'.txt',rows.join('\n')+'\n');
