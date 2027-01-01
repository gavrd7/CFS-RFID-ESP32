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
    #smLocalEditor #smEditor[data-raw-only="true"] > table:first-child tr:not(:first-child),
    #smLocalEditor #smEditor[data-raw-only="true"] :is(#smExternal,#smMatch){display:none}
    #smDialog a{color:#86cfff;text-decoration:underline;text-underline-offset:3px}
    #smDialog #smTitle,#smDialog .smLinks{align-items:center}
    #smDialog #smTitle{display:flex;gap:9px}
    #smTitle::before,.smLinks:not(:empty)::before,.smRecordIcon::before{content:"";background:var(--smLogo) center/contain no-repeat;width:26px;height:26px;flex:none}
    #smTitle::before,.smRecordIcon::before{width:32px;height:32px}
    #smDialog a.smRecordIcon{display:inline-flex;align-items:center;justify-content:center;justify-self:center;background:var(--panel2);border:1px solid var(--border);border-radius:10px;width:44px;height:44px}
    #smDialog a.smRecordIcon:is(:hover,:focus-visible){border-color:var(--accent);background:#304660}
    #smDialog .smRecordLink{display:inline-flex;align-items:center;min-height:36px}
    #smNotice .smRecordLink{margin-inline:6px;gap:6px}
    #smNotice .smRecordLink::before{content:"";background:var(--smLogo) center/contain no-repeat;width:22px;height:22px}
    #smDialog .smColourRow{display:grid;grid-template-columns:minmax(46px,25%) minmax(0,1fr);align-items:center;gap:8px;max-width:360px;margin-bottom:6px}
    #smDialog #smPicker,#smDialog #smHex{box-sizing:border-box;width:100%;min-width:0;height:44px;margin:0}
    #smDialog .smLinks{display:flex;gap:12px;flex-wrap:wrap;justify-content:center;margin:8px 0}
    #smDialog #smResults td{border-bottom:1px solid var(--border);vertical-align:middle}
    #smDialog #smResults td:first-child{width:53%}
    #smDialog .smChoices{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:9px;align-items:stretch}
    #smDialog .smChoices .btn{margin:0;width:100%;padding:10px 6px;line-height:1.25;min-height:44px;white-space:normal}
    #smDialog .smChoices a{align-self:center;text-align:center}
    #smDialog .smChoices .btn:last-child:nth-child(odd){grid-column:1/-1}
    #smDialog .smMore{margin:14px 0;border:1px solid var(--border);border-radius:12px;padding:12px}
    #smDialog summary{cursor:pointer;font-weight:600}
    #smDialog :is(input[type=number],input[type=datetime-local],textarea){color:var(--ink);font:inherit;max-width:100%;width:min(360px,100%);padding:10px;border:1px solid #47617c;border-radius:9px;background:var(--panel2)}
    #smDialog input[type=color]{min-width:46px;height:40px;vertical-align:middle}
    #smDialog .btn:disabled{opacity:.55}
    #smDialog .smInline{display:flex;align-items:center;gap:8px;flex-wrap:wrap}
    #smDialog .smInline input[type=text]{flex:1;min-width:110px}
    #smDialog .smInline .btn{margin:0}
    @media(max-width:680px){#smDialog #smResults td{display:block;width:100%;text-align:left}#smDialog #smResults td:first-child{border:0}#smDialog #smResults tr{display:block}}
  #smExternalResults{max-height:min(35vh,320px);overflow-y:auto;overscroll-behavior:contain}
    #smExternalResults button{display:flex;align-items:center;gap:10px;width:100%;padding:12px;text-align:left;background:transparent;color:inherit;font:inherit;border:0;border-bottom:1px solid #47617c;cursor:pointer}
    #smExternalResults button:is(:hover,:focus-visible,[aria-pressed=true]){background:#304660}
    #smExternalResults span,#smRollChip{display:inline-block;width:22px;height:22px;flex:none;border:1px solid #aac0d3;border-radius:50%}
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
<div class="smLinks" id="smLookupLinks"></div>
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
<div class="smLinks" id="smReadLinks"></div>
      <table id="smSpec" hidden>
        <tr><td>Filament ID</td><td id="smSpec0"></td></tr>
        <tr><td>Manufacturer</td><td id="smSpec1"></td></tr>
        <tr><td>Spoolman name</td><td id="smSourceName"></td></tr>
        <tr><td>Suggested product</td><td id="smSpec2"></td></tr>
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
        <p class="mv-intro">Choose a compatible material or template. Check the suggested product and colour before saving. Saving a new material changes the local database. Printer sync is separate.</p>
        <table class="smForm">
          <tr><td>Material</td><td><select id="smCfsMode" aria-label="Material action"><option value="use">Use existing material</option><option value="copy">Create from template</option></select></td></tr>
          <tr><td>Local record</td><td><select id="smCfsId" aria-label="Local material or template"></select></td></tr>
          <tr><td>Spool size</td><td><select id="smCfsWeight" aria-label="Spool size"></select></td></tr>
          <tr><td>Tag colour</td><td><span id="smCfsShade"></span><input type="color" id="smCfsColor" aria-label="Tag colour"></td></tr>
          <tbody id="smNewFields" hidden>
            <tr><td><label for="smCfsBrand">Brand</label></td><td><input type="text" id="smCfsBrand" maxlength="64"></td></tr>
            <tr><td><label for="smCfsName">CFS product name</label></td><td><input type="text" id="smCfsName" maxlength="64"></td></tr>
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
        <tr><td>Rows per page</td><td><select aria-label="Rows per page" id="smLimit"><option>4</option><option>8</option><option>12</option><option>20</option></select></td></tr>
        <tr id="smFieldRow"><td>Match</td><td><select id="smField" aria-label="Match"><option value="all">Name, then brand, then material</option><option value="name">Product name</option><option value="brand">Manufacturer</option><option value="material">Material</option></select></td></tr>
        <tr><td><label for="smQuery">Search term</label></td><td><input type="text" id="smQuery" maxlength="64" placeholder="Name, ID or blank to browse"></td></tr>
      </table>
      <div class="mv-action-row"><button class="btn" id="smPrev" hidden>Previous</button><button class="btn" id="smFind">Search</button><button class="btn" id="smNext" hidden>Next</button></div>
      <output id="smFeedback" aria-live="polite"></output>
      <table id="smResults"></table>
    </section>
    <section id="smProfiles" aria-label="Local profiles" hidden>
      <p class="mv-intro">Choose a saved link or select a local material to inspect its full record. Saving a link is separate from editing the reader database.</p>
      <table class="smForm">
        <tr><td><label for="smLocal">Saved profiles</label></td><td><select id="smLocal"></select></td></tr>
      </table>
      <div class="smLinks" id="smLocalLinks"></div><div id="smLocalEditor"></div>
      <div class="mv-action-row">
        <button class="btn" id="smFromRead">Choose filament</button>
        <button class="btn" id="smStore">Save local profile</button>
        <button class="btn" id="smToWrite">Write to Spoolman</button>
      </div>
    </section>
    <section id="smWrite" aria-label="Write to Spoolman" hidden>
      <div class="mv-action-row"><button class="btn" id="smHomeRoll">Use current CFS selection</button><button class="btn" id="smScanRoll" disabled>Use scanned tag</button></div>
<div id="smWriteLinks" class="smLinks"></div>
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
        <tr><td><label for="smVendor">Spoolman vendor ID</label></td><td><div class="smInline"><input type="text" id="smVendor" readonly placeholder="Select manufacturer"><button type="button" class="btn" id="smChooseVendor">Find vendor</button></div><select hidden aria-label="Vendor matches" id="smVendors"></select></td></tr>
        <tr><td><label for="smName">Spoolman name</label></td><td><input type="text" id="smName" maxlength="64"></td></tr>
        <tr><td><label for="smMaterial">Exact material</label></td><td><input type="text" id="smMaterial" maxlength="64"></td></tr>
        <tr><td><label for="smHex">Colour (hex)</label></td><td><div class="smColourRow"><input aria-label="Colour picker" type="color" id="smPicker"><input type="text" id="smHex" placeholder="RRGGBB or RRGGBBAA" maxlength="9"></div><label>Opacity <input id="smOpacity" type="range" min="0" max="255" value="255"><span id="smAlpha">100%</span></label></td></tr>
        <tr><td><label for="smDiameter">Diameter (mm)</label></td><td><input type="text" id="smDiameter" maxlength="64"></td></tr>
        <tr><td><label for="smDensity">Density (g/cm³)</label></td><td><input type="text" id="smDensity" maxlength="64"></td></tr>
      </table>
      <details class="smMore" id="smExternal"><summary>Look up a colour in SpoolmanDB</summary>
      <div class="smInline"><input type="text" aria-label="SpoolmanDB query" id="smExternalQuery" placeholder="Colour or product, e.g. Black"><button type="button" class="btn" id="smExternalSearch">Search</button></div>
      <div hidden id="smExternalResults" role="group" aria-label="Choose catalogue colour"></div>
      <button type="button" hidden class="btn" id="smMoreColours">Load more colours</button><output id="smExternalMsg"></output></details>
      <details class="smMore" id="smAdvanced"><summary>Full reader material record</summary>
        <p>Choose a local material first. This edits the reader database directly, independently of the saved Spoolman link. A later manual printer push can include these changes.</p>
        <input type="text" id="smFilter" placeholder="Filter fields, e.g. pressure" aria-label="Filter material fields">
        <div id="smRaw"></div><button class="btn" id="smSaveRaw" type="button" disabled>Review material changes</button>
      </details>
      <div id="smFilamentOptions"><details class="smMore"><summary>Filament properties and temperatures</summary><table class="smForm"><tr><td><label for="smFWeight">Full weight (g)</label></td><td><input type="text" id="smFWeight" ></td></tr><tr><td><label for="smFTare">Empty spool (g)</label></td><td><input type="text" id="smFTare" ></td></tr><tr><td><label for="smFPrice">Price</label></td><td><input type="text" id="smFPrice" ></td></tr><tr><td><label for="smFNozzle">Nozzle (°C)</label></td><td><input type="text" id="smFNozzle" ></td></tr><tr><td><label for="smFBed">Bed (°C)</label></td><td><input type="text" id="smFBed" ></td></tr><tr><td><label for="smFArticle">Article number</label></td><td><input type="text" id="smFArticle" ></td></tr><tr><td><label for="smFComment">Comment</label></td><td><input type="text" id="smFComment" ></td></tr><tr><td><label for="smFExternalId">External ID</label></td><td><input type="text" id="smFExternalId" ></td></tr><tr><td><label for="smFColors">Multiple colours (comma-separated hex)</label></td><td><input type="text" id="smFColors" ></td></tr><tr><td>Colour direction</td><td><select id="smDirection" aria-label="Colour direction"><option value="coaxial">Coaxial</option><option value="longitudinal">Longitudinal</option></select></td></tr></table></details><details class="smMore"><summary>Extra fields</summary><button type="button" class="btn" id="smFLoad">Load from Spoolman</button><table class="smForm" id="smFExtras"></table></details></div>
      <output id="smMatch"></output>
        </div>
      </div>
      <div class="mv-action-row">

        <button class="btn" id="smPush">Create filament</button>
      </div>
      <section id="smRoll" hidden>
        <table class="smForm">
          <tr><td>Colour</td><td><div class="smInline"><span id="smRollChip"></span><span id="smRollHex"></span>
            <button type="button" class="btn" id="smVariant">Different colour</button></div>
            <small>Colour comes from the filament. Choose another filament or create a colour variant.</small></td></tr>
          <tr><td><label for="smCount">Count</label></td><td><input type="number" id="smCount" min="1" max="50" value="1"></td></tr>
          <tr><td><label for="smInitial">Starting weight (g)</label></td><td><input type="number" id="smInitial" min="0" step="any" list="smSizes"></td></tr>
          <tr><td>Fill level</td><td><select id="smFill" aria-label="Fill level"><option value="full">Full</option><option value="used">Used weight</option><option value="remaining">Remaining weight</option><option value="measured">Measured weight</option></select></td></tr>
          <tr id="smFillRow" hidden><td><label for="smRemaining" id="smWeightLabel">Remaining (g)</label></td><td><input type="number" min="0" step="any" id="smRemaining"></td></tr>
          <tr><td><label for="smTare">Empty spool (g)</label></td><td><input type="text" id="smTare" ></td></tr><tr><td><label for="smLocation">Location</label></td><td><input type="text" id="smLocation" ></td></tr><tr><td><label for="smLot">Lot number</label></td><td><input type="text" id="smLot" ></td></tr><tr><td><label for="smPrice">Price (server currency)</label></td><td><input type="text" id="smPrice" ></td></tr><tr><td><label for="smFirst">First used</label></td><td><input type="datetime-local" id="smFirst" ></td></tr><tr><td><label for="smLast">Last used</label></td><td><input type="datetime-local" id="smLast" ></td></tr><tr><td><label for="smComment">Comment</label></td><td><input type="text" id="smComment" ></td></tr>
        </table>
        <datalist id="smSizes"><option value="250"><option value="500"><option value="750"><option value="1000"><option value="2000"><option value="3000"></datalist>
        <details class="smMore"><summary>Extra fields</summary><button type="button" class="btn" id="smSLoad">Load from Spoolman</button><table class="smForm" id="smSExtras"></table></details>
        <div class="mv-action-row"><button class="btn" id="smCreate">Add spool to Spoolman</button></div>
      </section>
    </section>
    <section id="smSettings" aria-label="Connection settings">
    <p class="mv-intro" id="smMode"></p>
      <table class="smForm">
        <tr><td><label for="smurl">Server URL</label></td>
          <td><input type="text" inputmode="url" id="smurl" placeholder="http://spoolman.local:7912"></td></tr>
        <tr><td><label for="smAuth">Authentication</label></td>
          <td><select id="smAuth"><option value="none">None</option><option value="token">API token</option></select></td></tr>
        <tr id="smTokenRow" hidden><td><label for="smToken">API token</label></td>
          <td><input type="password" id="smToken" autocomplete="new-password" autocapitalize="off" spellcheck="false" maxlength="512">
            <small id="smTokenHelp"></small></td></tr>
        <tr><td>Reader display</td><td><label><input id="smAuto" type="checkbox"> Look up tags with the browser closed</label></td></tr>
      </table>
    <div class="mv-action-row"><button type="button" class="btn" id="smconnect">Test and enable</button>
      <button type="button" class="btn" id="smSave">Save Settings</button></div>
      <output id="smSaved" aria-live="polite"></output>
    </section>
  </div>
</dialog>
<script type="module" src="/spoolman.js"></script>
)SM"
