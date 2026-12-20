#pragma once
static const char spoolmanPage[] PROGMEM = R"SM(<!doctype html>
<html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Spoolman | CFS RFID</title>
<style>
body{font:16px/1.5 system-ui;max-width:38rem;margin:3rem auto;padding:0 1rem;color:#162941}
input,button{font:inherit;padding:.55rem;border:1px solid #879bb0;border-radius:.4rem}
button{background:#0047ab;color:white;cursor:pointer}
output{display:block;white-space:pre-line;background:#eff5fc;padding:1rem;margin:1rem 0}
input{max-width:90%}
</style>
<a href="/">← CFS RFID</a><h1>Spoolman</h1>
<p>Use a trusted LAN server with browser access enabled. While connected, this tab sends held tag UIDs to that server for lookup. Close this tab to stop.</p>
<label>Server URL<br><input id="url" type="url" placeholder="http://spoolman.local:7912" size="32"></label>
<button id="connect">Test and enable</button>
<output id="status">Disabled</output>
<section id="link" hidden>
<label>Existing spool ID <input id="target" type="number" min="1"></label>
<button id="review">Review link</button>
</section>
<script>
const el = id => document.getElementById(id);
const show = message => el('status').textContent = message;

function server(value) {
  const url = new URL(value);
  if (!['http:', 'https:'].includes(url.protocol) || url.username || url.password ||
      url.search || url.hash) throw Error('Enter a base URL without credentials or query parameters.');
  return url.href.replace(/\/+$/, '') + '/api/v1';
}

async function request(url, body) {
  const options = {credentials:'omit', redirect:'error', cache:'no-store',
                   signal:AbortSignal.timeout(5000)};
  if (body) Object.assign(options, {method:'POST', headers:{'Content-Type':'application/json'},
                                    body:JSON.stringify(body)});
  const response = await fetch(url, options);
  if (response.status === 409) throw Error('Tag already linked. Check Spoolman.');
  if (!response.ok) throw Error('HTTP ' + response.status);
  return response.json();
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

async function held() {
  const response = await fetch('/spoolman/held', {cache:'no-store',signal:AbortSignal.timeout(2500)});
  const uid = await response.text();
  if (!response.ok || !/^(?:[\da-f]{8}|[\da-f]{14}|[\da-f]{20})?$/i.test(uid))
    throw Error('Reader unavailable');
  return uid.toUpperCase();
}

let api, current = '', generation = 0, reviewing = false;
async function read(uid, token) {
  try {
    const row = await lookup(api, uid);
    if (token !== generation) return;
    show(uid + '\n' + (row ? describe(row) : 'Unlinked tag'));
    el('link').hidden = !!row;
  } catch (error) {
    if (token === generation) show('Spoolman unavailable · ' + error.message + '\nRemove and retry.');
  }
}

async function poll() {
  if (!api) return;
  try {
    const uid = await held();
    if (uid !== current) {
      current = uid;
      generation++;
      el('link').hidden = true;
      if (uid) {
        show('Looking up ' + uid);
        read(uid, generation);
      } else show('Hold a tag against the reader.');
    }
  } catch {
    generation++;
    current = '';
    el('link').hidden = true;
    show('Reader unavailable');
  }
  if (api) setTimeout(poll, 650);
}

el('connect').onclick = async () => {
  if (api) return location.reload();
  el('connect').disabled = el('url').disabled = true;
  try {
    const base = server(el('url').value);
    const {version} = await request(base + '/info');
    const match = /^v?(\d+)\.(\d+)\./.exec(version);
    if (!match || (+match[1] === 0 && +match[2] < 27)) throw Error('Requires Spoolman 0.27.0+');
    api = base;
    el('connect').textContent = 'Disconnect';
    show('Connected · Hold a tag against the reader.');
    poll();
  } catch (error) {
    el('url').disabled = false;
    show('Connection failed · ' + error.message + '\nCheck the server URL and browser access (CORS).');
  }
  el('connect').disabled = false;
};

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
    if (await held() !== uid || token !== generation) return;
    submitted = true;
    el('link').hidden = true;
    await request(api + '/spool/' + id + '/tag', {uid});
    const result = await lookup(api, uid);
    if (result?.id !== id) throw Error('Link could not be verified.');
    if (token === generation) show('Link verified · ' + uid + '\n' + describe(result));
  } catch (error) {
    if (token === generation) show(error.message + (submitted ? '\nCheck Spoolman before retrying.' : ''));
  } finally {
    reviewing = el('review').disabled = false;
  }
};
</script></html>)SM";
