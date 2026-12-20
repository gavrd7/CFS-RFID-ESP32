// Included in indexData with the existing dialog styles and controls.
R"SM(
<dialog id="smDialog" aria-labelledby="smTitle">
  <style>
    #smDialog .main{max-width:780px}
    #smDialog table{table-layout:fixed;width:100%}
    #smDialog td:first-child{width:34%;text-align:right;color:var(--muted)}
    #smDialog td+td{text-align:left}
    #smDialog input[type=text],#smDialog select{width:100%;max-width:360px;margin:0}
    #smDialog progress{display:block;width:100%;max-width:360px;height:10px;margin-top:8px;accent-color:var(--accent)}
    #smDialog [hidden]{display:none!important}
    #smDialog summary{cursor:pointer;font-weight:600;padding:10px 0}
    #smDialog output{display:block;text-align:center;white-space:pre-line;overflow-wrap:anywhere;padding:12px 0}
    #smChip{display:inline-block;width:23px;height:23px;vertical-align:middle;border-radius:50%;border:1px solid var(--muted);margin-right:9px}
    @media(max-width:540px){#smDialog .smForm td{display:block;width:100%;text-align:left;padding:6px 12px}}
  </style>
  <div class="main">
    <header class="mv-head">
      <div><strong id="smTitle">Spoolman</strong><span class="mv-sub">Tap a tag once to see its details</span></div>
      <button type="button" class="btn" id="smClose">Back</button>
    </header>
    <p class="mv-intro" id="smMode"></p>
    <details id="smSettings" open>
      <summary>Connection settings</summary>
      <table class="smForm">
        <tr><td><label for="smurl">Server URL</label></td>
          <td><input type="text" inputmode="url" id="smurl" placeholder="http://spoolman.local:7912"></td></tr>
        <tr><td>Reader display</td><td><label><input id="smAuto" type="checkbox"> Look up tags with the browser closed</label></td></tr>
      </table>
      <div class="mv-action-row"><button type="button" class="btn" id="smSave">Save Settings</button></div>
      <output id="smSaved" aria-live="polite"></output>
    </details>
    <div class="mv-action-row"><button type="button" class="btn" id="smconnect">Test and enable</button></div>
    <output id="smstatus" aria-live="polite">Disabled</output>
    <table id="smDetails" hidden>
      <tr><td>Tag UID</td><td><span id="smValue0"></span></td></tr>
      <tr><td>Spool</td><td><span id="smValue1"></span></td></tr>
      <tr><td>Manufacturer</td><td><span id="smValue2"></span></td></tr>
      <tr><td>Filament</td><td><span id="smValue3"></span></td></tr>
      <tr><td>Material</td><td><span id="smValue4"></span></td></tr>
      <tr><td>Colour</td><td><span id="smChip"></span><span id="smValue5"></span></td></tr>
      <tr><td>Remaining</td><td><span id="smValue6"></span><progress id="smBar" hidden></progress></td></tr>
      <tr><td>Location</td><td><span id="smValue7"></span></td></tr>
    </table>
    <section id="smlink" hidden>
      <div class="mv-action-row">
        <label for="smtarget">Existing spool ID</label>
        <input id="smtarget" type="number" min="1" style="width:8rem">
        <button type="button" class="btn" id="smreview">Review link</button>
      </div>
    </section>
    <div class="mv-action-row" id="smActions" hidden>
      <button class="btn" id="smUse">Use this filament</button>
      <button class="btn" id="smUnlink">Unlink tag</button>
    </div>
    <details id="smCatalogue" hidden>
      <summary>Spoolman catalogue</summary>
      <table class="smForm">
        <tr><td>Search</td><td><select id="smKind" aria-label="Search in">
          <option value="Spool">Active spools</option><option value="Filament">Filaments</option>
          <option value="Vendor">Manufacturers</option></select></td></tr>
        <tr><td><label for="smQuery">Name</label></td><td><input type="text" id="smQuery" maxlength="64" placeholder="Filament or manufacturer name"></td></tr>
      </table>
      <div class="mv-action-row"><button class="btn" id="smPrev" hidden>Previous</button><button class="btn" id="smFind">Search</button><button class="btn" id="smNext" hidden>Next</button></div>
      <table id="smResults"></table>
    </details>
    <details id="smProfiles" hidden>
      <summary>Local profiles</summary>
      <p class="mv-intro">Review a filament or start from an existing material. These profiles stay on the reader and are excluded from printer uploads.</p>
      <table class="smForm">
        <tr><td><label for="smLocal">Saved profiles</label></td><td><select id="smLocal"></select></td></tr>
        <tr><td><label for="smSource">Local material</label></td><td><select id="smSource"></select></td></tr>
        <tr><td><label for="smBrand">Manufacturer</label></td><td><input type="text" id="smBrand" maxlength="64"></td></tr>
        <tr><td><label for="smVendor">Spoolman vendor ID</label></td><td><input type="text" id="smVendor" maxlength="64"></td></tr>
        <tr><td><label for="smName">Product name</label></td><td><input type="text" id="smName" maxlength="64"></td></tr>
        <tr><td><label for="smMaterial">Exact material</label></td><td><input type="text" id="smMaterial" maxlength="64"></td></tr>
        <tr><td><label for="smHex">Colour (hex)</label></td><td><input type="text" id="smHex" maxlength="64"></td></tr>
        <tr><td><label for="smDiameter">Diameter (mm)</label></td><td><input type="text" id="smDiameter" maxlength="64"></td></tr>
        <tr><td><label for="smDensity">Density (g/cm³)</label></td><td><input type="text" id="smDensity" maxlength="64"></td></tr>
      </table>
      <output id="smMatch"></output>
      <div class="mv-action-row">
        <button class="btn" id="smStore">Save local profile</button>
        <button class="btn" id="smPush">Create filament</button>
        <button class="btn" id="smClear">New draft</button>
      </div>
      <section id="smRoll" hidden>
        <table class="smForm">
          <tr><td><label for="smInitial">Starting weight (g)</label></td><td><input type="text" inputmode="decimal" id="smInitial"></td></tr>
          <tr><td><label for="smRemaining">Remaining (g)</label></td><td><input type="text" inputmode="decimal" id="smRemaining"></td></tr>
        </table>
        <div class="mv-action-row"><button class="btn" id="smCreate">Create spool</button></div>
      </section>
    </details>
    <output id="smNotice" aria-live="polite"></output>
  </div>
</dialog>
<script type="module">
const el = id => document.getElementById('sm' + id);
const panel = el('Dialog');
let scanned = null, profiles = [], revision = '', materialList = [], draftId = 0, page = 0;
const notice = message => el('Notice').textContent = message;
const val = key => el(key).value.trim();
const norm = value => String(value || '').toLowerCase().replace(/[^a-z0-9]/g,'');
function family(value) {
  const match = norm(value).match(/petg|pla|abs|asa|tpu|nylon|p[ac]|hips/);
  return match ? match[0] : norm(value);
}
function similar(a,b) {
  const x = norm(a.brand), y = norm(b.brand);
  const name = norm(a.name), other = norm(b.name);
  return !!(x && y && (x.includes(y) || y.includes(x)) &&
    ((name && other && (name.includes(other) || other.includes(name))) ||
    (a.material && family(a.material) === family(b.material) &&
      (!a.diameter || !b.diameter || Number(a.diameter) === Number(b.diameter)))));
}
function label(p) {
  return [p.brand,p.name,p.material,p.diameter && p.diameter+' mm',p.hex && '#'+p.hex].filter(Boolean).join(' · ');
}
function fromFilament(f) {
  return {id:f.id,brand:f.vendor?.name,vendor:f.vendor?.id,name:f.name,material:f.material,
          diameter:f.diameter,density:f.density,hex:f.color_hex,weight:f.weight};
}
function draft() {
  return {server:api,id:draftId,source:val('Source'),brand:val('Brand'),vendor:Number(val('Vendor')),
    name:val('Name'),material:val('Material'),hex:val('Hex').replace(/^#/,'').toUpperCase(),
    diameter:Number(val('Diameter')),density:Number(val('Density'))};
}
function matches(p) {
  return [...materialList,...profiles.filter(x=>x.server===api && x.id!==p.id)].filter(x=>similar(p,x));
}
function refreshMatches() {
  const p = draft(), found = matches(p);
  const old = profiles.find(x=>x.server===api && x.id===draftId);
  el('Match').textContent = [draftId ? 'Spoolman filament #'+draftId : 'New filament',
    old && 'Saved · '+label(old),found.length && 'Possible matches',
    ...found.slice(0,5).map(x=>(x.source ? 'Local #'+x.source : 'Filament #'+x.id)+' · '+label(x))].filter(Boolean).join('\n');
}
function useProfile(p={}) {
  draftId = p.id || 0;
  const saved = profiles.find(x=>x.server===api && x.id===draftId);
  el('Local').value = saved ? String(draftId) : '';
  el('Source').value = saved?.source || p.source || '';
  for (const k of ['Brand','Vendor','Name','Material','Diameter','Density','Hex'])
    el(k).value = p[k.toLowerCase()] ?? '';
  el('Roll').hidden = !draftId;
  el('Push').hidden = !!draftId;
  el('Store').hidden = !draftId;
  el('Initial').value = p.weight ?? '';
  el('Remaining').value = '';
  el('Profiles').open = true;
  refreshMatches();
}
function options() {
  el('Local').replaceChildren(new Option('New draft',''));
  for (const p of profiles.filter(x=>x.server===api))
    el('Local').add(new Option('#'+p.id+' · '+label(p),p.id));
  el('Source').replaceChildren(new Option('Separate reader profile',''));
  for (const p of materialList)
    el('Source').add(new Option('#'+p.source+' · '+label(p),p.source));
}
async function loadProfiles(epoch) {
  const res = await fetch('/spoolman/profiles',{cache:'no-store'});
  if (!res.ok) throw Error('Profiles unavailable');
  const data = await res.json();
  if (session!==epoch) return;
  revision = data.rev;
  profiles = data.rows;
  materialList = [];
  try {
    materialList = JSON.parse(jsonDb).result.list.map(({base:b})=>({
      source:String(b.id),brand:b.brand,name:b.name,material:b.meterialType,diameter:b.diameter}));
  } catch { notice('Local materials unavailable. Reopen Spoolman after the database loads.'); }
  options();
  useProfile();
  el('Profiles').open = false;
  el('Profiles').hidden = false;
  el('Catalogue').hidden = false;
}
function action(key, fn) {
  el(key).onclick = async () => {
    const epoch = session;
    el(key).disabled = true;
    notice('');
    try { await fn(); }
    catch (err) { if (session===epoch) notice(err.message); }
    finally { el(key).disabled = false; }
  };
}
el('Local').onchange = () => useProfile(profiles.find(p=>p.server===api && p.id===Number(val('Local'))));
el('Source').onchange = () => {
  const p = materialList.find(x=>x.source===val('Source'));
  if (!draftId && p) useProfile(p);
  else refreshMatches();
};
el('Profiles').oninput = refreshMatches;
action('Clear',()=>useProfile());
action('Use',()=>{ useProfile(fromFilament(scanned.filament)); el('Profiles').scrollIntoView(); });
action('Store',async () => {
  const p = draft(), epoch = session;
  if (!p.id || !p.name || !p.brand || !p.material || !(p.diameter>0)) throw Error('Check name, manufacturer, material and diameter.');
  const old = profiles.find(x=>x.server===api && x.id===p.id);
  const target = materialList.find(x=>x.source===p.source);
  if (!confirm([old ? 'Replace '+label(old) : 'Save filament #'+p.id,label(p),
      target ? 'Link to '+label(target) : 'Create separate reader profile',
      matches(p).length ? 'Similar materials exist. Confirm your choice.' : ''].join('\n'))) return;
  const rows = profiles.filter(x=>x!==old).concat(p);
  const res = await fetch('/spoolman/profiles',{method:'POST',headers:{'X-Spoolman':'1'},
    body:new URLSearchParams({rows:JSON.stringify(rows),rev:revision})});
  const token = await res.text();
  if (!res.ok) throw Error(token);
  if (epoch!==session) return;
  revision = token;
  profiles = rows;
  options();
  useProfile(p);
  notice('Saved reader profile for filament #'+p.id);
});
action('Unlink',async () => {
  const row = scanned, uid = current, token = generation;
  if (!row?.id || !uid || !confirm('Remove UID '+uid+' from spool #'+row.id+'?')) return;
  await request(api+'/spool/'+row.id+'/tag',{uid},'unlink');
  if (token!==generation) return;
  const check = await lookup(api,uid);
  if (token!==generation) return;
  if (check) throw Error('Unlink could not be verified. Check Spoolman.');
  details(uid,null);
  el('link').hidden = false;
  show('Unlinked tag · '+uid);
});
async function search(index) {
  const kind = val('Kind'), q = val('Query'), epoch = session;
  const rows = await request(api+'/info',null,'find'+kind,{q,page:index});
  if (epoch!==session || kind!==val('Kind') || q!==val('Query')) return;
  page = index;
  el('Prev').hidden = !page;
  el('Next').hidden = rows.length<4;
  el('Results').replaceChildren();
  notice(rows.length ? '' : 'No matches on this page.');
  for (const row of rows) {
    const line = el('Results').insertRow();
    line.insertCell().textContent = kind==='Spool' ? describe(row) :
      kind==='Vendor' ? row.name+' #'+row.id : label(fromFilament(row))+' #'+row.id;
    const btn = document.createElement('button');
    btn.className = 'btn';
    btn.textContent = kind==='Spool' ? 'Select spool' : kind==='Vendor' ? 'Use manufacturer' : 'Use filament';
    line.insertCell().append(btn);
    btn.onclick = () => {
      if (kind==='Spool') {
        if (el('link').hidden || !current) return notice('Tap an unlinked tag first.');
        el('target').value = row.id;
        el('link').scrollIntoView();
      } else {
        if (kind==='Vendor') {
          el('Brand').value = row.name;
          el('Vendor').value = row.id;
          el('Profiles').open = true;
          refreshMatches();
        } else useProfile(fromFilament(row));
        el('Profiles').scrollIntoView();
      }
    };
  }
}
action('Find',()=>search(0));
action('Next',()=>search(page+1));
action('Prev',()=>search(page-1));
el('Kind').onchange = el('Query').oninput = () => {
  el('Results').replaceChildren();
  el('Next').hidden = el('Prev').hidden = true;
};

action('Push',async () => {
  const p = draft(), epoch = session;
  if (!p.name || !p.material || !p.brand || !Number.isInteger(p.vendor) || p.vendor<1 ||
      !(p.diameter>0) || !(p.density>0) || !/^[A-F0-9]{6}$/.test(p.hex))
    throw Error('Choose an existing manufacturer and supply name, material, density, diameter and six-digit colour.');
  const vendors = await request(api+'/info',null,'findVendor',{q:p.brand,page:0});
  if (!vendors.some(x=>x.id===p.vendor && norm(x.name)===norm(p.brand)))
    throw Error('Check the manufacturer and ID using catalogue search.');
  const rows = [];
  for (let n=0; n<10; n++) {
    const batch = await request(api+'/info',null,'findFilament',{q:p.name,page:n});
    if (epoch!==session) return;
    rows.push(...batch);
    if (batch.length<4) break;
    if (n===9) throw Error('Too many possible matches. Use a more specific product name.');
  }
  if (epoch!==session) return;
  const found = rows.map(fromFilament).filter(x=>x.vendor===p.vendor || similar(p,x));
  if (found.length) {
    el('Catalogue').open = true;
    el('Kind').value = 'Filament';
    el('Query').value = p.name;
    await search(0);
    if (epoch!==session) return;
    if (found.some(x=>x.vendor===p.vendor && norm(x.name)===norm(p.name) &&
        norm(x.material)===norm(p.material) && norm(x.hex)===norm(p.hex) && x.diameter===p.diameter))
      return notice('Matching filament found. Select it in the catalogue.');
  }
  if (!confirm(['Create a separate Spoolman filament?',label(p),'Density '+p.density+' g/cm³',
      ...found.slice(0,6).map(x=>'Possible match #'+x.id+' · '+label(x))].join('\n'))) return;
  const created = await request(api+'/filament',{vendor_id:p.vendor,name:p.name,material:p.material,
    diameter:p.diameter,density:p.density,color_hex:p.hex},'newFilament');
  if (session!==epoch) return;
  if (!created?.id) throw Error('Check Spoolman before retrying.');
  useProfile(fromFilament(created));
  notice('Created filament #'+created.id+'. You can now create a spool.');
});
action('Create',async () => {
  const id = draftId, initial = Number(val('Initial')), remaining = Number(val('Remaining')), epoch = session;
  if (!id || !Number.isFinite(initial) || !(initial>0) || !val('Remaining') || !(remaining>=0 && remaining<=initial))
    throw Error('Enter both weights. Remaining must be between zero and the starting weight.');
  const f = await request(api+'/filament/'+id,null,'getFilament');
  if (epoch!==session || f.id!==id || !confirm('Create a spool for #'+id+' · '+label(fromFilament(f))+
      '\n'+remaining+' g remaining of '+initial+' g?')) return;
  const row = await request(api+'/spool',{filament_id:id,initial_weight:initial,remaining_weight:remaining},'newSpool');
  if (session!==epoch) return;
  if (!row?.id) throw Error('Check Spoolman before retrying.');
  el('Remaining').value = '';
  notice('Created spool #'+row.id+'. Tag assignment is separate.');
});

async function openSpoolman() {
  panel.showModal();
  const epoch = session;
  el('connect').disabled = el('Save').disabled = el('url').disabled = true;
  try {
    const res = await fetch('/spoolman/settings',{cache:'no-store',signal:AbortSignal.timeout(4000)});
    if (!res.ok) throw Error();
    const cfg = await res.text();
    if (epoch !== session) return;
    if (cfg.length > 1) el('url').value = cfg.slice(1);
    el('Auto').checked = cfg.startsWith('1');
    el('Mode').textContent = el('Auto').checked ? 'Standalone lookups on' : 'Standalone lookups off';
    el('Settings').open = !el('Auto').checked;
    if (el('Auto').checked) await connect();
  } catch {
    if (epoch === session) show('Could not read settings.');
  } finally {
    if (!api && epoch === session) el('connect').disabled = el('url').disabled = false;
    el('Save').disabled = false;
  }
}
el('Open').onclick = openSpoolman;
el('Close').onclick = () => panel.close();
panel.onclose = disconnect;
el('Save').onclick = async () => {
  const epoch = session;
  el('Save').disabled = true;
  try {
    const base = server(el('url').value).slice(0,-7);
    if (el('Auto').checked && !api) throw Error('Test and enable this server before turning on standalone lookups.');
    const res = await fetch('/spoolman/settings',{method:'POST',headers:{'X-Spoolman':'1'},
      body:new URLSearchParams({base,auto:el('Auto').checked?'1':'0'}),signal:AbortSignal.timeout(5000)});
    if (!res.ok) throw Error(await res.text());
    if (epoch === session) el('Mode').textContent = el('Auto').checked ? 'Standalone lookups on' : 'Standalone lookups off';
    if (epoch === session) el('Saved').textContent = el('Auto').checked ?
      'Saved. Passive scans will use this server even after you leave.' : 'Saved. Standalone lookups are off.';
  } catch (e) { el('Saved').textContent = e.message; }
  finally { el('Save').disabled = false; }
};

function details(uid,row) {
  scanned = row;
  el('Actions').hidden = !row;
  el('Unlink').hidden = !row?.id;
  el('Details').hidden = !row;
  if (!row) return;
  const f = row.filament;
  const hex = /^[0-9a-f]{6}([0-9a-f]{2})?$/i.test(f.color_hex) ? '#'+f.color_hex.slice(0,6) : '';
  const weight = row.remaining_weight;
  const full = row.initial_weight ?? f.weight;
  const values = [uid,row.id ? (row.archived?'Archived #':'#')+row.id : 'Filament only',
    f.vendor?.name,[f.name,'#'+f.id].filter(Boolean).join(' · '),f.material,hex,
    weight == null ? '' : weight+' g',row.location];
  values.forEach((value,i)=>el('Value'+i).textContent = value ?? '');
  el('Chip').hidden = !hex;
  el('Chip').style.backgroundColor = hex;
  const bar = el('Bar');
  bar.hidden = !(Number.isFinite(weight) && full > 0 && weight >= 0 && weight <= full);
  if (!bar.hidden) {
    bar.max = full;
    bar.value = weight;
    bar.setAttribute('aria-label','Remaining filament');
    el('Value6').textContent += ' of '+full+' g ('+Math.round(weight/full*100)+'%)';
  }
}
let session = 0, timer;
function disconnect() {
  session++;
  generation++;
  clearTimeout(timer);
  details('',null);
  el('Catalogue').hidden = el('Profiles').hidden = true;
  el('Results').textContent = '';
  el('Catalogue').open = false;
  notice('');
  el('Saved').textContent = '';
  api = current = lastScan = '';
  el('link').hidden = true;
  el('target').value = '';
  el('connect').disabled = el('url').disabled = false;
  el('connect').textContent = 'Test and enable';
  show('Disabled');
}
const show = message => el('status').textContent = message;

function server(value) {
  const url = new URL(value);
  if (!['http:', 'https:'].includes(url.protocol) || url.username || url.password ||
      url.search || url.hash) throw Error('Enter a base URL without credentials or query parameters.');
  return url.href.replace(/\/+$/, '') + '/api/v1';
}

// Only the ESP32 contacts Spoolman. Each submission runs once on the reader.
async function request(url, body, operation, extras={}) {
  const epoch = session, scan = generation;
  const [base, route] = url.split(/\/api\/v1(?=\/(?:info|spool|filament)\b)/);
  const path = new URL(route, 'http://reader');
  const [, resource, id] = path.pathname.split('/');
  const op = operation || (body ? 'link' : id ? 'preview' : resource);
  const params = new URLSearchParams({...extras, data:body ? JSON.stringify(body) : "", base, op, scan:lastScan, id:id || '', uid:body?.uid || path.searchParams.get('tag') || ''});
  const pause = () => new Promise(resolve => setTimeout(resolve, 300));
  const active = () => {
    if (epoch !== session || ((!operation || operation==='unlink') && scan !== generation)) throw Error('Request cancelled');
  };
  for (let i = 0; i < 80; i++) {
    active();
    const start = await fetch('/spoolman/request', {method:'POST', headers:{'X-Spoolman':'1'},
      body:params, signal:AbortSignal.timeout(4000)});
    if (start.status === 429 && !body) { await pause(); continue; }
    if (start.status !== 202) throw Error(await start.text() || 'Reader request failed');
    const ticket = await start.text();
    for (let j = 0; j < 80; j++) {
      await pause();
      active();
      const response = await fetch('/spoolman/result?ticket=' + encodeURIComponent(ticket),
        {cache:'no-store',signal:AbortSignal.timeout(4000)});
      if (response.status === 202) continue;
      if (response.status === 409 && op==='link') throw Error('Tag already linked. Check Spoolman.');
      if (!response.ok) throw Error(await response.text() || 'HTTP ' + response.status);
      return response.status === 204 ? null : response.json();
    }
    break;
  }
  throw Error('Reader timed out. Check Spoolman before retrying.');
}

async function lookup(api, uid) {
  const rows = await request(api + '/spool?tag=' + uid + '&allow_archived=true&limit=1');
  if (!Array.isArray(rows)) throw Error('Invalid spool response');
  if (rows.length) return rows[0];
  const materials = await request(api + '/filament?tag=' + uid + '&limit=1');
  if (!Array.isArray(materials)) throw Error('Invalid filament response');
  return materials.length ? {filament:materials[0]} : null;
}

function describe(row) {
  const f = row.filament;
  return [row.id ? (row.archived ? 'Archived spool #' : 'Spool #') + row.id : 'Filament only',
          [f.vendor?.name, f.name, f.material].filter(Boolean).join(' · '),
          'Filament #' + f.id, f.color_hex && '#' + f.color_hex,
          row.remaining_weight == null ? '' : row.remaining_weight + ' g',
          row.location].filter(Boolean).join('\n');
}

async function latestScan() {
  const response = await fetch('/spoolman/scan', {cache:'no-store',signal:AbortSignal.timeout(2500)});
  const value = await response.text();
  if (!response.ok || !/^(?:0:|[\da-f]{2,16}:(?:[\da-f]{8}|[\da-f]{14}|[\da-f]{20}))$/i.test(value))
    throw Error('Reader unavailable');
  const [id, uid] = value.split(':');
  return {id, uid:uid.toUpperCase()};
}

let api, current = '', lastScan = '', generation = 0, reviewing = false;
async function read(uid, token) {
  try {
    const row = await lookup(api, uid);
    if (token !== generation) return;
    details(uid,row);
    show(row ? (row.id ? 'Spool #'+row.id+' · '+uid : 'Filament only · '+uid) : 'Unlinked tag · '+uid);
    el('link').hidden = !!row;
  } catch (error) {
    if (token === generation) show('Spoolman unavailable · ' + error.message + '\nTap again to retry.');
  }
}

async function poll(epoch) {
  if (!api) return;
  try {
    const {id, uid} = await latestScan();
    if (epoch !== session) return;
    if (id !== lastScan) {
      details('',null);
      lastScan = id;
      current = uid;
      generation++;
      el('link').hidden = true;
      el('target').value = '';
      if (uid) {
        show('Looking up ' + uid);
        read(uid, generation);
      } else show('Connected · Tap a tag once.');
    }
  } catch {
    // A transient poll failure must not erase a completed lookup.
    if (epoch !== session) return;
    if (!current) show('Reader unavailable · Reconnecting…');
  }
  if (api) timer = setTimeout(() => poll(epoch), 650);
}

async function connect() {
  if (api) return disconnect();
  const epoch = ++session;
  el('connect').disabled = el('url').disabled = true;
  try {
    const base = server(el('url').value);
    show('Connecting from reader…');
    // Ignore presentations from before this connection, including a previous visit.
    const baseline = await latestScan();
    if (epoch !== session) return;
    lastScan = baseline.id;
    const {version} = await request(base + '/info');
    if (epoch !== session) return;
    const match = /^v?(\d+)\.(\d+)\./.exec(version);
    if (!match || (+match[1] === 0 && +match[2] < 27)) throw Error('Requires Spoolman 0.27.0+');
    api = base;
    el('connect').textContent = 'Disconnect';
    show('Connected · Tap a tag once.');
    loadProfiles(epoch).catch(()=>{ if (epoch===session) notice('Could not load local profiles.'); });
    poll(epoch);
  } catch (error) {
    if (epoch !== session) return;
    el('url').disabled = false;
    show('Connection failed · ' + error.message);
  }
  el('connect').disabled = false;
};

el('connect').onclick = connect;
if (location.hash === '#spoolman') openSpoolman();

el('review').onclick = async () => {
  const id = Number(el('target').value);
  const uid = current, token = generation;
  if (reviewing || !uid || el('link').hidden) return;
  if (!Number.isSafeInteger(id) || id < 1) return show('Enter a positive spool ID.');
  reviewing = el('review').disabled = true;
  let submitted = false;
  try {
    const row = await request(api + '/spool/' + id);
    if (token !== generation) return;
    if (row.id !== id || row.archived) throw Error('Choose an active spool.');
    if (!confirm(describe(row) + '\nLink UID ' + uid + ' in Spoolman?')) return;
    const latest = await latestScan();
    if (token !== generation || latest.id !== lastScan || latest.uid !== uid) return;
    submitted = true;
    el('link').hidden = true;
    await request(api + '/spool/' + id + '/tag', {uid});
    if (token !== generation) return;
    const result = await lookup(api, uid);
    if (result?.id !== id) throw Error('Link could not be verified.');
    if (token === generation) details(uid,result);
    if (token === generation) show('Link verified · ' + uid + '\n' + describe(result));
  } catch (error) {
    if (token === generation) show(error.message + (submitted ? '\nCheck Spoolman before retrying.' : ''));
  } finally {
    reviewing = el('review').disabled = false;
  }
};
</script>
)SM"
