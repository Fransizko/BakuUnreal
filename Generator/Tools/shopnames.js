// Boards for every shop, hotel and office: names.json -> data/boards.json (cells of 1024x128 in 8192 atlases). data/signs/boards.ps1 draws them.
const fs=require('fs'),P=require('path'),br=require('./brands');const W=require('./where'),D=W.dir;const L=JSON.parse(fs.readFileSync(P.join(D,'names.json')));
const cells=new Map(),out={cells:[],shops:{}};
for(const s of L){if(!s.id||s.cls==='fixed')continue;const b=br.brand(s),k=br.kind(s.kind);s.text=s.text.replace(/\s*[\/\\]\s*Bayıl.*$/i,'').replace(/\s*-\s*(Qolden Koust|Kroun Otel|Rivyera Otel|Mun Koun|Qreys Teras)$/i,'').trim();const bg=b?.bg||k.bg||s.bg,fg=b?.fg||k.fg||s.fg,key=(b?'@'+b.id:s.text+'|'+s.cls)+bg+fg;
 let i=cells.get(key);if(i===undefined){i=out.cells.length;if(i>=2048)continue;cells.set(key,i);out.cells.push({t:s.text,bg,fg,cls:s.cls,kind:s.kind,plain:!!b,at:i>>9,x:(i&7)*1024,y:((i>>3)&63)*128})}
 out.shops[s.id]={cell:i,bg,fg,brand:b?.id||null}}
fs.writeFileSync(P.join(D,'boards.json'),JSON.stringify(out));
const c={};for(const v of Object.values(out.shops))if(v.brand)c[v.brand]=(c[v.brand]||0)+1;console.log('boards',out.cells.length,'atlases',(out.cells.length-1>>9)+1,'places',Object.keys(out.shops).length,'chains',JSON.stringify(c));
fs.writeFileSync(P.join(D,'letters_in.json'),JSON.stringify(br.all.map(([id,,o])=>({id,parts:o.letters,sub:o.sub||null}))));
