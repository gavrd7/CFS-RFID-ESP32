// Run from repository root with node --test tests/spoolman.test.cjs
const test = require('node:test');
const assert = require('node:assert/strict');
const vm = require('node:vm');
const page = require('node:fs').readFileSync('firmware/CFS_RFID_XIAO_C6_TFT/src/WWW/spoolman.h','utf8');
const script = require('node:fs').readFileSync('firmware/CFS_RFID_XIAO_C6_TFT/src/WWW/spoolman.js','utf8');
function setup() {
  const nodes = {};
  const ctx = vm.createContext({URL, URLSearchParams, AbortSignal, setTimeout:fn=>fn(), clearTimeout, location:{hash:""}, document:{createElement:()=>({}),
    getElementById: id => nodes[id] ||= {style:{},get value(){return this.v??'';},set value(v){this.v=id==='smBar'?Number(v):String(v);},append(child){this.child=child;},setAttribute(k,v){this[k]=v;}}
  }});
  vm.runInContext(script,ctx);
  return ctx;
}
const row = {id:7,filament:{id:3,name:'Matte'}};
test('preserve proxy path, archived state and zero grams', () => {
  const c = setup();
  assert.equal(c.server('http://lan/proxy/'),'http://lan/proxy/api/v1');
  assert.throws(()=>c.server('http://user:secret@lan'));
  assert.match(c.describe({...row,archived:true,remaining_weight:0}),/Archived spool #7[\s\S]*0 g/);
  assert.doesNotMatch(c.describe(row),/ g/);
});
test('only fall back after successful empty spool response', async () => {
  const c = setup(), calls = [];
  c.request = async path => { calls.push(path); return calls.length===1 ? [] : [row.filament]; };
  assert.equal((await c.lookup('', '0000AABB')).filament.id,3);
  assert.deepEqual(calls,['/spool?tag=0000AABB&allow_archived=true&limit=1','/filament?tag=0000AABB&limit=1']);
  c.request = async path => {calls.push(path); throw Error('offline');};
  await assert.rejects(c.lookup('', '0000AABB'),/offline/);
  assert.equal(calls.length,3);
});
test('ignore late lookup', async () => {
  const c = setup();
  c.lookup = async () => row;
  await c.read('00000001',0);
  await c.read('00000002',-1);
  assert.match(c.document.getElementById('smstatus').textContent,/00000001/);
});
test('cancel, swapped tag, confirmed link and readback', async () => {
  const c = setup(), writes = [];
  vm.runInContext("api='/api/v1';current='0000ABCD';lastScan='ab';el('target').value='7'",c);
  const link = c.document.getElementById('smreview').onclick;
  c.request = async (path,body) => {
    if(body) writes.push([path,body.uid]);
    return path.includes('?') ? [row] : row;
  };
  c.confirm = () => false;
  await link();
  c.confirm = () => true;
  c.latestScan = async () => ({uid:'0000ABCD', id:'cd'});
  await link();
  assert.equal(writes.length,0);
  c.latestScan = async () => ({uid:'0000ABCD', id:'ab'});
  await link();
  assert.deepEqual(writes,[['/api/v1/spool/7/tag','0000ABCD']]);
  assert.match(c.document.getElementById('smstatus').textContent,/Link verified/);
});

test('closing during connection ignores the late server response', async () => {
  const c = setup();
  c.request = async () => ({version:'0.27.1'});
  const get = id => c.document.getElementById('sm' + id);
  get('url').value = 'http://lan';
  const pending = get('connect').onclick();
  get('Dialog').onclose();
  await pending;
  assert.equal(get('status').textContent,'Disabled');
  assert.equal(get('connect').disabled,false);
  assert.equal(vm.runInContext('api',c),'');
});

test('HTTPS proxy prefix, UID and link use reader endpoints only', async () => {
  const c = setup(), ops = [];
  c.fetch = async (url,options) => {
    if (url === '/spoolman/request') {
      assert.equal(options.headers['X-Spoolman'],'1');
      assert.equal(options.body.get('base'),'https://lan/proxy');
      ops.push([options.body.get('op'),options.body.get('id'),options.body.get('uid')]);
      return {status:202,text:async()=> 'abc'};
    }
    assert.equal(url,'/spoolman/result?ticket=abc');
    return {status:200,ok:true,json:async()=>[]};
  };
  const base = c.server('https://lan/proxy/');
  await c.request(base+'/info');
  await c.lookup(base,'0000ABCD');
  await c.request(base+'/spool/7');
  await c.request(base+'/spool/7/tag',{uid:'0000ABCD'});
  assert.deepEqual(ops,[['info','',''],['spool','','0000ABCD'],['filament','','0000ABCD'],
    ['preview','7',''],['link','7','0000ABCD']]);
});

test('never retry link submission when busy', async () => {
  const c = setup();
  let calls = 0;
  c.fetch = async () => { calls++; return {status:429,text:async()=> 'Reader busy'}; };
  await assert.rejects(c.request('https://lan/api/v1/spool/7/tag',{uid:'0000ABCD'}),/busy/);
  assert.equal(calls,1);
});

test('one short tap persists, repeated polls do not duplicate, same UID can be tapped again', async () => {
  const c = setup();
  c.setTimeout = () => 1;
  let event = 'ab:0000abcd';
  c.fetch = async () => ({ok:true,text:async()=>event});
  vm.runInContext("api='/api/v1'",c);
  const seen = [];
  c.lookup = async (_,uid) => { seen.push(uid); return row; };
  await c.poll(0);
  await c.poll(0);
  assert.deepEqual(seen,['0000ABCD']);
  assert.match(c.document.getElementById('smstatus').textContent,/Spool #7/);
  event = 'cd:0000abcd';
  await c.poll(0);
  event = 'ef:00000001';
  await c.poll(0);
  assert.deepEqual(seen,['0000ABCD','0000ABCD','00000001']);
  assert.match(c.document.getElementById('smstatus').textContent,/00000001/);
});

test('opening Spoolman skips the previous scan', async () => {
  const c = setup();
  c.setTimeout = () => 1;
  c.latestScan = async () => ({id:'aa',uid:'0000ABCD'});
  c.request = async () => ({version:'0.27.1'});
  c.fetch=async(path,opts)=>{
    assert.equal(path,'/spoolman/settings');
    assert.equal(opts.body.get('base'),'https://lan');
    assert.equal(opts.body.get('auto'),'0');
    return {ok:true};
  };
  c.loadProfiles=async()=>{};
  c.document.getElementById('smurl').value = 'https://lan';
  c.document.getElementById('smSaved').textContent='Test and enable this server';
  await c.document.getElementById('smconnect').onclick();
  assert.equal(c.document.getElementById('smSaved').textContent,'');
  assert.equal(c.document.getElementById('smLookup').hidden,false);
  await c.poll(1);
  assert.equal(vm.runInContext('current',c),'');
  assert.match(c.document.getElementById('smstatus').textContent,/Tap a tag/);
});

test('spool details show zero, skip unknown weights and clear old colours', () => {
  const c = setup(), get = id => c.document.getElementById('sm'+id);
  c.details('01234567',{...row,remaining_weight:0,initial_weight:800,filament:{...row.filament,color_hex:'090909'}});
  assert.equal(get('Bar').value,0);
  assert.equal(get('Bar').max,800);
  assert.equal(get('Chip').style.backgroundColor,'#090909');
  c.details('01234567',row);
  assert.equal(get('Bar').hidden,true);
  assert.equal(get('Value6').textContent,'');
  assert.equal(get('Chip').hidden,true);
});

test('likely matches preserve the original variant and distinguish other brands', () => {
  const c=setup();
  const p={brand:'ELEGOO',material:'PLA-CF',name:'Carbon',diameter:1.75};
  assert.ok(c.similar(p,{brand:'Elegoo UK',material:'PLA',name:'Black',diameter:1.75}));
  assert.equal(p.material,'PLA-CF');
  assert.equal(c.similar(p,{...p,brand:'Another'}),false);
});
test('unlink verifies the UID is gone after a single confirmed request', async () => {
  const c=setup(), calls=[];
  c.details('0000ABCD',row);
  vm.runInContext("api='/api/v1'; current='0000ABCD'; lastScan='ab'",c);
  c.confirm=()=>true;
  c.request=async (path,data,op)=>{calls.push(op); return [];};
  await c.document.getElementById('smUnlink').onclick();
  assert.deepEqual(calls,['unlink',undefined,undefined]);
  assert.equal(c.document.getElementById('smlink').hidden,false);
});
test('creating a spool uses live filament identity and preserves zero grams', async () => {
  const c=setup(), writes=[];
  vm.runInContext("api='/api/v1';draftId=3;el('Initial').value='1000';el('Remaining').value='0'",c);
  c.confirm=()=>true;
  c.request=async (path,data,op)=>{
    if(op==='getFilament') return row.filament;
    writes.push(JSON.stringify(data));
    return row;
  };
  await c.document.getElementById('smCreate').onclick();
  assert.deepEqual(writes,[JSON.stringify({filament_id:3,initial_weight:1000,remaining_weight:0})]);
});
test('save standalone mode requires an active connection and keeps the proxy prefix', async () => {
  const c=setup(), saves=[];
  const get=id=>c.document.getElementById('sm'+id);
  get('url').value='https://lan/prefix/';
  get('Auto').checked=true;
  c.fetch=async (path,opts)=>{saves.push(opts.body.get('base'));return {ok:true};};
  await get('Save').onclick();
  assert.equal(saves.length,0);
  vm.runInContext("api='https://lan/prefix/api/v1'",c);
  await get('Save').onclick();
  assert.deepEqual(saves,['https://lan/prefix']);
});

test('one page at a time, draft retained and write actions kept off lookup', () => {
  const c = setup(), get = id => c.document.getElementById('sm'+id);
  const pages = ['Lookup','Read','Catalogue','Profiles','Write','Settings'];
  const visible = () => pages.filter(id=>!get(id).hidden);
  assert.deepEqual(visible(),['Settings']);
  assert.equal(get('GoWrite').disabled,true);
  vm.runInContext("api='https://lan/api/v1';profilesReady=true;navigate('Lookup')",c);
  get('Name').value='Matte';
  for(const id of pages) {
    get('Go'+id).onclick();
    assert.deepEqual(visible(),[id]);
    assert.equal(get('Go'+id)['aria-current'],'page');
  }
  assert.equal(get('Name').value,'Matte');
  c.disconnect();
  assert.deepEqual(visible(),['Settings']);
});
test('filament data stays read-only until the user chooses a destination', () => {
  const c=setup(), get=id=>c.document.getElementById('sm'+id);
  vm.runInContext("api='https://lan/api/v1';profilesReady=true;navigate('Read')",c);
  c.inspectFilament({...row.filament,diameter:1.75,settings_bed_temp:0},'Catalogue');
  assert.equal(get('Spec5').textContent,'1.75 mm');
  assert.equal(get('Spec9').textContent,'0 °C');
  assert.equal(get('Name').value,'');
  get('Import').onclick();
  assert.equal(get('Profiles').hidden,false);
  assert.equal(get('Name').value,'Matte');
  assert.equal(get('LocalEditor').child,get('Editor'));
  get('GoWrite').onclick();
  assert.equal(get('Roll').hidden,false);
  assert.equal(get('Editor').hidden,true);
});

test('home toolbar places a single offline Spoolman button after Settings', () => {
  const html = require('node:fs').readFileSync('firmware/CFS_RFID_XIAO_C6_TFT/src/WWW/html.h','utf8');
  const toolbar = html.split('<div class="mv-tools">')[1].split('</div>')[0];
  assert.equal(html.match(/id="smOpen"/g).length,1);
  assert.match(toolbar,/aria-label="Settings"[\s\S]*onclick="openConf\(\)"[\s\S]*id="smOpen" aria-label="Spoolman"/);
  assert.match(toolbar,/id="smOpen"[\s\S]*MIT License[\s\S]*<svg /);
  assert.doesNotMatch(toolbar,/<img |<script/);
});

test('search submits product, manufacturer then material and renders matching spools',async()=>{
  const c=setup(), get=id=>c.document.getElementById('sm'+id), calls=[], buttons=[];
  c.document.createElement=()=>({append:b=>buttons.push(b)});
  Object.assign(get('Results'),{replaceChildren(){},insertRow:()=>({insertCell:()=>({append:b=>buttons.push(b)})})});
  get('Kind').value='Spool';
  get('Query').value='PLA';
  get('Field').value='all';
  vm.runInContext("api='https://lan/api/v1'",c);
  c.fetch=async(url,o)=>{
    if(o.method==='POST'){
      assert.equal(o.body.get('op'),'findSpool');
      assert.equal(o.body.get('q'),'PLA');
      calls.push(o.body.get('field'));
      return {status:202,text:async()=>'ticket'};
    }
    return {ok:true,status:200,json:async()=>calls.length===3?[row]:[]};
  };
  await get('Find').onclick();
  assert.deepEqual(calls,['name','brand','material']);
  assert.match(get('Feedback').textContent,/1 shown/);
  assert.ok(buttons.some(b=>b.textContent==='Prepare CFS tag'));
});
test('catalogue exposes search errors and ignores stale results',async()=>{
  const c=setup(),get=id=>c.document.getElementById('sm'+id);
  get('Results').replaceChildren=()=>{};
  get('Kind').value='Vendor';
  c.request=async()=>{throw Error('offline');};
  await c.search(0);
  assert.match(get('Feedback').textContent,/offline/);
  c.request=async()=>{get('Query').oninput();return [];};
  await c.search(0);
  assert.equal(get('Feedback').textContent,'');
});
test('template creation retains independent parameters, rejects duplicates and filled variants',()=>{
  const c=setup();
  const source={base:{id:'90001',brand:'Generic',name:'Matte',meterialType:'PLA',diameter:'1.75'},
    kvParam:{filament_density:'1.24',nozzle_temperature_range_low:'190',filament_vendor:'Generic'}};
  const fields={brand:'Elegoo',name:'Matte',density:1.26,minTemp:195,maxTemp:230};
  const added=c.cloneMaterial([source],source,fields);
  assert.equal(added.base.id,'90002');
  assert.equal(added.kvParam.filament_density,'1.24');
  assert.equal(added.kvParam.nozzle_temperature_range_low,'190');
  assert.equal(source.kvParam.filament_vendor,'Generic');
  assert.throws(()=>c.cloneMaterial([source,added],source,fields),/Already present/);
  assert.ok(!c.compatible({material:'PLA-CF',diameter:1.75},source.base));
  assert.ok(c.compatible({material:'PLA+',diameter:1.75},source.base));
});

test('distributed browser module matches editable source',()=>{
  const header=require('node:fs').readFileSync('firmware/CFS_RFID_XIAO_C6_TFT/src/WWW/spoolman_js.h','utf8');
  const bytes=Buffer.from(header.split('= {')[1].match(/\d+/g).map(Number));
  assert.equal(require('node:zlib').gunzipSync(bytes).toString(),script);
});
test('larger catalogue pages stay in four-row reader batches and retain fallback field',async()=>{
  const c=setup(),get=id=>c.document.getElementById('sm'+id),pages=[];
  c.document.createElement=()=>({append(){}});
  Object.assign(get('Results'),{replaceChildren(){},insertRow:()=>({insertCell:()=>({append(){}})})});
  get('Kind').value='Spool';get('Limit').value='12';get('Field').value='all';get('Query').value='Elegoo';
  c.request=async(_,b,op,opts)=>{
    if(opts.field==='name') return [];
    pages.push(opts.field+opts.page);
    return [row,row,row,row];
  };
  await c.search(0);await c.search(1);
  assert.deepEqual(pages,['brand0','brand1','brand2','brand3','brand4','brand5']);
  assert.match(get('Feedback').textContent,/12 shown/);
});
test('measured, used, remaining and full fill with optional spool data',()=>{
  const c=setup(),get=id=>c.document.getElementById('sm'+id);
  for(const [key,value] of Object.entries({Fill:'measured',Tare:154,Initial:1000,Remaining:354,Price:0,Lot:'AB',Location:'Dry box'})) get(key).value=value;
  const b=c.spoolBody(9);
  assert.equal(b.remaining_weight,200);assert.equal(b.price,0);assert.equal(b.lot_nr,'AB');
  get('Fill').value='used';assert.equal(c.spoolBody(9).remaining_weight,646);
  get('Fill').value='full';assert.equal(c.spoolBody(9).remaining_weight,1000);
  get('Fill').value='remaining';assert.equal(c.spoolBody(9).remaining_weight,354);
  get('Fill').value='measured';get('Tare').value='';
  assert.throws(()=>c.spoolBody(9),/empty spool/);
});
test('stop a multi-roll submission on an ambiguous result',async()=>{
  const c=setup(),get=id=>c.document.getElementById('sm'+id);
  vm.runInContext("api='https://lan/api/v1';draftId=3",c);
  get('Initial').value=1000;get('Count').value=3;get('Fill').value='full';
  c.confirm=()=>true;
  let posts=0;
  c.request=async(_,body,op)=>{
    if(op==='getFilament')return row.filament;
    if(++posts===2)throw Error('Timeout');
    return row;
  };
  await get('Create').onclick();
  assert.equal(posts,2);
  assert.match(get('Notice').textContent,/Confirmed 1 of 3/);
});
test('scanned filament independent of home fields and links preserve proxy path',async()=>{
  const c=setup(),get=id=>c.document.getElementById('sm'+id);
  vm.runInContext("api='https://lan/prefix/api/v1';current='0000ABCD';profilesReady=true",c);
  c.details('0000ABCD',{...row,initial_weight:750,remaining_weight:51,filament:{...row.filament,vendor:{name:'Elegoo',id:9}}});
  await get('ScanRoll').onclick();
  assert.equal(get('Name').value,'Matte');assert.equal(get('Initial').value,'750');
  assert.equal(get('Remaining').value,'');
  assert.equal(get('WriteLinks').child.href,'https://lan/prefix/?view=manufacturers&sel=vendor:9');
  assert.equal(vm.runInContext('grams(21.6000000000023)',c),'21.6');
});
test('edit one pressure setting independently of every other material value',()=>{
  const c=setup(), record={base:{density:1.26,diameter:'1.75',minTemp:190,maxTemp:230},kvParam:{pressure_advance:'0.03',filament_density:'1.24'}};
  const edit={group:'Slicer',key:'pressure_advance',input:{value:'0.04'},original:'0.03',value:'0.03'};
  const {copy,changes}=c.revisedMaterial(record,[edit]);
  assert.equal(changes.length,1);assert.equal(copy.kvParam.pressure_advance,'0.04');
  assert.equal(copy.kvParam.filament_density,'1.24');assert.equal(record.kvParam.pressure_advance,'0.03');
});
test('hex and opacity round trip',()=>{
  const c=setup(),get=id=>c.document.getElementById('sm'+id);
  get('Hex').value='#09090980';c.syncColour();
  assert.equal(get('Opacity').value,'128');
  get('Opacity').value=255;get('Opacity').oninput();
  assert.equal(get('Hex').value,'090909');
});
test('colour search keeps the brand across pages and applies the selected hex',async()=>{
  const c=setup(),get=id=>c.document.getElementById('sm'+id),calls=[],buttons=[];
  c.document.createElement=()=>({style:{},append(){},setAttribute(){}});
  Object.assign(get('ExternalResults'),{replaceChildren(){buttons.length=0;},append(b){buttons.push(b);}});
  get('Brand').value='Eryone';
  get('ExternalQuery').value='Black';
  c.request=async(_,body,op,{q,offset})=>{
    calls.push([op,q,offset]);
    return offset?[{manufacturer:'ERYONE',color_hexes:['001122','111111']}]:
      Array(12).fill({manufacturer:'Other',color_hex:'000000'});
  };
  await get('ExternalSearch').onclick();
  assert.equal(buttons.length,0);
  assert.equal(get('MoreColours').hidden,false);
  await get('MoreColours').onclick();
  assert.deepEqual(calls,[['external','Eryone Black',0],['external','Eryone Black',12]]);
  assert.equal(get('MoreColours').hidden,true);
  buttons[0].onclick();
  assert.equal(get('Hex').value,'001122');
  get('Brand').oninput();
  assert.equal(get('ExternalResults').hidden,true);
});
test('different colour opens an unsaved variant and retains roll fields',async()=>{
  const c=setup(),get=id=>c.document.getElementById('sm'+id);
  c.useProfile({id:26,brand:'Eryone',name:'TPU',hex:'090909',weight:1000});
  assert.equal(get('RollHex').textContent,'#090909');
  get('Location').value='Dry box';
  get('Remaining').value='0';
  await get('Variant').onclick();
  assert.equal(get('Hex').value,'');
  assert.equal(get('Brand').value,'Eryone');
  assert.equal(get('Roll').hidden,true);
  assert.equal(get('External').open,true);
  assert.equal(get('Remaining').value,'0');
  assert.equal(get('Location').value,'Dry box');
});
test('shared record links label each destination and name icon-only buttons',()=>{
  const c=setup(),items=[],node={append:a=>items.push(a)};
  vm.runInContext("api='https://lan/prefix/api/v1'",c);
  for(const kind of ['spool','filament','vendor']) c.recordLink(node,kind,10);
  assert.deepEqual(items.map(a=>a.textContent),['Open Spool','Open Filament','Open Vendor']);
  c.recordLink(node,'spool',10,true);
  const icon=items[3];
  assert.equal(icon.className,'smRecordIcon');
  assert.match(icon.ariaLabel,/Open Spool #10/);
  assert.equal(icon.href,items[0].href);
  assert.equal(items[1].href,'https://lan/prefix/filament/show/10');
  c.recordLink(node,'vendor',1,true);
  assert.equal(items[4].href,'https://lan/prefix/?view=manufacturers&sel=vendor:1');
  assert.equal(icon.rel,'noopener noreferrer');
});
for(const kind of ['Spool','Filament']) test(kind+' catalogue retains rows across slow batches',async()=>{
  const c=setup(),get=id=>c.document.getElementById('sm'+id),calls=[];
  let shown=0;
  Object.assign(get('Results'),{replaceChildren(){shown=0;},insertRow(){shown++;return {insertCell:()=>({append(){}})};}});
  c.document.createElement=()=>({append(){}});
  get('Kind').value=kind;
  get('Limit').value='20';
  get('Query').value=kind==='Filament'?'eryone':'';
  get('Field').value=kind==='Filament'?'brand':'name';
  c.request=async(_,body,op,opts)=>{
    assert.equal(body,null);
    assert.equal(op,'find'+kind);
    assert.equal(opts.q,get('Query').value);
    assert.equal(opts.field,get('Field').value);
    assert.equal(shown,opts.page*4);
    calls.push(opts.page);
    if(calls.length===2 || (kind==='Filament' && opts.page===1))
      throw Object.assign(Error('timed out'),{name:'TimeoutError'});
    return Array(4).fill(kind==='Spool'?row:row.filament);
  };
  await c.search(0);
  assert.deepEqual(calls,kind==='Spool'?[0,1,1,2,3,4]:[0,1,1]);
  assert.equal(shown,kind==='Spool'?20:4);
  assert.match(get('Feedback').textContent,kind==='Spool'?/20 shown/:/4 shown · Incomplete/);
});
test('saved URL reconnects on every open without enabling standalone or rewriting preferences',async()=>{
  const c=setup(),get=id=>c.document.getElementById('sm'+id);
  get('Dialog').showModal=()=>{};
  c.poll=()=>{};c.loadProfiles=async()=>{};
  c.latestScan=async()=>({id:'aa',uid:'0000ABCD'});
  let requests=0;
  c.fetch=async(path,opts)=>{
    assert.equal(path,'/spoolman/settings');
    assert.equal(opts.method,undefined);
    return {ok:true,text:async()=>'0https://lan/prefix'};
  };
  c.request=async url=>{
    assert.equal(url,'https://lan/prefix/api/v1/info');
    requests++;
    return {version:'0.27.1'};
  };
  for(let n=0;n<2;n++){
    await c.openSpoolman();
    assert.equal(get('Auto').checked,false);
    assert.equal(get('Lookup').hidden,false);
    c.disconnect();
  }
  assert.equal(requests,2);
});
test('local material save failure opens a dialog without moving the editor',async()=>{
  const c=setup(),get=id=>c.document.getElementById('sm'+id);
  const dialog=get('Dialog');dialog.open=true;dialog.scrollTop=940;
  let message;
  c.alert=text=>message=text;
  c.action('Prepare',async()=>{throw Error('Local save failed: incomplete flash write');});
  await get('Prepare').onclick();
  assert.match(message,/flash write/);
  assert.equal(dialog.scrollTop,940);
  assert.equal(get('Prepare').disabled,false);
});
test('product and shade suggestions work across brands, materials and free-text colours',()=>{
  const c=setup();
  for(const [brand,material,name,product,colour] of [
    ['Prusament','PETG','Mango Yellow','PETG','Mango Yellow'],
    ['Another','PCTG','Aurora 742','PCTG','Aurora 742'],
    ['ELEGOO','PLA','Matte Navy Blue','PLA Matte','Navy Blue'],
    ['Geeetech','PLA','Geeetech PLA Silk - Silver','PLA Silk','Silver'],
    ['Eryone','TPU','TPU 95A','TPU 95A',''],
    ['Sunlu','PETG','High Speed Matte PETG - Yellow','High Speed Matte PETG','Yellow'],
    ['Other','PLA','PLA+ White','PLA+','White'],
    ['Other','PA','Pastel Dream','PA','Pastel Dream'],
    ['Other','PA-GF','PA-GF Moss','PA-GF','Moss']
  ]){
    const info=c.productDetails({vendor:{name:brand},name,material,color_hex:'123456'});
    assert.equal(info.product,product,name);
    assert.equal(info.colour,colour,name);
  }
  const explicit=c.productDetails({name:'Special',material:'PLA',extra:{product_name:'"Studio PLA"',color_name:'"Moon"'}});
  assert.equal(explicit.product,'Studio PLA');
  assert.equal(explicit.colour,'Moon');
});
test('Prusament import separates the CFS product, shade and RGB while preserving the Spoolman name',async()=>{
  const c=setup(),get=id=>c.document.getElementById('sm'+id);
  const f={id:27,vendor:{name:'Prusament'},name:'Mango Yellow',material:'PETG',color_hex:'F2B706',diameter:1.75,density:1.27,weight:1000};
  const source={base:{id:'00003',brand:'Generic',name:'Generic PETG',meterialType:'PETG',diameter:'1.75',minTemp:220,maxTemp:270,colors:['#ffffff']},kvParam:{filament_vendor:'Generic'}};
  c.jsonDb=JSON.stringify({result:{list:[source]}});
  c.Option=function(){};
  for(const id of ['CfsId','CfsWeight'])Object.assign(get(id),{replaceChildren(){},add(){}});
  get('Cfs').scrollIntoView=()=>{};
  c.inspectFilament(f);
  assert.equal(get('SourceName').textContent,'Mango Yellow');
  assert.equal(get('Spec2').textContent,'PETG');
  assert.equal(get('Spec4').textContent,'Mango Yellow · #F2B706');
  c.prepareCfs();
  get('CfsId').value='00003';get('CfsMode').value='copy';get('CfsWeight').value='1 KG';
  c.previewTemplate();
  c.confirm=()=>true;
  let saved;
  c.saveNewMaterial=async r=>{saved=r;};
  c.change_types=()=>{};get('Dialog').close=()=>{};
  c.fetch=async()=>({ok:true,text:async()=>'OK'});
  await get('Prepare').onclick();
  assert.equal(saved.base.name,'PETG');
  assert.equal(saved.base.brand,'Prusament');
  assert.equal(saved.base.colors[0],'#F2B706');
  assert.equal(saved.base.density,1.27);
  assert.equal(c.document.getElementById('materialColor').value.toUpperCase(),'#F2B706');
  assert.equal(f.name,'Mango Yellow');
});
