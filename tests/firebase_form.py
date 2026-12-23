"""Verify Firebase setup is saved through the local HTTP form."""
import ast
import re
import subprocess
from pathlib import Path

source = Path('Inc/firebase_web.inc').read_text().split('static int firebaseField')[0]
html = ''.join(ast.literal_eval(s) for s in re.findall(r'"(?:[^"\\]|\\.)*"', source))
subprocess.run(['node', '-e', r'''
const {chromium}=require('playwright');
const assert=require('node:assert/strict');
(async()=>{
 const browser=await chromium.launch({executablePath:'/usr/bin/chromium',args:['--no-sandbox']});
 try{
  const page=await browser.newPage();
  const html=require('fs').readFileSync(0,'utf8');
  let saved=false;
  await page.route('http://device/**',async route=>{
   const request=route.request();
   if(request.url()==='http://device/firebase')return route.fulfill({contentType:'text/html',body:html});
   if(request.url().endsWith('/set')){
    assert.equal(request.headers()['x-firebase'],'test.firebaseio.com,SANDWITCH001,example-key,device@example.com,fixture,8.8.8.8,1,3');
    saved=true;
   }
   return route.fulfill({json:['test.firebaseio.com','SANDWITCH001','example-key','device@example.com','8.8.8.8',1,3,'OK',0,0]});
  });
  await page.goto('http://device/firebase');
  await page.waitForFunction(()=>!document.getElementById('fields').disabled);
  await page.locator('#host').fill('https://test.firebaseio.com/');
  await page.locator('#password').fill('fixture');
  await page.getByRole('button',{name:'Zapisz'}).click();
  await page.getByText('Zapisano',{exact:false}).waitFor();
  assert(saved);
  assert.equal(await page.locator('#password').inputValue(),'');
 }finally{await browser.close();}
 console.log('Firebase HTTP configuration saved; password is not returned');
})().catch(error=>{console.error(error);process.exitCode=1;});
'''], input=html, text=True, check=True)
