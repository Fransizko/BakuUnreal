// The "Yeni Şəhər" houses and the long front opposite the Water Sports Palace. Turned by a script from the Unity project's StreetFront.cs (our own model, metres): columns, balconies, mansard roofs.
// Local x runs to the viewer's right, y up, z towards the street. Shop signs are plain boards: the street photographs of the Unity version are not used here.
module.exports=({M,chunk,vert,quad,tint})=>{const clamp=(v,a,b)=>Math.min(b,Math.max(a,v)),lerp=(a,b,t)=>a+(b-a)*t,Stone=0,Edge=1,Recess=2,Frame=3,Glass=4,Sky=5,Iron=6,Roof=7,Brass=8,Shade=9,Ivory=10,Red=11,Ashlar=12;
const MAT=[[M.plaster,8],[M.plaster,12],[M.plaster,13],[M.woodPanel,0],[M.pane,0],[M.glass,0],[M.trim,0],[M.trim,0],[M.gold,0],[M.pane,0],[M.plaster,7],[M.brickRed,0],[M.sandstone,0]];
return(f,yard)=>{const id=f.number||0,origin=[f.endX,f.endZ],R=[f.x-f.endX,f.z-f.endZ],length=Math.hypot(...R),right=R.map(v=>v/length),normal=[right[1],-right[0]],ground=Math.max(f.y0||0,f.y1||0)+.17,eaves=id===0?f.top:f.top-2.70,storey=(eaves-ground-3.8)/4;let tris=0;
const World=p=>[origin[0]+right[0]*p[0]+normal[0]*p[2],p[1],origin[1]+right[1]*p[0]+normal[1]*p[2]];
function Quad(m,a,b,c,d){const P=[a,b,c,d].map(World),u=P[1].map((v,i)=>v-P[0][i]),w=P[2].map((v,i)=>v-P[0][i]),k=[u[1]*w[2]-u[2]*w[1],u[2]*w[0]-u[0]*w[2],u[0]*w[1]-u[1]*w[0]],l=Math.hypot(...k);if(l<1e-7)return;const N=k.map(v=>v/l),[mt,tn]=MAT[m];tint(tn);const h=chunk(mt,(P[0][0]+P[2][0])/2,(P[0][2]+P[2][2])/2),U=[a,b,c,d].map(p=>Math.abs(N[1])>.7?[p[0]/4,p[2]/4]:[(p[0]+p[2])/4,p[1]/4]);quad(h,...P.map((p,i)=>vert(h,p,N,U[i])));tris+=2;tint(0)}
function Box(m,l,r,b,t,back,front){if(r<=l||t<=b||front<=back)return;const p=(x,y,z)=>[x,y,z];Quad(m,p(l,b,front),p(l,t,front),p(r,t,front),p(r,b,front));if(front-back>(yard?.28:.05)){Quad(m,p(l,b,back),p(l,t,back),p(l,t,front),p(l,b,front));Quad(m,p(r,b,front),p(r,t,front),p(r,t,back),p(r,b,back));Quad(m,p(l,t,front),p(l,t,back),p(r,t,back),p(r,t,front));if(front-back>.12)Quad(m,p(l,b,back),p(l,b,front),p(r,b,front),p(r,b,back))}}
function Strip(m,y,height,depth,l=0,r=-1){Box(m,l,r<0?length:r,y,y+height,.03,depth)}
function Segment(m,l,r,z0,z1,b,t,depth){const a=[l,b,z0],c=[r,b,z1],q=(p,h,d)=>[p[0],p[1]+(h?t-b:0),p[2]-(d?depth:0)];Quad(m,a,q(a,1),q(c,1),c);Quad(m,q(a,1),q(a,1,1),q(c,1,1),q(c,1));Quad(m,q(a,0,1),a,c,q(c,0,1))}
function Arch(x,y,radius,z,m){const count=10,At=(a,r,d)=>[x+r*Math.cos(a),y+r*Math.sin(a),d];for(let i=0;i<count;i++){const a=i*Math.PI/count,b=(i+1)*Math.PI/count,p=At(a,radius,z),q=At(b,radius,z),u=At(a,radius+.145,z),v=At(b,radius+.145,z),k=(w,d)=>[w[0],w[1],w[2]-d];Quad(m,p,q,v,u);Quad(m,u,v,k(v,.16),k(u,.16));Quad(Recess,k(p,.16),k(q,.16),q,p);Quad(Shade,[x,y,z-.135],k(q,.135),k(p,.135),[x,y,z-.135])}Box(Edge,x-.10,x+.10,y+radius-.03,y+radius+.22,z-.07,z+.07)}
function Sign(mid,y,w,h){Box(Frame,mid-w/2-.06,mid+w/2+.06,y-.05,y+h+.05,.45,.898);Box(Ivory,mid-w/2,mid+w/2,y,y+h,.898,.91)}function Lettering(){}
            function Window(mid,w,b,t,z,seed,door=false)
            {
                let l=mid-w*.5,r=mid+w*.5;
                Box(Recess,l-.14,r+.14,b-.10,t+.12,z-.09,z+.03);
                Box(Frame,l,r,b,t,z+.02,z+.075);
                let panes=w>2.65?3:2;
                let step=w/panes;
                for(let k=0;k<panes;k++){
                    let a=l+k*step;
                    let glass=(seed*7+k)%11<2?Sky:seed%5==0?Shade:Glass;
                    Box(glass,a+.055,a+step-.055,b+.07,t-.07,z+.071,z+.09);
                    if(!door && (seed+k)%4==0)
                        Box(Recess,a+.055,a+.16,b+.09,t-.10,z+.09,z+.105);
                    if(door&&k<2){
                        let grip=mid+(k==0?-.105:.105);
                        Box(Brass,grip-.018,grip+.018,b+.82,b+1.27,z+.09,z+.17);
                    }
                }
                Box(Frame,l,r,t-.48,t-.41,z+.081,z+.123);
                for(const x of [l-.1,r+.1])
                    Box(Edge,x-.068,x+.068,b-.1,t+.13,z+.015,z+.205);
                Box(Edge,l-.22,r+.22,t+.09,t+.22,z,z+.25);
                if(!door)Box(Edge,l-.22,r+.22,b-.16,b-.045,z,z+.32);
            }
            function Column(x,b,t,z,w)
            {
                let h=w*.5;
                Box(Stone,x-h,x+h,b,t,z-.15,z+.31);
                Box(Edge,x-h+.06,x+h-.06,b+.97,t-.6,z+.30,z+.35);
                Box(Stone,x-h-.1,x+h+.1,b,b+.78,z-.07,z+.44);
                Box(Recess,x-h+.03,x+h-.03,b+.13,b+.66,z+.44,z+.456);
                Box(Edge,x-h+.07,x+h-.07,b+.18,b+.61,z+.456,z+.48);
                for(const y of [b+.78,b+.91,t-.61,t-.19])
                    Box(Edge,x-h-.145,x+h+.145,y,y+.105,z-.04,z+.53);
                Box(Edge,x-h-.07,x+h+.07,t-.51,t-.18,z+.12,z+.39);
                for(let i=-2;i<=2;i++){
                    let at=x+i*w*.21;
                    Box(Stone,at-.036,at+.036,t-.49,t-.25,z+.38,z+.46);
                }
            }
            function Balcony(x,y,w,z,curved)
            {
                let l=x-w/2,r=x+w/2;
                if(curved){
                    const steps=14;
                    const Depth=(k)=>z+.42+.58*Math.sin(k*Math.PI/steps);
                    for(let k=0;k<steps;k++){
                        let a=l+w*k/steps,c=l+w*(k+1)/steps,d=Depth(k),e=Depth(k+1);
                        Segment(Stone,a,c,d,e,y-.19,y,.77);
                        Segment(Edge,a,c,d+.055,e+.055,y-.04,y+.05,.13);
                        Segment(Iron,a,c,d,e,y+.78,y+.85,.06);
                        Segment(Iron,a,c,d,e,y+.19,y+.225,.04);
                        Box(Iron,a-.017,a+.017,y+.04,y+.81,d-.055,d);
                        if(k%2==0)Box(Brass,a-.033,a+.033,y+.43,y+.51,d-.068,d+.01);
                    }
                    for(const a of [l,r]){
                        Box(Iron,a-.026,a+.026,y+.78,y+.85,z,z+.44);
                        Box(Iron,a-.026,a+.026,y,y+.81,z+.38,z+.44);
                    }
                }else{
                    Box(Stone,l,r,y-.13,y+.02,z,z+.61);
                    Box(Edge,l-.05,r+.05,y+.65,y+.76,z+.28,z+.66);
                    for(let j=0;j<9;j++){
                        let u=l+.09+(w-.18)*j/8;
                        let h=j==0||j==8?.10:.04;
                        Box(Edge,u-h,u+h,y+.01,y+.66,z+.39,z+.54);
                        Box(Stone,u-.068,u+.068,y+.13,y+.35,z+.36,z+.57);
                    }
                }
            }
            function Cornice(l,r,y,z)
            {
                Strip(Stone,y-.36,.16,z+.25,l,r);
                Strip(Edge,y-.20,.13,z+.39,l,r);
                Strip(Edge,y+.12,.15,z+.61,l,r);
                Strip(Stone,y+.27,.09,z+.68,l,r);
                let count=Math.round((r-l)/.34);
                for(let k=0;k<count;k++){
                    let x=l+(r-l)*(k+.5)/count;
                    Box(Edge,x-.08,x+.08,y-.085,y+.13,z-.06,z+.46);
                }
            }
            function Roofline(bays,step,park=false)
            {
                let ridge=id==0?f.top+2.95:f.top;
                Box(Roof,0,length,eaves,ridge,-.13,.29);
                Strip(Iron,ridge-.06,.145,.39);
                let seaside=f.name=="1079608216_4";
                let rightTower=seaside||id==1||id==4||f.name=="152945887_11";
                let leftTower=seaside||id==3||id==6||id==10||(park&&!rightTower);
                let n=seaside?2:id==8?bays:3;
                if(id==0){
                    let l=leftTower?n*step:0,r=rightTower?length-n*step:length;
                    const Foot=(x,k=0)=>[x,eaves+.24,.86+k];
                    const Cap=(x,k=0)=>[x,ridge,.31+k];
                    Quad(Roof,Foot(l),Cap(l),Cap(r),Foot(r));
                    for(let x=l+.22;x<r-.06;x+=.57){
                        
                        Quad(Iron,Foot(x,.025),Cap(x,.025),Cap(x+.025,.025),Foot(x+.025,.025));
                    }
                    for(const x of [l,r]){
                        let a=Foot(x);let b=Cap(x);const c=[x,a[1],.27];
                        if(x==l)Quad(Roof,c,b,a,a);else Quad(Roof,a,b,c,c);
                    }
                }
                function Tower(start){
                    Box(Stone,start,start+step*n,eaves,ridge+1.24,-2.9,.398);
                    Strip(Edge,ridge+1.24,.18,.62,start,start+step*n);
                    Strip(Stone,ridge+1.42,.13,.72,start,start+step*n);
                    if(seaside)Balcony(start+step*n*.5,ridge+1.52,step*n-.28,-.25,false);
                }
                if(rightTower)Tower(length-step*n);
                if(leftTower||id==8)Tower(0);
                for(let j=0;j<bays;j++){

                    if(f.name=="318926800_3"&&j>=2&&j<=4)continue;
                    let mid=(j+.5)*step;
                    let high=(leftTower&&j<n)||(rightTower&&j>=bays-n)||id==8;
                    let z=id==0&&!high?.91:high?.42:.32,b=eaves+.31;
                    if(id==0&&!high)Box(Recess,mid-.68,mid+.68,b,b+.88,.29,z);
                    Box(Shade,mid-.59,mid+.59,b,b+.84,z,z+.08);
                    Arch(mid,b+.84,.59,z+.22,Edge);
                    for(const x of [mid-.66,mid+.66])Box(Edge,x-.084,x+.084,b,b+.85,z-.03,z+.22);
                    Box(Frame,mid-.033,mid+.033,b,b+1.33,z+.085,z+.115);
                    if(high)Window(mid,1.28,ridge-.49,ridge+.79,z,4);
                }
                Cornice(0,length,eaves,.46);
            }
            function Shopfront()
            {
                let count=id==1?11:id==4?10:id==8?5:id==9?7:id==7?12:9;
                let w=length/count;
                let y=ground;
                for(let j=0;j<count;j++){
                    let a=w*j,mid=a+w*.5;
                    let street=lerp(f.y1,f.y0,mid/length);
                    let sill=street+.20;
                    let door=(id==1||id==4||id==6)?j%3!=1||j==count-1:
                        id==9?j==4:id==3?j==6:j==1||j==count-2;
                    let width=w*(door?.64:.61);
                    Window(mid,width,door?sill:y+.52,y+2.73,.17,j+id,door);
                    if(door){
                        Box(Stone,mid-width*.56,mid+width*.56,street-.44,sill-.01,.1,.65);
                        Box(Edge,mid-width*.55,mid+width*.55,sill-.09,sill,.16,.71);
                    }
                    if(id==1&&j==count-1)Arch(mid,y+2.70,.87,.52,Edge);
                    if(id==7&&!door){
                        for(let k=-2;k<=2;k++)Box(Ivory,mid+k*.28-.014,mid+k*.28+.014,y+.54,y+2.72,.28,.31);
                        for(let k=1;k<=4;k++)Box(Ivory,mid-width/2,mid+width/2,y+.52+k*.43,y+.55+k*.43,.28,.31);
                    }
                }
                for(let j=0;j<=count;j++){
                    let a=Math.max(0,w*j-w*.15),b=Math.min(length,w*j+w*.15);
                    for(let k=0;k<8;k++)Box(Stone,a,b,y-.54+k*.46,y-.1+k*.46,.1,.48);
                    Box(Edge,a-.046,b+.046,y-.73,y+.13,.13,.55);
                    Box(Edge,a-.07,b+.07,y+2.97,y+3.14,.13,.6);
                }
                if(id==1){
                    Sign(length*.085,y+3.01,length*.157,.55,6,562,174,590);
                    Sign(length*.219,y+3.01,length*.10,.57,183,563,259,594);
                    Sign(length*.448,y+3.01,length*.126,.55,534,563,669,594);
                    Sign(length*.611,y+3.01,length*.124,.55,751,561,907,588);
                    let center=length-.86*w;
                    Box(Red,center-2.5,center+2.5,y+2.98,y+3.6,.50,.91);
                    Lettering(center,y+3.29,4.68,"YENİ ŞƏHƏR MARKET");
                }
                if(id==3)Sign(6.5*w,y+2.91,2.5,.56,723,414,777,434);
                if(id==4)Sign(4.5*w,y+2.91,2.47,.61,537,518,595,541);
                if(id==6){
                    Box(Iron,w*1.5-1.6,w*1.5+1.6,y+2.99,y+3.58,.51,.90);
                    Lettering(1.5*w,y+3.28,3.05,"SMART");
                    Sign(4.5*w,y+3.01,4.9,.59,624,492,805,529);
                }
            }
            function Atrium()
            {
                let c=length*.5,w=length*.126,y=ground;
                for(let side=-1;side<=1;side+=2){
                    for(let j=0;j<3;j++){
                        let a=c+side*(w+(j+.5)*(c-w)/3);
                        for(let k=0;k<4;k++){
                            let b=y+.57+k*storey*1.2;
                            Window(a,1.84,b,b+2.35,.22,j+k+id);
                            if(k==3)Arch(a,b+2.35,.93,.54,Edge);
                            if(k==2&&j==1)Balcony(a,b,2.21,.32,true);
                        }
                        Column(c+side*(w+(j+1)*(c-w-.5)/3),y+3.77,eaves,.28,.56);
                    }
                }
                Cornice(0,length,eaves,.46);
                Box(Stone,c-w,c+w,y-.74,f.top+3,-1.85,.92);
                Window(c,3.75,y+.47,y+3.01,.957,3,true);
                for(let j=-1;j<=1;j+=2){
                    Column(c+j*(w-.68),y+3.7,eaves+1.02,1.01,.89);
                    Box(Edge,c+j*(w-.68)-.60,c+j*(w-.68)+.60,y-.66,y+3.74,.77,1.45);
                }
                let width=w-1.52;
                Box(Glass,c-width,c+width,y+3.85,eaves+.46,.92,1);
                for(let i=0;i<=5;i++){
                    let a=c-width+2*width*i/5;
                    Box(id==2?Frame:Ivory,a-.038,a+.038,y+3.85,eaves+.46,1,1.088);
                }
                for(let i=0;i<9;i++)Strip(id==2?Frame:Ivory,y+3.86+(eaves-y-3.4)*i/8,.067,1.08,c-width,c+width);
                Strip(Edge,y+3.52,.31,1.62,c-w-.18,c+w+.18);
                Cornice(c-w-.13,c+w+.13,eaves+1.03,1.1);
                if(id==5)Window(c,4.3,eaves+1.66,f.top+1.85,.96,2);
                else for(let j=-1;j<=1;j++)Window(c+2.18*j,1.52,eaves+1.84,f.top+1.98,.96,2);
                Strip(Edge,f.top+2.78,.35,1.43,c-w-.12,c+w+.12);
                Arch(c,f.top+3.1,1.09,1.28,Edge);
                for(let j=0;j<6;j++){
                    let p=(j+.5)*length/6;
                    if(Math.abs(p-c)<w)continue;
                    Window(p,1.31,eaves+.69,eaves+1.65,.18,3);
                    Arch(p,eaves+1.65,.68,.43,Stone);
                }
            }
            function Bay(mid)
            {
                const sections=9;
                let y=ground;
                for(let i=0;i<sections;i++){
                    let a=i*Math.PI/sections,b=(i+1)*Math.PI/sections;
                    let l=mid-1.76*Math.cos(a),r=mid-1.76*Math.cos(b);
                    let z0=.42+1.23*Math.sin(a),z1=.42+1.23*Math.sin(b);
                    Segment(Glass,l,r,z0,z1,y,f.top+.46,.18);
                    Box(Ivory,l-.04,l+.04,y,f.top+.52,z0-.04,z0+.065);
                    for(let k=0;k<=5;k++){
                        let h=k==0?y-.24:y+3.13+(k-1)*storey;
                        Segment(Stone,l,r,z0+.14,z1+.14,h,h+.61,.54);
                        Segment(Edge,l,r,z0+.2,z1+.2,h+.54,h+.69,.60);
                    }
                    Segment(Stone,l,r,z0+.11,z1+.11,f.top+.11,f.top+.91,.46);
                }
            }
            function Apartments()
            {
                let bays=id==7?11:id==8?5:id==9?7:9;
                let step=length/bays,y=ground;
                for(let i=0;i<=bays;i++){
                    let px=clamp(i*step,.37,length-.37);
                    if(id!=9||i!=3)Column(px,y+3.82,eaves,.25,i%3==0?.71:.46);
                    if(i==bays)break;
                    let mid=(i+.5)*step;
                    let curved=id==8?i==0||i==3:id==7?i==1||i==3||i==8:i==2||i==4||i==7;
                    for(let level=0;level<4;level++){
                        let b=y+3.8+level*storey;
                        let round=curved&&level>0;
                        let width=Math.min(id==9?2.77:1.83,step*.53);
                        Window(mid,width,b+(round?.11:.36),b+storey-.43,.18,level*7+i+id);
                        if(id!=9)Balcony(mid,b+.125,width+.38,.30,round);
                        else if(level==3||level==0)Balcony(mid,b+.125,width+.59,.33,false);
                        if((i*13+level*7+id)%23==0 && step>3.34){
                            let cx=mid+width/2+.39,cy=b+1.21;
                            Box(Ivory,cx-.29,cx+.29,cy,cy+.41,.25,.62);
                            for(let k=0;k<5;k++)Box(Recess,cx-.23,cx+.23,cy+.05+k*.068,cy+.073+k*.068,.62,.634);
                        }
                    }
                }
                Roofline(bays,step);
                if(id==9)Bay(length*.402);
            }

            function Seaside()
            {
                const bays=22;
                let step=length/bays,y=f.base,deck=y+3.48,h=(eaves-deck)/4;
                Box(Ashlar,0,length,f.low-.6,eaves,-.05,.16);
                for(let line=1;line<=6;line++)
                    Strip(Recess,y+.48*line,.032,.183);
                Strip(Recess,deck-.48,.16,.45);
                Strip(Stone,deck-.32,.19,.65);
                Strip(Edge,deck-.13,.13,.83);
                for(let i=0;i<=bays;i++){
                    let x=clamp(step*i,.5,length-.5);
                    Column(x,deck,eaves-.31,.26,i==0||i==bays||i%5==2?.71:.48);
                    if(i==bays)break;
                    let u=(i+.5)*step;
                    let entry=i%5==1||i==9||i==19;
                    let foot=lerp(y-.45,y-.15,u/length);
                    Window(u,entry?1.67:2.06,entry?foot:y+.3,y+2.77,.22,13*i+3,entry);
                    if(entry)Box(Recess,u-1.04,u+1.04,f.low-.25,foot+.04,.15,.44);
                    if(i==3||i==5||i==15){
                        for(let k=0;k<14;k++)
                            Box(k%4==0?Frame:Sky,u-.97,u+.97,y+.34+k*.133,y+.46+k*.133,.316,.35);
                    }
                    if(i==6||i==10||i==17){
                        Box(Ivory,u+1.09,u+1.77,y+1.94,y+2.45,.16,.56);
                        for(let k=0;k<6;k++)Box(Frame,u+1.15,u+1.61,y+2+k*.066,y+2.03+k*.066,.56,.58);
                    }
                    let iron=i==2||i==7||i==9||i==12||i==14||i==19;
                    for(let j=0;j<4;j++){
                        let b=deck+j*h;
                        Window(u,1.67,b+(iron?.17:.42),b+h-.45,.22,i*9+j*7);
                        if(j>0||!iron)Balcony(u,b+.16,2.04,.32,iron);
                        if(j==0&&!iron)Box(Stone,u-1.09,u+1.09,b+.02,b+.13,.18,.82);
                    }
                }
                Roofline(bays,step);

                let cx=length-step*4.1,baseY=eaves+2.94;
                const Point=(k,r,rise)=>{const a=k*Math.PI/8;return[cx+r*Math.cos(a),baseY+rise,-3.65+r*Math.sin(a)]};
                const radii=[3.36,3.27,2.96,2.27,1.18];
                const rises=[0,.54,1.31,1.98,2.45];
                for(let k=0;k<16;k++)for(let j=1;j<radii.length;j++)
                    Quad(Roof,Point(k,radii[j-1],rises[j-1]),Point(k+1,radii[j-1],rises[j-1]),
                        Point(k+1,radii[j],rises[j]),Point(k,radii[j],rises[j]));
                Box(Iron,cx-1.19,cx+1.19,baseY+2.39,baseY+2.77,-4.84,-2.46);
            }

            function ParkFront(centre)
            {
                let bays=centre?7:9;
                let step=length/bays,y=f.base,mid=length*.5;
                let h=(f.top-y-3.48)/4;
                Box(Ashlar,0,length,y+.11,f.top,-.05,.16);
                for(let i=0;i<=bays;i++){
                    let x=clamp(step*i,.46,length-.46);
                    let major=centre?(i==2||i==5):i%3==0;
                    Column(x,y+3.5,f.top-.3,major?.37:.22,major?.62:.42);
                    if(i==bays)break;
                    let u=(i+.5)*step,w=step*.50;
                    let recessed=centre&&i>=2&&i<=4;
                    let entrance=i==bays/2;
                    Window(u,w,entrance?y+.07:y+.59,y+2.84,.2,i,entrance);
                    if(centre&&i%2==1)Arch(u,y+2.15,w*.54,.55,Edge);
                    for(let j=0;j<4;j++){
                        let sill=y+3.48+j*h;
                        let rail=!recessed&&(centre||i%3!=2);
                        Window(u,w,sill+(rail?.23:.45),sill+h-.44,.21,11*i+3*j);
                        if(rail)Balcony(u,sill+.18,w+.36,.32,false);
                        else Box(Stone,u-w*.55,u+w*.55,sill+.08,sill+.22,.13,.38);
                    }
                }
                Strip(Recess,y+2.97,.15,.38);
                Strip(Stone,y+3.12,.25,.69);
                Strip(Edge,y+3.37,.13,.83);
                if(!centre){
                    Roofline(bays,step,true);
                    return;
                }
                Roofline(bays,step);
                let l=step*2,r=length-l,t=f.top+3.38;
                Box(Ashlar,l,r,f.top+.28,t,-2.5,.65);
                for(let j=0;j<3;j++){
                    Window(l+(j+.5)*step,1.35,f.top+.68,t-.58,.68,j);
                    Column(l+j*step,f.top+.4,t-.2,.65,.37);
                }
                Column(r,f.top+.4,t-.2,.65,.37);
                Cornice(l-.35,r+.35,t,.89);
                const a=[l,t+.36,.95],b=[mid,t+1.45,.95],c=[r,t+.36,.95];
                Quad(Stone,a,b,c,c);
                for(const p of [a,c]){const S=p[0]<mid?p:b,E=p[0]<mid?b:p,k=(q,u,d)=>[q[0],q[1]+u,q[2]+d];Quad(Edge,k(S,0,.36),k(S,.17,.36),k(E,.17,.36),k(E,0,.36));Quad(Edge,k(S,.17,.36),k(S,.17,0),k(E,.17,0),k(E,.17,.36));
                }
            }
            function Courtyard()
            {
                
                let y=f.base,h=(f.top-y)/5;
                if(f.name=="1079608216_4"){
                    Seaside();
                    
                    return;
                }
                Box(Recess,0,length,f.low-.73,y+.12,-.04,.08);
                if(f.name=="152945887_23"||f.name=="318926800_3"||f.name=="152945887_11"){
                    ParkFront(f.name=="318926800_3");
                    
                    return;
                }
                if(f.name=="152945887_22"||f.name=="152945887_12"||f.name=="318926800_0"||f.name=="318926800_2"){
                    Box(Ashlar,0,length,y+.11,f.top,-.04,.1);
                    Strip(Edge,y+3.37,.13,.48);
                    for(const x of [.44,length*.5,length-.44])
                        Column(x,y+3.5,f.top-.3,.12,.52);
                    Box(Roof,0,length,f.top,f.top+2.95,-.06,.15);
                    Cornice(0,length,f.top,.16);
                    
                    return;
                }
                Box(Stone,0,length,y+.11,f.top,-.04,.055);
                Strip(Edge,y+.11,.14,.16);
                Strip(Stone,y+h-.13,.16,.19);
                Strip(Edge,y+h+.03,.11,.29);
                Strip(Stone,f.top-.38,.18,.28);
                Strip(Edge,f.top-.20,.19,.41);


                if(length>=2.35 && f.name!="152945887_4"){
                    let count=Math.max(1,Math.round(length/3.25));
                    if(f.door && count%2==0)count++;
                    let pitch=length/count;
                    for(let col=0;col<count;col++){
                        let x=(col+.5)*pitch;
                        for(let floor=0;floor<5;floor++){
                            if(floor==0 && f.door && Math.abs(x-length*.5)<2.55)continue;
                            let b=y+floor*h;
                            Window(x,Math.min(1.62,pitch*.51),b+.79,b+h-.68,.065,
                                   col*19+floor*7+Math.round(length));
                        }
                    }
                    for(let j=0;j<=count;j++){
                        if(j!=0 && j!=count && (j%3!=0 || count-j<2))continue;
                        let x=clamp(j*pitch,.34,length-.34);
                        Column(x,y+h+.14,f.top-.38,.06,.36);
                    }
                }
                
            }
if(yard)Courtyard();else{Box(Recess,0,length,Math.min(f.y0,f.y1)-.85,ground+.10,-.16,.22);Box(Stone,0,length,ground+.09,eaves,-.13,.17);Strip(Stone,ground+3.07,.54,.55);Strip(Edge,ground+3.58,.18,.76);Strip(Stone,ground+3.76,.09,.81);if(id===2||id===5)Atrium();else{Shopfront();Apartments()}}
return tris}};
