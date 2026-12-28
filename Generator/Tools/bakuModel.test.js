'use strict';
const assert=require('node:assert/strict');
const model=require('./bakuModel')();
assert.equal(model.count,36978);
assert.equal([...model.models()].filter(m=>m.mat===0).length,89);
assert.equal([...model.models()].find(m=>m.id===6384).o.length,4);
const first=model.models().next().value;
assert.equal(first.id,6383);
assert.ok(first.o[0][1]<-2480);
const q={o:first.o.slice().reverse(),h:[]};
assert.equal(model.take({...q,h:[first.o]}),undefined);
assert.equal(model.take({o:q.o.map(([x,z])=>[x+2,z]),h:[]}),undefined);
assert.equal(model.take(q,()=>true),undefined);
assert.equal(model.used,0);
assert.equal(model.take(q).id,6383);
assert.equal(model.take(q),undefined);
assert.equal(model.used,1);
// Giriş, yolun içindən keçməsi və əvvəlki bina ilə kəsişmə ayrı yoxlanır.
const opts={
  inside:()=>true,own:()=>true,inB:(x,z)=>x===first.o[0][0]&&z===first.o[0][1],
  occupied:()=>false,blocked:()=>false,draw:()=>assert.fail('Qorunan bina dəyişdi')
};
assert.deepEqual(model.complete(opts).matched,[first.id]);
const other=require('./bakuModel')();
assert.deepEqual(other.complete({...opts,occupied:()=>true}).existing,[first.id]);
assert.deepEqual(other.complete({...opts,blocked:()=>true}).blocked,[first.id]);
assert.deepEqual(other.complete({...opts,draw:m=>assert.equal(m.id,first.id)}).added,[first.id]);
assert.equal(other.used,1);
const X=111320*Math.cos(40.366*Math.PI/180);
for(const e of require('./data/osm.json').elements) {
  if(e.type!=='way'||!e.tags?.building||!e.geometry?.every(Boolean)) continue;
  const o=e.geometry.slice(0,-1).map(p=>[(p.lon-49.8395)*X,(p.lat-40.366)*111132]);
  if(o.length>=3) model.take({o,h:[]});
}
console.log('OSM konturları ilə ilkin uyğunluq',model.used-1);
assert.ok(model.used>1);
