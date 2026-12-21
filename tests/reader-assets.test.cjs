const test=require('node:test');
const assert=require('node:assert/strict');
const fs=require('node:fs');
const {gunzipSync}=require('node:zlib');
const dir='firmware/CFS_RFID_XIAO_C6_TFT/';
const web=dir+'src/WWW/';

test('offline reader stylesheet matches the firmware asset and includes icon attribution',()=>{
  const html=fs.readFileSync(web+'html.h','utf8');
  const css=fs.readFileSync(web+'reader.css');
  const ino=fs.readFileSync(dir+'CFS_RFID_XIAO_C6_TFT.ino','utf8');
  const header=fs.readFileSync(web+'reader_css.h','utf8');
  const bytes=Buffer.from(header.split('= {')[1].match(/\d+/g).map(Number));
  assert.deepEqual(gunzipSync(bytes),css);
  assert.ok(bytes.length<css.length);
  assert.match(css.toString(),/Google Material Symbols Outlined, Contactless[\s\S]*Apache License[\s\S]*\.mv-tools/);
  assert.match(html,/<link rel="stylesheet" href="\/reader.css">/);
  const route=ino.split('webServer.on("/reader.css", HTTP_GET')[1].split('});')[0];
  assert.match(route,/Content-Encoding","gzip"/);
  assert.match(route,/text\/css.*sizeof\(readerCSS\)/);
});

test('compressed reader page matches both source fragments and loads board metadata',()=>{
  const html=fs.readFileSync(web+'html.h','utf8');
  const dialog=fs.readFileSync(web+'spoolman.h','utf8');
  const header=fs.readFileSync(web+'reader_page.h','utf8');
  const bytes=Buffer.from(header.split('= {')[1].match(/\d+/g).map(Number));
  const page=gunzipSync(bytes).toString();
  const expected=html.slice(html.indexOf('R"==(')+5,html.lastIndexOf(')=="'))
    .replace(')=="\n#include "spoolman.h"\nR"==(',()=>dialog.slice(dialog.indexOf('R"SM(')+5,dialog.lastIndexOf(')SM"')));
  assert.ok(page===expected,'Regenerate with python3 tools/pack_reader_page.py');
  assert.ok(page.includes('src="/reader-info.js"'));
  assert.ok(!/%(BOARD_NAME|FW_VERSION)%/.test(page));
  for(const id of ['readerBoard','readerVersion','updateBoard']) assert.ok(page.includes('id="'+id+'"'));
  for(const script of page.matchAll(/<script>([\s\S]*?)<\/script>/g)) new Function(script[1]);
});
