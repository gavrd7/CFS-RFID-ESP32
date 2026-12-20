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
  </div>
</dialog>
<script type="module">
const el = id => document.getElementById('sm' + id);
const panel = el('Dialog');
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
    if (epoch === session) el('Saved').textContent = el('Auto').checked ?
      'Saved. Passive scans will use this server even after you leave.' : 'Saved. Standalone lookups are off.';
  } catch (e) { el('Saved').textContent = e.message; }
  finally { el('Save').disabled = false; }
};

function details(uid,row) {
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
async function request(url, body) {
  const epoch = session, scan = generation;
  const [base, route] = url.split(/\/api\/v1(?=\/(?:info|spool|filament)\b)/);
  const path = new URL(route, 'http://reader');
  const [, resource, id] = path.pathname.split('/');
  const op = body ? 'link' : id ? 'preview' : resource;
  const params = new URLSearchParams({base, op, scan:lastScan, id:id || '', uid:body?.uid || path.searchParams.get('tag') || ''});
  const pause = () => new Promise(resolve => setTimeout(resolve, 300));
  const active = () => {
    if (epoch !== session || scan !== generation) throw Error('Request cancelled');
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
      if (response.status === 409) throw Error('Tag already linked. Check Spoolman.');
      if (!response.ok) throw Error(await response.text() || 'HTTP ' + response.status);
      return response.json();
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
