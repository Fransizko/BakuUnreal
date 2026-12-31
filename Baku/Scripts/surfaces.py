# The look of the city: the Unity shaders (Building, Ground, Road, Leaf) rewritten as Unreal materials.
# Inside every shader w is the place in game metres (x east, y up, z north) and n the surface direction in the same axes.
import unreal, os
A = unreal.AssetToolsHelpers.get_asset_tools(); L = unreal.EditorAssetLibrary; ME = unreal.MaterialEditingLibrary; P = unreal.MaterialProperty; OT = unreal.CustomMaterialOutputType
AXES = 'float3 w=float3(-W.x,W.z,W.y)/100; float3 n=normalize(float3(-N.x,N.z,N.y)); float dist=Depth/100;\n'
BUILDING = '''struct F {
 float Hash(float3 p){p=frac(p*.1031);p+=dot(p,p.yzx+33.33);return frac((p.x+p.y)*p.z);}
 float Noise2(float2 p){float2 i=floor(p),f=frac(p);f=f*f*(3-2*f);return lerp(lerp(Hash(float3(i,1)),Hash(float3(i+float2(1,0),1)),f.x),lerp(Hash(float3(i+float2(0,1),1)),Hash(float3(i+1,1)),f.x),f.y);}
 // a room behind the glass, one window bay wide: colour, and the light falling there in w
 float4 Room(float2 cell,float3 ray,float seed){
  float3 p=float3(cell*2-1,-1); float3 r=float3(abs(ray.x)<1e-4?1e-4:ray.x,abs(ray.y)<1e-4?1e-4:ray.y,abs(ray.z)<1e-4?1e-4:ray.z),k=1/r; float3 t=abs(k)-p*k; float d=min(min(t.x,t.y),t.z); p+=d*ray; float depth=saturate((p.z+1)*.5);
  float3 wall=lerp(float3(.78,.72,.62),float3(.55,.62,.66),frac(seed*13.7)); wall=lerp(wall,float3(.72,.5,.4),step(.8,frac(seed*31.3)));
  float3 c=wall*.8; if(t.y<=min(t.x,t.z)+1e-4) c=p.y>0?float3(.86,.85,.82):float3(.30,.21,.14); else if(t.z<=t.x) c=wall;
  if(t.z<min(t.x,t.y)){float2 q=p.xy;float s=frac(seed*71.1); if(abs(q.x-(s-.5))<.38&&q.y<-.25-.25*s) c*=.35; if(abs(q.x+(s-.5)*.8)<.18&&abs(q.y-.25)<.2) c*=.5;}
  return float4(c,(1-depth*.55)*(.55+.45*saturate(p.y*.5+.6)));}
} f;
''' + AXES + '''float glassy=Tint*smoothstep(.7,.9,Aa), side=dot(w.xz,float2(-n.z,n.x));
float grime=f.Noise2(float2(side*.55,w.y*.16))*.6+f.Noise2(float2(side*2.7,w.y*.35)+7)*.4, streak=f.Noise2(float2(side*5.5,w.y*.11)+31);
float3 weather=lerp(float3(.74,.72,.69),float3(1.06,1.05,1.03),saturate(grime*1.35))*lerp(.9,1,streak);
float3 c=A*Col.rgb; if(Tint>.5) c*=lerp(C*lerp(1,weather,saturate(1.2-abs(n.y))),1,glassy);
float fine=smoothstep(26,3,dist)*(1-glassy); if(fine>.01){ float2 q=abs(n.y)>.5?w.xz:float2(side,w.y); c*=1+((f.Noise2(q*41)*.5+f.Noise2(q*113+9)*.5)-.5)*.2*fine; } // grain of stone and plaster, seen only from close by
Glow=0; if(City>.01&&glassy>.3&&Night<.99){ // the town mirrored in big panes: every pane hangs a little differently, so the picture breaks at the joints
 float2 pane=floor(float2(UV.x,1-UV.y)*max(Cells.xy,1)); float3 v=float3(-V.x,V.z,V.y), t=float3(f.Hash(float3(pane,5))-.5,f.Hash(float3(pane,8))-.5,f.Hash(float3(pane,11))-.5)*.022; float3 r=reflect(-v,normalize(n+t)), q=w+r*150; float2 plot=floor(q.xz/float2(38,31)); float hh=f.Hash(float3(plot,3)),top=14+hh*hh*58; float inTown=smoothstep(top+.8,top-.8,q.y)*glassy*City;
 if(inTown>.01){ float3 wall=lerp(float3(.55,.46,.34),float3(.46,.46,.46),f.Hash(float3(plot,9))); float2 g=frac(float2(dot(q.xz,float2(.8,.6))/3.4,q.y/3.4)); wall*=lerp(1,.3,step(.32,g.x)*step(.36,g.y)); if(q.y<7.5) wall=float3(.13,.13,.13); wall*=lerp(.55,1,f.Hash(float3(plot,14))); c*=1-inTown*.86; Glow+=wall*inTown*(SunL*.085+Air*.3)*(1-Night)*.55; } }
if(glassy>.05&&Cells.w>0&&abs(n.y)<.5){
 float2 c0=float2(UV.x,1-UV.y)*Cells.xy; float key=dot(floor(n.xz*9+.37),float2(3,17))*(City>.01?0:1)+floor(dot(C,float3(91,57,33))*4+.5)*.25; float seed=f.Hash(float3(floor(c0),key));
 float3 ray=float3(-VT.x,VT.y,max(VT.z,.02))*float3(1.25,1.2,.62); float see=glassy*smoothstep(170,60,dist)*smoothstep(.12,.5,VT.z);
 float4 room=f.Room(frac(c0),ray,seed); c=lerp(c,c*.35,see); Glow=lerp(Glow,room.rgb*room.w*.16*Day*(1-Night),see*(City>.5?.55:1)); }
if(Night>.01&&Tint>.5&&glassy>.05){float2 bay=floor(float2(UV.x,1-UV.y)*Cells.xy); float key=dot(floor(n.xz*9+.37),float2(3,17))*(City>.01?0:1)+floor(dot(C,float3(91,57,33))*4+.5)*.25; float sd=f.Hash(float3(bay,key)); float on=step(sd,Cells.z*smoothstep(0,.5,Night)),tone=City>.01&&City<.5?.1:frac(sd*57.3); float3 lamp=tone<.62?float3(1,.68,.36):tone<.88?float3(1,.86,.66):float3(.7,.86,1); Glow+=glassy*on*lamp*(City>.01&&City<.5?.55+.35*frac(sd*211.7):.35+.65*frac(sd*211.7))*Cells.w*Night*NightLight*(.45+A*1.5);}
Glow+=c*Lamp*Night*NightLight*6; Glow+=c*float3(1,.72,.42)*Flood*Night*NightLight*2.2*(.5+.5*saturate(1-abs(n.y)))*(1-glassy);
return float4(saturate(c),1-(Tint>.5?Aa:Smooth*lerp(1,Aa,FromPic)));'''
GROUND = AXES + '''float3 map=Texture2DSample(Map,MapSampler,UV).rgb; float g=saturate((map.g-max(map.r,map.b)*1.03)*16);
float2 pu=(w.xz-float2(-2586.93,-4889.81))*float2(1/4792.17,1/6667.92); float inPhoto=smoothstep(0,.04,min(min(pu.x,pu.y),min(1-pu.x,1-pu.y))); float3 photo=Texture2DSample(Satellite,SatelliteSampler,saturate(float2(pu.x,1-pu.y))).rgb*step(.0001,inPhoto); float farView=smoothstep(60,500,dist);
float2 px=float2(1324,1536)+float2(dot(w.xz,float2(1.292416667,.0034375)),dot(w.xz,float2(.0034375,-1.292416667))), size=float2(3792,2133), edge=min(px,size-px);
float3 high=Texture2DSample(SkySat,SkySatSampler,px/size).rgb; float cover=smoothstep(0,64,min(edge.x,edge.y))*smoothstep(.001,.012,max(high.r,high.g)); photo=lerp(photo,high,cover);
float land=smoothstep(.005,.05,max(photo.r,photo.g))*inPhoto; cover*=inPhoto; map=lerp(map,photo,land*lerp(.18,.85,farView)+cover*lerp(.08,.1,farView)*land);
float2 t=w.xz*float2(1,-1)/3.5, t2=w.zx*float2(1,-1)/(3.5*5.3);
float3 grass=Texture2DSample(Grass,GrassSampler,t).rgb/max(.02,Texture2DSampleLevel(Grass,GrassSampler,t,10).rgb); grass*=lerp(.75,1.25,Texture2DSample(Grass,GrassSampler,t2).g/max(.02,Texture2DSampleLevel(Grass,GrassSampler,t2,10).g)*.5);
float3 hard=Texture2DSample(Hard,HardSampler,t).rgb/max(.02,Texture2DSampleLevel(Hard,HardSampler,t,10).rgb);
float3 nt=lerp(UnpackNormalMap(Texture2DSample(HardN,HardNSampler,t)).xyz,UnpackNormalMap(Texture2DSample(GrassN,GrassNSampler,t)).xyz,g);
float sand=smoothstep(1.55,1.95,map.r/max(.01,map.b))*(1-g)*(1-cover*.8); if(sand>.01){ float2 q=float2(w.x*.8+w.z*.6,w.z*.8-w.x*.6); float a=Texture2DSample(Grass,GrassSampler,q/1.1).g/max(.02,Texture2DSampleLevel(Grass,GrassSampler,q,10).g), b=Texture2DSample(Grass,GrassSampler,q/13).g/max(.02,Texture2DSampleLevel(Grass,GrassSampler,q,10).g); hard=lerp(hard,(.80+.10*a+.10*b).xxx,sand); nt=lerp(nt,float3(nt.xy*.12,1),sand); } // sand and bare soil have no paving stones
float dry=(1-sand*.7)*saturate(Texture2DSample(Grass,GrassSampler,w.xz/47).g*2.1-.42)*(1-g)*smoothstep(.10,.3,map.r-map.b*.8); map=lerp(map,map*float3(.74,.74,.55),dry*.55); map*=lerp(.80,1,g); map=lerp(dot(map,float3(.3,.55,.15)).xxx,map,lerp(1,.82,g));
Nrm=normalize(N+float3(-nt.x,-nt.y,0)*.8); return float4(saturate(map*min(2.2,lerp(hard,grass,g))),.9);'''
# Asphalt: grain close by, slow changes of tone, a few repaired pieces and, in worn places only, thin cracks a finger wide that nobody sees from afar
ROAD = '''struct F {
 float2 H2(float2 p){float3 q=frac(p.xyx*float3(.1031,.1030,.0973));q+=dot(q,q.yzx+33.33);return frac((q.xx+q.yz)*q.zy);}
 float No(float2 p){float2 i=floor(p),f=frac(p);f=f*f*(3-2*f);return lerp(lerp(H2(i).x,H2(i+float2(1,0)).x,f.x),lerp(H2(i+float2(0,1)).x,H2(i+1).x,f.x),f.y);}
} f;
''' + AXES + '''float2 m=w.xz; float near=smoothstep(70,12,dist); float2 t=m*float2(1,-1)/3.7,t2=float2(m.y,m.x)/9.1;
float3 c=lerp(Texture2DSample(Map,MapSampler,t).rgb,Texture2DSample(Map,MapSampler,t2).rgb,.38); c=lerp(dot(c,float3(.3,.55,.15)).xxx,c,.45)*Col.rgb*1.45; float3 nt=UnpackNormalMap(Texture2DSample(HardN,HardNSampler,t)).xyz; nt.xy*=1.15;
float big=f.No(m/31)*.55+f.No(m/8.3+5)*.45,fine=f.No(m/1.3); c*=lerp(.86,1.12,big)*lerp(.96,1.04,fine);
float2 cell=floor(m/19),hp=f.H2(cell+3),ho=f.H2(cell+71); float ra=hp.y*6.28; float2 q=frac(m/19)*19-float2(6,6)-ho*7; q=abs(float2(q.x*cos(ra)+q.y*sin(ra),q.y*cos(ra)-q.x*sin(ra))); float2 ms=float2(.7+ho.x*.8,1.1+ho.y*2.2); float mend=step(hp.x,.2)*smoothstep(.03,-.03,max(q.x-ms.x,q.y-ms.y)); c*=1-mend*.1;
float crack=0,seen=smoothstep(24,7,dist); if(seen>0){float worn=smoothstep(.62,.78,f.No(m/23+40)); if(worn>0){float2 cp=m+(float2(f.No(m*.9),f.No(m*.9+19))-.5)*1.2+(float2(f.No(m*6.1),f.No(m*6.1+7))-.5)*.17; float hw=.0022+dist*.00016; float a=abs(f.No(cp/5.5+3)-.5),b=abs(f.No(cp/3.1+57)-.5); crack=max(smoothstep(hw,hw*.35,a),smoothstep(hw,hw*.35,b*.75)*step(.55,f.No(m/4+9)))*worn*seen*(1-mend);}} c*=1-crack*.24; nt.xy*=1+crack*.6;
float oil=smoothstep(.84,.95,f.No(m/2.1+77))*smoothstep(.5,.8,f.No(m/9+13)); c*=1-oil*.2;
Nrm=normalize(N+float3(-nt.x,-nt.y,0)*near*.9); return float4(saturate(c),1-saturate(Smooth+(big-.5)*.12+oil*.22+mend*.04-crack*.15));'''
# The Flame Towers after dark: fire, the flag and rising sparks take turns on the glass (heights in game metres)
LED = BUILDING.replace('return float4(saturate(c),1-', '''if(Night>.01){float hh=saturate((w.y-112)/176); float wall=saturate(1-abs(n.y)*1.2), along=dot(w.xz,float2(.74,.67)); float2 cell=float2(1.5,1.9),g=floor(float2(along,w.y)/cell)*cell; float gh=saturate((g.y-112)/176),dotp=smoothstep(.62,.25,length(frac(float2(along,w.y)/cell)-.5));
 float fr=f.Noise2(float2(g.x*.075,g.y*.035-T*.75))*.65+f.Noise2(float2(g.x*.15+3,g.y*.07-T*1.1))*.35+.35*f.Noise2(float2(g.x*.16+5,g.y*.07-T*1.4)); fr=saturate((fr-.36-gh*.42)*3.2); float3 fire=lerp(float3(.55,.02,0),float3(1,.28,.02),saturate(fr*1.6)); fire=lerp(fire,float3(1,.72,.18),saturate(fr*1.7-.8))*fr;
 float wave=gh+sin(g.x*.06+T*1.3)*.035; float3 flag=wave>.667?float3(0,.42,.85):wave>.333?float3(.95,.03,.08):float3(0,.55,.2); flag*=.75+.25*sin(g.x*.09-T*2+g.y*.03); float sp=step(.93,f.Hash(float3(floor(g.x/1.5),floor(g.y/1.9-T*5),2))); float3 white=float3(.35,.55,1)*(.1+sp*1.2)+float3(.05,.08,.2);
 float k=frac(T/42)*3,e=smoothstep(.9,1,frac(k)); float3 LA=k<1?fire:k<2?flag:white,LB=k<1?flag:k<2?white:fire; Glow=lerp(LA,LB,e)*(.35+.9*dotp)*wall*smoothstep(.02,.08,hh)*Night*NightLight*7;}
return float4(saturate(c),1-''')
JET = '''float v=1-UV.y,u=abs(UV.x-.5)*2; float a=frac(sin(dot(floor(float2(UV.x*26,v*18-T*7)),float2(12.99,78.23)))*43758.5),b=frac(sin(dot(floor(float2(UV.x*34,v*24+T*5)),float2(9.7,41.3)))*24634.6); float core=step(u,.05+.16*v)*step(.25,a); float fall=step(.16+.1*v,u)*step(u,.2+.75*pow(saturate(1-v),.6)*saturate(v*5))*step(.72,b); Mask=max(core,fall)*step(v,.98-.12*a); return float4(.86,.92,.96,.25);'''
# The glass of a shop. UV holds: floor(u) = kind of shop, floor(v) = width in metres; the fractions (.04 to .96) = place along the front and height. Small numbers, because meshes keep UV in half precision.
SHOP = '''struct F {
 float H(float2 p){float3 q=frac(p.xyx*float3(.1031,.1030,.0973));q+=dot(q,q.yzx+33.33);return frac((q.x+q.y)*q.z);}
 float3 Hue(float h){return saturate(abs(frac(h+float3(0,.667,.333))*6-3)-1);}
 float3 Goods(float2 c,float cat,float seed){float a=H(c+seed*7.3),b=H(c*1.7+3.1+seed);float3 k=a<.16?float3(.62,.05,.05):a<.3?float3(.8,.42,.05):a<.42?float3(.82,.66,.12):a<.55?float3(.1,.34,.1):a<.66?float3(.06,.14,.38):a<.8?float3(.78,.76,.7):a<.9?float3(.28,.15,.07):float3(.34,.06,.2); k=lerp(k,.6,b*.35)*lerp(.4,1,H(c+9.7)); if(cat==3) k=lerp(1,lerp(float3(.35,.75,.55),float3(.45,.6,.9),a),step(.45,b)*.7); if(cat==12) k=lerp(k,float3(.5,.36,.25),.35); if(cat==9) k=lerp(float3(.72,.44,.18),float3(.93,.78,.5),a); if(cat==8) k=lerp(float3(.95,.8,.45),float3(.9,.93,.97),a); if(cat==6) k=lerp(.06,float3(.3,.5,.9),step(.6,a)*b); return k;}
 // one flat layer of furniture at a depth: colour and cover in w
 float4 Layer(float cat,float id,float2 p,float W,float hgt,float seed,float3 acc){
  float x=p.x,y=p.y; float4 o=0; float s=H(float2(id*3.7,seed));
  if(cat==0||cat==3||cat==8||cat==9||cat==12||cat==6||cat==11){                      // shelves with goods
   float top=id==0?(cat==3?1.02:1.42):id==1?1.85:min(2.35,hgt-.35), gap=id==2?0:.95; float bay=id==2?W+1:2.6; float bx=frac((x+s*bay)/bay)*bay; if(y<top&&bx>gap*.5&&bx<bay-gap*.5||id==2&&y<top){
    float sh=cat==6?.62:cat==8?.4:.34; float row=floor(y/sh), fy=frac(y/sh)*sh; float wdt=cat==0?.115:cat==12?.045:cat==3?.09:cat==8?.16:cat==9?.24:cat==11?.55:.75; float cx=floor(x/wdt), fx=frac(x/wdt)*wdt; float tall=sh*(.5+.38*H(float2(cx,row)+id*17));
    float3 wood=cat==0?float3(.8,.82,.83):cat==3?float3(.92,.94,.95):cat==8?float3(.16,.12,.1):cat==9?float3(.62,.42,.24):cat==6?float3(.2,.21,.23):float3(.6,.46,.32); o=float4(wood*.35,1);
    if(fy<.035) o.rgb=cat==0?lerp(float3(.95,.85,.15),wood,step(.5,H(float2(floor(x/.3),row)))):wood; else if(fy<tall&&fx>.008) o.rgb=Goods(float2(cx,row)+id*31,cat,seed)*(.55+.45*fy/tall); } }
  if(cat==5){                                                                        // clothes on rails, mannequins at the window
   if(id==0){float bay=1.9; float k=floor(x/bay+s),bx=frac(x/bay+s)*bay-.95; float3 c1=lerp(Hue(H(float2(k,seed))),H(float2(k,3)),.6)*.7+.05,c2=lerp(Hue(H(float2(k,seed+5))),H(float2(k,8)),.7)*.5+.03; float r=y<.1?.17:y<.85?.075+.05*(y/.85):y<1.42?.17-.05*abs(y-1.2):y<1.5?.045:y<1.74?.095*sqrt(saturate(1-pow((y-1.62)/.13,2))):0; if(H(float2(k,seed+1))>.35&&abs(bx)<r) o=float4(y<.1?.2:y<.88?c2:y<1.46?c1:float3(.86,.82,.77),1);}
   else {float top=id==1?1.5:2.25,low=id==1?.45:.3; float bay=2.2,bx=frac((x+s*3)/bay)*bay; if(bx>.35&&y<top+.04&&y>low){float cx=floor(x/.07),k=H(float2(floor(x/.55),seed+id)); float len=low+.12*H(float2(cx,2)); if(y>top) o=float4(.75,.76,.78,1); else if(y>len) o=float4(lerp(Hue(k),H(float2(floor(x/.55),9)),.62)*(.35+.5*H(float2(cx,id)))+.03,1);} if(id==2&&o.w<.5&&y<.32) o=float4(.5,.4,.3,1);} }
  if(cat==1||cat==2){                                                                // tables, chairs, lamps, a bar at the back
   if(id<2){float bay=2.1,k=floor(x/bay+s*2),bx=frac(x/bay+s*2)*bay-1.05; float3 cl=cat==2?float3(.88,.86,.82):float3(.42,.27,.16); if(abs(bx)<.42&&y>.7&&y<.75) o=float4(cl,1); else if(cat==2&&abs(bx)<.42&&y>.42&&y<=.7) o=float4(cl*.85,1); else if(abs(bx)<.035&&y<=.7) o=float4(.06,.06,.06,1); else if(abs(abs(bx)-.72)<.2&&(y>.42&&y<.48||y>=.48&&y<.95&&abs(abs(bx)-.88)<.035)) o=float4(lerp(float3(.32,.18,.1),acc,.35),1); else if(abs(abs(bx)-.62)<.02&&y<.42) o=float4(.08,.07,.06,1); else if(abs(bx)<.05&&y>=.75&&y<.86) o=float4(.95,.95,.92,1); float2 l=float2(bx,y-2.02); if(length(l)<.13) o=float4(1,.78,.45,2.6); else if(abs(bx)<.008&&y>2.02) o=float4(.05,.05,.05,1);}
   else {if(y<1.08) o=float4(y>1.02?float3(.2,.17,.15):lerp(float3(.36,.22,.13),acc,.25)*(.8+.2*step(.1,frac(x/.5))),1); else if(y>1.35&&y<2.1&&frac(y/.38)<.82&&frac(y/.38)>.1&&H(float2(floor(x/.1),floor(y/.38)))>.25&&frac(x/.1)>.2) o=float4(lerp(Hue(H(float2(floor(x/.1),4))),float3(.3,.2,.1),.4)*.7,1); else if(y>2.2&&y<2.7&&abs(frac(x/2.4)-.5)<.36) o=float4(frac(y/.09)<.5&&H(float2(floor(x/.05),floor(y/.09)))>.4?.85:.05,.05*0+(frac(y/.09)<.5&&H(float2(floor(x/.05),floor(y/.09)))>.4?.8:.05),.05,1);} }
  if(cat==4||cat==13){                                                               // bank, office, lobby
   if(id==1&&y<1.12){float bay=cat==13?W:2.4,bx=frac(x/bay)*bay; if(bx<bay*.72) o=float4(y>1.05?float3(.75,.74,.72):cat==13?float3(.3,.19,.12):lerp(float3(.85,.85,.86),acc,step(.7,y)*.8),1);} if(id==1&&cat==4&&o.w<.5&&y>1.12&&y<1.6&&abs(frac(x/2.4)*2.4-.8)<.28) o=float4(.05,.08,.14,1);
   if(id==2&&y>1.5&&y<2.3&&abs(x-W*.5)<W*.22) o=float4(lerp(acc,1,.08),1.35); if(id==0&&y<.8&&frac(x/2.7+s)<.2) o=float4(lerp(float3(.2,.22,.25),acc,.3)*(y>.42?.8:1),1);}
  if(cat==7){if(id==2){float bx=frac(x/1.35)*1.35-.67; if(abs(bx)<.42&&y>.95&&y<2.05) o=float4(abs(bx)>.38||y<.99||y>2.01?float3(1,.93,.8)*1.8:float3(.62,.68,.72),1); else if(y<.85&&y>.78) o=float4(.9,.88,.86,1);} else if(id==1){float bx=frac(x/1.35)*1.35-.67; if(abs(bx)<.27&&y>.45&&y<1.12) o=float4(lerp(.09,acc,.3),1); else if(abs(bx)<.04&&y<=.45) o=float4(.7,.7,.72,1);} }
  if(cat==10){float t=.35+id*.42; float cx=floor(x/.16),cy=floor(y/.16); if(y<t+.38&&y>t-.3) {float2 q=frac(float2(x,y)/.16)-.5; o=float4(length(q)<.46?lerp(Hue(H(float2(cx,cy)+seed)*.35+.8),1,.3*H(float2(cy,cx))):float3(.12,.3,.1),1);} else if(y<=t-.3) o=float4(.35,.33,.3,1);}
  return o;}
} f;
''' + AXES + '''float gv=1-UV.y; float cat=floor(UV.x),Wm=max(1,floor(gv)),Hm=cat==13?2.85:2.6; float seed=floor(frac(sin(dot(C,float3(91,57,33))+Wm*7.7+dot(floor(n.xz*9+.37),float2(3,17)))*43758.5)*16); float2 q=saturate((float2(frac(UV.x),frac(gv))-.04)/.92)*float2(Wm,Hm);
float3 acc=pow(C,2.2); float3 ray=float3(-VT.x,VT.y,max(VT.z,.03)); float3 o=float3(q,0); float far=smoothstep(150,60,dist); float dep=cat==5||cat==13?6:cat==8||cat==7?3.6:4.8;
float3 col=0; float cover=0; float3 rd=ray/ray.z;                                    // position at depth z is o + rd*z
if(far>0){ float layers[3]; layers[0]=cat==5?.55:cat==1||cat==2?1.1:1.3; layers[1]=dep*.62; layers[2]=dep-.06;
 float room=dep; float tx=rd.x>0?(Wm-o.x)/max(rd.x,1e-4):o.x/max(-rd.x,1e-4); float ty=rd.y>0?(Hm+.35-o.y)/max(rd.y,1e-4):(o.y+.02)/max(-rd.y,1e-4); float tw=min(min(tx,ty),dep);
 for(int i=0;i<3;i++){float z=layers[i]; if(cover<.5&&z<tw){float2 p=o.xy+rd.xy*z; float4 l=f.Layer(cat,i,p,Wm,Hm,seed,acc); if(l.w>.5){col=l.rgb*(l.w>2?l.w:1)*lerp(1,.62,z/dep); cover=1;}}}
 if(cover<.5){float3 p=float3(o.xy+rd.xy*tw,tw); float light=lerp(1,.6,tw/dep); float3 wall=cat==1||cat==2?lerp(float3(.62,.5,.38),acc,.25):cat==13?float3(.72,.64,.52):float3(.84,.84,.82);
  if(tw==ty) {if(rd.y>0){float2 g=float2(abs(frac(p.x/1.8)-.5),abs(frac(p.z/1.2)-.5)); col=g.x<.33&&g.y<.12?float3(1,.96,.88)*2.4:.75;} else {float2 t=frac(p.xz/(cat==1||cat==2?float2(.14,1.1):.6)); float e=step(.03,t.x)*step(.03,t.y); col=(cat==1||cat==2||cat==5?float3(.4,.27,.17):cat==13?float3(.6,.56,.5):float3(.66,.65,.62))*lerp(.7,1,e);}} else col=wall; col*=light;}
 } else col=lerp(float3(.12,.13,.14),acc,.15);
float fres=pow(1-saturate(VT.z),4); float seen=(1-fres*.8)*lerp(.6,1,far);
Glow=col*seen*lerp(Day,NightLight,Night); return float4(.012,.013,.015,.06);'''
PAINT = AXES + '''float g=frac(sin(dot(floor(w.xz*3)+floor(w.y*3),float2(12.99,78.23)))*43758.5); return float4(pow(C,2.2)*(.94+.06*g),1-Smooth);'''
GLOWING = AXES + '''float3 c=pow(C,2.2); Glow=c*lerp(Day*.9,NightLight*5,Night); return float4(c*.6,.5);'''
BOARD = AXES + '''Glow=A*lerp(0,NightLight*1.3,Night); return float4(A,1-Smooth);'''
FARCITY = AXES + '''float4 C4=float4(C,Ca); float layer=floor(C4.a*255+.5); float3 c; float r=.8; if(layer>254){float3 map=Texture2DSample(Map,MapSampler,UV).rgb; float2 pu=(w.xz-float2(-2586.93,-4889.81))*float2(1/4792.17,1/6667.92); float inPhoto=smoothstep(0,.04,min(min(pu.x,pu.y),min(1-pu.x,1-pu.y))); float3 photo=Texture2DSample(Satellite,SatelliteSampler,saturate(float2(pu.x,1-pu.y))).rgb*step(.0001,inPhoto); float2 px=float2(1324,1536)+float2(dot(w.xz,float2(1.292416667,.0034375)),dot(w.xz,float2(.0034375,-1.292416667))),size=float2(3792,2133),edge=min(px,size-px); float3 high=Texture2DSample(SkySat,SkySatSampler,px/size).rgb; float cover=smoothstep(0,64,min(edge.x,edge.y))*smoothstep(.001,.012,max(high.r,high.g)); photo=lerp(photo,high,cover); float land=smoothstep(.005,.05,max(photo.r,photo.g))*inPhoto; cover*=inPhoto; c=lerp(map,photo,land*.85+cover*.1*land); r=.9;}
else {float4 a=Texture2DArraySample(Stack,StackSampler,float3(UV,layer)); c=a.rgb*pow(C4.rgb,2.2); r=1-saturate(a.a*.45); float glassy=smoothstep(.7,.9,a.a); if(Night>.01&&glassy>.1&&abs(n.y)<.5){float2 bay=floor(float2(UV.x,1-UV.y)*4); float s=frac(sin(dot(bay,float2(12.99,78.23))+dot(floor(n.xz*9),float2(3,17)))*43758.5); Glow=step(s,.42)*glassy*float3(1,.74,.44)*(.4+.6*frac(s*31))*Night*NightLight;} else Glow=0;}
if(layer>254) Glow=0; return float4(saturate(c),r);'''
# The Caspian: long swell and small ripples as moving slopes, darker water far from the shore
SEA = '''struct F { float2 Slope(float2 p,float t){float2 g=0; float2 d[7]; d[0]=float2(.8,.6);d[1]=float2(.35,.94);d[2]=float2(-.5,.87);d[3]=float2(.97,-.24);d[4]=float2(-.86,.5);d[5]=float2(.1,-.99);d[6]=float2(.6,-.8); float k=.16,a=.34; for(int i=0;i<7;i++){float ph=dot(p,d[i])*k+t*sqrt(9.8*k)+i*1.7; g+=d[i]*cos(ph)*a*k*.55; k*=1.83; a*=.6;} return g;}
 float N(float2 p){float2 i=floor(p),q=frac(p);q=q*q*(3-2*q);float2 e=float2(127.1,311.7);float4 h=frac(sin(float4(dot(i,e),dot(i+float2(1,0),e),dot(i+float2(0,1),e),dot(i+1,e)))*43758.5);return lerp(lerp(h.x,h.y,q.x),lerp(h.z,h.w,q.x),q.y);} } f;
float3 w=float3(-W.x,W.z,W.y)/100; float dist=Depth/100; float2 g=f.Slope(w.xz,T)*lerp(1,.25,saturate(dist/900)); float2 r=float2(f.N(w.xz*2.3+T*.9)-f.N(w.xz*2.3-T*.7+9),f.N(w.xz*2.1-T*.8+31)-f.N(w.xz*2.2+T*.6+57))*.11*saturate(1-dist/220); g+=r;
Nrm=normalize(float3(g.x,-g.y,1)); float patch=f.N(w.xz/140+T*.01)*.6+f.N(w.xz/37)*.4; float3 c=lerp(float3(.006,.035,.045),float3(.012,.06,.066),patch); float bay=1-smoothstep(900.,2350.,length((w.xz-float2(280.,-2810.))*float2(1.,.87)));
float ripple=saturate(.5+g.x*3.-g.y*1.6);
float3 water=lerp(float3(.038,.135,.174),float3(.09,.245,.285),saturate(patch*.65+ripple*.35));
c=lerp(c,water,bay);
float crest=smoothstep(.115,.2,length(g))*f.N(w.xz*1.1+T*.5)*saturate(1-dist/500); c=lerp(c,.5,crest*.35); float glossRoughness=lerp(.07,.2,saturate(dist/1500))+crest*.3;
float promenade=smoothstep(-950.,-730.,w.z)*(1.-smoothstep(1.,1.46,length((w.xz-float2(850.,-80.))/float2(1800.,1200.))));
float waveLight=saturate(.46*patch+.54*ripple);
float3 harbour=lerp(float3(.015,.074,.093),float3(.055,.169,.196),waveLight);
c=lerp(c,harbour,promenade*.89);
return float4(c,lerp(glossRoughness,.41+.085*patch+.11*crest,promenade));'''
# After the rain: every surface that looks up is dark and shiny, hollows hold water, white lines on the road are worn. Wet comes from the collection Hava (ABakuSky); Open is the light of the sky, so tunnels and rooms stay dry
WET = '''struct F {
 float2 H2(float2 p){float3 q=frac(p.xyx*float3(.1031,.1030,.0973));q+=dot(q,q.yzx+33.33);return frac((q.xx+q.yz)*q.zy);}
 float No(float2 p){float2 i=floor(p),f=frac(p);f=f*f*(3-2*f);return lerp(lerp(H2(i).x,H2(i+float2(1,0)).x,f.x),lerp(H2(i+float2(0,1)).x,H2(i+1).x,f.x),f.y);}
} f;
float3 w=float3(-W.x,W.z,W.y)/100; float dist=Depth/100, up=saturate(N.z); float4 o=float4(C,R); Nw=B; Shine=.5;
if(Worn>0&&up>.8){ float m=f.No(w.xz*7.3)*.36+f.No(w.xz*23+5)*.36+f.No(w.xz*61+9)*.28, zone=f.No(w.xz/19+2)*.6+f.No(w.xz*.8+27)*.4; float gone=smoothstep(.50,.72,m+(zone-.5)*.4)*lerp(.3,.62,smoothstep(45,8,dist)); o.rgb=lerp(o.rgb*lerp(.66,.82,f.No(w.xz*.7+41)),float3(.06,.06,.063),gone*Worn); }
float k=Wet*smoothstep(.08,.34,Open)*(w.y<700?1:0); if(k<=.001) return o;
float lie=smoothstep(.55,.97,up), level=smoothstep(.9972,.9995,up)*smoothstep(800,180,dist), green=saturate((o.g-max(o.r*.99,o.b))/max(o.g,.008)*7);
float damp=f.No(w.xz/6.3+31)*.55+f.No(w.xz/1.7+11)*.45, pool=0, rim=0;
if(level>0&&Soak>.01){ float2 q=w.xz+(float2(f.No(w.xz/2.7+61),f.No(w.xz/2.7+83))-.5)*2.6; float a=f.No(q/6.1+3)*.46+f.No(q/2.3+7)*.32+f.No(w.xz/.61+19)*.15+f.No(w.xz/.19+23)*.07+(f.No(w.xz/47+5)-.5)*.3-(1-Soak)*.10; pool=smoothstep(.645,.69,a)*level*(1-green); rim=smoothstep(.44,.67,a)*level*(1-green); }
float wet=k*lerp(.3,lerp(.7,1,damp),lie); o.rgb*=lerp(1,lerp(.7,.44,Soak),wet); o.rgb*=lerp(1,.72,pool*k);
float film=lerp(.42,.2,saturate(damp*1.25-.12)); film=lerp(film,.13,rim*.85); film=lerp(film,.66,green); film=lerp(film,.27,smoothstep(40,180,dist)*(1-green)*.7); o.a=min(o.a,lerp(o.a,film,wet*lie)); o.a=lerp(o.a,.045,pool*k); Shine=lerp(.5,.42,pool*k);
Nw=normalize(lerp(B,float3(0,0,1),max(pool*.97,lerp(.42,.8,rim)*lie)*k)); return o;'''
LAMPS = {'M_headlight': .35, 'M_taillight': .3, 'M_lampHead': 5, 'M_signPaint': 1.1, 'M_bulb': 3, 'M_taxisign': 1.2, 'M_sign': 1, 'M_names0': .5, 'M_names1': .5, 'M_names2': .5, 'M_names3': .8}   # what shines after dark
LEAF = '''float3 c=A*Col.rgb; float gy=dot(c,float3(.35,.5,.15)); c=lerp(gy.xxx,c,.72)*lerp(float3(.80,.80,.70),float3(1.04,.94,.76),R); Through=saturate(c*float3(1.0,1.05,.45)*.5); Nrm=float3(0,0,Side); return float4(saturate(c),.82);'''

import json as _json
EXT = _json.load(open(os.path.join(unreal.SystemLibrary.get_project_directory(), 'Content', 'BakuData', 'extent.json')))   # the area of the map and light pictures, written by sky_full.js
# Light from the sky, worked out once for the whole city (Generator/Tools/skylight.js): narrow streets are darker, squares open; sunlit ground lights the walls. Rooms (above 700 m) get their own soft light.
SKY = '''float3 w=float3(-W.x,W.z,W.y)/100; float3 n=normalize(float3(-N.x,N.z,N.y)); if(w.y>1150){Bounce=float3(1,.97,.92)*(W.y>0?17+9*saturate(-N.z):6); return 1;} if(w.y>700){Bounce=float3(1,.95,.88)*(62+24*n.y+14*n.x+8*n.z); return 0;}
float2 uv=(w.xz+n.xz*3.2-float2(X0,Z0))*float2(1/SX,1/SZ); float4 s=Texture2DSampleLevel(Sky,SkySampler,float2(uv.x,1-uv.y),0); float h=w.y-(s.a*255-4);
float o=h<8?lerp(s.r,s.g,saturate((h-1.5)/6.5)):lerp(s.g,s.b,saturate((h-8)/14)); o=lerp(o,1,smoothstep(24,60,h)); if(any(uv<0)||any(uv>1)) o=1; o=lerp(.42,1,o*o*(1.5-.5*o)); float low=smoothstep(2.4,4.4,-h);
Bounce=lerp(Sun/3.14159*float3(.95,.82,.64)*(.17*SunUp*o*saturate(.62-.55*n.y)),float3(1,.86,.62)*(Sun*.011+9)*(1+.35*n.y),low); return lerp(o,.05,low);'''.replace('X0', '%.1f' % EXT['x0']).replace('Z0', '%.1f' % EXT['z0']).replace('SX', '%.1f' % (EXT['x1'] - EXT['x0'])).replace('SZ', '%.1f' % (EXT['z1'] - EXT['z0']))   # below the street lies a tunnel: lamps instead of sky
def air():
    """The collection with the weather: Wet 0..1, how much of the evening sky is seen, the light of the painted sky and of the town on the clouds."""
    p = '/Game/Materials/Hava'
    if L.does_asset_exist(p): return unreal.load_asset(p)
    h = A.create_asset('Hava', '/Game/Materials', unreal.MaterialParameterCollection, unreal.MaterialParameterCollectionFactoryNew()); ps = []
    for k, v in (('Wet', 0.0), ('Evening', 0.0), ('Light', 4000.0), ('Town', 0.0), ('Turn', 0.0)): q = unreal.CollectionScalarParameter(); q.set_editor_property('parameter_name', k); q.set_editor_property('default_value', v); ps.append(q)
    h.set_editor_property('scalar_parameters', ps); L.save_loaded_asset(h, False); return h
def wetness(m, rgb, rough, bump, soak):
    """Puts the rain between a surface and the material: colour, roughness and bump go in, the wet ones come out. Gives back the node, so that sky() can tell it where the sky is seen."""
    E = lambda c, x, y: ME.create_material_expression(m, c, x, y); c = E(unreal.MaterialExpressionCustom, -150, -300); ins = []; names = ['C', 'R', 'B', 'W', 'N', 'Depth', 'Wet', 'Open', 'Soak', 'Worn']
    for k in names: i = unreal.CustomInput(); i.set_editor_property('input_name', k); ins.append(i)
    outs = []
    for k, t in (('Nw', OT.CMOT_FLOAT3), ('Shine', OT.CMOT_FLOAT1)): o = unreal.CustomOutput(); o.set_editor_property('output_name', k); o.set_editor_property('output_type', t); outs.append(o)
    c.set_editor_property('inputs', ins); c.set_editor_property('output_type', OT.CMOT_FLOAT4); c.set_editor_property('additional_outputs', outs); c.set_editor_property('code', WET); c.set_editor_property('description', 'Wet')
    up = E(unreal.MaterialExpressionConstant3Vector, -500, -500); up.set_editor_property('constant', unreal.LinearColor(0, 0, 1)); h = E(unreal.MaterialExpressionCollectionParameter, -500, -400); h.set_editor_property('collection', air()); h.set_editor_property('parameter_name', 'Wet')
    def num(n, v, y): e = E(unreal.MaterialExpressionScalarParameter, -500, y); e.set_editor_property('parameter_name', n); e.set_editor_property('default_value', v); return e, ''
    for k, (e, pin) in (('C', (rgb, '')), ('R', (rough, '')), ('B', bump or (up, '')), ('W', (E(unreal.MaterialExpressionWorldPosition, -500, -300), '')), ('N', (E(unreal.MaterialExpressionVertexNormalWS, -500, -250), '')), ('Depth', (E(unreal.MaterialExpressionPixelDepth, -500, -200), '')), ('Wet', (h, '')), ('Soak', num('Soak', soak, -150)), ('Worn', num('Worn', 0, -100))):
        if not ME.connect_material_expressions(e, pin, c, k): unreal.log_error('BAKU wet: input %s not connected' % k)
    def mask(**ch):
        x = E(unreal.MaterialExpressionComponentMask, 100, -300); [x.set_editor_property(q, q in ch) for q in 'rgba']
        if not ME.connect_material_expressions(c, 'return', x, ''): ME.connect_material_expressions(c, '', x, '')
        return x
    a, b = mask(r=1, g=1, b=1), mask(a=1); ME.connect_material_property(a, '', P.MP_BASE_COLOR); ME.connect_material_property(b, '', P.MP_ROUGHNESS); ME.connect_material_property(c, 'Shine', P.MP_SPECULAR)
    if bump: ME.connect_material_property(c, 'Nw', P.MP_NORMAL)
    return c, a
def sky(m, mood, albedo, glow=None, wet=None):
    """Adds the light of the sky to a surface: shade for the skylight, bounced sun as a weak glow of its own colour.
    With an occlusion of 0 the engine drops the glow too. The metro halls and the train (1300 m up) have no skylight, so there it is 1 and the surfaces light themselves a little."""
    E = lambda c, x, y: ME.create_material_expression(m, c, x, y); c = E(unreal.MaterialExpressionCustom, -350, 900); ins = []
    for k in ('W', 'N', 'Sky', 'Sun', 'SunUp'): i = unreal.CustomInput(); i.set_editor_property('input_name', k); ins.append(i)
    o = unreal.CustomOutput(); o.set_editor_property('output_name', 'Bounce'); o.set_editor_property('output_type', OT.CMOT_FLOAT3)
    c.set_editor_property('inputs', ins); c.set_editor_property('output_type', OT.CMOT_FLOAT1); c.set_editor_property('additional_outputs', [o]); c.set_editor_property('code', SKY); c.set_editor_property('description', 'Sky')
    t = E(unreal.MaterialExpressionTextureObjectParameter, -700, 1000); t.set_editor_property('parameter_name', 'SkyMap'); t.set_editor_property('texture', unreal.load_asset('/Game/Textures/T_skyFull')); t.set_editor_property('sampler_type', unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    ME.connect_material_expressions(E(unreal.MaterialExpressionWorldPosition, -700, 800), '', c, 'W'); ME.connect_material_expressions(E(unreal.MaterialExpressionVertexNormalWS, -700, 880), '', c, 'N'); ME.connect_material_expressions(t, '', c, 'Sky')
    for k in ('Sun', 'SunUp'): p = E(unreal.MaterialExpressionCollectionParameter, -700, 1100); p.set_editor_property('collection', mood); p.set_editor_property('parameter_name', k); ME.connect_material_expressions(p, '', c, k)
    if not ME.connect_material_property(c, 'return', P.MP_AMBIENT_OCCLUSION): ME.connect_material_property(c, '', P.MP_AMBIENT_OCCLUSION)
    if wet and not ME.connect_material_expressions(c, 'return', wet, 'Open') and not ME.connect_material_expressions(c, '', wet, 'Open'): unreal.log_error('BAKU wet: no sky')
    x = E(unreal.MaterialExpressionMultiply, -100, 900); ME.connect_material_expressions(albedo[0], albedo[1], x, 'A'); ME.connect_material_expressions(c, 'Bounce', x, 'B')
    if glow: a = E(unreal.MaterialExpressionAdd, 0, 900); ME.connect_material_expressions(glow[0], glow[1], a, 'A'); ME.connect_material_expressions(x, '', a, 'B'); x = a
    ME.connect_material_property(x, '', P.MP_EMISSIVE_COLOR)
# (letters so far: b, c, d)
# a new name for parents whose old file could not be replaced (raise the letter if that happens again)
LETTER = {k: '_g' for k in ('M_BakuGround', 'M_BakuCut', 'M_BakuShop', 'M_BakuPaint', 'M_BakuGlow', 'M_BakuOutside', 'M_BakuRoomScreen', 'M_BakuRoomGlass', 'M_Baku', 'M_BakuAccent', 'M_BakuBoard', 'M_BakuFar', 'M_BakuLeaf', 'M_BakuLed', 'M_BakuRoad')}
SOAK = {'M_BakuRoad': 1, 'M_BakuGround': .75, 'M_Baku': .7, 'M_BakuPaint': .3, 'M_BakuFar': .4}   # which surfaces get wet in the rain and how much water stays on them
def path(name): return '/Game/Materials/' + name + LETTER.get(name, '')
def build(tname, fresh=False):
    """Makes the parent materials and returns them by kind. fresh: True makes all again, a set of names only those."""
    out = {}; mp = '/Game/Materials/Mood2'
    if L.does_asset_exist(mp): mood = unreal.load_asset(mp)
    else:
        mood = A.create_asset('Mood2', '/Game/Materials', unreal.MaterialParameterCollection, unreal.MaterialParameterCollectionFactoryNew()); ps = []
        for k, v in (('Night', 0.0), ('Sun', 90000.0), ('SunUp', .74)): q = unreal.CollectionScalarParameter(); q.set_editor_property('parameter_name', k); q.set_editor_property('default_value', v); ps.append(q)
        mood.set_editor_property('scalar_parameters', ps); L.save_loaded_asset(mood, False)
    for name, code in (('M_Baku', BUILDING), ('M_BakuCut', BUILDING), ('M_BakuLed', LED), ('M_BakuJet', JET), ('M_BakuShop', SHOP), ('M_BakuPaint', PAINT), ('M_BakuGlow', GLOWING), ('M_BakuBoard', BOARD), ('M_BakuSea', SEA), ('M_BakuFar', FARCITY), ('M_BakuGround', GROUND), ('M_BakuRoad', ROAD), ('M_BakuLeaf', LEAF)):
        p = path(name)
        old = unreal.load_asset(p) if L.does_asset_exist(p) else None
        if old and not (fresh is True or fresh and name in fresh): out[name] = old; continue
        if old: ME.delete_all_material_expressions(old)
        m = old or A.create_asset(os.path.basename(p), '/Game/Materials', unreal.Material, unreal.MaterialFactoryNew()); row = [0]
        def E(c, x=-1200):
            row[0] += 1; return ME.create_material_expression(m, c, x, row[0] * 110 - 900)
        def scalar(n, v): e = E(unreal.MaterialExpressionScalarParameter); e.set_editor_property('parameter_name', n); e.set_editor_property('default_value', v); return e, ''
        def vector(n, v, pin): e = E(unreal.MaterialExpressionVectorParameter); e.set_editor_property('parameter_name', n); e.set_editor_property('default_value', unreal.LinearColor(*v)); return e, pin
        uv = E(unreal.MaterialExpressionTextureCoordinate, -1900); s = E(unreal.MaterialExpressionAppendVector, -1700); su, sv = scalar('ScaleU', 1)[0], scalar('ScaleV', 1)[0]; ME.connect_material_expressions(su, '', s, 'A'); ME.connect_material_expressions(sv, '', s, 'B'); st = E(unreal.MaterialExpressionMultiply, -1500); ME.connect_material_expressions(uv, '', st, 'A'); ME.connect_material_expressions(s, '', st, 'B')
        def tex(n, d, k): e = E(unreal.MaterialExpressionTextureSampleParameter2D); e.set_editor_property('parameter_name', n); e.set_editor_property('texture', unreal.load_asset(d)); e.set_editor_property('sampler_type', k); ME.connect_material_expressions(st, '', e, 'UVs'); return e
        def obj(n, f, normal=False):
            e = E(unreal.MaterialExpressionTextureObjectParameter); e.set_editor_property('parameter_name', n); e.set_editor_property('texture', unreal.load_asset('/Game/Textures/' + tname(f))); e.set_editor_property('sampler_type', unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL if normal else unreal.MaterialSamplerType.SAMPLERTYPE_COLOR); return e, ''
        put, extra = [], []; space = lambda: [('W', (E(unreal.MaterialExpressionWorldPosition), '')), ('N', (E(unreal.MaterialExpressionVertexNormalWS), '')), ('Depth', (E(unreal.MaterialExpressionPixelDepth), ''))]
        if name in ('M_Baku', 'M_BakuCut', 'M_BakuLed', 'M_BakuLeaf', 'M_BakuBoard'): base = tex('Base', '/Engine/EngineResources/WhiteSquareTexture', unreal.MaterialSamplerType.SAMPLERTYPE_COLOR); put += [('A', (base, 'RGB'))]
        def tangent_view():
            v = E(unreal.MaterialExpressionTransform, -1200); v.set_editor_property('transform_source_type', unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD); v.set_editor_property('transform_type', unreal.MaterialVectorCoordTransform.TRANSFORM_TANGENT); ME.connect_material_expressions(E(unreal.MaterialExpressionCameraVectorWS, -1500), '', v, ''); return v, ''
        def night(): n = E(unreal.MaterialExpressionCollectionParameter); n.set_editor_property('collection', mood); n.set_editor_property('parameter_name', 'Night'); return n, ''
        def mooded(h, k): q = E(unreal.MaterialExpressionCollectionParameter); q.set_editor_property('collection', h); q.set_editor_property('parameter_name', k); return q, ''
        if name in ('M_Baku', 'M_BakuCut', 'M_BakuLed'):
            view = E(unreal.MaterialExpressionTransform, -1200); view.set_editor_property('transform_source_type', unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD); view.set_editor_property('transform_type', unreal.MaterialVectorCoordTransform.TRANSFORM_TANGENT); ME.connect_material_expressions(E(unreal.MaterialExpressionCameraVectorWS, -1500), '', view, '')
            put += space() + [('Aa', (base, 'A')), ('UV', (st, '')), ('C', (E(unreal.MaterialExpressionVertexColor), '')), ('VT', (view, '')), ('Col', vector('Color', (1, 1, 1, 1), '')), ('Cells', vector('Cells', (4, 4, 0, 0), 'RGBA')), ('Smooth', scalar('Smooth', .3)), ('FromPic', scalar('SmoothFromPicture', 0)), ('Tint', scalar('UseTint', 0)), ('Day', scalar('RoomLight', 1500)), ('NightLight', scalar('NightLight', 3.4)), ('Night', night()), ('Lamp', scalar('Lamp', 0)), ('Flood', scalar('Flood', 0)), ('City', scalar('City', 0)), ('V', (E(unreal.MaterialExpressionCameraVectorWS), '')), ('SunL', mooded(mood, 'Sun')), ('Air', mooded(air(), 'Light'))]; extra = [('Glow', 3)]
            bump = tex('Bump', '/Engine/EngineMaterials/DefaultNormal', unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL); ME.connect_material_property(bump, 'RGB', P.MP_NORMAL); mt = scalar('Metal', 0)[0]; ME.connect_material_property(mt, '', P.MP_METALLIC)
        if name in ('M_BakuShop', 'M_BakuPaint', 'M_BakuGlow', 'M_BakuBoard'):
            put += space() + [('C', (E(unreal.MaterialExpressionVertexColor), '')), ('Smooth', scalar('Smooth', .4)), ('Day', scalar('RoomLight', 1700)), ('NightLight', scalar('NightLight', 8)), ('Night', night())]; extra = [] if name == 'M_BakuPaint' else [('Glow', 3)]
            if name == 'M_BakuShop': put += [('UV', (st, '')), ('VT', tangent_view())]
        if name == 'M_BakuSea': put += [('W', (E(unreal.MaterialExpressionWorldPosition), '')), ('Depth', (E(unreal.MaterialExpressionPixelDepth), '')), ('T', (E(unreal.MaterialExpressionTime), ''))]; extra = [('Nrm', 3)]
        if name == 'M_BakuLed': put += [('T', (E(unreal.MaterialExpressionTime), ''))]
        if name == 'M_BakuJet': put += [('UV', (st, '')), ('T', (E(unreal.MaterialExpressionTime), ''))]; extra = [('Mask', 1)]
        if name == 'M_BakuFar':
            st4 = E(unreal.MaterialExpressionTextureObjectParameter); st4.set_editor_property('parameter_name', 'Stack'); st4.set_editor_property('texture', unreal.load_asset('/Game/Textures/T_farStack2')); st4.set_editor_property('sampler_type', unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
            put += space() + [('C', (E(unreal.MaterialExpressionVertexColor), '')), ('Ca', (E(unreal.MaterialExpressionVertexColor), 'A')), ('UV', (st, '')), ('Stack', (st4, '')), ('Map', obj('Base', 'ground.png')), ('Satellite', obj('Satellite', 'bakuSatellite.png')), ('SkySat', obj('SkySat', 'bakuSkySat.jpg')), ('NightLight', scalar('NightLight', 3)), ('Night', night())]; extra = [('Glow', 3)]
        if name == 'M_BakuGround': put += space() + [('UV', (st, '')), ('Map', obj('Base', 'ground.png')), ('Satellite', obj('Satellite', 'bakuSatellite.png')), ('SkySat', obj('SkySat', 'bakuSkySat.jpg')), ('Grass', obj('Grass', 'leafy_grass_Diffuse.jpg')), ('GrassN', obj('GrassN', 'leafy_grass_nor_gl.jpg', True)), ('Hard', obj('Hard', 'concrete_pavement_Diffuse.jpg')), ('HardN', obj('HardN', 'concrete_pavement_nor_gl.jpg', True))]; extra = [('Nrm', 3)]
        if name == 'M_BakuRoad': put += space() + [('Map', obj('Base', 'clean_asphalt_Diffuse.jpg')), ('HardN', obj('Bump', 'clean_asphalt_nor_gl.jpg', True)), ('Col', vector('Color', (1, 1, 1, 1), '')), ('Smooth', scalar('Smooth', .22))]; extra = [('Nrm', 3)]
        if name == 'M_BakuLeaf': put += [('Col', vector('Color', (1, 1, 1, 1), '')), ('R', (E(unreal.MaterialExpressionPerInstanceRandom), '')), ('Side', (E(unreal.MaterialExpressionTwoSidedSign), ''))]; extra = [('Through', 3), ('Nrm', 3)]
        c = ME.create_material_expression(m, unreal.MaterialExpressionCustom, -700, 0); ins = []
        for k, _ in put: i = unreal.CustomInput(); i.set_editor_property('input_name', k); ins.append(i)
        outs = []
        for k, n in extra: o = unreal.CustomOutput(); o.set_editor_property('output_name', k); o.set_editor_property('output_type', OT.CMOT_FLOAT1 if n == 1 else OT.CMOT_FLOAT3); outs.append(o)
        c.set_editor_property('description', name); c.set_editor_property('output_type', OT.CMOT_FLOAT4); c.set_editor_property('inputs', ins); c.set_editor_property('additional_outputs', outs); c.set_editor_property('code', code)
        for k, (e, pin) in put:
            if not ME.connect_material_expressions(e, pin, c, k): unreal.log_error('BAKU %s: input %s not connected (%s)' % (name, k, pin))
        def mask(e, pin, **ch): x = ME.create_material_expression(m, unreal.MaterialExpressionComponentMask, -400, 0); [x.set_editor_property(q, q in ch) for q in 'rgba']; ME.connect_material_expressions(e, pin, x, ''); return x
        main = 'return'
        if not ME.connect_material_expressions(c, main, mask(c, main, r=1, g=1, b=1), ''): main = ''
        rgb, al = mask(c, main, r=1, g=1, b=1), mask(c, main, a=1); ME.connect_material_property(rgb, '', P.MP_BASE_COLOR); ME.connect_material_property(al, '', P.MP_ROUGHNESS)
        for k, _ in extra:
            t = {'Glow': P.MP_EMISSIVE_COLOR, 'Nrm': P.MP_NORMAL, 'Through': P.MP_SUBSURFACE_COLOR, 'Mask': P.MP_OPACITY_MASK}[k]
            if not ME.connect_material_property(c, k, t): unreal.log_error('BAKU %s: output %s not connected' % (name, k))
        w = None
        if name in SOAK: w, rgb = wetness(m, rgb, al, (c, 'Nrm') if any(k == 'Nrm' for k, _ in extra) else (bump, 'RGB') if name in ('M_Baku', 'M_BakuLed') else None, SOAK[name])
        if name not in ('M_BakuSea', 'M_BakuGlow', 'M_BakuJet'): sky(m, mood, (rgb, ''), (c, 'Glow') if any(k == 'Glow' for k, _ in extra) else None, w)
        if name in ('M_BakuGround', 'M_BakuRoad', 'M_BakuSea'): m.set_editor_property('tangent_space_normal', False)
        if name in ('M_BakuCut', 'M_BakuLeaf'): m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_MASKED); m.set_editor_property('two_sided', True); m.set_editor_property('opacity_mask_clip_value', .4); ME.connect_material_property(base, 'A', P.MP_OPACITY_MASK)
        if name == 'M_BakuSea':   # no water where there is land: tunnels run below the sea level there
            t = ME.create_material_expression(m, unreal.MaterialExpressionTextureObjectParameter, -900, 1500); t.set_editor_property('parameter_name', 'SkyMap'); t.set_editor_property('texture', unreal.load_asset('/Game/Textures/T_skyFull')); t.set_editor_property('sampler_type', unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR); wp = ME.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -900, 1650); q = ME.create_material_expression(m, unreal.MaterialExpressionCustom, -600, 1500); qi = []
            for k in ('W', 'Sky'): i = unreal.CustomInput(); i.set_editor_property('input_name', k); qi.append(i)
            q.set_editor_property('inputs', qi); q.set_editor_property('output_type', OT.CMOT_FLOAT1); q.set_editor_property('code', 'float2 uv=(float2(-W.x,W.y)/100-float2(%.1f,%.1f))*float2(1/%.1f,1/%.1f); if(any(uv<0)||any(uv>1)) return 1; return Texture2DSampleLevel(Sky,SkySampler,float2(uv.x,1-uv.y),0).a*255>5.1?0:1;' % (EXT['x0'], EXT['z0'], EXT['x1'] - EXT['x0'], EXT['z1'] - EXT['z0'])); ME.connect_material_expressions(wp, '', q, 'W'); ME.connect_material_expressions(t, '', q, 'Sky'); m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_MASKED); ME.connect_material_property(q, '', P.MP_OPACITY_MASK)
        if name == 'M_BakuJet': m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_MASKED); m.set_editor_property('two_sided', True); m.set_editor_property('opacity_mask_clip_value', .4)
        if name == 'M_BakuLeaf': m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
        for k in ('used_with_nanite', 'used_with_instanced_static_meshes'): m.set_editor_property(k, True)
        ME.recompile_material(m); L.save_loaded_asset(m, False); out[name] = m; unreal.log('BAKU parent ' + name)
    simple(out, mood, fresh); return out
def sky_accent(m, mood):
    v = ME.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -800, 300); v.set_editor_property('parameter_name', 'Color'); sky(m, mood, (v, '')); ME.recompile_material(m); L.save_loaded_asset(m, False)
UNDER = '''float3 a=A*Col.rgb; float lamp=C.r, day=C.g; float3 warm=float3(1,.95,.87);
Occ=lerp(.15,1,day); /* the engine multiplies the finished picture, glow too, by the occlusion: the lamps are divided by it */ Glow=a*(warm*lamp*lerp(9000,8.5,Night)*(1+Lamp*4)/Occ+Sun/3.14159*float3(.95,.82,.64)*(.105*SunUp*day)); return float4(a,1-lerp(Smooth,Aa,FromPic));'''
def simple(out, mood, fresh):
    """Car paint, traffic lights and the skin and clothes of people."""
    def make(name):
        p = path(name); old = unreal.load_asset(p) if L.does_asset_exist(p) else None
        if old and not (fresh is True or fresh and name in fresh): out[name] = old; return None
        if old: ME.delete_all_material_expressions(old)
        m = old or A.create_asset(os.path.basename(p), '/Game/Materials', unreal.Material, unreal.MaterialFactoryNew()); out[name] = m; return m
    def end(m, *uses):
        for k in uses: m.set_editor_property(k, True)
        ME.recompile_material(m); L.save_loaded_asset(m, False)
    def num(m, n, v, y): e = ME.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -700, y); e.set_editor_property('parameter_name', n); e.set_editor_property('default_value', v); return e
    m = make('M_BakuCarPaint')
    if m:
        c = ME.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -700, 0); c.set_editor_property('parameter_name', 'Color'); c.set_editor_property('default_value', unreal.LinearColor(.5, .5, .5, 1)); i = ME.create_material_expression(m, unreal.MaterialExpressionPerInstanceCustomData3Vector, -700, 200); i.set_editor_property('data_index', 0); u = num(m, 'UseInstance', 1, 350); x = ME.create_material_expression(m, unreal.MaterialExpressionLinearInterpolate, -350, 100); ME.connect_material_expressions(c, '', x, 'A'); ME.connect_material_expressions(i, '', x, 'B'); ME.connect_material_expressions(u, '', x, 'Alpha'); ME.connect_material_property(x, '', P.MP_BASE_COLOR)
        sky(m, mood, (x, '')); m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_CLEAR_COAT); ME.connect_material_property(num(m, 'Metal', .25, 450), '', P.MP_METALLIC); ME.connect_material_property(num(m, 'Rough', .38, 550), '', P.MP_ROUGHNESS); ME.connect_material_property(num(m, 'Coat', 1, 650), '', P.MP_CUSTOM_DATA0); ME.connect_material_property(num(m, 'CoatRough', .04, 750), '', P.MP_CUSTOM_DATA1); end(m, 'used_with_instanced_static_meshes')
    m = make('M_BakuLight')
    if m:
        i = ME.create_material_expression(m, unreal.MaterialExpressionPerInstanceCustomData3Vector, -700, 0); i.set_editor_property('data_index', 0); k = ME.create_material_expression(m, unreal.MaterialExpressionCollectionParameter, -700, 200); k.set_editor_property('collection', mood); k.set_editor_property('parameter_name', 'Night'); a = num(m, 'DayLight', 26000, 300); b = num(m, 'NightLight', 240, 400); x = ME.create_material_expression(m, unreal.MaterialExpressionLinearInterpolate, -450, 250); ME.connect_material_expressions(a, '', x, 'A'); ME.connect_material_expressions(b, '', x, 'B'); ME.connect_material_expressions(k, '', x, 'Alpha'); y = ME.create_material_expression(m, unreal.MaterialExpressionMultiply, -250, 100); ME.connect_material_expressions(i, '', y, 'A'); ME.connect_material_expressions(x, '', y, 'B'); ME.connect_material_property(y, '', P.MP_EMISSIVE_COLOR); ME.connect_material_property(i, '', P.MP_BASE_COLOR); end(m, 'used_with_instanced_static_meshes')
    def flat(name, code, inputs, emissive, lit=None, blend=None):
        m = make(name)
        if not m: return
        c = ME.create_material_expression(m, unreal.MaterialExpressionCustom, -350, 0); ins = []
        for k, _ in inputs: i = unreal.CustomInput(); i.set_editor_property('input_name', k); ins.append(i)
        c.set_editor_property('inputs', ins); c.set_editor_property('output_type', OT.CMOT_FLOAT3); c.set_editor_property('code', code)
        for k, (cls, pin) in inputs:
            e = ME.create_material_expression(m, cls, -800, 0)
            if cls == unreal.MaterialExpressionCollectionParameter: e.set_editor_property('collection', mood); e.set_editor_property('parameter_name', 'Night')
            if cls == unreal.MaterialExpressionVectorParameter: e.set_editor_property('parameter_name', 'Color'); e.set_editor_property('default_value', unreal.LinearColor(.3, .05, .05, 1))
            ME.connect_material_expressions(e, pin, c, k)
        ME.connect_material_property(c, '', P.MP_EMISSIVE_COLOR if emissive else P.MP_BASE_COLOR)
        if blend: m.set_editor_property('blend_mode', blend); m.set_editor_property('two_sided', True); ME.connect_material_property(num(m, 'Opacity', .16, 300), '', P.MP_OPACITY); m.set_editor_property('translucency_lighting_mode', unreal.TranslucencyLightingMode.TLM_SURFACE)
        ME.connect_material_property(num(m, 'Rough', lit if lit is not None else .5, 450), '', P.MP_ROUGHNESS); end(m)
    uv, wp, col, nt, tm = (unreal.MaterialExpressionTextureCoordinate, ''), (unreal.MaterialExpressionWorldPosition, ''), (unreal.MaterialExpressionVectorParameter, ''), (unreal.MaterialExpressionCollectionParameter, ''), (unreal.MaterialExpressionTime, '')
    m = make('M_BakuUnder')   # the foot tunnels: vertex colour r = light of the lamps, g = how much of the sky is seen (Generator/Tools/underpass.js)
    if m:
        E = lambda c, x, y: ME.create_material_expression(m, c, x, y)
        def pic(n, d, k, y): e = E(unreal.MaterialExpressionTextureSampleParameter2D, -1000, y); e.set_editor_property('parameter_name', n); e.set_editor_property('texture', unreal.load_asset(d)); e.set_editor_property('sampler_type', k); return e
        def mood_of(k, y): e = E(unreal.MaterialExpressionCollectionParameter, -1000, y); e.set_editor_property('collection', mood); e.set_editor_property('parameter_name', k); return e
        t = pic('Base', '/Engine/EngineResources/WhiteSquareTexture', unreal.MaterialSamplerType.SAMPLERTYPE_COLOR, 0); v = E(unreal.MaterialExpressionVectorParameter, -1000, 250); v.set_editor_property('parameter_name', 'Color'); v.set_editor_property('default_value', unreal.LinearColor(1, 1, 1, 1)); vc = E(unreal.MaterialExpressionVertexColor, -1000, 450)
        put = [('A', t, 'RGB'), ('Aa', t, 'A'), ('Col', v, ''), ('C', vc, ''), ('Smooth', num(m, 'Smooth', .4, 650), ''), ('FromPic', num(m, 'SmoothFromPicture', 0, 750), ''), ('Lamp', num(m, 'Lamp', 0, 850), ''), ('Night', mood_of('Night', 950), ''), ('Sun', mood_of('Sun', 1050), ''), ('SunUp', mood_of('SunUp', 1150), '')]
        c = E(unreal.MaterialExpressionCustom, -500, 200); ins, outs = [], []
        for k, _, _ in put: i = unreal.CustomInput(); i.set_editor_property('input_name', k); ins.append(i)
        for k, w in (('Glow', OT.CMOT_FLOAT3), ('Occ', OT.CMOT_FLOAT1)): o = unreal.CustomOutput(); o.set_editor_property('output_name', k); o.set_editor_property('output_type', w); outs.append(o)
        c.set_editor_property('inputs', ins); c.set_editor_property('output_type', OT.CMOT_FLOAT4); c.set_editor_property('additional_outputs', outs); c.set_editor_property('code', UNDER); c.set_editor_property('description', 'Under')
        for k, e, pin in put:
            if not ME.connect_material_expressions(e, pin, c, k): unreal.log_error('BAKU under: input %s not connected' % k)
        for ch, to in (('rgb', P.MP_BASE_COLOR), ('a', P.MP_ROUGHNESS)):
            x = E(unreal.MaterialExpressionComponentMask, -200, 0); [x.set_editor_property(q, q in ch) for q in 'rgba']
            if not ME.connect_material_expressions(c, 'return', x, ''): ME.connect_material_expressions(c, '', x, '')
            ME.connect_material_property(x, '', to)
        if not ME.connect_material_property(c, 'Glow', P.MP_EMISSIVE_COLOR) or not ME.connect_material_property(c, 'Occ', P.MP_AMBIENT_OCCLUSION): unreal.log_error('BAKU under: outputs')
        ME.connect_material_property(pic('Bump', '/Engine/EngineMaterials/DefaultNormal', unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL, 1300), 'RGB', P.MP_NORMAL); ME.connect_material_property(num(m, 'Metal', 0, 1500), '', P.MP_METALLIC); end(m)
    flat('M_BakuPoly', 'return float3(.012,.20,.145)*lerp(5200,7,Night);', [('Night', nt)], True, .12, unreal.BlendMode.BLEND_TRANSLUCENT)
    if 'M_BakuPoly' in out and (fresh is True or fresh and 'M_BakuPoly' in fresh):
        g = out['M_BakuPoly']; g.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
        for e in ME.get_material_expressions(g) if hasattr(ME, 'get_material_expressions') else []:
            if isinstance(e, unreal.MaterialExpressionScalarParameter) and str(e.get_editor_property('parameter_name')) == 'Opacity': e.set_editor_property('default_value', .62)
        ME.recompile_material(g); L.save_loaded_asset(g, False)
    flat('M_BakuAccent', 'return Color;', [('Color', col)], False, .4)
    if 'M_BakuAccent' in out and (fresh is True or fresh and 'M_BakuAccent' in fresh): sky_accent(out['M_BakuAccent'], mood)
    flat('M_BakuRoomGlass', 'return float3(5,6,6.5);', [], True, .05, unreal.BlendMode.BLEND_TRANSLUCENT)
    if 'M_BakuRoomGlass' in out and (fresh is True or fresh and 'M_BakuRoomGlass' in fresh): g = out['M_BakuRoomGlass']; g.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT); ME.recompile_material(g); L.save_loaded_asset(g, False)
    flat('M_BakuRoomLight', 'return float3(1,.94,.84)*2600;', [], True)
    flat('M_BakuRoomScreen', 'float2 q=UV; float t=floor(T*.25); float3 h=frac(sin(dot(floor(W.xy/60),float2(1.3,7.7))+t*2.3+float3(0,2,4))*437.5); float b=.5+.5*sin(q.x*7+T)*sin(q.y*5-T*.7); return lerp(h,float3(.9,.95,1),b*.6)*26;', [('UV', uv), ('W', wp), ('T', tm)], True)
    flat('M_BakuOutside', 'float y=1-UV.y; float2 c=floor(float2(UV.x*46,0)); float s=.28+.3*frac(sin(c.x*12.9)*4375.5); float3 day=y<.16?float3(.5,.47,.42):y<s?float3(.62,.52,.38)*(.55+.45*step(.35,frac(UV.x*92))*step(.4,frac(y*22))):lerp(float3(.75,.85,.95),float3(.3,.52,.85),y); float3 dark=y<.16?.03:y<s?float3(.03,.027,.02)+step(.72,frac(sin(dot(floor(float2(UV.x*92,y*22)),float2(3.1,9.7)))*991.3))*float3(.9,.6,.25)*.5:float3(.008,.012,.03); return lerp(day*34,dark*9,Night);', [('UV', uv), ('Night', nt)], True)
    for name, cut in (('M_BakuPerson', False), ('M_BakuHair', True)):
        m = make(name)
        if not m: continue
        def tex(n, d, k, y): e = ME.create_material_expression(m, unreal.MaterialExpressionTextureSampleParameter2D, -700, y); e.set_editor_property('parameter_name', n); e.set_editor_property('texture', unreal.load_asset(d)); e.set_editor_property('sampler_type', k); return e
        t = tex('Base', '/Engine/EngineResources/WhiteSquareTexture', unreal.MaterialSamplerType.SAMPLERTYPE_COLOR, 0); ME.connect_material_property(t, 'RGB', P.MP_BASE_COLOR); ME.connect_material_property(num(m, 'Rough', .72, 300), '', P.MP_ROUGHNESS); ME.connect_material_property(num(m, 'Shine', .3, 400), '', P.MP_SPECULAR)
        if cut: ME.connect_material_property(t, 'A', P.MP_OPACITY_MASK); m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_MASKED); m.set_editor_property('two_sided', True)
        else: ME.connect_material_property(tex('Bump', '/Engine/EngineMaterials/DefaultNormal', unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL, 500), 'RGB', P.MP_NORMAL)
        sky(m, mood, (t, 'RGB')); end(m, 'used_with_skeletal_mesh')
def kind(n, d):
    if n == 'M_paint': return 'M_BakuCarPaint'
    if n == 'M_377_Glass': return 'M_BakuLed'
    if d.get('kind'): return {'paint': 'M_BakuPaint', 'shop': 'M_BakuShop', 'glow': 'M_BakuGlow', 'board': 'M_BakuBoard', 'plain': 'M_Baku', 'far': 'M_BakuFar', 'accent': 'M_BakuAccent', 'roomglass': 'M_BakuRoomGlass', 'roomlight': 'M_BakuRoomLight', 'roomscreen': 'M_BakuRoomScreen', 'outside': 'M_BakuOutside', 'jet': 'M_BakuJet', 'under': 'M_BakuUnder', 'poly': 'M_BakuPoly'}[d['kind']]
    return 'M_BakuGround' if n == 'M_ground' else 'M_BakuRoad' if n == 'M_asphalt' else 'M_BakuLeaf' if n[2:] in ('leafcard', 'pinecard', 'palmcard', 'olivecard') else 'M_BakuCut' if d['cut'] else 'M_Baku'
