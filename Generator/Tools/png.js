// Minimal PNG read (8-bit RGB/RGBA) and write (RGB).
const fs=require('fs'),zlib=require('zlib');
const T=new Uint32Array(256).map((_,n)=>{for(let k=0;k<8;k++)n=n&1?0xedb88320^(n>>>1):n>>>1;return n>>>0});
const crc=b=>{let c=~0;for(const x of b)c=T[(c^x)&255]^(c>>>8);return(~c)>>>0};
exports.write=(f,w,h,rgb,nc=3)=>{/*ch=3)*/const raw=Buffer.alloc((w*nc+1)*h);for(let y=0;y<h;y++)Buffer.from(rgb.buffer,rgb.byteOffset+y*w*nc,w*nc).copy(raw,y*(w*nc+1)+1);
 const ch=(t,d)=>{const b=Buffer.alloc(12+d.length);b.writeUInt32BE(d.length);b.write(t,4,'latin1');d.copy(b,8);b.writeUInt32BE(crc(b.subarray(4,8+d.length)),8+d.length);return b};
 const H=Buffer.alloc(13);H.writeUInt32BE(w);H.writeUInt32BE(h,4);H[8]=8;H[9]=nc===4?6:2;
 fs.writeFileSync(f,Buffer.concat([Buffer.from([137,80,78,71,13,10,26,10]),ch('IHDR',H),ch('IDAT',zlib.deflateSync(raw,{level:6})),ch('IEND',Buffer.alloc(0))]))};
exports.read=f=>{const b=fs.readFileSync(f);let p=8,w,h,c,ids=[];while(p<b.length){const n=b.readUInt32BE(p),t=b.toString('latin1',p+4,p+8),d=b.subarray(p+8,p+8+n);if(t==='IHDR'){w=d.readUInt32BE(0);h=d.readUInt32BE(4);if(d[8]!==8||![2,6].includes(d[9])||d[12])throw Error('png format '+f);c=d[9]===2?3:4}if(t==='IDAT')ids.push(d);p+=12+n}
 const r=zlib.inflateSync(Buffer.concat(ids)),s=w*c,o=new Uint8Array(s*h);for(let y=0;y<h;y++){const F=r[y*(s+1)];for(let i=0;i<s;i++){const x=r[y*(s+1)+1+i],a=i>=c?o[y*s+i-c]:0,u=y?o[(y-1)*s+i]:0,q=y&&i>=c?o[(y-1)*s+i-c]:0;let v=0;if(F===1)v=a;else if(F===2)v=u;else if(F===3)v=(a+u)>>1;else if(F===4){const e=a+u-q,A=Math.abs(e-a),B=Math.abs(e-u),C=Math.abs(e-q);v=A<=B&&A<=C?a:B<=C?u:q}o[y*s+i]=x+v}}return{w,h,c,d:o}};
