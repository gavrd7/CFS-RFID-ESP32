const test=require('node:test'), assert=require('node:assert/strict'), fs=require('node:fs'), vm=require('node:vm');
const html=fs.readFileSync('firmware/CFS_RFID_XIAO_C6_TFT/src/WWW/html.h','utf8');
const code=html.slice(html.indexOf('// Printer transfer guard'),html.indexOf('function loadDbUpdate'));
const serialize=JSON.stringify;
function fixture(){
  const kvParam=Object.fromEntries(code.match(/'(activate_chamber_temp_control [^']+)'/)[1].split(' ').map(k=>[k,'0']));
  Object.assign(kvParam,{filament_type:'PLA',filament_density:'1.24',pressure_advance:'0.03',nozzle_temperature:'220',
    nozzle_temperature_initial_layer:'220',nozzle_temperature_range_low:'210',nozzle_temperature_range_high:'230'});
  const base={id:'00001',brand:'Generic',name:'PLA',meterialType:'PLA',density:1.24,diameter:'1.75',minTemp:190,maxTemp:230,
    colors:['#ffffff'],rank:10,costPerMeter:0,weightPerMeter:0,shrinkageRate:0,softeningTemp:0,dryingTemp:0,dryingTime:0,isSoluble:false,isSupport:false};
  return {code:0,result:{count:1,version:'1',list:[{base,kvParam,engineVersion:'3.0.0',printerIntName:'F008',nozzleDiameter:['0.4']}]}};
}
function add(db){
  const row=structuredClone(db.result.list[0]);
  Object.assign(row.base,{id:'99999',brand:'Example',name:'Test PLA'});
  db.result.list.push(row);db.result.count++;
}
function setup(){
  const nodes={}, get=id=>nodes[id]??={scrollIntoView(){},style:{}};
  get('printer_host').value='printer';get('pushMaterial').value='99999';
  const state={live:fixture(),disk:fixture(),posts:[],get,confirm:true};
  add(state.disk);
  const c=vm.createContext({jsonDb:serialize(state.disk),document:{getElementById:get},pushAgentBase:()=>'reader',
    loadVendors(){},renderMaterialList(){},Blob,FormData,localStorage:{setItem(k,v){this[k]=v},getItem(k){return this[k]}}});
  vm.runInContext(code,c);
  c.reviewTransfer=async()=>state.confirm;
  c.transferText=async(url,opt)=>{
    if(!opt) return {ticket:'token',text:serialize(url.startsWith('reader')?state.live:state.disk)};
    state.posts.push(url);
    if(url==='/savedb'){
      if(!state.interrupt) state.disk=JSON.parse(await opt.body.get('file').text());
    }else if(url.includes('/pushdb')){
      if(state.fail)throw Error(state.fail);
      state.live=JSON.parse(opt.body);
      if(state.corrupt)state.live.result.list[0].base.rank++;
    }
    return {text:'OK'};
  };
  state.c=c;
  return state;
}
test('addition preserves unrelated live edits and reboots only after readback',async()=>{
  const s=setup();s.live.result.list[0].base.rank=77;s.get('mmReboot').checked=true;
  await s.c.pushToPrinter();
  assert.deepEqual(s.posts,['reader/pushdb?ticket=token','reader/verified-reboot?ticket=token']);
  assert.equal(s.live.result.list[0].base.rank,77);
  assert.equal(s.live.result.count,2);
});
for(const mode of ['backup failed','timeout','corrupt']) test(mode+' stops without retry or reboot',async()=>{
  const s=setup();s.get('mmReboot').checked=true;
  if(mode==='corrupt') s.corrupt=true;else s.fail=mode;
  await s.c.pushToPrinter();
  assert.equal(s.posts.length,1);
  assert.match(s.get('mmMessage').textContent,/unconfirmed/);
});
test('cancel, ID collision and incomplete template never submit',async()=>{
  const s=setup();s.confirm=false;await s.c.pushToPrinter();s.confirm=true;
  add(s.live);s.live.result.list[1].base.rank++;
  await s.c.pushToPrinter();assert.match(s.get('mmMessage').textContent,/conflict/);
  s.live=fixture();delete s.disk.result.list[1].kvParam.pressure_advance;s.c.jsonDb=serialize(s.disk);
  await s.c.pushToPrinter();assert.deepEqual(s.posts,[]);
});
test('sync verifies flash, stale update blocked, unchanged baseline allows intended edit',async()=>{
  const s=setup();await s.c.syncLiveFromPrinter();assert.deepEqual(s.disk,s.live);
  s.get('pushMaterial').value='00001';
  s.disk.result.list[0].base.rank=11;s.c.jsonDb=serialize(s.disk);
  s.live.result.list[0].base.rank=12;
  await s.c.pushToPrinter();assert.deepEqual(s.posts,['/savedb']);
  s.live.result.list[0].base.rank=10;await s.c.pushToPrinter();
  assert.equal(s.live.result.list[0].base.rank,11);
});
test('interrupted sync leaves browser state unchanged',async()=>{
  const s=setup(),before=s.c.jsonDb;s.interrupt=true;
  await s.c.syncLiveFromPrinter();
  assert.equal(s.c.jsonDb,before);assert.match(s.get('mmMessage').textContent,/readback mismatch/);
});
test('reject malformed database, duplicate IDs and inconsistent counts',()=>{
  const {c}=setup(),d=fixture();
  assert.throws(()=>c.checkedDb('{'));
  d.result.count++;assert.throws(()=>c.checkedDb(serialize(d)));
  d.result.list.push(d.result.list[0]);assert.throws(()=>c.checkedDb(serialize(d)));
});
test('staged reader database is compressed and round-trips losslessly',async()=>{
  const c=vm.createContext({Blob,FormData,Response,CompressionStream});
  vm.runInContext(code,c);
  const data=serialize(fixture());
  const file=(await c.readerDbForm(data)).get('file');
  assert.equal(file.name,'material_database.json.gz');
  assert.ok(file.size<data.length);
  assert.equal(require('node:zlib').gunzipSync(await file.arrayBuffer()).toString(),data);
  c.CompressionStream=undefined;
  assert.equal(await (await c.readerDbForm(data)).get('file').text(),data);
});
test('whole database combines edits and additions, retaining printer-only entries in one upload',async()=>{
  const s=setup();
  await s.c.syncLiveFromPrinter();
  s.disk.result.list[0].base.rank=20;
  add(s.disk);add(s.live);
  Object.assign(s.live.result.list[1].base,{id:'90001',name:'Printer only'});
  s.c.jsonDb=serialize(s.disk);
  s.get('pushMaterial').value='all';
  let preview;
  s.c.reviewTransfer=async text=>{preview=text;return true;};
  await s.c.pushToPrinter();
  assert.match(preview,/1 added · 1 updated · 1 unchanged · 0 deleted/);
  assert.match(preview,/Update #00001/);
  assert.match(preview,/Add #99999/);
  assert.equal(s.live.result.list[0].base.rank,20);
  assert.equal(s.live.result.list[1].base.name,'Printer only');
  assert.equal(s.live.result.count,3);
  assert.deepEqual(s.posts,['/savedb','reader/pushdb?ticket=token']);
  await s.c.pushToPrinter();
  assert.equal(s.posts.length,2);
});
test('whole database preserves a printer-only change across subsequent merges',async()=>{
  const s=setup();
  await s.c.syncLiveFromPrinter();
  s.live.result.list[0].base.rank=33;
  add(s.disk);
  s.get('pushMaterial').value='all';
  for(const rank of [14,15]){
    s.disk.result.list[1].base.rank=rank;
    s.c.jsonDb=serialize(s.disk);
    await s.c.pushToPrinter();
    assert.equal(s.live.result.list[0].base.rank,33);
    assert.equal(s.live.result.list[1].base.rank,rank);
  }
});
test('whole database blocks all writes on conflict, duplicate, cancellation or failed verification',async()=>{
  for(const mode of ['conflict','duplicate','cancel','corrupt']){
    const s=setup();
    await s.c.syncLiveFromPrinter();s.posts.length=0;
    add(s.disk);
    if(mode==='conflict'){s.live.result.list[0].base.rank++;s.disk.result.list[0].base.rank+=2;}
    if(mode==='duplicate'){add(s.disk);s.disk.result.list[2].base.id='90002';}
    s.confirm=mode!=='cancel';s.corrupt=mode==='corrupt';
    s.c.jsonDb=serialize(s.disk);
    s.get('pushMaterial').value='all';s.get('mmReboot').checked=true;
    await s.c.pushToPrinter();
    assert.equal(s.posts.length,s.corrupt?1:0,mode);
    if(s.corrupt)assert.match(s.get('mmMessage').textContent,/readback mismatch/);
  }
});
test('printer backup only downloads live data and never replaces the reader',async()=>{
  const s=setup(),before=serialize(s.disk);
  let download;
  s.c.mmMsg=()=>{};
  s.c.downloadSnapshot=(data,name)=>{download=[data,name];};
  await s.c.downloadPrinterDb();
  assert.deepEqual(download,[serialize(s.live),'printer_material_database.json']);
  assert.equal(serialize(s.disk),before);
  assert.equal(s.c.jsonDb,before);
  assert.deepEqual(s.posts,[]);
});
test('pull review identifies lost and changed records before saving',async()=>{
  const s=setup();
  s.live.result.list[0].base.rank++;
  let review;
  s.c.reviewTransfer=async(...args)=>{review=args;return false;};
  await s.c.syncLiveFromPrinter();
  assert.match(review[0],/Removed from reader: 1\n#99999 Example Test PLA/);
  assert.match(review[0],/Replaced on reader: 1\n#00001 Generic PLA/);
  assert.equal(review[4],2);
  assert.deepEqual(s.posts,[]);
});
test('first visit has no previous backup and replacement captures the original reader',async()=>{
  const s=setup(), before=s.c.jsonDb;
  s.c.refreshBackupStatus();
  assert.equal(s.get('previousBackup').disabled,true);
  await s.c.syncLiveFromPrinter();
  assert.equal(s.get('previousBackup').disabled,false);
  assert.equal(s.c.refreshBackupStatus(),before);
});
test('blocked browser storage prevents replacement',async()=>{
  const s=setup();
  s.c.localStorage=null;
  s.c.refreshBackupStatus();
  assert.equal(s.get('previousBackup').disabled,true);
  await s.c.syncLiveFromPrinter();
  assert.deepEqual(s.posts,[]);
});
