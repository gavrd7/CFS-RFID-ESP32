// HTML fragment included in indexData alongside the other full-screen dialogs.
R"SM(
<dialog id="smDialog" aria-labelledby="smTitle">
  <div class="main">
    <header class="mv-head">
      <strong id="smTitle">Spoolman</strong>
      <button type="button" class="btn" id="smClose">Back</button>
    </header>
    <p class="mv-intro">Use a trusted LAN server. While connected, this page looks up held tag UIDs. Going back disconnects the reader.</p>
    <table><tr><td>
      <label for="smurl">Server URL</label>
      <input type="text" inputmode="url" id="smurl" placeholder="http://spoolman.local:7912" style="display:block;width:100%;margin:10px 0">
      <div class="mv-action-row"><button type="button" class="btn" id="smconnect">Test and enable</button></div>
    </td></tr><tr><td>
      <output id="smstatus" style="display:block;white-space:pre-line;line-height:1.6;text-align:center">Disabled</output>
      <section id="smlink" hidden>
        <div class="mv-action-row">
          <label for="smtarget">Existing spool ID</label>
          <input id="smtarget" type="number" min="1" style="width:8rem">
          <button type="button" class="btn" id="smreview">Review link</button>
        </div>
      </section>
    </td></tr></table>
  </div>
</dialog>
<script type="module">
const el = id => document.getElementById('sm' + id);
const panel = el('Dialog');
el('Open').onclick = () => panel.showModal();
el('Close').onclick = () => panel.close();
panel.onclose = disconnect;
if (location.hash === '#spoolman') panel.showModal();

let session = 0, timer;
function disconnect() {
  session++;
  generation++;
  clearTimeout(timer);
  api = current = '';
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

async function poll(epoch) {
  if (!api) return;
  try {
    const uid = await held();
    if (epoch !== session) return;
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
    if (epoch !== session) return;
    generation++;
    current = '';
    el('link').hidden = true;
    show('Reader unavailable');
  }
  if (api) timer = setTimeout(() => poll(epoch), 650);
}

el('connect').onclick = async () => {
  if (api) return disconnect();
  const epoch = ++session;
  el('connect').disabled = el('url').disabled = true;
  try {
    const base = server(el('url').value);
    const {version} = await request(base + '/info');
    if (epoch !== session) return;
    const match = /^v?(\d+)\.(\d+)\./.exec(version);
    if (!match || (+match[1] === 0 && +match[2] < 27)) throw Error('Requires Spoolman 0.27.0+');
    api = base;
    el('connect').textContent = 'Disconnect';
    show('Connected · Hold a tag against the reader.');
    poll(epoch);
  } catch (error) {
    if (epoch !== session) return;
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
    if (token !== generation) return;
    const result = await lookup(api, uid);
    if (result?.id !== id) throw Error('Link could not be verified.');
    if (token === generation) show('Link verified · ' + uid + '\n' + describe(result));
  } catch (error) {
    if (token === generation) show(error.message + (submitted ? '\nCheck Spoolman before retrying.' : ''));
  } finally {
    reviewing = el('review').disabled = false;
  }
};
</script>
)SM"
