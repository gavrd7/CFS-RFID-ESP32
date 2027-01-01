
const el = id => document.getElementById('sm' + id);
const panel = el('Dialog');
// Reuse the licensed home icon offline without duplicating SVG element IDs.
const logo = el('Open').querySelector?.('svg');
if (logo) panel.style.setProperty('--smLogo','url("data:image/svg+xml,'+encodeURIComponent(logo.outerHTML)+'")');
const pages = ['Lookup','Read','Catalogue','Profiles','Write','Settings'];
let activePage = 'Settings', selectedFilament = null, profilesReady = false;
function layoutEditor() {
  const local = activePage === 'Profiles';
  el(local ? 'LocalEditor' : 'WriteEditor').append(el('Editor'));
  el('Editor').hidden = !local && !!draftId;
  el('Editor').setAttribute('data-raw-only',String(local && !draftId));
  el('ToWrite').hidden = !draftId;
  el('ChooseVendor').hidden = false;
  el('FilamentOptions').hidden=!!draftId;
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
    Catalogue:'Search by name or ID. Press Enter or Search. Leave the box empty to browse the selected number of rows.',
    Profiles:'Save a link between a Spoolman filament and a reader material. No spool, tag or printer is changed.',
    Write:'A filament is a product. A spool is one physical roll. Choose an existing filament first to avoid duplicates.',
    Settings:'Opening Spoolman reconnects to the saved URL. Clear the URL and save to forget it. Standalone lookups are separate and continue with the browser closed.'
  }[activePage];
  el('State').textContent = api ? 'Connected' : 'Disconnected';
  notice('');
  layoutEditor();
  panel.scrollTop = 0;
}
for (const name of pages) el('Go'+name).onclick = () => navigate(name);

// A Spoolman name is free text. Prefer explicit extra fields, then separate
// product/finish and shade without relying on a vendor or colour dictionary.
function productDetails(f) {
  const raw=(f.name||'').trim(), material=(f.material||'').trim();
  const brand=(f.vendor?.name||'').trim();
  function extra(key) {
    let value=f.extra?.[key];
    if(typeof value!=='string') return '';
    try { value=JSON.parse(value); } catch {} // Some servers supply plain text.
    return typeof value==='string'?value.trim():'';
  }
  const explicit=extra('product_name');
  const shade=extra('colour_name') || extra('color_name');
  const codes=(f.multi_color_hexes || f.color_hex || '').split(',').map(x=>x.trim().replace(/^#/,''))
    .filter(x=>/^[a-f0-9]{6}([a-f0-9]{2})?$/i.test(x)).map(x=>'#'+x.toUpperCase());
  let name=raw;
  if(brand && name.toLowerCase().startsWith(brand.toLowerCase()+' ')) name=name.slice(brand.length).trim();
  let product=material, colour='';
  const finish=/^(?:high[ -](?:speed|flow)|matte|silk|basic|plus|pro|hyper|glossy|[0-9]{2,3}[ad])(?=\s|$)/i;
  const split=name.split(/\s+[-–—|]\s+/);
  const pos=material?name.toLowerCase().indexOf(material.toLowerCase()):-1;
  if(pos>=0 && (!pos || /[\s-]/.test(name[pos-1])) && !/[a-z0-9]/i.test(name.charAt(pos+material.length))){
    const end=pos+material.length;
    const suffix=name.slice(end).match(/^(?:\+|-(?:cf|gf)\d*)/i)?.[0] || '';
    product=name.slice(0,end)+suffix;
    let rest=name.slice(end+suffix.length).replace(/^[\s–—|-]+/,'');
    const variant=rest.match(finish)?.[0];
    if(variant) {
      product+=' '+variant;
      rest=rest.slice(variant.length).replace(/^[\s–—|-]+/,'');
    }
    colour=rest;
  } else if(split.length>1) {
    product=split.shift();
    colour=split.join(' - ');
  } else if(name && material && codes.length) {
    const variant=name.match(finish)?.[0];
    if(variant) product+=' '+variant;
    colour=name.slice(variant?.length||0).trim();
  } else if(name) product=name;
  if(shade && name && !name.toLowerCase().includes(shade.toLowerCase())) product=name;
  if(explicit) product=explicit;
  if(shade) colour=shade;
  else if(product.toLowerCase()===name.toLowerCase()) colour='';
  return {product,colour,codes,display:[colour,...codes].filter(Boolean).join(' · ')};
}
function inspectFilament(f, origin='', initial=null) {
  selectedWeight=initial ?? f?.weight ?? null;
  el('Cfs').hidden=true;
  el('Make').hidden=!f;
  selectedFilament = f;
  links('Read',f,origin.startsWith('Spool #')?Number(origin.slice(7)):null);
  el('Origin').textContent = origin || 'Tap a tag or choose a filament from the catalogue.';
  el('Spec').hidden = !f;
  el('Import').hidden = el('UseRoll').hidden = !f || !profilesReady;
  const unit = (n,s) => n == null ? '' : n+' '+s;
  const info=f && productDetails(f);
  el('SourceName').textContent=f?.name || '—';
  const fields = f ? ['#'+f.id,f.vendor?.name,info.product,f.material,info.display,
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
  if(!draftId && !val('Vendor')) findVendor().catch(e=>notice(e.message));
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
el('ScanRoll').disabled=true;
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
          diameter:f.diameter,density:f.density,hex:f.color_hex,colors:f.multi_color_hexes,weight:f.weight,tare:f.spool_weight};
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
let variant=false;
function useProfile(p={},keepRoll=false) {
  variant=false;
  ++vendorVersion;
  draftId = p.id || 0;
  links('Local',draftId?{id:draftId,vendor:{id:p.vendor}}:null);
  links('Write',draftId?{id:draftId,vendor:{id:p.vendor}}:null);
  if(!keepRoll) resetRoll(p);
  const colours=String(p.colors || p.hex || '').split(',').map(x=>x.trim()).filter(x=>/^[a-f0-9]{6}([a-f0-9]{2})?$/i.test(x));
  el('RollHex').textContent=colours.length?colours.map(x=>'#'+x).join(' · '):'Unknown';
  el('RollChip').hidden=!colours.length;
  el('RollChip').style.backgroundColor=colours.length?'#'+colours[0]:'transparent';
  resetExtras('F');
  for(const k of Object.keys(filamentFields)) el('F'+k).value='';
  el('Advanced').open=false;
  el('Vendors').hidden=true;
  clearColours();
  el('ExternalQuery').value='';
  const saved = profiles.find(x=>x.server===api && x.id===draftId);
  el('Local').value = saved ? String(draftId) : '';
  el('Source').value = saved?.source || p.source || '';
  for (const k of ['Brand','Vendor','Name','Material','Diameter','Density','Hex'])
    el(k).value = p[k.toLowerCase()] ?? '';
  syncColour();
  rawFields();
  el('Roll').hidden = !draftId;
  el('Push').hidden = !!draftId;
  el('Store').hidden = !draftId;
  if(!keepRoll) el('Initial').value = p.weight ?? '';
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
      source:String(b.id),brand:b.brand,name:b.name,material:b.meterialType,diameter:b.diameter,density:b.density}));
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
    catch (err) {
      if(session!==epoch) return;
      if(panel.open && ['Prepare','SaveRaw','Store'].includes(key)) alert(err.message);
      else notice(err.message);
    }
    finally { el(key).disabled = false; }
  };
}
el('Local').onchange = () => useProfile(profiles.find(p=>p.server===api && p.id===Number(val('Local'))));
el('Source').onchange = () => {
  const p = materialList.find(x=>x.source===val('Source'));
  if (!draftId && activePage==='Profiles') { rawFields(); return; }
  if (!draftId && p) {useProfile(p);findVendor().catch(e=>notice(e.message));}
  else {rawFields();refreshMatches();}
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
let searchVersion = 0, lastField='name';
function appendResults(kind,rows) {
    for (const row of rows) {
      const line = el('Results').insertRow();
      line.insertCell().textContent = kind==='Spool' ? describe(row) :
        kind==='Vendor' ? row.name+' #'+row.id : label(fromFilament(row))+' #'+row.id;
      const cell=document.createElement('div');
      cell.className='smChoices';
      line.insertCell().append(cell);
      function button(title, click) {
        const btn = document.createElement('button');
        btn.type='button';
        btn.className='btn';
        btn.textContent=title;
        btn.onclick=click;
        cell.append(btn);
      }
      recordLink(cell,kind.toLowerCase(),row.id,true);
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
}
async function search(index) {
  const kind = val('Kind'), q = val('Query'), epoch = session, version = ++searchVersion;
  const limit=Number(val('Limit')) || 4;
  const field = kind==='Vendor' ? 'name' : val('Field');
  const id = /^#?\d+$/.test(q) && kind!=='Vendor' ? Number(q.replace('#','')) : 0;
  const active = () => epoch===session && version===searchVersion;
  el('Results').replaceChildren();
  el('Prev').hidden = el('Next').hidden = true;
  let shown=0;
  el('Feedback').textContent = 'Searching Spoolman…';
  try {
    let rows, used = field;
    async function readPage(url,op,params) {
      try { return await request(url,null,op,params); }
      catch(e) {
        if(!active() || e.name!=='TimeoutError') throw e;
        el('Feedback').textContent=(rows?.length||0)+' shown · Reader timed out. Retrying this search once…';
        return request(url,null,op,params);
      }
    }
    if (id) {
      const item = await readPage(api+'/'+kind.toLowerCase()+'/'+id,kind==='Spool'?'preview':'getFilament');
      rows = item.archived ? [] : [item];
      if(active()) appendResults(kind,rows);
    } else {
      const fields = field==='all' && q ? ['name','brand','material'] : [field];
      for (used of (index ? [lastField] : fields)) {
        rows=[];
        for(let i=0;i<limit;i+=4) {
          el('Feedback').textContent='Searching Spoolman… '+rows.length+' of '+limit;
          const batch=await readPage(api+'/info','find'+kind,{q,page:(index*limit+i)/4,field:used});
          if(!active()) return;
          if(!Array.isArray(batch)) throw Error('Unexpected response from Spoolman');
          appendResults(kind,batch);
          shown+=batch.length;
          rows.push(...batch);
          if(batch.length<4) break;
        }
        lastField=used;
        if (rows.length || index) break;
      }
    }
    if (!active()) return;
    page = index;
    el('Prev').hidden = !page;
    el('Next').hidden = rows.length<limit;
    el('Feedback').textContent = rows.length ? 'Page '+(page+1)+' · '+rows.length+' shown'+
      (q && !id && kind!=='Vendor' ? ' · '+({name:'Product name',brand:'Manufacturer',material:'Material'})[used] : '') :
      index ? 'End of results. Choose Previous.' : 'No matches. Try one word, a numeric ID or leave the box empty to browse.';
  } catch(e) {
    if (active()) {
      page=index;
      const reason=e.name==='TimeoutError'?'Reader timed out twice. Check the reader connection.':e.message;
      el('Feedback').textContent=(shown?'Page '+(index+1)+' · '+shown+' shown · Incomplete · ':'Search failed · ')+reason;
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
el('Limit').onchange = el('Kind').onchange = el('Field').onchange = el('Query').oninput = () => {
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
    const rows=localRows(),info=productDetails(f);
    const list=rows.filter(r=>compatible(f,r.base));
    if (!list.length) throw Error('No compatible type and diameter. Review the material in Settings before preparing this tag.');
    const mapped=profiles.find(p=>p.server===api && p.id===f.id)?.source;
    const score=b=>b.id===mapped?100:(norm(b.brand)===norm(f.vendor?.name)?10:0)+
      (b.name.toLowerCase()===info.product.toLowerCase()?5:0)+(['matte','silk','plus','hyper'].some(x=>norm(f.name).includes(x)&&norm(b.name).includes(x))?2:0);
    list.sort((a,b)=>score(b.base)-score(a.base));
    el('CfsId').replaceChildren(new Option('Choose a material…',''));
    for (const {base:b} of list) el('CfsId').add(new Option('#'+b.id+' · '+b.brand+' · '+b.name+' ('+b.meterialType+')',b.id));
    el('CfsId').value=list[0].base.id===mapped ? mapped : '';
    el('CfsMode').value='use';
    el('CfsWeight').replaceChildren(new Option('Choose spool size…',''));
    for(const [name,g] of Object.entries(sizes)) el('CfsWeight').add(new Option(name,name,false,g===selectedWeight));
    el('CfsColor').value=info.codes[0]?.slice(0,7) || '#000000';
    el('CfsBrand').value=f.vendor?.name || '';
    el('CfsName').value=info.product;
    el('CfsShade').textContent=!info.codes.length?'No colour supplied. Check the tag colour.':info.codes.length>1?'Multiple colours. Select one for the tag.':info.colour;
    el('CfsColor').oninput=()=>{el('CfsShade').textContent='';};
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
async function saveNewMaterial(record,original) {
  const getDb=async()=>{
    const res=await fetch('/material_database.json',{cache:'no-store'});
    if (!res.ok) throw Error('Could not verify reader database.');
    return res.json();
  };
  const before=JSON.parse(jsonDb);
  if (JSON.stringify(await getDb())!==JSON.stringify(before)) throw Error('Reader database changed. Reload before saving.');
  if(original) {
    const i=before.result.list.findIndex(x=>x.base.id===original.base.id);
    if(i<0 || JSON.stringify(before.result.list[i])!==JSON.stringify(original)) throw Error('Material changed. Reopen the editor.');
    before.result.list[i]=record;
  } else before.result.list.push(record);
  before.result.count=before.result.list.length;
  const content=JSON.stringify(before), data=await readerDbForm(content);
  const res=await fetch('/savedb',{method:'POST',body:data});
  if (!res.ok) throw Error(await res.text());
  if (JSON.stringify(await getDb())!==content) throw Error('Save not verified. Reload before retrying.');
  jsonDb=content;
  const home=document.getElementById('materialType')?.value;
  loadVendors();
  if(home && original) {
    document.getElementById('materialBrand').value=findBrandForMaterialId(home);
    change_types();
    document.getElementById('materialType').value=home;
  }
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
  if(copy && /^#[0-9a-f]{6}$/i.test(color)) {
    const codes=productDetails(f).codes.map(code=>code.slice(0,7));
    if(codes.length || color!=='#000000') b.colors=[...new Set([color.toUpperCase(),...(codes.length>1?codes:[])])];
  }
  if (!confirm([copy?'Add a local material from #'+source.base.id+'?':'Use existing material?',
      '#'+b.id+' · '+b.brand+' · '+b.name+' · '+b.meterialType,weight+' · '+color,
      copy ? 'Saved on the reader only. Select this ID separately in Review Push to Printer.' : '',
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
  if(!val('Vendor') && val('Brand')) await findVendor();
  const p = draft(), epoch = session, originalWeight = val('Initial');
  if (!p.name || !p.material || !p.brand || !Number.isInteger(p.vendor) || p.vendor<1 ||
      !(p.diameter>0) || !(p.density>0) || (!val('FColors') && !/^[A-F0-9]{6}([A-F0-9]{2})?$/.test(p.hex)))
    throw Error('Select a vendor and supply name, material, density, diameter and a six- or eight-digit colour.');
  const payload=newFilamentBody(p);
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
  if (epoch!==session) return;
  const created = await request(api+'/filament',payload,'newFilament');
  if (session!==epoch) return;
  if (!created?.id) throw Error('Check Spoolman before retrying.');
  useProfile(fromFilament(created),variant);
  if (originalWeight) el('Initial').value=originalWeight;
  notice('Created filament #'+created.id+'. You can now create a spool.');
});
function recordLink(node,type,id,iconOnly=false,showId=false) {
  if (!api || !id || !node.append) return;
  const a=document.createElement('a');
  // The Library client has no /vendor/show/:id compatibility route.
  const key=encodeURIComponent(id);
  a.href=api.slice(0,-7)+(type==='vendor'
    ? '/?view=manufacturers&sel=vendor:'+key
    : '/'+type+'/show/'+key);
  a.target='_blank';
  a.rel='noopener noreferrer';
  const label='Open '+type[0].toUpperCase()+type.slice(1);
  a.title=label+' #'+id+' in Spoolman (new tab)';
  a.ariaLabel=a.title;
  a.className=iconOnly?'smRecordIcon':'smRecordLink';
  if(!iconOnly) a.textContent=label+(showId?' #'+id:'');
  node.append(a);
}
function links(where,f,spool) {
  const node=el(where+'Links');
  node.textContent='';
  recordLink(node,'spool',spool);
  recordLink(node,'filament',f?.id);
  recordLink(node,'vendor',f?.vendor?.id);
}
const grams=n=>String(Math.round(n*100)/100);
let extraFields={S:[],F:[]};
function resetExtras(k) {
  extraFields[k]=[];
  el(k+'Extras').textContent='';
}
function extraValues(k) {
  const values={};
  for (const [def,input] of extraFields[k]) {
    const raw=input.value.trim();
    if (!raw) continue;
    let value=raw;
    if (def.field_type==='boolean') value=raw==='true';
    if (['float','integer'].includes(def.field_type)) {
      value=Number(raw);
      if(!Number.isFinite(value) || (def.field_type==='integer' && !Number.isInteger(value))) throw Error('Invalid '+def.name);
    }
    if(def.field_type==='datetime') value=new Date(raw).toISOString();
    if(def.multi_choice || def.field_type.endsWith('_range')) value=JSON.parse(raw);
    values[def.key]=JSON.stringify(value);
  }
  return Object.keys(values).length ? {extra:values} : {};
}
async function loadExtras(k) {
  const epoch=session, id=draftId;
  const defs=await request(api+'/info',null,k==='S'?'spoolFields':'filamentFields');
  if (epoch!==session || id!==draftId) return;
  resetExtras(k);
  if(!defs.length) return notice('No custom fields configured in Spoolman.');
  for(const def of defs) {
    const tr=el(k+'Extras').insertRow();
    tr.insertCell().textContent=def.name+(def.unit?' ('+def.unit+')':'');
    const choices=def.field_type==='boolean'?['true','false']:def.choices;
    const select=choices?.length && !def.multi_choice;
    const input=document.createElement(select?'select':'input');
    input.setAttribute('aria-label',def.name);
    if(select) for(const v of ['',...choices]) input.add(new Option(v,v));
    else {
      input.type=def.field_type==='datetime'?'datetime-local':'text';
      if(def.multi_choice || def.field_type.endsWith('_range')) input.placeholder='JSON array';
    }
    tr.insertCell().append(input);
    extraFields[k].push([def,input]);
  }
}
for (const k of ['S','F']) action(k+'Load',()=>loadExtras(k));

function optionalNumber(key,positive=false) {
  if(!val(key)) return undefined;
  const n=Number(val(key));
  if(!Number.isFinite(n) || n<0 || (positive && !n)) throw Error('Check numeric fields.');
  return n;
}
function spoolBody(id) {
  const initial=optionalNumber('Initial',true), mode=val('Fill') || 'remaining';
  const amount=optionalNumber('Remaining'), tare=optionalNumber('Tare');
  if(!initial || (mode!=='full' && amount==null)) throw Error('Enter the required weights.');
  if(mode==='measured' && tare==null) throw Error('Enter the empty spool weight for a measured roll.');
  const left=mode==='full'?initial:mode==='used'?initial-amount:mode==='measured'?amount-tare:amount;
  if(!(left>=0 && left<=initial)) throw Error('Remaining weight must be between zero and the starting weight.');
  const body={filament_id:id,initial_weight:initial,remaining_weight:left,...extraValues('S')};
  if(tare!=null) body.spool_weight=tare;
  if(val('Price')) body.price=optionalNumber('Price');
  for (const [k,field] of [['Location','location'],['Lot','lot_nr'],['Comment','comment']])
    if(val(k)) body[field]=val(k);
  if(val('First')) body.first_used=new Date(val('First')).toISOString();
  if(val('Last')) body.last_used=new Date(val('Last')).toISOString();
  if(body.first_used && body.last_used && body.last_used<body.first_used) throw Error('Last used precedes first used.');
  return body;
}
el('Fill').onchange=()=>{
  el('FillRow').hidden=val('Fill')==='full';
  el('WeightLabel').textContent=({used:'Used (g)',remaining:'Remaining (g)',measured:'Total including spool (g)'})[val('Fill')] || '';
  el('Remaining').value='';
};
function resetRoll(p) {
  for(const k of ['Location','Lot','Comment','First','Last','Price']) el(k).value='';
  el('Count').value=1;
  el('Fill').value='full';
  el('Fill').onchange();
  el('Tare').value=p.tare ?? '';
  resetExtras('S');
}
action('ScanRoll',()=>{
  if(!scanned?.filament) throw Error('Scan a linked tag first.');
  useProfile(fromFilament(scanned.filament));
  el('Initial').value=scanned.initial_weight ?? scanned.filament.weight ?? '';
  notice('Using '+current+' · '+label(fromFilament(scanned.filament))+'. Creates a separate roll. Existing tag links stay unchanged.');
});
function syncColour() {
  const hex=val('Hex').replace(/^#/,'');
  if(/^[a-f0-9]{6}([a-f0-9]{2})?$/i.test(hex)) el('Picker').value='#'+hex.slice(0,6);
  if(!hex) el('Picker').value='#000000';
  el('Opacity').value=hex.length===8?parseInt(hex.slice(6),16):255;
  el('Alpha').textContent=Math.round(Number(el('Opacity').value)*100/255)+'%';
}
el('Hex').oninput=syncColour;
el('Opacity').oninput=el('Picker').oninput=()=>{
  const a=Number(el('Opacity').value);
  el('Hex').value=(val('Picker').slice(1)+(a===255?'':a.toString(16).padStart(2,'0'))).toUpperCase();
  syncColour();
};
let vendorVersion=0;
el('Brand').oninput=()=>{
  clearColours();
  vendorVersion++;
  el('Vendor').value='';
  el('Vendors').hidden=true;
};
async function findVendor() {
  const brand=val('Brand'), version=++vendorVersion, epoch=session;
  const found=await request(api+'/info',null,'findVendor',{q:brand,page:0});
  if(version!==vendorVersion || epoch!==session || brand!==val('Brand')) return;
  const select=el('Vendors');
  select.replaceChildren(new Option('Select a manufacturer…',''));
  for(const v of found) select.add(new Option(v.name+' · #'+v.id,v.id));
  select.hidden=!found.length;
  select.onchange=()=>{
    const v=found.find(x=>x.id===Number(select.value));
    if(v) {clearColours();el('Vendor').value=v.id;el('Brand').value=v.name;select.hidden=true;refreshMatches();}
  };
  const exact=found.filter(v=>norm(v.name)===norm(brand));
  if(exact.length===1){select.value=exact[0].id;select.onchange();}
  else if(!found.length) notice('No vendor found. Try a shorter manufacturer name.');
}
action('ChooseVendor',findVendor);
action('Variant',()=>{
  const p=draft();
  useProfile({...p,id:0,hex:''},true);
  variant=true;
  el('External').open=true;
  notice('Choose the new colour and check the product name. Create the filament first, then confirm the spool. Your roll details are retained.');
  el('Hex').focus?.();
});
let colourSearch=null;
function clearColours(){
  colourSearch=null;
  el('ExternalResults').hidden=el('MoreColours').hidden=true;
  el('ExternalMsg').textContent='';
}
el('ExternalQuery').oninput=clearColours;
async function loadColours(){
  const state=colourSearch, list=el('ExternalResults');
  if(!state || state.busy) return;
  state.busy=true;
  el('ExternalMsg').textContent='Searching…';
  try {
    const rows=await request(api+'/info',null,'external',{q:state.q,offset:state.offset});
    if(state!==colourSearch || state.epoch!==session || state.brand!==val('Brand')) return;
    state.offset+=rows.length;
    for(const r of rows){
      if(state.brand && norm(r.manufacturer)!==norm(state.brand)) continue;
      for(const hex of r.color_hexes || [r.color_hex]){
        if(!/^[a-f0-9]{6}([a-f0-9]{2})?$/i.test(hex)) continue;
        const title=[r.manufacturer,r.name,r.material,'#'+hex].join(' · ');
        if(state.seen.has(title)) continue;
        state.seen.add(title);
        const btn=document.createElement('button'), chip=document.createElement('span');
        btn.type='button';
        chip.style.backgroundColor='#'+hex;
        btn.append(chip,title);
        btn.onclick=()=>{
          state.selected?.setAttribute('aria-pressed','false');
          state.selected=btn;
          btn.setAttribute('aria-pressed','true');
          el('Hex').value=hex;
          syncColour();
          refreshMatches();
        };
        list.append(btn);
      }
    }
    list.hidden=!state.seen.size;
    el('MoreColours').hidden=rows.length<12;
    el('ExternalMsg').textContent=(state.brand || 'All manufacturers')+' · '+state.seen.size+' colours'+
      (list.hidden?' · Try fewer words or check the manufacturer.':' · Select a colour or enter a hex code.');
  } catch(err){
    if(state===colourSearch) el('ExternalMsg').textContent=err.message;
  } finally {state.busy=false;}
}
action('MoreColours',loadColours);
action('ExternalSearch',async()=>{
  clearColours();
  const brand=val('Brand'), q=[brand,val('ExternalQuery')].filter(Boolean).join(' ');
  if(!q) throw Error('Enter a manufacturer or filament name.');
  el('ExternalResults').replaceChildren();
  el('ExternalResults').scrollTop=0;
  colourSearch={brand,q,epoch:session,offset:0,seen:new Set()};
  await loadColours();
});
const filamentFields={Weight:'weight',Tare:'spool_weight',Price:'price',Nozzle:'settings_extruder_temp',Bed:'settings_bed_temp',Article:'article_number',Comment:'comment',ExternalId:'external_id',Colors:'multi_color_hexes'};
function newFilamentBody(p) {
  const body={vendor_id:p.vendor,name:p.name,material:p.material,diameter:p.diameter,density:p.density,...extraValues('F')};
  for(const [key,field] of Object.entries(filamentFields)) {
    const v=val('F'+key);
    if(v) body[field]=['Weight','Tare','Price','Nozzle','Bed'].includes(key)?optionalNumber('F'+key,key==='Weight'):v;
  }
  if(body.multi_color_hexes) {
    const colors=body.multi_color_hexes.split(',').map(x=>x.trim().replace(/^#/,''));
    if(colors.length<2 || colors.some(x=>!/^[a-f0-9]{6}([a-f0-9]{2})?$/i.test(x))) throw Error('Check the multiple colour values.');
    body.multi_color_hexes=colors.join(',');
    body.multi_color_direction=val('Direction');
  } else body.color_hex=p.hex;
  return body;
}
let editingRecord, controls=[];
function rawFields() {
  controls=[];
  editingRecord=null;
  const box=el('Raw');
  box.textContent='';
  el('SaveRaw').disabled=true;
  if(!val('Source') || !el('Advanced').open) return;
  const item=localRows().find(x=>String(x.base.id)===val('Source'));
  if(!item) return;
  editingRecord=item;
  for (const [group,fields] of [['Material',item.base],['Slicer',item.kvParam],['Record',item]]) {
    const heading=document.createElement('h4');
    heading.textContent=group;
    const table=document.createElement('table');
    table.className='smForm';
    box.append(heading,table);
    for(const [key,value] of Object.entries(fields||{})) {
      if(group==='Record' && ['base','kvParam'].includes(key)) continue;
      const tr=table.insertRow(), input=document.createElement('textarea');
      tr.insertCell().textContent=key.replaceAll('_',' ');
      input.rows=String(value).includes('\n')?4:1;
      input.value=typeof value==='string'?value:JSON.stringify(value);
      input.readOnly=group==='Record' || (group==='Material' && key==='id');
      input.setAttribute('aria-label',group+' '+key);
      tr.insertCell().append(input);
      controls.push({tr,input,group,key,value,original:input.value});
    }
  }
  el('SaveRaw').disabled=false;
  el('Filter').oninput();
}
el('Filter').oninput=()=>{
  for(const {tr,key} of controls) tr.hidden=!norm(key).includes(norm(val('Filter')));
};
el('Advanced').ontoggle=()=>{if(el('Advanced').open && !editingRecord) rawFields();};
function revisedMaterial(record,edits) {
  const copy=JSON.parse(JSON.stringify(record)), changes=[];
  for(const {group,key,input,value,original} of edits) {
    if(input.readOnly || input.value===original) continue;
    const next=typeof value==='string'?input.value:JSON.parse(input.value);
    if(next==null || typeof next!==typeof value || Array.isArray(next)!==Array.isArray(value)) throw Error('Invalid '+key);
    if(group==='Material' && ['name','brand','meterialType','diameter'].includes(key) &&
      (!String(next).trim() || /[<>&"\x00-\x1f]/.test(next))) throw Error('Check '+key);
    if(key==='colors' && (!Array.isArray(next) || !next.length || next.some(c=>!/^#[0-9a-f]{6}$/i.test(c)))) throw Error('Use an array of hex colours.');
    if(key==='pressure_advance' && (!String(next).trim() || !(Number(next)>=0) || !Number.isFinite(Number(next)))) throw Error('Invalid pressure advance.');
    if(key==='enable_pressure_advance' && !['0','1'].includes(String(next))) throw Error('Use 1 or 0 to enable or disable pressure advance.');
    (group==='Material'?copy.base:copy.kvParam)[key]=next;
    changes.push(group+' · '+key+' · '+original+' → '+input.value);
  }
  const b=copy.base;
  if(!(Number(b.diameter)>0 && b.density>0 && b.maxTemp>=b.minTemp)) throw Error('Check density, diameter and temperatures.');
  return {copy,changes};
}
action('SaveRaw',async()=>{
  const original=editingRecord;
  if(!original || val('Source')!==String(original.base.id)) return;
  const {copy,changes}=revisedMaterial(original,controls);
  if(!changes.length) return notice('No material fields changed.');
  if(!confirm('Update local material #'+copy.base.id+'? A later printer push may include these edits.\n'+changes.join('\n'))) return;
  await saveNewMaterial(copy,original);
  const p=materialList.find(x=>x.source===String(copy.base.id));
  if(p) Object.assign(p,{brand:copy.base.brand,name:copy.base.name,material:copy.base.meterialType,diameter:copy.base.diameter,density:copy.base.density});
  rawFields();
  notice('Local material saved and verified. Printer unchanged.');
});
action('Create',async () => {
  const startScan=generation, id=draftId, epoch=session, count=Number(val('Count')||1);
  if(!id || !Number.isInteger(count) || count<1 || count>50) throw Error('Choose a filament and a count between 1 and 50.');
  const body=spoolBody(id), ids=[];
  const f=await request(api+'/filament/'+id,null,'getFilament');
  if(epoch!==session || id!==draftId || f.id!==id || !confirm('Create '+count+' spool(s) for #'+id+' · '+label(fromFilament(f))+
    '\nEach has '+grams(body.remaining_weight)+' g remaining of '+grams(body.initial_weight)+' g'+
    (body.location?' · '+body.location:'')+'?')) return;
  try {
    for(let i=0;i<count;i++) {
      if(session!==epoch || draftId!==id) throw Error('Selection changed.');
      notice('Adding roll '+(i+1)+' of '+count+'…');
      const row=await request(api+'/spool',body,'newSpool');
      if(!row?.id) throw Error('Missing spool ID.');
      ids.push(row.id);
    }
  } catch(e) {
    throw Error(e.message+' Confirmed '+ids.length+' of '+count+' ('+ids.join(', ')+'). Check inventory before retrying.');
  }
  if(epoch!==session) return;
  resetRoll({tare:body.spool_weight});
  const link=count===1 && current && !el('link').hidden && generation===startScan;
  if(link) { el('target').value=ids[0]; navigate('Lookup'); }
  notice('Created '+count+' spool(s). '+(link?'Review the tag link separately.':'Tag links are unchanged.'));
  for(const created of ids) recordLink(el('Notice'),'spool',created,false,ids.length>1);
});

let rememberedBase='', hasToken=false;
function refreshAuth() {
  const enabled = el('Auth').value === 'token';
  el('TokenRow').hidden = !enabled;
  if (!enabled) el('Token').value = '';
  el('Token').placeholder = hasToken ? 'Leave blank to keep' : 'Paste token only';
  el('TokenHelp').textContent = 'Use HTTPS for Spoolman. Set up only on a trusted LAN. The reader page uses HTTP.';
}
function lockAuth(locked) {
  el('Auth').disabled = el('Token').disabled = locked;
}
function credentials(base) {
  if (!base || el('Auth').value === 'none') return {auth:'none'};
  if (!base.startsWith('https://')) throw Error('API tokens require an HTTPS server URL.');
  const token = val('Token');
  if (token) return {auth:'replace', token};
  if (hasToken && base === rememberedBase) return {auth:'keep'};
  throw Error('Enter an API token for this server.');
}
async function rememberServer(base,auto,auth) {
  const res=await fetch('/spoolman/settings',{method:'POST',headers:{'X-Spoolman':'1'},
    body:new URLSearchParams({base,auto:auto?'1':'0',...auth}),signal:AbortSignal.timeout(5000)});
  if(!res.ok) throw Error(await res.text());
  rememberedBase=base;
  hasToken=auth.auth!=='none';
  el('Token').value='';
  el('Auth').value=hasToken?'token':'none';
  refreshAuth();
}
async function openSpoolman() {
  navigate('Settings');
  panel.showModal();
  lockAuth(true);
  el('Token').value='';
  const epoch = session;
  el('connect').disabled = el('Save').disabled = el('url').disabled = true;
  try {
    const res = await fetch('/spoolman/settings',{cache:'no-store',signal:AbortSignal.timeout(4000)});
    if (!res.ok) throw Error();
    const cfg = await res.text();
    if (epoch !== session) return;
    rememberedBase=cfg.slice(1);
    hasToken=res.headers?.get('X-Spoolman-Auth')==='token';
    el('Auth').value=hasToken?'token':'none';
    refreshAuth();
    el('url').value=rememberedBase;
    el('Auto').checked = cfg.startsWith('1');
    el('Mode').textContent = el('Auto').checked ? 'Standalone lookups on' : 'Standalone lookups off';

    if (rememberedBase) await connect();
  } catch {
    if (epoch === session) el('Saved').textContent = 'Could not read settings.';
  } finally {
    if (!api && epoch === session) {
      el('connect').disabled = el('url').disabled = false;
      lockAuth(false);
    }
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
    const base = val('url') ? server(val('url')).slice(0,-7) : '';
    if (!base) el('Auto').checked=false;
    if (el('Auto').checked && api!==base+'/api/v1') throw Error('Test and enable this server before turning on standalone lookups.');
    const auth=credentials(base);
    if (auth.auth==='replace') throw Error('Choose Test and enable to verify and save the token.');
    await rememberServer(base,el('Auto').checked,auth);
    if(!base && epoch===session) {
      el('Saved').textContent='Server forgotten. Standalone lookups are off.';
      el('Mode').textContent='Standalone lookups off';
      return;
    }
    if (epoch === session) el('Mode').textContent = el('Auto').checked ? 'Standalone lookups on' : 'Standalone lookups off';
    if (epoch === session) el('Saved').textContent = el('Auto').checked ?
      'Saved. Passive scans will use this server even after you leave.' : 'Saved. Standalone lookups are off.';
  } catch (e) { el('Saved').textContent = e.message; }
  finally { el('Save').disabled = false; }
};

function details(uid,row) {
  scanned = row;
  links('Lookup',row?.filament,row?.id);
  el('ScanRoll').disabled=!row?.filament;
  el('ScanRoll').textContent=row?.filament ? 'Use scanned tag · '+(row.filament.vendor?.name || row.filament.name || uid) : 'Use scanned tag';
  if (activePage==='Lookup' || (activePage==='Read' && el('Cfs').hidden)) inspectFilament(row?.filament, row ? 'Tag '+uid : '',row?.initial_weight);
  el('Actions').hidden = !row;
  el('Unlink').hidden = !row?.id;
  el('Details').hidden = !row;
  if (!row) return;
  const f = row.filament;
  const hex = /^[0-9a-f]{6}([0-9a-f]{2})?$/i.test(f.color_hex) ? '#'+f.color_hex.slice(0,6) : '';
  const weight = row.remaining_weight;
  const full = row.initial_weight ?? f.weight;
  const info=productDetails(f);
  const values = [uid,row.id ? (row.archived?'Archived #':'#')+row.id : 'Filament only',
    f.vendor?.name,[info.product,'#'+f.id].filter(Boolean).join(' · '),f.material,info.display,
    weight == null ? '' : grams(weight)+' g',row.location];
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
  el('Token').value='';
  lockAuth(false);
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
  // Catalogue reads can wait for a slow reader. Keep mutation deadlines unchanged.
  const timeout=!body && ['findSpool','findFilament','findVendor','preview','getFilament'].includes(op)?16000:4000;
  const params = new URLSearchParams({...extras, data:body ? JSON.stringify(body) : "", base, op, scan:lastScan, id:id || '', uid:body?.uid || path.searchParams.get('tag') || ''});
  const pause = () => new Promise(resolve => setTimeout(resolve, 300));
  const active = () => {
    if (epoch !== session || ((!operation || operation==='unlink') && scan !== generation)) throw Error('Request cancelled');
  };
  for (let i = 0; i < 80; i++) {
    active();
    const start = await fetch('/spoolman/request', {method:'POST', headers:{'X-Spoolman':'1'},
      body:params, signal:AbortSignal.timeout(timeout)});
    if (start.status === 429 && !body) { await pause(); continue; }
    if (start.status !== 202) throw Error(await start.text() || 'Reader request failed');
    const ticket = await start.text();
    for (let j = 0; j < 80; j++) {
      await pause();
      active();
      const response = await fetch('/spoolman/result?ticket=' + encodeURIComponent(ticket),
        {cache:'no-store',signal:AbortSignal.timeout(timeout)});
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
          row.remaining_weight == null ? '' : grams(row.remaining_weight) + ' g',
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
  lockAuth(true);
  el('Save').disabled = true;
  el('connect').disabled = el('url').disabled = true;
  try {
    const base = server(el('url').value);
    el('Saved').textContent = 'Connecting from reader…';
    // Ignore presentations from before this connection, including a previous visit.
    const baseline = await latestScan();
    if (epoch !== session) return;
    lastScan = baseline.id;
    const auth = credentials(base.slice(0,-7));
    const {version} = await request(base + '/info',null,undefined,auth);
    if (epoch !== session) return;
    const match = /^v?(\d+)\.(\d+)\./.exec(version);
    if (!match || (+match[1] === 0 && +match[2] < 27)) throw Error('Requires Spoolman 0.27.0+');
    if(base.slice(0,-7)!==rememberedBase || auth.auth==='replace' || (auth.auth==='none' && hasToken)) {
      // A newly tested server never inherits passive scanning permission.
      await rememberServer(base.slice(0,-7),false,auth);
      el('Auto').checked=false;
      if(epoch!==session) return;
      el('Mode').textContent='Standalone lookups off';
    }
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
    lockAuth(false);
    el('Token').value='';
    el('Saved').textContent = 'Connection failed · '+error.message;
  }
  el('connect').disabled = el('Save').disabled = false;
};

el('Auth').onchange = refreshAuth;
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
