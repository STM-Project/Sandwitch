const {chromium}=require('playwright'),assert=require('node:assert/strict');
(async()=>{
 const b=await chromium.launch({executablePath:'/usr/bin/chromium',args:['--no-sandbox']});
 try{
 const p=await b.newPage();
 const errors=[];
 p.on('pageerror',e=>errors.push(e.message));
 const data=[9000,4500,...Array(32).fill([560,1690]).flat(),560];
 const raw=data.map(v=>v.toString(16).padStart(4,'0')).join('');
 let sends=0;
 await p.route('http://device/**',async route=>{
 const req=route.request(),path=new URL(req.url()).pathname;
 if(path==='/ir')return route.fulfill({contentType:'text/html',body:'<body><script src="/ir-1.js"></script></body>'});
 if(path==='/ir-1.js')return route.fulfill({contentType:'application/javascript',path:'IR/ir_ui.js'});
 if(!path.startsWith('/ir/'))return route.abort();
 assert.equal(req.headers()['x-ir'],'1');
 const id=Number(path.slice(5))+1;
 let body='-';
 if(path==='/ir/start')body='0,1';
 else if(path.startsWith('/ir/t')){assert.equal(path,'/ir/t038'+raw);body='5,3000';sends++}
 else if(id<=5||sends===1)body=id+','+id*500+','+raw;
 return route.fulfill({body});
 });
 await p.goto('http://device/ir');
 p.setDefaultTimeout(7500);
 await p.waitForSelector('#rows section:nth-child(5)');
 assert.match(await p.innerText('#info'),/NEC/);
 await p.click('#pause');await p.click('#plus');
 assert.ok(await p.$eval('#pan',n=>Number(n.max)>0));
 await p.click('#save');await p.click('#load');
 assert.equal(await p.locator('#library option').count(),1);
 await p.click('#loop');await p.waitForFunction(()=>document.querySelector('#test').textContent.includes('zgodne'));
 const d=p.waitForEvent('download');await p.click('#csv');
 const text=require('fs').readFileSync(await (await d).path(),'utf8');
 assert.match(text,/1,0,0,9000,0,9000/);
 await p.click('#loop');await p.waitForFunction(()=>document.querySelector('#test').textContent.includes('Brak'));
 assert.deepEqual(errors,[]); console.log('Chromium OK');
 } finally{await b.close()}
})()
