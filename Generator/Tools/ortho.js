// North-up WGS84 imagery. Keep uncovered pixels from the OSM map.
const fs=require('node:fs'),path=require('node:path'),png=require('./png');
function overlay(out,n,[south,west,north,east],src,[s,w,h,e]){
 if(![s,w,h,e].every(Number.isFinite)||s>=h||w>=e||s>=north||h<=south||w>=east||e<=west)
  throw Error('Expected overlapping [south,west,north,east] in EPSG:4326');
 const xs=Array.from({length:n},(_,i)=>Math.floor((west-w+(i+.5)*(east-west)/n)*src.w/(e-w)));
 for(let row=0;row<n;row++){
  const y=Math.floor((h-north+(row+.5)*(north-south)/n)*src.h/(h-s));
  if(y<0||y>=src.h)continue;
  for(let col=0;col<n;col++){
   const x=xs[col];if(x<0||x>=src.w)continue;
   const i=(y*src.w+x)*src.c,j=(row*n+col)*3,alpha=src.c===4?src.d[i+3]/255:1;
   for(let c=0;c<3;c++)out[j+c]=Math.round(out[j+c]*(1-alpha)+src.d[i+c]*alpha);
  }
 }
}
function importTiles(out,n,bounds){
 const folder=path.join(__dirname,'data','ortho');
 if(!fs.existsSync(folder))return;
 for(const f of fs.readdirSync(folder).filter(f=>f.endsWith('.png')).sort()){
  const meta=JSON.parse(fs.readFileSync(path.join(folder,f.slice(0,-4)+'.json')));
  overlay(out,n,bounds,png.read(path.join(folder,f)),meta.bounds);
  console.log('Orthophoto',f,meta.source);
 }
}
module.exports={overlay,importTiles};
