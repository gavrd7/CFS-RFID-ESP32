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
