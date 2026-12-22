const assert = require('node:assert/strict');
const fs = require('node:fs');
const vm = require('node:vm');
const { chromium } = require('playwright');

const props = {
  DEVICE_ID: 'sandwitch', DEVICE_TOKEN: 'a'.repeat(64), PANEL_KEY: 'test',
  getProperty(key) { return this[key] || null; },
  setProperties(values) { Object.assign(this, values); },
};
const history = [];
const context = vm.createContext({
  PropertiesService: { getScriptProperties: () => props },
  ContentService: { createTextOutput: text => ({ setMimeType: () => text }), MimeType: { TEXT: 0 } },
  LockService: { getScriptLock: () => ({ tryLock: () => true, releaseLock() {} }) },
  SpreadsheetApp: { openById: () => ({ getSheetByName: name => name === 'Sterowanie' ? {
    getRange: cell => ({
      getValue: () => cell === 'A2' ? 'sandwitch' : false,
      setValues: () => {},
    }),
  } : ({
    getLastRow: () => history.length+1, appendRow: row => history.push(row),
  }) }) },
});
vm.runInContext(fs.readFileSync('cloud/google-apps-script/Code.gs','utf8'),context);
const message = (nonce, rows, next, ack = 0, result = 0, token = props.DEVICE_TOKEN) =>
  context.doPost({ parameter: { v:'2', device:'sandwitch', token, nonce: nonce.repeat(32),
    rows, next: String(next), ack: String(ack), result: String(result) } });

const simplified = {device:'sandwitch',token:props.DEVICE_TOKEN,nonce:'f'.repeat(32),
  relayAck:'0',sensorPort:'2',channels:'2',temperature10:'32767',humidity10:'564',relayPort:'21'};
assert.match(context.doPost({parameter:simplified}),/^STM32CLOUD1:.*:0$/);
assert.equal(JSON.parse(props.SIMPLE_SENSOR).humidity,56.4);
assert.equal(history.length,0);

assert.equal(message('a','1,3,0,526f6f6d,,215.',2,0,0,'wrong'),'ERROR:request');
assert.equal(message('a','1,3,0,zz,,215.',2),'ERROR:panel');
assert.match(message('a','1,3,0,526f6f6d,,215.',2),/:0$/);
assert.match(message('a','1,3,0,526f6f6d,,215.',2),/:0$/);
assert.equal(history.length,1);
assert.match(message('b','21,1,1,46616e,,25.22,0,1,4c616d70,,0.23,10,0,,,0,1,86400,0,0,0,3600,0,0,0.24,11,0,,,0,1,22,1,5.',25),/:0$/);

(async () => {
  const browser = await chromium.launch({executablePath:'/usr/bin/chromium',args:['--no-sandbox']});
  try {
    const page = await browser.newPage();
    await page.exposeFunction('remote', (method,args) => {
      if (method === 'queuePortCommand') return context.queuePortCommand(...args);
      return { history:[], temperature:null, ack:null, panel:context.readDashboard_(props) };
    });
    await page.addInitScript(() => {
      globalThis.google = {script:{get run(){
        const chain = {
          withSuccessHandler(fn) { this.success = fn; return this; },
          withFailureHandler(fn) { this.failure = fn; return this; },
          getPanelState(...args) { this.call('getPanelState',args); },
          queuePortCommand(...args) { this.call('queuePortCommand',args); },
          call(method,args) { remote(method,args).then(this.success,this.failure); },
        };
        return chain;
      }}};
    });
    const html = fs.readFileSync('cloud/google-apps-script/Panel.html','utf8');
    await page.route('http://panel.test/**',route => route.fulfill({contentType:'text/html',body:html}));
    await page.goto('http://panel.test/');
    await page.locator('#key').fill('test');
    await page.getByRole('button',{name:'Połącz'}).click();
    await page.getByRole('heading',{name:'Room'}).waitFor();
    await page.getByRole('article').filter({hasText:'P21'}).getByRole('button',{name:'Steruj'}).click();
    await page.getByLabel('Wypełnienie (%)').fill('75');
    await page.getByRole('button',{name:'Wyślij'}).click();
    await page.getByText('P21 · Czeka na sterownik').waitFor();
    assert.match(message('c','21,1,1,46616e,,25.',22),/:1,2,21,75$/);
    assert.match(message('d','21,1,1,46616e,,75.',22,1,1),/:0$/);
    await page.evaluate(() => refresh());
    await page.getByText('P21 · Zatwierdzone przez sterownik').waitFor();
    await page.getByText('75 %',{exact:true}).waitFor();
    await page.getByRole('article').filter({hasText:'P23'}).getByRole('button',{name:'Ustawienia'}).click();
    assert.equal(await page.getByLabel('ON 1',{exact:true}).inputValue(),'00:00:00');
    await page.getByRole('button',{name:'Wyślij'}).click();
    await page.getByText('P23 · Czeka na sterownik').waitFor();
    assert.match(message('e','23,10,0,,,0,1,86400,0,0,0,3600,0,0,0.',24),
      /:2,4,23,1,86400,0,0,0,3600,0,0,0$/);
  } finally {
    await browser.close();
  }
  console.log('Google panel: authentication, port updates, history, PWM, timer midnight and acknowledgement OK');
})().catch(error => { console.error(error); process.exitCode = 1; });
