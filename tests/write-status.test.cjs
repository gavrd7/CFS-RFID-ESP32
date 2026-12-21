const test = require('node:test');
const assert = require('node:assert/strict');
const vm = require('node:vm');
const html = require('node:fs').readFileSync('firmware/CFS_RFID_XIAO_C6_TFT/src/WWW/html.h','utf8');
const source = html.slice(html.indexOf('    var readPollTimer'),html.indexOf('    function armReadTag'));
function reader(outcomes, accepted=true) {
  const calls=[], timers=new Map(), message={};
  let tick=0;
  const ctx=vm.createContext({
    document:{getElementById:()=>message}, AbortSignal, clearInterval,
    setTimeout(fn){timers.set(++tick,fn);return tick;},
    clearTimeout(id){timers.delete(id);},
    async fetch(url,options) {
      calls.push([url,options.method || 'GET']);
      if(url==='/canceltag')return {ok:true};
      if(url==='/writetag')return {ok:accepted,headers:{get:()=> 'abc-12'},text:async()=>accepted?'READY TO WRITE':'Apply first'};
      assert.equal(url,'/writeresult?id=abc-12');
      const state=outcomes.shift();
      if(state==='offline')throw Error();
      return {ok:state!=='unknown',status:state==='unknown'?404:200,text:async()=>state};
    }
  });
  vm.runInContext(source,ctx);
  return {ctx,calls,message,timers,async poll(){
    const [id,fn]=timers.entries().next().value;
    timers.delete(id);
    await fn();
  }};
}
for(const [outcome,pattern] of [['complete',/Write complete/],['failed',/Write failed/],['cancelled',/Write cancelled/],['unknown',/status unknown/]]) {
  test('waiting then '+outcome+' stops polling',async()=>{
    const r=reader(['waiting',outcome]);
    await r.ctx.armWriteTag();
    assert.match(r.message.textContent,/Present tag/);
    await r.ctx.armWriteTag();
    await r.poll();
    assert.match(r.message.textContent,pattern);
    assert.equal(r.timers.size,0);
    assert.equal(r.calls.filter(x=>x[1]==='POST').length,1);
  });
}
test('a fast write and a transient connection error never repeat the write',async()=>{
  const r=reader(['offline','complete']);
  await r.ctx.armWriteTag();
  await r.poll();
  assert.match(r.message.textContent,/Write complete/);
  assert.deepEqual(r.calls.map(x=>x[1]),['POST','GET','GET']);
});
test('rejected arming shows the reader message without polling',async()=>{
  const r=reader([],false);
  await r.ctx.armWriteTag();
  assert.equal(r.message.textContent,'Apply first');
  assert.equal(r.calls.length,1);
});
test('cancel supersedes a pending status reply',async()=>{
  let release;
  const r=reader([new Promise(resolve=>{release=resolve;})]);
  const pending=r.ctx.armWriteTag();
  await new Promise(resolve=>setImmediate(resolve));
  await r.ctx.cancelTagAction();
  release('complete');
  await pending;
  assert.match(r.message.textContent,/passive scanning/);
  assert.equal(r.timers.size,0);
});
test('lost result stops with an uncertain outcome',async()=>{
  const r=reader(Array(4).fill('offline'));
  await r.ctx.armWriteTag();
  for(let n=0;n<3;n++)await r.poll();
  assert.equal(r.timers.size,0);
  assert.match(r.message.textContent,/status unknown/);
  assert.equal(r.calls.filter(x=>x[1]==='POST').length,1);
});
