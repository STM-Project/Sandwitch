const assert = require('node:assert/strict');
const fs = require('node:fs');
const { chromium, devices } = require('playwright');

(async () => {
  const browser = await chromium.launch({ executablePath: '/usr/bin/chromium', args: ['--no-sandbox'] });
  try {
    const page = await browser.newPage(devices['Pixel 7']);
    const html = fs.readFileSync('cloud/firebase/Panel.html','utf8');
    const sdk = {
      app: 'export const initializeApp = options => options; export async function deleteApp() {}',
      auth: `export const initializeAuth = () => ({});
        export const inMemoryPersistence = {};
        export async function signInWithEmailAndPassword() {}
        export async function signOut() {}`,
      database: `export const getDatabase = () => ({});
        export const ref = (_,path) => path;
        export function onValue(path, callback) {
          window.listeners[path] = value => callback({ val: () => value });
          return () => delete window.listeners[path];
        }
        export async function runTransaction(path, update) {
          const value = update(window.command || null);
          if (value === undefined) return {committed:false};
          window.command = value;
          window.listeners[path](value);
          return {committed:true};
        }`,
    };
    await page.addInitScript(() => { window.listeners = {}; });
    await page.route('https://www.gstatic.com/firebasejs/**', route => {
      const file = route.request().url().match(/firebase-(\w+)\.js$/)[1];
      return route.fulfill({ contentType: 'application/javascript', headers:{'Access-Control-Allow-Origin':'*'}, body:sdk[file] });
    });
    await page.route('http://panel.test/**', route => route.fulfill({ contentType:'text/html', body:html }));
    await page.goto('http://panel.test/');
    await page.locator('#databaseUrl').fill('https://sandbox.firebaseio.com/');
    await page.locator('#apiKey').fill('test-key');
    await page.locator('#email').fill('panel@example.com');
    await page.locator('#password').fill('fixture');
    await page.getByRole('button',{name:'Połącz'}).click();
    await page.waitForFunction(()=>Object.keys(window.listeners).length===2);
    const ports = {
      P5:'5,9,0,436c696d617465,5248,234,564,1,2.',
      P21:'21,1,1,46616e,,25.',
      P22:'22,0,1,4c616d70,,0.',
      P23:'23,10,0,,,0,1,86400,0,0,0,3600,0,0,0.',
      P24:'24,11,0,,,0,5,320,16,5.',
    };
    for (const key of Object.keys(ports)) ports[key]=ports[key].padEnd(192,'~');
    await page.evaluate(ports=>window.listeners['devices/SANDWITCH001/state']({seq:1,ts:Date.now(),ports}),ports);
    const colors=await page.locator('[data-port="5"] .portValue').evaluateAll(elements=>elements.map(el=>getComputedStyle(el).color));
    assert.deepEqual(colors,['rgb(221, 0, 0)','rgb(0, 0, 221)']);
    await page.getByRole('button',{name:'Steruj',exact:true}).click();
    assert.equal(await page.locator('#editorFields fieldset').count(),4);
    await page.getByLabel('Wypełnienie (%)').fill('75');
    await page.locator('#editorFields select').selectOption('1');
    await page.getByRole('button',{name:'Wyślij',exact:true}).click();
    await page.getByText('Oczekuje na zapis',{exact:true}).waitFor();
    const wire=await page.evaluate(()=>window.command);
    assert.match(wire,/^E\d{10};B;(\d+),2,21,75;\1,1,22,1$/);
    const ack=Number(wire.match(/;B;(\d+),/)[1]);
    await page.evaluate(({ack,ports})=>window.listeners['devices/SANDWITCH001/state']({seq:2,ts:Date.now(),ports,ack,result:1}),{ack,ports});
    await page.getByText('Oczekuje na zapis',{exact:true}).waitFor({state:'detached'});
    await page.getByRole('button',{name:'Zamknij panel'}).click();
    await page.getByRole('button',{name:'Połącz'}).waitFor();
    await page.route('https://www.gstatic.com/firebasejs/**', route => route.abort());
    await page.reload();
    await page.locator('#password').fill('fixture');
    await page.getByRole('button',{name:'Połącz'}).click();
    await page.getByText('Nie udało się załadować Firebase.',{exact:false}).waitFor();
  } finally { await browser.close(); }
  console.log('Firebase panel: login, tiles, colors, batch settings and acknowledgement OK');
})().catch(error=>{console.error(error);process.exitCode=1;});
