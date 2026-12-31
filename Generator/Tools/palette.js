// Painted surfaces of shops and small objects share one list of colours. City meshes store colour 16+index in the tint byte, small objects point their UV at a cell of propPaint.png.
const fs=require('fs'),P=require('path'),F=P.join(__dirname,'data/palette.json');let L=fs.existsSync(F)?JSON.parse(fs.readFileSync(F)):[];
exports.index=h=>{h=h.toLowerCase();let i=L.indexOf(h);if(i<0){if(L.length>=240)return near(h);i=L.push(h)-1}return i};
const rgb=h=>[1,3,5].map(k=>parseInt(h.slice(k,k+2),16));const near=h=>{const a=rgb(h);let b=0,bd=1e9;L.forEach((q,i)=>{const c=rgb(q),d=(a[0]-c[0])**2+(a[1]-c[1])**2+(a[2]-c[2])**2;if(d<bd){bd=d;b=i}});return b};
exports.uv=h=>{const i=exports.index(h);return[(i%16+.5)/16,1-((i>>4)+.5)/16]};exports.reset=()=>{L=[]};
exports.save=out=>{fs.writeFileSync(F,JSON.stringify(L));const n=256,o=new Uint8Array(n*n*3).fill(200);L.forEach((h,i)=>{const c=rgb(h);for(let y=0;y<16;y++)for(let x=0;x<16;x++)o.set(c,(((i>>4)*16+y)*n+(i%16)*16+x)*3)});require('./png').write(P.join(out,'Textures/propPaint.png'),n,n,o);return L.length};
exports.list=()=>L;
