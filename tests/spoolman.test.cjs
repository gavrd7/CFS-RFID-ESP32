// Run from repository root with node --test tests/spoolman.test.cjs
const test = require('node:test');
const assert = require('node:assert/strict');
const vm = require('node:vm');
const page = require('node:fs').readFileSync('firmware/CFS_RFID_XIAO_C6_TFT/src/WWW/spoolman.h','utf8');
const script = page.split('<script type="module">')[1].split('</script>')[0];
function setup() {
  const nodes = {};
  const ctx = vm.createContext({URL, AbortSignal, clearTimeout, location:{hash:""}, document:{
    getElementById: id => nodes[id] ||= {}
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
  vm.runInContext("api='/api/v1';current='0000ABCD';el('target').value='7'",c);
  const link = c.document.getElementById('smreview').onclick;
  c.request = async (path,body) => {
    if(body) writes.push([path,body.uid]);
    return path.includes('?') ? [row] : row;
  };
  c.confirm = () => false;
  await link();
  c.confirm = () => true;
  c.held = async () => '00000001';
  await link();
  assert.equal(writes.length,0);
  c.held = async () => '0000ABCD';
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
