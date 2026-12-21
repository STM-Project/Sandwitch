"""Google settings remain usable after a lost initial Wi-Fi data request."""
import ast
import re
import subprocess
from pathlib import Path

source = Path('Inc/google_web.inc').read_text().split('_Static_assert')[0]
html = ''.join(ast.literal_eval(s) for s in re.findall(r'"(?:[^"\\]|\\.)*"', source))
subprocess.run(['node', '-e', "const {chromium}=require('playwright');\n(async()=>{\nconst browser=await chromium.launch({headless:true,executablePath:'/usr/bin/chromium',args:['--no-sandbox']});\nconst page=await browser.newPage();\npage.setDefaultTimeout(10000);\nconst html=require('fs').readFileSync(0,'utf8');\nlet count=0,saved=false;\npage.on('pageerror',e=>{throw e});\nawait page.route('http://device/**',async route=>{\n const req=route.request();\n if(req.url()==='http://device/google')return route.fulfill({contentType:'text/html',body:html});\n if(++count===1)return route.abort();\n if(req.url().includes('/set')){saved=true;if(!req.headers()['x-google'])throw Error('Missing configuration');}\n return route.fulfill({contentType:'application/json',body:JSON.stringify(['deploy','device','8.8.8.8',60,28,0,'OFF',0,0,-1])});\n});\nawait page.goto('http://device/google');\nawait page.waitForFunction(()=>!document.getElementById('fields').disabled);\nawait page.locator('#deviceG').fill('newdevice');\nawait page.locator('#formG button').click();\nawait page.getByText('Zapisano',{exact:true}).waitFor();\nif(!saved||count<3)throw Error('retry/save failed');\nawait browser.close();\nconsole.log('Google form retries failed Wi-Fi read, enables fields and saves with header OK');\n})().catch(e=>{console.error(e);process.exit(1)});\n"], input=html, text=True, check=True)
