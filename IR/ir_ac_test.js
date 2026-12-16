const {chromium}=require('playwright'), assert=require('node:assert/strict'),fs=require('fs')
;(async()=>{
 const b=await chromium.launch({executablePath:'/usr/bin/chromium',args:['--no-sandbox']})
 try{
 const p=await b.newPage({ignoreHTTPSErrors:!!process.env.TEST_PROXY}), packets=[]
 const html=fs.readFileSync(__dirname+'/ir_ac.html','utf8')
 if(process.argv[2])assert(fs.readFileSync(process.argv[2]).includes(Buffer.from(html)))
 p.on('pageerror',console.error)
 p.on('console',m=>console.log(m.text()))
 await p.route('http://device/**',r=>{
 const path=new URL(r.request().url()).pathname
 if(path.endsWith('/klima'))return r.fulfill({contentType:'text/html;charset=utf-8',body:html})
 if(path.endsWith('/ports'))return r.fulfill({body:'1,1,4143'})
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
 console.log('OK')
 }finally{await b.close()}
})()
