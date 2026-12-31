// node tests/gzip.js path/to/fw.bin [old-uncompressed-firmware.bin]
const fs=require('node:fs'),zlib=require('node:zlib'),http=require('node:http')
const assert=require('node:assert/strict'),{chromium}=require('playwright')
const fw=fs.readFileSync(process.argv[2])
const old=process.argv[3] && fs.readFileSync(process.argv[3])
const assets=new Map(), transmittedBytes=new Set()
for(const m of fw.toString('latin1').matchAll(/Content-Encoding: gzip\r\nContent-Length: (\d+)\r\nConnection: close\r\n\r\n/g)){
 const start=fw.lastIndexOf('HTTP/1.0 200 OK',m.index)
 const pos=m.index+m[0].length,end=pos+Number(m[1])
 const gz=fw.subarray(pos,end),body=zlib.gunzipSync(gz)
 for(const byte of gz)transmittedBytes.add(byte)
 if(body.includes("<title>Ekrany LCD"))assert(body.equals(fs.readFileSync(__dirname+"/../tools/favorites.html")))
 if(old)assert(old.includes(body))
 const name=body.includes("async function initMap")?"/obraz":body.includes("Wgrywanie Obrazu")?"/load":body.includes('<title>Ekrany LCD')?'/lcd':body.includes('<title>Analizator IR')?'/ir':body.includes('<title>Klimatyzacja IR')?'/ir/klima':
   body.includes('<title>Firebase')?'/firebase':body.includes('<title>Modbus TCP')?'/modbus':
   body.includes("getElementById('plots')")?'/charts.js':'/ui.js'
 assets.set(name,{response:fw.subarray(start,end),body})
}
assert.equal(assets.size,9)
assert.equal(transmittedBytes.size,256)
;(async()=>{
 const b=await chromium.launch({executablePath:'/usr/bin/chromium',args:['--no-sandbox']})
 let chunk=1480
 const server=http.createServer((req,res)=>{
   const a=assets.get(req.url)
   if(!a){res.end('test');return}
   const sock=req.socket
   for(let i=0;i<a.response.length;i+=chunk)sock.write(a.response.subarray(i,i+chunk))
   sock.end()
 })
 try{
   await new Promise(resolve=>server.listen(0,'127.0.0.1',resolve))
   const url='http://127.0.0.1:'+server.address().port
   const p=await b.newPage()
   p.setDefaultTimeout(5000)
   await p.goto(url)
   for(chunk of [1480,2400]){
     for(const [name,a] of assets){
       const bytes=await p.evaluate(async path=>{
         const r=await fetch(path,{cache:'no-store'})
         return [...new Uint8Array(await r.arrayBuffer())]
       },name)
       assert(Buffer.from(bytes).equals(a.body),name)
     }
   }
   const map=await b.newPage()
   map.setDefaultTimeout(5000)
   await map.route('**/mapdata',r=>r.fulfill({json:{width:320,height:240,points:[[15,25],[0,0]],
     png:'iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAQAAAC1HAwCAAAAC0lEQVR42mNk+A8AAQUBAScY42YAAAAASUVORK5CYII='}}))
   await map.route('**/SensLora.txt_*',r=>r.fulfill({body:'+21.01+22.00'}))
   await map.goto(url+'/obraz')
   await map.waitForFunction(()=>document.querySelector('#tu_xxx1')?.textContent.includes('+21.0 °C'))
   assert.equal(await map.locator('#mapImage').evaluate(e=>e.width===320 && e.height===240 && e.naturalWidth===1),true)
   await map.mouse.click(220,180)
   await map.waitForSelector('#tu_xxx2')
   await map.close()
   const lcd=await b.newPage()
   lcd.setDefaultTimeout(4000)
   let saved
   await lcd.route('**/lcd?*',r=>{
     const query=r.request().url().split('?')[1]
     assert.equal(r.request().headers()['x-ir'],'1')
     if(query.startsWith('save='))saved=query
     return r.fulfill({body:query==='data'?'9 0 0\n'+[0,1,1,2,2].map(n=>n+' 0'.repeat(14)+'\n').join('')+'0 Puste\n28 P28 PK': 'OK'})
   })
   await lcd.goto(url+'/lcd')
   await lcd.waitForSelector('#cells select')
   assert.equal(await lcd.locator('#cells select').count(),6)
   assert.equal(await lcd.locator('#layout option').count(),1)
   await lcd.selectOption('#screenNo',{label:'5'})
   await lcd.selectOption('#layout',{index:1})
   assert.equal(await lcd.locator('#cells select').count(),8)
   await lcd.selectOption('#layout',{index:0})
   assert.equal(await lcd.locator('#cells select').count(),4)
   await lcd.selectOption('#layout',{index:2})
   assert.equal(await lcd.locator('#cells select').count(),14)
   await lcd.selectOption('#boot',{label:'4'})
   await lcd.locator('#cells select').last().selectOption('28')
   await lcd.click('#save')
   await lcd.waitForSelector('text=Zapisano')
   assert.equal(saved,'save=9,4,3,3'+',0'.repeat(13)+',28')
   await lcd.close()
   console.log('LCD browser profile selection and save OK')
   const compactForms=await b.newPage()
   await compactForms.goto(url)
   await compactForms.setContent(`<link rel=icon><form>
     <script type=text/plain class=cfg>timer,13,133,00:00:00,07:30:01,--:--:--,--:--:--,08:15:02,--:--:--,--:--:--,--:--:--</script>
     <script type=text/plain class=cfg>thermostat,7,24,+025 ,+002 ,01:03
130,2,130,5</script>
     <i id=cfgEnd></i></form>`)
   await compactForms.addScriptTag({content:assets.get('/ui.js').body.toString('latin1')})
   await compactForms.waitForSelector('[name=n_s_Term_prog_007]')
   const outputSettings=await compactForms.locator('form').evaluate(form=>Object.fromEntries(new FormData(form)))
   assert.equal(outputSettings.n_s_Tim_godzON1_013,'00:00:00')
   assert.equal(outputSettings.n_s_Tim_godzON2_013,'07:30:01')
   assert.equal(outputSettings.n_s_Tim_godzON3_013,'--:--:--')
   assert.equal(outputSettings.n_s_Tim_godzOF1_013,'08:15:02')
   assert.equal(outputSettings.n_s_Tim_akt1_013,'on')
   assert.equal(outputSettings.n_s_Tim_akt2_013,undefined)
   assert.equal(outputSettings.n_s_Tim_akt3_013,'on')
   assert.equal(outputSettings.n_s_Tim_akt8_013,'tak')
   assert.equal(outputSettings.n_s_Term_seltempwilg_007,'W02')
   assert.equal(outputSettings.n_s_Term_prog_007,'+025 ')
   assert.equal(outputSettings.n_s_Term_hist_007,'+002 ')
   assert.equal(outputSettings.n_s_Term_czas_reak_007,'01:03')
   assert.equal(await compactForms.textContent('#n_s_Term_nr_wy_007'),'24')
   console.log('Compact timer and thermostat forms OK')
   await compactForms.close()
   for(const recording of [0,1]){
     const panel=await b.newPage()
     panel.setDefaultTimeout(4000)
     await panel.goto(url+'/3main')
     await panel.setContent(`<link rel=icon><i id=tu_zgr></i><i id=tu_gsm></i><script id=ports type=text/plain data-page=15 data-recording=${recording} data-refresh=1000>5,9,-1,-1,-1,4,4,-1,-1,-1,-1,0,5445,,,,,,
7,4,-1,0,0,6,-1,-1,-1,-1,-1,0,5745,,,,,,
21,1,10,-1,-1,-1,-1,-1,-1,0,0,0,4952,,,,,,</script>`)
     await panel.addScriptTag({content:assets.get('/ui.js').body.toString('latin1')})
     assert.equal(await panel.locator('[name=n_GPIO_val_005]').isDisabled(),!!recording)
     assert.equal(await panel.locator('[name=n_GPIO_val_007] option[value="02"]').evaluate(o=>o.disabled),!!recording)
     if(!recording)await panel.selectOption('[name=n_GPIO_val_005]','03')
     await panel.selectOption('[name=n_GPIO_val_021]','08')
     const target=url+'/lpc.cgi/'+(recording?'':'n_GPIO_val_005=03&')+'n_GPIO_val_021=08&n_109_zapisz='
     await panel.getByText('Zapisz Tryb',{exact:true}).click()
     await panel.waitForURL(target)
     await panel.close()
   }
   for(const page of [6,15]){
     const panel=await b.newPage()
     panel.setDefaultTimeout(4000)
     await panel.goto(url)
     let state=0
     await panel.route('**/TME.txt',r=>{
       const t=Buffer.alloc(464,48)
       t[25]=48+state
       t[35]=48+(state^1)
       return r.fulfill({body:t})
     })
     await panel.setContent(`<link rel=icon><i id=tu_zgr></i><i id=tu_gsm></i><script id=ports type=text/plain data-page=${page} data-refresh=80>28,0,0,-1,-1,-1,-1,-1,-1,-1,-1,0,504b,4f4e,4f4646,,,
21,8,10,-1,-1,-1,-1,-1,-1,0,0,0,4952,4f4e,4f4646,,,</script>`)
     await panel.addScriptTag({content:assets.get('/ui.js').body.toString('latin1')})
     for(state of [0,1,2,3]){
       await panel.waitForFunction(on=>{
         const buttons=[...document.querySelectorAll('button.c')]
         return buttons.length===2 && buttons.every((el,i)=>
           el.textContent===((on^i)?'ON':'OFF') &&
           getComputedStyle(el).color===((on^i)?'rgb(255, 255, 255)':'rgb(0, 0, 0)'))
       },state&1)
     }
     // No polling after a click. Check the actual command reply separately.
     await panel.unroute('**/TME.txt')
     await panel.route('**/TME.txt',r=>r.abort())
     const cdp=await panel.context().newCDPSession(panel)
     await cdp.send('Emulation.setAutoDarkModeOverride',{enabled:true})
     await panel.emulateMedia({colorScheme:'dark'})
     await panel.addStyleTag({content:'button.c{color:red!important;-webkit-text-fill-color:red!important}'})
     for(const [index,path,on] of [[0,'001',false],[1,'011',true]]){
       await panel.route('**/mobile/pk'+path,r=>r.fulfill({body:on?'<font color="#fff">ON</font>':'<font color="#000">OFF</font>'}))
       const button=panel.locator('button.c').nth(index)
       await button.click()
       await panel.waitForFunction(([i,pressed])=>document.querySelectorAll('button.c')[i].getAttribute('aria-pressed')===String(pressed),[index,on])
       const color=on?'rgb(255, 255, 255)':'rgb(0, 0, 0)'
       assert.deepEqual(await button.evaluate(el=>[getComputedStyle(el).color,getComputedStyle(el).webkitTextFillColor]),[color,color])
       const {PNG}=require('pngjs')
       const {data}=PNG.sync.read(await button.screenshot())
       const level=on?255:0
       let pixels=0
       for(let i=0;i<data.length;i+=4)
         if(data[i]===level && data[i+1]===level && data[i+2]===level)pixels++
       assert(pixels>5,'Missing '+color+' pixels on page '+page+' count '+pixels)
     }
     await panel.close()
   }
   const pwmPanel=await b.newPage()
   pwmPanel.setDefaultTimeout(4000)
   await pwmPanel.goto(url)
   let duty='004'
   await pwmPanel.route('**/TME.txt',r=>r.fulfill({body:'0'.repeat(844)+'|PWM:001,002,'+duty}))
   await pwmPanel.setContent('<link rel=icon><i id=tu_zgr></i><i id=tu_gsm></i><script id=ports type=text/plain data-page=6 data-refresh=80>23,1,-1,-1,-1,-1,-1,-1,-1,-1,2,17,50574d</script>')
   await pwmPanel.addScriptTag({content:assets.get('/ui.js').body.toString('latin1')})
   for(duty of ['004','075','100','000']){
     await pwmPanel.waitForFunction(value=>
       document.querySelector('input[type=range]')?.value===value &&
       document.querySelector('.pwm-value')?.textContent===value,String(Number(duty)))
   }
   await pwmPanel.close()
   console.log('Relay/IR button colors OK')
   const logic=await b.newPage()
   const gates=[8,8,8,8,4,4,2].map(n=>'G,1,1,1'+',1,1'.repeat(n))
   await logic.setContent('<link rel=icon><form action="http://logic.test/lpc.cgi/A117" style="margin-top:97px"><script class=cfg type=text/plain>logic,4\n0,4,57656a73636965\n20,0,506f7274203231\n24,0,506f7274203235204f4332\n'+gates.join('\n')+'</script><i id=cfgEnd></i></form>')
   await logic.addScriptTag({content:assets.get('/ui.js').body.toString('latin1')})
   await logic.waitForSelector('[name=n_s_SW8d]')
   for(const width of [1903,1366,800]){
     await logic.setViewportSize({width,height:930})
     await logic.evaluate(()=>new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(r))))
     assert(await logic.evaluate(()=>{
       const board=document.querySelector('#logicBoard')
       const fields=[...board.querySelectorAll('select,button')]
       const boxes=fields.map(e=>e.getBoundingClientRect())
       const canvas=board.querySelector('canvas').getBoundingClientRect()
       return fields.length===93 && fields.every(e=>e.form) &&
         document.documentElement.scrollWidth<=innerWidth &&
         boxes.every((a,i)=>a.left>=canvas.left && a.right<=canvas.right &&
           a.top>=canvas.top && a.bottom<=canvas.bottom &&
           boxes.slice(i+1).every(b=>a.right<=b.left || b.right<=a.left ||
             a.top>=b.bottom || b.top>=a.bottom))
     }), 'Logic controls overlap at '+width)
   }
   assert.equal(await logic.locator("#logicResult").innerText(),"Port 25 OC2")
   await logic.route("http://logic.test/**",r=>r.fulfill({body:"ok"}))
   const [req]=await Promise.all([logic.waitForRequest("http://logic.test/**"),logic.locator("[name=n_109_zapisz]").click()])
   assert.equal(new URL(req.url()).searchParams.get("n_s_LG"),"040"+"01".repeat(91))
   await logic.close()
   const packed=fs.readFileSync(__dirname+'/../Inc/packed_html.inc','ascii')
   const pairs=Buffer.alloc(256)
   for(const [,i,a,c] of packed.matchAll(/\[(\d+)\] = \{(\d+),(\d+)\}/g)){pairs[2*i]=+a;pairs[2*i+1]=+c}
   const rotation=Buffer.from([...packed.split('packed_HttpRotSettings[] =')[1].split(';')[0].matchAll(/\\x(..)/g)].map(m=>parseInt(m[1],16)))
   assert(pairs.length===256 && rotation.length && fw.includes(rotation) && fw.includes(pairs))
   const expand=c=>c<128?String.fromCharCode(c):expand(pairs[2*c-256])+expand(pairs[2*c-255])
   const settings=Array.from(rotation,expand).join('')
   await p.setContent(`<link rel=icon><form><script class=cfg type=text/plain>rotation\n21,11,8,1,4952,3</script>${settings}<i id=cfgEnd></i>`)
   await p.addScriptTag({content:assets.get('/ui.js').body.toString('latin1')})
   const next=p.getByRole('button',{name:'Nowy widok'})
   await next.waitFor()
   const tile=p.locator('#rotationClassic.corner-radius')
   assert.equal(await tile.locator('[name=n_109_zapisz]').count(),1)
   assert.equal(await tile.locator('header button[type=button]').count(),1)
   const data=()=>p.evaluate(()=>[...new FormData(document.querySelector('form'))])
   await p.selectOption('[name=n_s_Rot_dob_001]','03')
   await p.locator('label[for=wr_checkboxS002_011]').click()
   const before=await data()
   assert.equal(Object.fromEntries(before).n_s_Rplan_001,'0'.repeat(30)+'003000000')
   assert.equal(before.at(-1)[0],'n_109_zapisz')
   await next.click()
   assert.equal(await tile.count(),0)
   assert.deepEqual(await data(),before)
   await p.uncheck('[name=n_s_Rot_akt001_011]')
   const after=await data()
   assert.equal(Object.fromEntries(after).n_s_Rplan_001,'0'.repeat(30)+'002000000')
   await p.getByRole('button',{name:'Widok klasyczny'}).click()
   assert.deepEqual(await data(),after)
   assert(await tile.isVisible())
   assert.equal(await p.locator('[name=n_109_zapisz]').count(),1)
   console.log('Rotation switch OK')
   await p.goto(url)
   const sms=await b.newPage({viewport:{width:1903,height:930}})
   const users=Array.from({length:8},(_,i)=>'0,0,0,'+Buffer.from('+4800000000'+i).toString('hex'))
   const ports=Array.from({length:18},(_,i)=>(i<14?i+1:i+3)+':'+i+':4')
   await sms.setContent(`<!DOCTYPE html><link rel=icon><form><style id=loading-form></style><script type=text/plain id=notifications>S,01:01,${ports.join(',')}\n${users.join('\n')}</script><button name=n_109_zapisz>Zapisz</button></form>`)
   await sms.addScriptTag({content:assets.get('/ui.js').body.toString('latin1')})
   const offsets=await sms.evaluate(()=>{
     const [a,b]=document.querySelectorAll('.notificationRows table')
     const y=e=>{const r=e.getBoundingClientRect();return r.top+r.height/2}
     return Array.from({length:8},(_,i)=>{
       const phone=a.rows[i+2].querySelector('input')
       phone.value='+4812345678'+i
       const data=new FormData(phone.form)
       if(data.get('n_s_nrtel'+(i+1)+'_001')!==phone.value || !phone.checkValidity())throw Error('phone')
       return y(phone)-y(b.rows[i+2].querySelector('label'))
     })
   })
   assert(offsets.every(d=>Math.abs(d)<=1),JSON.stringify(offsets))
   await sms.close()
   const sender=['192.0.2.1','sender@example.org','','465','SMTPS Haslo 535','smtp.poczta.onet.pl']
   const fields=sender.map(v=>Buffer.from(v).toString('hex')).join(',')
   await p.setContent(`<!DOCTYPE html><link rel=icon><form><style id=loading-form></style>
      <script type=text/plain id=notifications>E,10:30,${ports.join(",")}
${'0,0,0,\n'.repeat(8)}1,${fields}</script><i id=cfgEnd></i></form>`)
   await p.addScriptTag({content:assets.get('/ui.js').body.toString('latin1')})
   await p.setViewportSize({width:1903,height:930})
   const emailOffsets=await p.evaluate(()=>{
     const [a,b]=document.querySelectorAll('.notificationRows table')
     const y=e=>{const r=e.getBoundingClientRect();return r.top+r.height/2}
     return Array.from({length:8},(_,i)=>{
       const row=a.rows[i+2],other=b.rows[i+2]
       if(row.querySelector('span').textContent!==other.cells[0].textContent)throw Error('row number')
       const center=y(row.querySelector('input'))
       return Math.max(...[row.querySelector('label'),...other.querySelectorAll('label')].map(e=>Math.abs(center-y(e))))
     })
   })
   console.log('Email row offsets',emailOffsets)
   assert(emailOffsets.every(d=>d===0))
   const host=p.locator('[name=n_s_email_host_001]')
   assert.equal(await host.inputValue(),sender[5])
   assert.equal(await p.inputValue('[name=n_s_email_tryb_001]'),'0')
   assert.equal(await p.textContent('a[href="lpc.cgi/testemail"]'),'Wyslij test SMTPS')
   assert((await p.textContent('body')).includes(sender[4]))
   assert.equal(await p.inputValue('[name=n_s_email_has_001]'),'')
   for(const [name,valid] of [['',false],['smtp..test',false],['poczta.interia.pl',true],['smtp-a.example',true]]){
     await host.fill(name)
     assert.equal(await host.evaluate(e=>e.checkValidity()),valid,name)
   }
   await p.fill('[name=n_s_email_port_001]','25')
   await host.fill('')
   assert(await host.evaluate(e=>e.checkValidity()))
   console.log('SMTP form OK')
   await p.route(/raw\.githubusercontent\.com/,r=>r.fulfill({path:'IR/ac/generators.json',headers:{'Access-Control-Allow-Origin':'*'}}))
   await p.route('**/ir/ports',r=>r.fulfill({body:'1,1,4143'}))
   await p.goto(url+'/ir/klima')
   await p.waitForSelector('#scope')
   await p.click('#scope')
   await p.waitForSelector('#wave')
   assert(await p.textContent('#times'))
   console.log('Gzip browser and binary round trips OK')
 }finally{server.close();await b.close()}
})()
