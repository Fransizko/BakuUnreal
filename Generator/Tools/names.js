// Real names from OpenStreetMap -> sign list (data/names.json) packed into atlases; data/signs/names.ps1 draws them.
const fs=require('fs'),P=require('path');const W=require('./where'),D=W.dir;
const REAL_NAMES=true; // false: category words instead of business names (see README, trademarks)
const osm=JSON.parse(fs.readFileSync(P.join(D,'osm.json'))).elements;const h=s=>{let x=7;for(const c of s)x=Math.imul(x,31)+c.charCodeAt(0)|0;return Math.abs(x)};
const PAL=[['#ffffff','#1d1d22'],['#f3dfae','#4a2016'],['#ffffff','#7a1f2b'],['#1d1d22','#ece6da'],['#ffffff','#22496b'],['#ffffff','#2f5d3a'],['#ffffff','#5b3a78'],['#ffffff','#b0451b']];
const GENERIC={restaurant:'RESTORAN',cafe:'KAFE',fast_food:'FAST FOOD',bank:'BANK',pharmacy:'APTEK',clothes:'GEYİM',supermarket:'MARKET',convenience:'MARKET',beauty:'GÖZƏLLİK SALONU',hairdresser:'BƏRBƏR',hotel:'HOTEL',bakery:'ÇÖRƏK',jewelry:'ZƏRGƏRLİK',shoes:'AYAQQABI',florist:'GÜLLƏR',electronics:'ELEKTRONİKA',books:'KİTAB',bar:'BAR',pub:'PUB',optician:'OPTİKA',mobile_phone:'TELEFON',confectionery:'ŞİRNİYYAT',pastry:'ŞİRNİYYAT',furniture:'MEBEL',dentist:'STOMATOLOGİYA'};
const list=[];const seen=new Set();
for(const e of osm){const t=e.tags||{};const name=(t['name:az']||t.name||'').split(/[;|\\]/)[0].replace(/\s+/g,' ').trim();if(!name||name.length>70||/heykəl|abidə|büst/i.test(name)||/[؀-ۿ]/.test(name))continue;const kind=t.amenity||t.shop||t.tourism||t.healthcare||(t.office?'office_'+t.office:'')||(t.historic?'historic':'')||(t.building&&!t.highway?'building':'');if(!kind||t.highway||t.boundary||t.railway||/parking|bench|atm|toilets|taxi|bus_station|fuel|artwork|information|viewpoint|apartment|picnic|fountain|vending|charging|post_box|recycling|memorial|monument|marketplace|public_bath|shelter/.test(kind)||kind==='attraction'&&!t.building)continue;
 let cls='shop',col=PAL[h(name)%PAL.length];if(/school|kindergarten|college|university|music_school|library/.test(kind)){cls='civic';col=['#ffffff','#1f4f86']}else if(/hospital|clinic|doctors|dentist/.test(kind)){cls=/hospital/.test(kind)?'civic':'shop';col=['#ffffff','#b3202a']}else if(/pharmacy/.test(kind))col=['#ffffff','#0a7d45'];else if(/bank/.test(kind))col=['#ffffff','#143c78'];else if(/hotel|hostel|motel|guest/.test(kind)){cls=/hotel/.test(kind)?'hotel':'shop';col=['#f3dfae','#1c1a1e']}else if(/government|townhall|courthouse|police|diplomatic|ministry|post_office|fire/.test(kind)){cls='civic';col=['#f1d58a','#5a1420']}else if(/museum|theatre|arts|cinema|gallery|place_of_worship|historic|community/.test(kind)){cls='civic';col=['#f3e4bd','#3b2a1c']}else if(/mall|department/.test(kind)){cls='civic';col=['#ffffff','#20242c']}else if(kind==='building'){cls='civic';col=['#f2ead8','#3a3630']}
 const g=e.geometry||(e.members||[]).flatMap(m=>m.geometry||[]);const p=e.type==='node'?[e.lon,e.lat]:g.length?[g.reduce((s,q)=>s+q.lon,0)/g.length,g.reduce((s,q)=>s+q.lat,0)/g.length]:null;if(!p||!(W.RG?W.own((p[0]-49.8395)*111320*Math.cos(40.366*Math.PI/180),(p[1]-40.366)*111132):p[0]>=49.809&&p[0]<=49.8655&&p[1]>=40.322&&p[1]<=40.382))continue;
 const key=name.toLowerCase()+Math.round(p[0]*2500)+Math.round(p[1]*2500);if(seen.has(key))continue;seen.add(key);
 const text=REAL_NAMES||cls==='civic'?name:GENERIC[kind]||'MAĞAZA';list.push({text,kind,cls,fg:col[0],bg:col[1],lon:p[0],lat:p[1],area:e.type!=='node',id:e.type[0]+e.id})}
// Neftchi Gurban 164A, Yandex house YEAYfgRoTUQCQFpqfX91dXprZg==
if(W.land)list.push({text:'REAL MARKET',kind:'supermarket',cls:'shop',fg:'#ffffff',bg:'#285946',lon:49.838415,lat:40.344682,area:false,id:'local-real-bayil'});
for(const s of list){
 if(s.id==='n12758903929')Object.assign(s,{text:'LC WAIKIKI',bg:'#1653af',fg:'#ffffff'});
 if(s.id==='w1082398728')s.text='PARK BAYIL';
}
// shelf packing, 3 atlases of 4096
const A=4096,H=64;let at=0,x=0,y=0,n=0;for(const[k,t,fg,bg,w]of[['metro','METRO','#ffffff','#7b2d8e',224]]){list.push({text:t,kind:k,cls:'fixed',fg,bg,at,x,y,w});x+=w}const order=list.map((s,i)=>i).sort((a,b)=>({civic:0,hotel:1,shop:2,fixed:3}[list[a].cls]-{civic:0,hotel:1,shop:2,fixed:3}[list[b].cls]));for(const i of order){const s=list[i];if(s.cls==='fixed')continue;const L=s.id==='w1082398728'?28:s.text.length;s.w=L<=7?224:L<=13?352:L<=24?512:704;if(x+s.w>A){x=0;y+=H}if(y+H>A){at++;x=y=0}if(at>3){s.w=0;continue}s.at=at;s.x=x;s.y=y;x+=s.w;n++}
// Dedicated panels in unused rows of the last atlas. These aren't geocoded POIs.
for(const s of list)if(s.at===3&&s.y>=3072)s.w=0;
for(const [i,[text,fg,bg,w]] of [
 ['BUBLİK','#fffaf2','#47302c',224],['REAL MARKET','#ef4829','#124997',352],
 ['MEYVƏ TƏRƏVƏZ','#ffffff','#57bbdb',352],['KFC','#ffffff','#b81d27',160],
 ['CROCUS FITNESS','#ffffff','#191d22',416],['SABAH RESIDENCE','#f5e9d8','#303439',512],
 ['Hilton  ◉  Baku','#ffffff','#1b3853',416],['28 MAY','#403931','#dfcbb1',256],
 ['JW MARRIOTT','#ffffff','#454743',416],['28 MALL','#20324e','#f3eee5',256],
 ['QAFUR MƏMMƏDOV','#e9c477','#191e20',448],['REAL MARKET   •   REAL MARKET','#ffffff','#124997',832]
].entries())list.push({text,kind:'detail',cls:'fixed',fg,bg,at:3,x:0,y:3072+64*i,w});
fs.writeFileSync(P.join(D,'names.json'),JSON.stringify(list.filter(s=>s.w)));console.log('signs',n,'of',list.length,'atlases',at+1);const c={};for(const s of list)c[s.cls]=(c[s.cls]||0)+1;console.log(c)
