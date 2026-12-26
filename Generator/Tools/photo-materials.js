// Rectify surveyed image patches into repeatable Unity albedo + relief maps.
// Coordinates of the four corners are in the reference views specified below.
const fs=require('node:fs'),path=require('node:path'),png=require('./png');
const dir=path.join(__dirname,'../Assets/Baku/Resources/Textures');
const clamp=(x,a,b)=>Math.max(a,Math.min(x,b));
function image(name,width){
 const raw=fs.readFileSync(path.join(__dirname,'../Logs/photos/'+name+'.bgra'));
 const height=raw.length/width/4;
 return (x,y,k)=>{
  if(!(x>=0&&y>=0&&x<width-1&&y<height-1))throw Error(name+' outside photograph');
  const i=((y|0)*width+(x|0))*4+2-k,t=x%1,u=y%1,j=i+width*4;
  return (raw[i]*(1-t)+raw[i+4]*t)*(1-u)+(raw[j]*(1-t)+raw[j+4]*t)*u;
 };
}
function project([x,y,a,b,c,d,e,f]){
 const dx=a-c,dy=b-d,ex=e-c,ey=f-d,U=x-a+c-e,V=y-b+d-f;
 const g=(U*ey-V*ex)/(dx*ey-dy*ex),h=(dx*V-dy*U)/(dx*ey-dy*ex);
 return (u,v)=>[(x+((1+g)*a-x)*u+((1+h)*e-x)*v)/(1+g*u+h*v),(y+((1+g)*b-y)*u+((1+h)*f-y)*v)/(1+g*u+h*v)];
}
function material(name,file,width,w,h,corners,transform,target,relief,curve=0){
 const read=image(file,width),unique=['puppetFront','governmentArch','hiltonBlue','museumWindows','museumEntrance','museumFrieze'].includes(name),p=project(corners),data=new Float32Array(w*h*3),normal=Buffer.alloc(w*h*3),col=Buffer.alloc(w*h*4);
 const mean=[0,0,0],lum=new Float32Array(w*h);
 for(let y=0;y<h;y++)for(let x=0;x<w;x++){
  const u=(x+.5)/w,v=(y+.5)/h;
  const [a,b]=p(u,v),[xx,yy]=transform(a,b+curve*4*u*(1-u));
  for(let k=0;k<3;k++){
   let c=read(xx,yy,k);
   data[(y*w+x)*3+k]=c;mean[k]+=c/(w*h);
  }
 }
 // Remove broad illumination gradients without replacing the photographed joints.
 const radius=Math.round(w*.09);
 for(let k=0;k<3;k++){
  const sum=new Float64Array((w+1)*(h+1)),pitch=w+1;
  for(let y=0;y<h;y++)for(let x=0;x<w;x++){
   const j=y*pitch+x;
   sum[j+pitch+1]=data[(y*w+x)*3+k]+sum[j+pitch]+sum[j+1]-sum[j];
  }
  for(let y=0;y<h;y++)for(let x=0;x<w;x++){
   const l=Math.max(0,x-radius),r=Math.min(w,x+radius),t=Math.max(0,y-radius),b=Math.min(h,y+radius);
   const avg=(sum[b*pitch+r]-sum[b*pitch+l]-sum[t*pitch+r]+sum[t*pitch+l])/((r-l)*(b-t));
   const i=(y*w+x)*3+k,weight=unique?.18:name==='nizami81'?0:.72;
   data[i]*=target[k]/(mean[k]*(1-weight)+avg*weight);
  }
 }
 // Symmetric feather at the seam only. Preserve the full floor sequence on Nizami.
 for(const vertical of [false,true]){
  if(unique||vertical&&name==='nizami81')continue;
  const length=vertical?h:w,margin=Math.floor(length*.065);
  for(let q=0;q<(vertical?w:h);q++)for(let t=0;t<margin;t++)for(let k=0;k<3;k++){
   const index=p=>3*(vertical?p*w+q:q*w+p)+k;
   const a=index(t),b=index(length-t-1),delta=(data[b]-data[a])*.5*(1-t/margin)**2;
   data[a]+=delta;data[b]-=delta;
  }
 }
 for(let i=0;i<w*h;i++){
  for(let k=0;k<3;k++){const v=clamp(data[i*3+k],0,255);col[4*i+k]=v;lum[i]+=v/765}
  col[i*4+3]=name==='hiltonBlue'?161:name==='nizami81'&&lum[i]<.29?135:42;
 }
 const at=(x,y)=>lum[((y+h)%h)*w+(x+w)%w];
 for(let y=0;y<h;y++)for(let x=0;x<w;x++){
  const u=(at(x-1,y)-at(x+1,y))*relief,v=(at(x,y+1)-at(x,y-1))*relief;
  const m=127/Math.hypot(u,v,1),i=3*(y*w+x);
  normal[i]=128+u*m;normal[i+1]=128+v*m;normal[i+2]=128+m;
 }
 png.write(path.join(dir,name+'.png'),w,h,col,4);
 png.write(path.join(dir,name+'_n.png'),w,h,normal);
}
// Museum Centre, photograph by Marco Monelli. Use only unoccluded details.
material('museumEntrance','m3',4160,128,512,[615,174,678,174,682,461,619,461],(x,y)=>[1490+x,1490+y],[135,108,86],.55);
material('museumFrieze','m3',4160,2048,256,[10,62,1085,53,1085,163,12,176],(x,y)=>[1490+x,1490+y],[183,157,126],.92);
material('museumPaving','m3',4160,256,256,[486,99,634,136,492,180,351,144],(x,y)=>[1100+2*x,2750+2*y],[162,157,150],1.6);
if(process.argv.includes('--museum'))process.exit(0);
material('qalaRibs','tower',4096,512,512,[111,110,329,100,323,345,82,359],(x,y)=>[305+x/.65,860+y/.65],[176,150,119],1.3,-10);
material('qalaBase','q1',960,256,128,[260,340,330,320,332,390,260,404],(x,y)=>[100+x*390/350,130+y*390/350],[175,149,116],1);
material('icherisheherWall','w3',3264,1024,512,[41,81,551,92,601,305,13,306],(x,y)=>[1100+x*1480/610,990+y*1480/610],[169,147,122],2.7);
material('icherisheherSetts','road',4608,1024,1024,[124,27,403,19,536,291,29,301],(x,y)=>[1300+x*2250/640,2360+y*2250/640],[118,115,111],2.1);
material('oldTownWalk','road',4608,512,512,[255,52,593,52,285,375,5,349],(x,y)=>[x*2,2450+y*2],[145,136,124],1.45);
material('oldTownSetts','road',4608,2048,1024,[151,21,510,20,606,240,37,240],(x,y)=>[1080+x*4,2440+y*4],[118,116,112],2.4);
// Photograph from Icherisheher. Rectify individual arched bays, keeping ground at v=0.
material('oldTownArch','road',4608,512,1024,[914,85,1108,6,1105,577,919,540],(x,y)=>[x*4608/1120,y*4608/1120],[160,130,100],.8);
material('oldTownDoor','road',4608,512,1024,[55,83,246,195,241,550,55,615],(x,y)=>[x*4608/1120,y*4608/1120],[117,93,70],.8);
material('nizami81','n81',2560,512,2048,[362,27,494,67,485,536,360,535],(x,y)=>[x*3.2,y*3.2],[165,149,129],.65);
// Single elevation panels use inset UVs and no edge wrapping across the photograph.
material('puppetFront','puppet',4143,2048,512,[43,217,573,214,573,365,31,361],(x,y)=>[x*4143/650,y*4143/650],[179,152,123],.48);
material('governmentArch','hilton',8160,512,1024,[112,54,552,86,585,914,123,903],(x,y)=>[4720+x,900+y],[177,154,125],.62);
material('governmentWindows','hilton',8160,256,256,[42,80,257,89,268,329,50,316],(x,y)=>[5290+x,1260+y],[170,148,123],.6);
material('hiltonBlue','hilton',8160,512,1024,[23,40,521,54,594,789,23,797],(x,y)=>[1610+x,1510+y],[71,101,126],.45);
material('museumWindows','m3',4160,128,512,[241,177,302,177,304,465,242,465],(x,y)=>[1490+x,1490+y],[148,123,99],.52);
material('neftchilar','hilton',8160,1024,512,[388,284,462,287,542,321,407,316],(x,y)=>[x*8160/700,y*8160/700],[75,73,72],2.2);
const sat=image('sat',1250),{a,b,s,r}=require('./data/photos/registration.json');
const {minX,minZ,maxX,maxZ}=require('../Assets/Baku/Resources/cityinfo.json');
const pixels=Buffer.alloc(512*1024*3);
for(let j=0;j<1024;j++)for(let i=0;i<512;i++){
 const x=minX+(i+.5)*(maxX-minX)/512,z=maxZ-(j+.5)*(maxZ-minZ)/1024;
 for(let k=0;k<3;k++)pixels[(j*512+i)*3+k]=sat(a+s*x+r*z,b+r*x-s*z,k);
}
png.write(path.join(dir,'bakuSatellite.png'),512,1024,pixels);
