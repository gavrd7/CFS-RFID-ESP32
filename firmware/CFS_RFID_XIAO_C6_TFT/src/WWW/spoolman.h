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
    #smNav{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:7px;margin:0 0 16px}
    #smNav .btn{margin:0;padding:9px 5px;font-size:14px;background:var(--panel2);border:1px solid var(--border);min-height:42px}
    #smNav .btn[aria-current=page]{background:#1974ba;border-color:var(--accent);color:white}
    #smNav .btn:disabled{opacity:.55;cursor:default}
    #smDialog output:empty{display:none}
    #smDialog #smResults td:first-child{width:60%;text-align:left;white-space:pre-line}
    #smDialog #smResults td+td{text-align:center}
    #smDialog #smResults .btn{max-width:100%;margin:3px 0}
    @media(max-width:540px){#smNav{grid-template-columns:repeat(2,minmax(0,1fr))}}
    #smDialog output{display:block;text-align:center;white-space:pre-line;overflow-wrap:anywhere;padding:12px 0}
    #smChip{display:inline-block;width:23px;height:23px;vertical-align:middle;border-radius:50%;border:1px solid var(--muted);margin-right:9px}
    @media(max-width:540px){#smDialog .smForm td{display:block;width:100%;text-align:left;padding:6px 12px}}
  </style>
  <div class="main">
    <header class="mv-head">
      <div><strong id="smTitle">Spoolman</strong><span class="mv-sub" id="smState">Disconnected</span></div>
      <button type="button" class="btn" id="smClose">Back</button>
    </header>
    <nav id="smNav" aria-label="Spoolman pages">
      <button type="button" class="btn" id="smGoLookup" aria-controls="smLookup">Tag & spool</button>
      <button type="button" class="btn" id="smGoRead" aria-controls="smRead">Filament data</button>
      <button type="button" class="btn" id="smGoCatalogue" aria-controls="smCatalogue">Catalogue</button>
      <button type="button" class="btn" id="smGoProfiles" aria-controls="smProfiles">Local profiles</button>
      <button type="button" class="btn" id="smGoWrite" aria-controls="smWrite">Add to Spoolman</button>
      <button type="button" class="btn" id="smGoSettings" aria-controls="smSettings">Settings</button>
    </nav>
    <p class="mv-intro" id="smHelp"></p>
    <output id="smNotice" aria-live="polite"></output>
    <section id="smLookup" aria-label="Tag and spool lookup" hidden>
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
      <div class="mv-action-row"><button class="btn" id="smNewRoll">Add this spool to Spoolman</button></div>
      <div class="mv-action-row">
        <label for="smtarget">Existing spool ID</label>
        <input id="smtarget" type="number" min="1" style="width:8rem">
        <button class="btn" id="smPick">Find spool</button>
        <button type="button" class="btn" id="smreview">Review link</button>
      </div>
    </section>
    <div class="mv-action-row" id="smActions" hidden>
      <button class="btn" id="smUse">View filament</button>
      <button class="btn" id="smDirectTag">Prepare CFS tag</button>
      <button class="btn" id="smUnlink">Unlink tag</button>
    </div>
    </section>
    <section id="smRead" aria-label="Filament data" hidden>
      <p class="mv-intro" id="smOrigin">Tap a tag or choose a filament from the catalogue.</p>
      <table id="smSpec" hidden>
        <tr><td>Filament ID</td><td id="smSpec0"></td></tr>
        <tr><td>Manufacturer</td><td id="smSpec1"></td></tr>
        <tr><td>Product</td><td id="smSpec2"></td></tr>
        <tr><td>Material</td><td id="smSpec3"></td></tr>
        <tr><td>Colour</td><td id="smSpec4"></td></tr>
        <tr><td>Diameter</td><td id="smSpec5"></td></tr>
        <tr><td>Density</td><td id="smSpec6"></td></tr>
        <tr><td>Nominal weight</td><td id="smSpec7"></td></tr>
        <tr><td>Nozzle temperature</td><td id="smSpec8"></td></tr>
        <tr><td>Bed temperature</td><td id="smSpec9"></td></tr>
      </table>
      <div class="mv-action-row">
        <button class="btn" id="smBrowse">Find filament</button>
        <button class="btn" id="smImport" hidden>Review local profile</button>
        <button class="btn" id="smUseRoll" hidden>Add spool to Spoolman</button>
        <button class="btn" id="smMake" hidden>Prepare CFS tag</button>
      </div>
      <section id="smCfs" hidden>
        <p class="mv-intro">Choose an existing reader material or copy a compatible template. Saving a new material changes the local database. Printer sync is separate.</p>
        <table class="smForm">
          <tr><td>Material</td><td><select id="smCfsMode" aria-label="Material action"><option value="use">Use existing material</option><option value="copy">Create from template</option></select></td></tr>
          <tr><td>Local record</td><td><select id="smCfsId" aria-label="Local material or template"></select></td></tr>
          <tr><td>Spool size</td><td><select id="smCfsWeight" aria-label="Spool size"></select></td></tr>
          <tr><td>Tag colour</td><td><input type="color" id="smCfsColor" aria-label="Tag colour"></td></tr>
          <tbody id="smNewFields" hidden>
            <tr><td><label for="smCfsBrand">Brand</label></td><td><input type="text" id="smCfsBrand" maxlength="64"></td></tr>
            <tr><td><label for="smCfsName">Product name</label></td><td><input type="text" id="smCfsName" maxlength="64"></td></tr>
            <tr><td><label for="smCfsDensity">Density (g/cm³)</label></td><td><input type="text" id="smCfsDensity" maxlength="64"></td></tr>
            <tr><td><label for="smCfsMin">Min nozzle (°C)</label></td><td><input type="text" id="smCfsMin" maxlength="64"></td></tr>
            <tr><td><label for="smCfsMax">Max nozzle (°C)</label></td><td><input type="text" id="smCfsMax" maxlength="64"></td></tr>
          </tbody>
        </table>
        <output id="smCfsPreview"></output>
        <div class="mv-action-row"><button class="btn" id="smPrepare">Review and prepare tag</button></div>
      </section>
    </section>
    <section id="smCatalogue" aria-label="Catalogue" hidden>
      <table class="smForm">
        <tr><td>Search</td><td><select id="smKind" aria-label="Search in">
          <option value="Spool">Active spools</option><option value="Filament">Filaments</option>
          <option value="Vendor">Manufacturers</option></select></td></tr>
        <tr id="smFieldRow"><td>Match</td><td><select id="smField" aria-label="Match"><option value="all">Name, then brand, then material</option><option value="name">Product name</option><option value="brand">Manufacturer</option><option value="material">Material</option></select></td></tr>
        <tr><td><label for="smQuery">Search term</label></td><td><input type="text" id="smQuery" maxlength="64" placeholder="Name, ID or blank to browse"></td></tr>
      </table>
      <div class="mv-action-row"><button class="btn" id="smPrev" hidden>Previous</button><button class="btn" id="smFind">Search</button><button class="btn" id="smNext" hidden>Next</button></div>
      <output id="smFeedback" aria-live="polite"></output>
      <table id="smResults"></table>
    </section>
    <section id="smProfiles" aria-label="Local profiles" hidden>
      <p class="mv-intro">Choose a saved profile or review a filament from the reader or catalogue. These profiles stay on the reader and are excluded from printer uploads.</p>
      <table class="smForm">
        <tr><td><label for="smLocal">Saved profiles</label></td><td><select id="smLocal"></select></td></tr>
      </table>
      <div id="smLocalEditor"></div>
      <div class="mv-action-row">
        <button class="btn" id="smFromRead">Choose filament</button>
        <button class="btn" id="smStore">Save local profile</button>
        <button class="btn" id="smToWrite">Write to Spoolman</button>
      </div>
    </section>
    <section id="smWrite" aria-label="Write to Spoolman" hidden>
      <div class="mv-action-row"><button class="btn" id="smHomeRoll">Use current CFS selection</button></div>
      <p id="smWriteTitle" class="mv-intro"></p>
      <div class="mv-action-row">
        <button class="btn" id="smExisting">Choose existing filament</button>
        <button class="btn" id="smClear">New filament</button>
      </div>
      <div id="smWriteEditor">
        <div id="smEditor">
          <table class="smForm">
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
        </div>
      </div>
      <div class="mv-action-row">
        <button class="btn" id="smChooseVendor">Find manufacturer</button>
        <button class="btn" id="smPush">Create filament</button>
      </div>
      <section id="smRoll" hidden>
        <table class="smForm">
          <tr><td><label for="smInitial">Starting weight (g)</label></td><td><input type="text" inputmode="decimal" id="smInitial"></td></tr>
          <tr><td><label for="smRemaining">Remaining (g)</label></td><td><input type="text" inputmode="decimal" id="smRemaining"></td></tr>
        </table>
        <div class="mv-action-row"><button class="btn" id="smCreate">Add spool to Spoolman</button></div>
      </section>
    </section>
    <section id="smSettings" aria-label="Connection settings">
    <p class="mv-intro" id="smMode"></p>
      <table class="smForm">
        <tr><td><label for="smurl">Server URL</label></td>
          <td><input type="text" inputmode="url" id="smurl" placeholder="http://spoolman.local:7912"></td></tr>
        <tr><td>Reader display</td><td><label><input id="smAuto" type="checkbox"> Look up tags with the browser closed</label></td></tr>
      </table>
    <div class="mv-action-row"><button type="button" class="btn" id="smconnect">Test and enable</button>
      <button type="button" class="btn" id="smSave">Save Settings</button></div>
      <output id="smSaved" aria-live="polite"></output>
    </section>
  </div>
</dialog>
<script type="module">
const el = id => document.getElementById('sm' + id);
const panel = el('Dialog');
const pages = ['Lookup','Read','Catalogue','Profiles','Write','Settings'];
let activePage = 'Settings', selectedFilament = null, profilesReady = false;
function layoutEditor() {
  const local = activePage === 'Profiles';
  el(local ? 'LocalEditor' : 'WriteEditor').append(el('Editor'));
  el('Editor').hidden = local ? !draftId : !!draftId;
  el('ToWrite').hidden = !draftId;
  el('ChooseVendor').hidden = !!draftId;
  el('Clear').hidden = !draftId;
  el('WriteTitle').textContent = draftId
    ? 'Enter the starting and remaining grams for a new roll of filament #'+draftId+' · '+val('Brand')+' '+val('Name')
    : 'Create a filament from a local material or enter its details below.';
}
function navigate(to) {
  if (to==='Read' && !selectedFilament && scanned) inspectFilament(scanned.filament,'Tag '+current,scanned.initial_weight);
  activePage = api ? to : 'Settings';
  for (const id of pages) {
    el(id).hidden = id !== activePage;
    const button = el('Go'+id);
    button.disabled = id !== 'Settings' && (!api || (!profilesReady && ['Profiles','Write'].includes(id)));
    button.setAttribute('aria-current',id===activePage ? 'page' : 'false');
  }
  el('Help').textContent = {
    Lookup:'Tap once to look up a UID. Linking or unlinking changes the Spoolman association only. It does not write the physical tag.',
    Read:'Inspect a filament, save a reader profile or prepare a physical tag. Add spool creates another roll of this filament.',
    Catalogue:'Search by name or ID. Press Enter or Search. Leave the box empty to browse four results at a time.',
    Profiles:'Save a link between a Spoolman filament and a reader material. No spool, tag or printer is changed.',
    Write:'A filament is a product. A spool is one physical roll. Choose an existing filament first to avoid duplicates.',
    Settings:'Test and enable connects this session. Save Settings remembers the address. Standalone mode sends passive scans to this server even after you disconnect the page.'
  }[activePage];
  el('State').textContent = api ? 'Connected' : 'Disconnected';
  notice('');
  layoutEditor();
  panel.scrollTop = 0;
}
for (const name of pages) el('Go'+name).onclick = () => navigate(name);

function inspectFilament(f, origin='', initial=null) {
  selectedWeight=initial ?? f?.weight ?? null;
  el('Cfs').hidden=true;
  el('Make').hidden=!f;
  selectedFilament = f;
  el('Origin').textContent = origin || 'Tap a tag or choose a filament from the catalogue.';
  el('Spec').hidden = !f;
  el('Import').hidden = el('UseRoll').hidden = !f || !profilesReady;
  const unit = (n,s) => n == null ? '' : n+' '+s;
  const fields = f ? ['#'+f.id,f.vendor?.name,f.name,f.material,f.color_hex && '#'+f.color_hex,
    unit(f.diameter,'mm'),unit(f.density,'g/cm³'),unit(f.weight,'g'),
    unit(f.settings_extruder_temp,'°C'),unit(f.settings_bed_temp,'°C')] : [];
  for (let i=0;i<10;i++) el('Spec'+i).textContent = fields[i] || '—';
}
function browse(kind) {
  el('Kind').value = kind;
  el('Query').value = '';
  el('Kind').onchange();
  navigate('Catalogue');
}
function fromHome() {
  const home = id=>document.getElementById(id).value;
  const id=home('materialType');
  const item=localRows().find(r=>r.base.id===id);
  if (!item) throw Error('Read the CFS tag on the home page or select a material first.');
  const b=item.base, hex=home('materialColor').slice(1).toUpperCase(), weight=sizes[home('materialWeight')];
  const saved=profiles.filter(p=>p.server===api && p.source===id && norm(p.hex)===norm(hex));
  useProfile(saved.length===1?saved[0]:{brand:b.brand,name:b.name,material:b.meterialType,
    source:id,diameter:b.diameter,density:b.density,hex});
  el('Initial').value=weight ?? '';
  navigate('Write');
  notice('Loaded the home selection · '+b.brand+' '+b.name+' · #'+hex+'. Check that it matches the roll. A UID lookup alone does not read CFS settings.');
}
action('HomeRoll',fromHome);
action('NewRoll',()=>{
  if (!profilesReady) return notice('Wait for the local database to finish loading.');
  navigate('Write');
  notice('Choose an existing filament, or use the current CFS selection to start a new filament. Confirm the tag link separately after creating the spool.');
});
el('Pick').onclick = () => browse('Spool');
el('Browse').onclick = () => browse('Filament');
el('ChooseVendor').onclick = () => browse('Vendor');
el('Existing').onclick = () => browse('Filament');
el('FromRead').onclick = () => navigate('Read');
el('ToWrite').onclick = () => navigate('Write');
function choose(target) {
  if (!selectedFilament || !profilesReady) return;
  useProfile(fromFilament(selectedFilament));
  if (target==='Write') el('Initial').value=selectedWeight ?? '';
  navigate(target);
}
el('Import').onclick = () => choose('Profiles');
el('UseRoll').onclick = () => choose('Write');
let scanned = null, profiles = [], revision = '', materialList = [], draftId = 0, page = 0;
const notice = message => {
  el('Notice').textContent = message;
  if (message && panel.open) panel.scrollTop = 0;
};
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
  layoutEditor();
  refreshMatches();
}
function options() {
  el('Local').replaceChildren(new Option('Select a saved profile',''));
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
  profilesReady = true;
  el('GoProfiles').disabled = el('GoWrite').disabled = false;
  el('Import').hidden = el('UseRoll').hidden = !selectedFilament;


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
el('Editor').oninput = refreshMatches;
action('Clear',()=>{useProfile(); navigate('Write');});
action('Use',()=>{ inspectFilament(scanned.filament,'Tag '+current,scanned.initial_weight); navigate('Read'); });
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
let searchVersion = 0;
async function search(index) {
  const kind = val('Kind'), q = val('Query'), epoch = session, version = ++searchVersion;
  const field = kind==='Vendor' ? 'name' : val('Field');
  const id = /^#?\d+$/.test(q) && kind!=='Vendor' ? Number(q.replace('#','')) : 0;
  const active = () => epoch===session && version===searchVersion;
  el('Results').replaceChildren();
  el('Prev').hidden = el('Next').hidden = true;
  el('Feedback').textContent = 'Searching Spoolman…';
  try {
    let rows, used = field;
    if (id) {
      const item = await request(api+'/'+kind.toLowerCase()+'/'+id,null,kind==='Spool'?'preview':'getFilament');
      rows = item.archived ? [] : [item];
    } else {
      const fields = field==='all' && q ? ['name','brand','material'] : [field];
      for (used of fields) {
        rows = await request(api+'/info',null,'find'+kind,{q,page:index,field:used});
        if (!active()) return;
        if (!Array.isArray(rows)) throw Error('Unexpected response from Spoolman');
        if (rows.length || index) break;
      }
    }
    if (!active()) return;
    page = index;
    el('Prev').hidden = !page;
    el('Next').hidden = rows.length<4;
    el('Feedback').textContent = rows.length ? 'Page '+(page+1)+' · '+rows.length+' shown'+
      (q && !id && kind!=='Vendor' ? ' · '+({name:'Product name',brand:'Manufacturer',material:'Material'})[used] : '') :
      index ? 'End of results. Choose Previous.' : 'No matches. Try one word, a numeric ID or leave the box empty to browse.';
    for (const row of rows) {
      const line = el('Results').insertRow();
      line.insertCell().textContent = kind==='Spool' ? describe(row) :
        kind==='Vendor' ? row.name+' #'+row.id : label(fromFilament(row))+' #'+row.id;
      const cell = line.insertCell();
      function button(title, click) {
        const btn = document.createElement('button');
        btn.type='button';
        btn.className='btn';
        btn.textContent=title;
        btn.onclick=click;
        cell.append(btn);
      }
      if (kind==='Vendor') {
        button('Use manufacturer',()=>{
          if (!profilesReady) return notice('Local profiles are still loading.');
          if (draftId) useProfile();
          el('Brand').value=row.name;
          el('Vendor').value=row.id;
          navigate('Write');
          refreshMatches();
        });
        continue;
      }
      const f = row.filament || row;
      const select = () => inspectFilament(f,kind==='Spool' ? 'Spool #'+row.id : 'Catalogue',row.initial_weight);
      button('View filament',()=>{ select(); navigate('Read'); });
      if (kind==='Spool') {
        button('Prepare CFS tag',()=>{ select(); navigate('Read'); prepareCfs(); });
        button('Link scanned tag',()=>{
          if (el('link').hidden || !current) return notice('Tap an unlinked tag first.');
          el('target').value=row.id;
          navigate('Lookup');
        });
      } else button('Add spool',()=>{ select(); choose('Write'); });
    }
  } catch(e) {
    if (active()) {
      el('Feedback').textContent='Search failed · '+e.message;
      el('Prev').hidden=!page;
    }
  }
}
action('Find',()=>search(0));
action('Next',()=>search(page+1));
action('Prev',()=>search(page-1));
el('Query').onkeydown = e => {
  if (e.key==='Enter') { e.preventDefault(); search(0); }
};
el('Kind').onchange = el('Field').onchange = el('Query').oninput = () => {
  ++searchVersion;
  el('FieldRow').hidden = val('Kind')==='Vendor';
  el('Feedback').textContent = '';
  el('Results').replaceChildren();
  el('Next').hidden = el('Prev').hidden = true;
};

const sizes = {'1 KG':1000,'750 G':750,'600 G':600,'500 G':500,'250 G':250};
let selectedWeight = null;
function localRows() {
  if (typeof jsonDb!=='string' || !jsonDb) throw Error('Wait for the local material database to load.');
  return JSON.parse(jsonDb).result.list;
}
function compatible(f,b) {
  const type=norm(f.material), target=norm(b.meterialType);
  if (!type || !target || Number(f.diameter)!==Number(b.diameter)) return false;
  const additive = /(?:cf|gf|carbonfiber|carbonfibre|glassfiber|glassfibre)/i;
  if (additive.test(type+norm(f.name)) || additive.test(target)) return type===target && additive.test(target);
  return type===target || (['pla','petg','abs','asa','tpu'].includes(target) && family(type)===target);
}
function prepareCfs() {
  try {
    const f=selectedFilament;
    const list=localRows().filter(r=>compatible(f,r.base));
    if (!list.length) throw Error('No compatible type and diameter. Review the material in Settings before preparing this tag.');
    const mapped=profiles.find(p=>p.server===api && p.id===f.id)?.source;
    const score=b=>b.id===mapped?100:(norm(b.brand)===norm(f.vendor?.name)?10:0)+
      (norm(b.name)===norm(f.name)?5:0)+(['matte','silk','plus','hyper'].some(x=>norm(f.name).includes(x)&&norm(b.name).includes(x))?2:0);
    list.sort((a,b)=>score(b.base)-score(a.base));
    el('CfsId').replaceChildren(new Option('Choose a material…',''));
    for (const {base:b} of list) el('CfsId').add(new Option('#'+b.id+' · '+b.brand+' · '+b.name+' ('+b.meterialType+')',b.id));
    el('CfsId').value=list[0].base.id===mapped ? mapped : '';
    el('CfsMode').value='use';
    el('CfsWeight').replaceChildren(new Option('Choose spool size…',''));
    for(const [name,g] of Object.entries(sizes)) el('CfsWeight').add(new Option(name,name,false,g===selectedWeight));
    el('CfsColor').value=/^[0-9a-f]{6,8}$/i.test(f.color_hex)?'#'+f.color_hex.slice(0,6):'#000000';
    el('CfsBrand').value=f.vendor?.name || '';
    el('CfsName').value=f.name || '';
    el('CfsDensity').value=f.density ?? '';
    el('Cfs').hidden=false;
    previewTemplate();
    el('Cfs').scrollIntoView({block:'nearest'});
  } catch(e) { notice(e.message); }
}
function previewTemplate() {
  const copy=val('CfsMode')==='copy';
  el('NewFields').hidden=!copy;
  const b=localRows().find(x=>x.base.id===val('CfsId'))?.base;
  el('CfsMin').value=b?.minTemp ?? '';
  el('CfsMax').value=b?.maxTemp ?? '';
  el('CfsPreview').textContent=b ? b.brand+' · '+b.name+' · '+b.meterialType+' · '+b.minTemp+'–'+b.maxTemp+' °C'+
    (copy?'\nNew ID. Slicer settings are inherited unchanged. Check the temperature range and density.':'\nExisting material stays unchanged.') :
    'Choose a compatible material. Likely matches appear first. Check the colour and size.';
}
el('CfsId').onchange=el('CfsMode').onchange=previewTemplate;
el('Make').onclick=prepareCfs;
el('DirectTag').onclick=()=>{
  if (!scanned) return;
  inspectFilament(scanned.filament,'Tag '+current,scanned.initial_weight);
  navigate('Read');
  prepareCfs();
};
function cloneMaterial(list, source, fields) {
  const ids=new Set(list.map(x=>x.base.id));
  let id=90001;
  while (ids.has(String(id)) && id<=99999) id++;
  if (id>99999 || list.length!==ids.size) throw Error('Check local material IDs.');
  if (!source.kvParam || !Object.keys(source.kvParam).length || !source.base.meterialType)
    throw Error('Choose a complete template.');
  if (![fields.name,fields.brand].every(s=>s && !/[<>&"\x00-\x1f]/.test(s)) ||
      !(fields.density>0 && Number.isFinite(fields.density)) || !Number.isInteger(fields.minTemp) ||
      !Number.isInteger(fields.maxTemp) || fields.minTemp<=0 || fields.maxTemp<fields.minTemp)
    throw Error('Check brand, name, density and temperature range. Avoid markup characters.');
  const match=list.find(x=>norm(x.base.brand)===norm(fields.brand) && norm(x.base.name)===norm(fields.name));
  if (match) throw Error('Already present as #'+match.base.id+'. Select Use existing material.');
  const record=JSON.parse(JSON.stringify(source));
  Object.assign(record.base,fields,{id:String(id)});
  if ('filament_vendor' in record.kvParam) record.kvParam.filament_vendor=fields.brand;
  return record;
}
async function saveNewMaterial(record) {
  const getDb=async()=>{
    const res=await fetch('/material_database.json',{cache:'no-store'});
    if (!res.ok) throw Error('Could not verify reader database.');
    return res.json();
  };
  const before=JSON.parse(jsonDb);
  if (JSON.stringify(await getDb())!==JSON.stringify(before)) throw Error('Reader database changed. Reload before saving.');
  before.result.list.push(record);
  before.result.count=before.result.list.length;
  const content=JSON.stringify(before), data=new FormData();
  data.append('file',new Blob([content],{type:'application/json'}),'material_database.json');
  const res=await fetch('/savedb',{method:'POST',body:data});
  if (!res.ok) throw Error(await res.text());
  if (JSON.stringify(await getDb())!==content) throw Error('Save not verified. Reload before retrying.');
  jsonDb=content;
  loadVendors();
}
action('Prepare',async()=>{
  const list=localRows(), f=selectedFilament, epoch=session;
  const source=list.find(x=>x.base.id===val('CfsId'));
  const weight=val('CfsWeight'),color=val('CfsColor');
  if (!source || !compatible(f,source.base) || !sizes[weight]) throw Error('Choose a compatible material and spool size.');
  const copy=val('CfsMode')==='copy';
  const record=copy?cloneMaterial(list,source,{brand:val('CfsBrand'),name:val('CfsName'),
    density:Number(val('CfsDensity')),minTemp:Number(val('CfsMin')),maxTemp:Number(val('CfsMax'))}):source;
  const b=record.base;
  if (!confirm([copy?'Add a local material from #'+source.base.id+'?':'Use existing material?',
      '#'+b.id+' · '+b.brand+' · '+b.name+' · '+b.meterialType,weight+' · '+color,
      copy ? 'The record will be included in a later manual Push to Printer.' : '',
      'This loads the CFS writer. No tag or printer is written now.'].join('\n'))) return;
  if (copy) await saveNewMaterial(record);
  if (session!==epoch || selectedFilament!==f) return;
  const home=id=>document.getElementById(id);
  home('materialBrand').value=b.brand;
  change_types();
  home('materialType').value=b.id;
  home('materialWeight').value=weight;
  home('materialColor').value=color;
  if (home('materialType').value!==b.id) throw Error('Reload the reader database and choose the saved material.');
  const res=await fetch('/spooldata',{method:'POST',body:new URLSearchParams({materialType:b.id,
    materialWeight:weight,materialColor:color,displayBrand:b.brand,displayMaterial:b.name})});
  if (!res.ok || (await res.text()).trim()!=='OK') throw Error('Could not apply the selection. Check the reader before writing.');
  if (session!==epoch) return;
  panel.close();
  home('message').textContent='Ready · '+b.brand+' '+b.name+' #'+b.id+' · '+weight+' · '+color+
    '. Select Write Tag, then present the tag.'+(copy?' New local material only. The printer needs the same ID.':'');
});

action('Push',async () => {
  const p = draft(), epoch = session, originalWeight = val('Initial');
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

    el('Kind').value = 'Filament';
    el('Query').value = p.name;
    await search(0);
    if (epoch!==session) return;
    if (found.some(x=>x.vendor===p.vendor && norm(x.name)===norm(p.name) &&
        norm(x.material)===norm(p.material) && norm(x.hex)===norm(p.hex) && x.diameter===p.diameter))
      { navigate('Catalogue'); return notice('Matching filament found. Select it in the catalogue.'); }
  }
  if (!confirm(['Create a separate Spoolman filament?',label(p),'Density '+p.density+' g/cm³',
      ...found.slice(0,6).map(x=>'Possible match #'+x.id+' · '+label(x))].join('\n'))) return;
  const created = await request(api+'/filament',{vendor_id:p.vendor,name:p.name,material:p.material,
    diameter:p.diameter,density:p.density,color_hex:p.hex},'newFilament');
  if (session!==epoch) return;
  if (!created?.id) throw Error('Check Spoolman before retrying.');
  useProfile(fromFilament(created));
  if (originalWeight) el('Initial').value=originalWeight;
  notice('Created filament #'+created.id+'. You can now create a spool.');
});
action('Create',async () => {
  const startScan = generation;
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
  if (current && !el('link').hidden && generation===startScan) {
    el('target').value=row.id;
    navigate('Lookup');
    notice('Created spool #'+row.id+'. Choose Review link to associate UID '+current+'.');
  } else notice('Created spool #'+row.id+'. Tap the tag on Tag & spool to link it.');
});

async function openSpoolman() {
  navigate('Settings');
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

    if (el('Auto').checked) await connect();
  } catch {
    if (epoch === session) el('Saved').textContent = 'Could not read settings.';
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
  if (activePage==='Lookup' || (activePage==='Read' && el('Cfs').hidden)) inspectFilament(row?.filament, row ? 'Tag '+uid : '',row?.initial_weight);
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
  profilesReady = false;
  inspectFilament(null);
  el('Results').textContent = '';
  el('Feedback').textContent = '';

  notice('');
  el('Saved').textContent = '';
  api = current = lastScan = '';
  el('link').hidden = true;
  el('target').value = '';
  el('connect').disabled = el('url').disabled = false;
  el('connect').textContent = 'Test and enable';
  navigate('Settings');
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
      if (response.status === 404 && ['preview','getFilament'].includes(op)) throw Error('No record with that ID.');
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
    el('Saved').textContent = 'Connecting from reader…';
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
    el('Saved').textContent = '';
    navigate('Lookup');
    show('Connected · Tap a tag once.');
    loadProfiles(epoch).catch(()=>{ if (epoch===session) notice('Could not load local profiles.'); });
    poll(epoch);
  } catch (error) {
    if (epoch !== session) return;
    el('url').disabled = false;
    el('Saved').textContent = 'Connection failed · '+error.message;
  }
  el('connect').disabled = false;
};

el('connect').onclick = () => connect();
el('Auto').onchange = el('url').oninput = () => { el('Saved').textContent = ''; };
navigate('Settings');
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
    if (token === generation) show('Link verified · ' + uid);
  } catch (error) {
    if (token === generation) show(error.message + (submitted ? '\nCheck Spoolman before retrying.' : ''));
  } finally {
    reviewing = el('review').disabled = false;
  }
};
</script>
)SM"
