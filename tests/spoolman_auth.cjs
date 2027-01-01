// Run with node tests/spoolman_auth.cjs. Exercise the actual embedded offline assets.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const vm = require('node:vm');
const path = require('node:path');
const {gunzipSync} = require('node:zlib');
const www = path.join(__dirname, '../firmware/CFS_RFID_XIAO_C6_TFT/src/WWW');
function asset(name) {
  const source = fs.readFileSync(path.join(www,name),'utf8').split('{')[1];
  return gunzipSync(Buffer.from(source.match(/\d+/g).map(Number))).toString();
}
const js = asset('spoolman_js.h');
assert.equal(js, fs.readFileSync(path.join(www,'spoolman.js'),'utf8'));
const html = asset('reader_page.h');
assert.match(html, /type="password" id="smToken"/);
const controls = {};
function control(id) {
  return controls[id] ??= {value:'', style:{}, append(){}, setAttribute(){}, showModal(){},
    addEventListener(){}, replaceChildren(){}, querySelectorAll(){return []}};
}
const saved = {base:'http://local:7912',auto:'0',auth:'none'};
const requests = [];
async function fetch(url, options={}) {
  assert(!url.includes('fake.secret'));
  const form = Object.fromEntries(options.body || []);
  if (url === '/spoolman/settings') {
    if (options.method === 'POST') {
      Object.assign(saved,form);
      if (form.auth==='none') delete saved.token;
      return new Response('Saved');
    }
    return new Response(saved.auto+saved.base,{headers:{'X-Spoolman-Auth':saved.token?'token':'none'}});
  }
  if (url === '/spoolman/scan') return new Response('0:');
  if (url === '/spoolman/request') {
    requests.push(form);
    return new Response('ticket',{status:202});
  }
  if (url.startsWith('/spoolman/result?')) {
    const req = requests.at(-1);
    if (req.token==='bad') return new Response('Rejected',{status:401});
    return Response.json(req.op==='info'?{version:'2026.12.1'}:[]);
  }
  if (url === '/spoolman/profiles') return Response.json({rev:'0',rows:[]});
  throw Error(url);
}
const context=vm.createContext({document:{getElementById:control}, location:{hash:''},
  URL, URLSearchParams, AbortSignal, fetch, clearTimeout, console,
  setTimeout(fn,delay){ if(delay===300) fn(); }});
vm.runInContext(js,context);
const run=code=>vm.runInContext(code,context);
async function test(){
  await run('openSpoolman()');
  assert.equal(requests.at(-1).auth,'none');
  assert.equal(run('api'),'http://local:7912/api/v1');
  run('disconnect()');
  control('smAuth').value='token';
  control('smToken').value='fake.secret';
  await run('connect()');
  assert.match(control('smSaved').textContent,/HTTPS/);
  assert.equal(requests.length,1);
  control('smurl').value='https://example.org/sub/';
  control('smToken').value='fake.secret';
  await run('connect()');
  assert.equal(saved.token,'fake.secret');
  assert.equal(saved.base,'https://example.org/sub');
  assert.equal(control('smToken').value,'');
  run('disconnect()');
  await run('openSpoolman()');
  assert.equal(requests.at(-1).auth,'keep');
  assert.equal(requests.at(-1).token,undefined);
  await run("lookup(api,'00001234')");
  assert.deepEqual(requests.slice(-2).map(r=>r.op),['spool','filament']);
  assert(requests.slice(-2).every(r=>r.uid==='00001234' && !r.token));
  run('disconnect()');
  control('smToken').value='bad';
  await run('connect()');
  assert.match(control('smSaved').textContent,/Rejected/);
  assert.equal(saved.token,'fake.secret');
  assert.equal(control('smToken').value,'');
  control('smurl').value='https://other.test';
  await run('connect()');
  assert.match(control('smSaved').textContent,/Enter an API token/);
  assert.equal(requests.length,6);
  control('smAuth').value='none';
  await control('smSave').onclick();
  assert.equal(saved.token,undefined);
  console.log('Spoolman settings and UID lookup checks passed');
}
test().catch(e=>{console.error(e);process.exitCode=1});
