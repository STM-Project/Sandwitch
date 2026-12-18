const {chromium}=require('playwright'), assert=require('node:assert/strict'),fs=require('fs')
;(async()=>{
 const b=await chromium.launch({executablePath:'/usr/bin/chromium',args:['--no-sandbox']})
 try{
 const p=await b.newPage({ignoreHTTPSErrors:!!process.env.TEST_PROXY}), packets=[]
 const html=fs.readFileSync(__dirname+'/ir_ac.html','utf8')
 if(process.argv[2]){
   const fw=fs.readFileSync(process.argv[2])
   const match=[...fw.toString('latin1').matchAll(/Content-Encoding: gzip\r\nContent-Length: (\d+)\r\nConnection: close\r\n\r\n/g)]
   assert(match.some(m=>{
     const start=m.index+m[0].length
     return require('node:zlib').gunzipSync(fw.subarray(start,start+Number(m[1]))).equals(Buffer.from(html))
   }))
 }
 p.on('pageerror',console.error)
 p.on('console',m=>console.log(m.text()))
 await p.route('http://device/**',r=>{
 const path=new URL(r.request().url()).pathname
 if(path==='/ir')return r.fulfill({contentType:'text/html;charset=utf-8',body:'<body><script>'+fs.readFileSync(__dirname+'/ir_ui.js','utf8')+'</script>'})
 if(path.endsWith('/klima'))return r.fulfill({contentType:'text/html;charset=utf-8',body:html})
 if(path.endsWith('/ports'))return r.fulfill({body:'1,1,4143'})
 if(path.startsWith('/ir/echo/')){
   const offset=parseInt(path.slice(-4),16)
   const rx=[...durations]
   rx[2]+=5000
   return r.fulfill({body:rx.length+','+rx.slice(offset,offset+160).map(t=>t.toString(16).padStart(4,'0')).join('')})
 }
 packets.push(path.slice(7))
 return r.fulfill({body:'OK'})
 })
 const pkg=__dirname+'/ac/generators.json'
 if(!process.env.LIVE)await p.route(/raw.githubusercontent/,r=>r.fulfill({path:pkg,headers:{'Access-Control-Allow-Origin':'*'}}))
 await p.goto('http://device/ir/klima')
 await p.waitForFunction(()=>!document.querySelector('#file').disabled)
 console.log(await p.textContent('#info'))
 assert.equal(await p.locator('#brand option').count(),78)
 await p.selectOption('#brand','Hitachi')
 await p.selectOption('#proto',{label:'HITACHI_AC424'})
 const durations=(await p.inputValue('#raw')).split(' ').map(Number)
 assert.equal(durations.length,853)
 await p.click('#send')
 await p.waitForSelector('#send:enabled',{timeout:5000})
 assert.equal(packets.length,12)
 assert.deepEqual(packets.slice(0,-1).flatMap(s=>s.slice(16).match(/..../g).map(x=>parseInt(x,16))),durations)
 assert.equal(packets.at(-1).slice(8),'035594700')
 await p.route(/raw.githubusercontent/,r=>r.abort())
 await p.reload()
 await p.setInputFiles('#file',pkg)
 await p.waitForSelector('#panel',{timeout:3000})
 await p.selectOption('#brand','Hitachi')
 await p.selectOption('#proto',{label:'HITACHI_AC424'})
 await p.click('#scope')
 await p.waitForSelector('#times',{state:'attached',timeout:3000})
 assert.equal((await p.textContent('#times')).split('\n').length,853)
 await p.click('#paste')
 await p.fill('#inputRaw','500 500')
 await p.click('#displayRaw')
 assert.ok(await p.textContent('#errorRaw'))
 await p.fill('#inputRaw',durations.join(' '))
 await p.click('#displayRaw')
 assert.equal((await p.textContent('#times')).split('\n').length,853)
 await p.click('#loop',{timeout:5000})
 await p.waitForFunction(()=>document.querySelector('#test').textContent.includes('RX 853'),null,{timeout:4000})
 assert.ok(packets.at(-1).endsWith('0x'))
 assert.match(await p.textContent('#test'),/852 zgodnych/)
 assert.ok(await p.$eval('#wave',c=>{
   const a=c.getContext('2d').getImageData(0,0,c.width,c.height).data
   return a.some((v,i)=>!(i%4)&&v===255&&a[i+1]===181&&a[i+2]===97)
 }))
 for(const [button,state,op] of [['onFlash','ON','n'],['offFlash','OFF','f']]){
   const before=packets.length
   p.once('dialog',d=>d.dismiss())
   await p.click('#'+button)
   assert.equal(packets.length,before)
   p.once('dialog',d=>{assert.ok(d.message().includes('Port 21 IR1 AC · IR '+state));return d.accept()})
   await p.click('#'+button)
   await p.waitForFunction(state=>document.querySelector('#message').textContent.endsWith('IR '+state),state,{timeout:5000})
   assert.match(await p.textContent('#message'),/Zapisano i sprawdzono FLASH/)
   assert.equal(packets.at(-1).slice(8),'035594700'+op)
 }
 console.log('OK')
 }finally{await b.close()}
})()
