// İndeks və məlumat hissələrini oyunu açmadan yoxlayır.
const fs = require('node:fs');
const assert = require('node:assert/strict');
const data = fs.readFileSync(process.argv[2]||'Baku/Content/BakuData/streetDetail.bin');
assert.equal(data.toString('ascii',0,4),'BKD2');
const cells = data.readUInt32LE(4), totals = Array(15).fill(0), seen = new Set();
let offset = 8+cells*16, largest = 0;
assert(cells>0 && cells<=500000 && offset<=data.length);

for(let i=8; i<8+cells*16; i+=16){
    const east=data.readInt32LE(i), north=data.readInt32LE(i+4);
    const address=data.readUInt32LE(i+8), count=data.readUInt32LE(i+12);
    assert.equal(address,offset);
    assert(count>0 && count<=100000 && offset+count*20<=data.length);
    const key=east+','+north;
    assert(!seen.has(key),key);
    seen.add(key);
    largest=Math.max(largest,count);
    for(let j=0; j<count; j++,offset+=20){
        const x=data.readFloatLE(offset), z=data.readFloatLE(offset+4);
        const base=data.readFloatLE(offset+8), angle=data.readInt16LE(offset+12)/10000;
        const width=data.readUInt16LE(offset+14), height=data.readInt16LE(offset+16);
        const kind=data.readUInt16LE(offset+18);
        assert((kind<3 || kind>=16) && Math.abs(angle)<=3.142 && Number.isFinite(base));
        if(kind===0) assert(width>=680 && width<=3650 && height>=920 && height<=2750);
        else if(kind>=16){
            assert((kind&15)<12 && kind>>9>=1 && kind>>9<=5 && width>=145 && width<=2550 && height>=190 && height<=30000);
        }
        else assert(width>=400 && width<=14000 && Math.abs(height)<=.3*width+1);
        assert(Math.abs(x-east*80-40)<40.01 && Math.abs(z-north*80-40)<40.01);
        assert(x< -1800 || x>1100 || z< -4750 || z> -950);
        totals[kind<3?kind:3+(kind&15)]++;
    }
}
assert.equal(offset,data.length);
assert(totals.every(n=>n>0));
console.log({cells,largest,totals,bytes:offset});
