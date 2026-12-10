import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import vm from 'node:vm';

const html = readFileSync(new URL('../firmware/CFS_RFID_XIAO_C6_TFT/src/WWW/html.h', import.meta.url), 'utf8');
const recovery = html.match(/<script>\s*(async function refreshRfidHealth\(\)[\s\S]+?)<\/script>/)?.[1];
assert.ok(recovery);
assert.match(html, /id="rfidFaultNotice" hidden/);
assert.match(html, /id="rfidResetButton"[^>]+>Reset RFID/);
const elements = new Map();
let state = {hardwareFault: false, resets: 1, automaticResets: 0, automaticAttempts: 0, faults: 0,
  protocolRecoveries: 0, lastReadAgeMs: null};
let failedStatus = false;
let resetStatus = 409;
let posts = 0;
let completeReset;
let bound;
const context = vm.createContext({
  document: {
    getElementById(id) {
      if (!elements.has(id)) elements.set(id, {hidden: true, disabled: false, textContent: ''});
      return elements.get(id);
    },
  },
  window: {addEventListener(event, fn) { assert.equal(event, 'DOMContentLoaded'); bound = fn; }},
  setInterval(fn, delay) { assert.equal(delay, 3000); },
  async fetch(url, options) {
    if (url === '/rfid/status') {
      assert.equal(options.cache, 'no-store');
      return {ok: !failedStatus, json: async () => state};
    }
    assert.equal(url, '/rfid/reset');
    assert.equal(options.method, 'POST');
    posts++;
    await new Promise(resolve => {completeReset = resolve;});
    if (resetStatus === 200) state = {...state, hardwareFault: false, automaticAttempts: 0};
    return {ok: resetStatus === 200, text: async () => resetStatus === 200 ? 'RFID reset complete' : 'Device busy'};
  },
});
vm.runInContext(recovery, context);
assert.ok(bound);
await context.refreshRfidHealth();
assert.equal(elements.get('rfidFaultNotice').hidden, true);
state = {...state, hardwareFault: true, protocolRecoveries: 2};
await context.refreshRfidHealth();
assert.equal(elements.get('rfidFaultNotice').hidden, false);
assert.match(elements.get('rfidHealthDetails').textContent, /Protocol recoveries: 2/);
failedStatus = true;
await context.refreshRfidHealth();
assert.equal(elements.get('rfidFaultNotice').hidden, false);
failedStatus = false;
const denied = context.resetRfidReader(true);
await context.resetRfidReader(false);
assert.equal(posts, 1);
assert.equal(elements.get('homeRfidResetButton').disabled, true);
completeReset();
await denied;
assert.equal(elements.get('homeRfidResetButton').disabled, false);
assert.equal(elements.get('homeRfidResetResult').textContent, 'Reset failed: Device busy');
assert.equal(elements.get('rfidFaultNotice').hidden, false);
resetStatus = 200;
const accepted = context.resetRfidReader();
completeReset();
await accepted;
await context.refreshRfidHealth();
assert.equal(elements.get('rfidFaultNotice').hidden, true);
assert.equal(elements.get('rfidResetResult').textContent, 'RFID reset complete');
console.log('RFID recovery web checks passed');
