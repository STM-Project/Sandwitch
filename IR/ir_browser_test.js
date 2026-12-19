const {chromium}=require('playwright'),assert=require('node:assert/strict');
(async()=>{
 const b=await chromium.launch({executablePath:'/usr/bin/chromium',args:['--no-sandbox']});
 try{
 const p=await b.newPage();
 const errors=[];
 p.on('pageerror',e=>errors.push(e.message));
 const data=[9000,4500,...Array(32).fill([560,1690]).flat(),560];
 const raw=data.map(v=>v.toString(16).padStart(4,'0')).join('');
 const fs=require('node:fs');
 const js=fs.readFileSync('IR/ir_ui.js','utf8');
 const html=process.argv[2]?fs.readFileSync(process.argv[2],'utf8'):'<body><script>'+js+'</script></body>';
 assert.ok(html.includes(js));
 let sends=0,ports='0,73,5456,53616c6f6e,4c4544';
 const paths=[];
 await p.route('http://device/**',async route=>{
 const req=route.request(),path=new URL(req.url()).pathname;
 paths.push(path);
 if(path==='/ir')return route.fulfill({contentType:'text/html; charset=utf-8',body:html});
 if(!path.startsWith('/ir/'))return route.abort();
 assert.equal(req.headers()['x-ir'],'1');
 const id=Number(path.slice(5))+1;
 let body='-';
 if(path==='/ir/start'||path==='/ir/ports')body=ports;
 else if(path.startsWith('/ir/ac/')){
   if(path.endsWith('x')){assert.equal(path.slice(15),'004394700x');sends++}
   else assert.equal(path.slice(15),'00000000'+raw)
   body='OK'
 }
 else if(path.startsWith('/ir/echo/'))body=sends===1?'67,'+raw:'0,';
 else if(id<=5||sends===1)body=id+','+id*500+','+raw;
 return route.fulfill({body});
 });
 await p.goto('http://device/ir');
 p.setDefaultTimeout(7500);
 await p.waitForSelector('#wave');
 await p.waitForTimeout(800);
 assert.deepEqual(paths,['/ir']);
 await p.waitForFunction(()=>document.querySelector('#port').options.length===3);
 assert.deepEqual(paths,['/ir','/ir/ports']);
 assert.deepEqual(await p.locator('#port option').allTextContents(),['Port 21 IR1 TV','Port 24 IR4 Salon','Port 27 IR7 LED']);
 await p.selectOption('#port','6');
 ports='0,0';
 await p.click('#ports');
 await p.waitForFunction(()=>document.querySelector('#port').options.length===0);
 for(const id of ['port','send','loop'])assert.ok(await p.isDisabled('#'+id));
 ports='0,1,';
 await p.click('#ports');
 await p.waitForFunction(()=>document.querySelector('#port').options.length===1);
 assert.equal(await p.inputValue('#port'),'0');
 assert.equal(await p.locator("#port option").innerText(),"Port 21 IR1");
 await p.click('#pause');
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
 const vectors=fs.readFileSync('IR/Samsung32.txt','utf8').trim().split('\n\n').slice(1);
 assert.equal(vectors.length,15);
 for(const [index,vector] of vectors.entries()){
   await p.selectOption('#samsung',{index});
   await p.click('#tvLoad');
   assert.match(await p.innerText('#info'),/Samsung/);
   assert.equal(await p.inputValue('#freq'),'38');
   const times=(await p.textContent('#times')).split('\n').map(line=>line.trim().split(/\s+/)[2]);
   assert.equal(times.join(' '),vector.split('\n')[1]);
 }
 ports='5,1,';
 await p.click('#pause');
 await p.waitForTimeout(500);
 assert.match(await p.innerText('#info'),/Oczekiwanie/);
 for(const id of ['times','bits','measure','test','frameNote'])assert.equal(await p.textContent('#'+id),'');
 assert.ok(await p.isDisabled('#send'));
 assert.equal(await p.locator('#rows section').count(),5);
 assert.equal(await p.locator('#library option').count(),1);
 await p.click('#pause');
 ports='0,1,';
 await p.click('#pause');
 await p.waitForFunction(()=>document.querySelector('#info').textContent.includes('NEC'));
 assert.deepEqual(errors,[]); console.log('Chromium OK');
 } finally{await b.close()}
})()
