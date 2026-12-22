const assert = require('node:assert/strict');
const fs = require('node:fs');
const vm = require('node:vm');
const { chromium } = require('playwright');

const props = {
  DEVICE_ID: 'sandwitch', DEVICE_TOKEN: 'a'.repeat(64), PANEL_KEY: 'test',
  getProperty(key) { return this[key] || null; },
  setProperties(values) { Object.assign(this, values); },
};
const history = [], portHistory = [];
let hasPortHistory = false;
const log = rows => ({
  getLastRow: () => rows.length,
  appendRow: row => rows.push(row),
  getRange: (start, column, count, width) => ({
    getValues: () => rows.slice(start-1,start-1+count).map(row => row.slice(column-1,column-1+width)),
  }),
});
const fakeSpreadsheet = {
  insertSheet() { hasPortHistory = true; return log(portHistory); },
  getSheetByName(name) {
    if (name === 'Historia portów') return hasPortHistory ? log(portHistory) : null;
    if (name !== 'Sterowanie') return log(history);
    return {getRange: cell => ({
      getValue: () => cell === 'A2' ? 'sandwitch' : false,
      setValues: () => {},
    })};
  },
};
const context = vm.createContext({
  PropertiesService: { getScriptProperties: () => props },
  ContentService: { createTextOutput: text => ({ setMimeType: () => text }), MimeType: { TEXT: 0 } },
  LockService: { getScriptLock: () => ({ tryLock: () => true, releaseLock() {} }) },
  SpreadsheetApp: {openById: () => fakeSpreadsheet},
});
vm.runInContext(fs.readFileSync('cloud/google-apps-script/Code.gs','utf8'),context);
const message = (nonce, rows, next, ack = 0, result = 0, token = props.DEVICE_TOKEN) =>
  context.doPost({ parameter: { v:'2', batch:'1', device:'sandwitch', token, nonce: nonce.repeat(32),
    rows, next: String(next), ack: String(ack), result: String(result) } });

const simplified = {device:'sandwitch',token:props.DEVICE_TOKEN,nonce:'f'.repeat(32),
  relayAck:'0',sensorPort:'2',channels:'2',temperature10:'32767',humidity10:'564',relayPort:'21'};
assert.match(context.doPost({parameter:simplified}),/^STM32CLOUD1:.*:0$/);
assert.equal(JSON.parse(props.SIMPLE_SENSOR).humidity,56.4);
assert.equal(history.length,0);

assert.equal(message('a','1,3,0,526f6f6d,,215.',2,0,0,'wrong'),'ERROR:request');
assert.equal(message('a','1,3,0,zz,,215.',2),'ERROR:panel');
assert.match(message('a','1,3,0,526f6f6d,,215,1.2,9,0,444854,5248,234,564,1,2.',3),/:0$/);
assert.match(message('a','1,3,0,526f6f6d,,215,1.2,9,0,444854,5248,234,564,1,2.',3),/:0$/);
assert.equal(portHistory.length,2);
assert.equal(context.readSeries_(fakeSpreadsheet)['2H'][0][1],56.4);
assert.match(message('b','21,1,1,46616e,,25.22,0,1,4c616d70,,0.23,10,0,,,0,1,86400,0,0,0,3600,0,0,0.24,11,0,,,0,1,22,1,5.',25),/:0$/);

(async () => {
  const browser = await chromium.launch({executablePath:'/usr/bin/chromium',args:['--no-sandbox']});
  try {
    const page = await browser.newPage();
    await page.exposeFunction('remote', (method,args) => {
      if (method === 'queuePortCommands') return context.queuePortCommands(...args);
      return { history:[], temperature:null, ack:null, panel:context.readDashboard_(props), series:context.readSeries_(fakeSpreadsheet) };
    });
    await page.addInitScript(() => {
      globalThis.google = {script:{get run(){
        const chain = {
          withSuccessHandler(fn) { this.success = fn; return this; },
          withFailureHandler(fn) { this.failure = fn; return this; },
          getPanelState(...args) { this.call('getPanelState',args); },
          queuePortCommands(...args) { this.call('queuePortCommands',args); },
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
    await page.locator('#portGrid').getByText('Room',{exact:true}).waitFor();
    assert.deepEqual(await page.locator('#portGrid [data-port="2"] .portValue')
      .evaluateAll(rows=>rows.map(row=>getComputedStyle(row).color)), ['rgb(221, 0, 0)','rgb(0, 0, 221)']);
    await page.getByRole('checkbox',{name:'P2 · Temperatura · DHT'}).check();
    await page.getByRole('checkbox',{name:'P2 · Wilgotność · RH'}).check();
    const strokes = await page.locator('#chart polyline').evaluateAll(lines => lines.map(line => line.getAttribute('stroke')));
    assert.equal(strokes.length,3);
    assert.equal(new Set(strokes).size,3);
    assert.equal(await page.locator('#chart').getByText('100 % RH',{exact:true}).count(),1);
    await page.getByRole('checkbox',{name:'P2 · Temperatura · DHT'}).uncheck();
    assert.equal(await page.locator('#chart polyline').count(),2);
    for (const width of [320, 900, 1280]) {
      await page.setViewportSize({width,height:720});
      const layout = await page.locator('#portGrid').evaluate(grid => {
        const tiles = [...grid.children];
        const climate = grid.querySelector('[data-port="2"]');
        const measurements = [...climate.querySelectorAll('.portValue')].map(el=>el.getBoundingClientRect());
        const captions = [...climate.querySelectorAll('.tile-caption')].map(el=>el.getBoundingClientRect());
        return {
          firstPorts:tiles.slice(0,2).map(el=>el.dataset.port),
          sameHeight:tiles.every(el=>Math.abs(el.offsetHeight-tiles[0].offsetHeight)<=1),
          sameLine:Math.abs(measurements[0].top-measurements[1].top)<1,
          below:captions.every((caption,i)=>caption.top>=measurements[i].bottom && caption.left<=measurements[i].left),
          fits:grid.scrollWidth<=grid.clientWidth
        };
      });
      assert.deepEqual(layout,{firstPorts:['2','1'],sameHeight:true,sameLine:true,below:true,fits:true},'Tiles at '+width+'px');
    }
    const control = page.getByRole('button',{name:'Steruj',exact:true});
    assert.equal(await control.count(),1);
    assert.equal(await page.locator('#portGrid button').count(),0);
    await control.click();
    assert.equal(await page.getByRole('button',{name:'Wyślij',exact:true}).count(),1);
    assert.equal(await page.locator('#editorFields fieldset').count(),4);
    for (const width of [320,390,900]) {
      await page.setViewportSize({width,height:720});
      assert.equal(await page.locator('#portEditor').evaluate(el=>el.scrollWidth <= el.clientWidth),true);
      assert.equal(await page.locator('#editorFields .days input').count(),7);
    }
    await page.getByLabel('Wypełnienie (%)').fill('75');
    await page.locator('#editorFields select').selectOption('1');
    assert.equal(await page.getByLabel('ON 1',{exact:true}).inputValue(),'00:00:00');
    await page.getByLabel('Wt',{exact:true}).check();
    await page.getByLabel('Próg (°C)').fill('27');
    await page.getByLabel('Histereza (°C)').fill('2');
    await page.getByLabel('Zwłoka (s)').fill('18');
    await page.getByRole('button',{name:'Wyślij'}).click();
    const status = page.locator('#batchStatus');
    await status.filter({hasText:'Oczekuje na zapis'}).waitFor();
    assert.equal(await status.evaluate(el => getComputedStyle(el).color),'rgb(255, 133, 133)');
    const batch = /:B;1,2,21,75;1,1,22,1;1,4,23,3,86400,0,0,0,3600,0,0,0;1,3,24,27,2,18$/;
    assert.match(message('c','21,1,1,46616e,,25.',22),batch);
    assert.match(message('c','21,1,1,46616e,,25.',22),batch);
    assert.match(message('d','21,1,1,46616e,,75.22,0,1,4c616d70,,1.23,10,0,,,0,3,86400,0,0,0,3600,0,0,0.24,11,0,,,0,1,27,2,18.',25,1,1),/:0$/);
    await page.evaluate(() => refresh());
    await status.filter({hasText:'Oczekuje na zapis'}).waitFor({state:'detached'});
    await control.click();
    assert.equal(await page.getByLabel('Próg (°C)').inputValue(),'27');
    const rows = Array.from({length:33},(_,i) =>
      (i === 4 ? '5,9,0,444854,5248,234,564.' : (i+1)+',-1.').padEnd(192,'~')).join('');
    const complete = {v:'2',device:'sandwitch',token:props.DEVICE_TOKEN,nonce:'3'.repeat(32),
      rows,next:'1',full:'1',ack:'0',result:'0'};
    assert.equal(context.doPost({parameter:{...complete,rows:rows.slice(192)}}),'ERROR:panel');
    assert.match(context.doPost({parameter:complete}),/:0$/);
    assert.deepEqual(Array.from(context.readDashboard_(props).ports, row => row[0]),[5]);
  } finally {
    await browser.close();
  }
  console.log('Google panel: authentication, port updates, history, PWM, timer midnight, thermostat and acknowledgement OK');
})().catch(error => { console.error(error); process.exitCode = 1; });
