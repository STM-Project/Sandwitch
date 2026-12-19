"""Check the real short HTTP response, flash layout and physical port order."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).resolve().parents[1]
src=(root/'Src/http.c').read_text('latin1')
code=r'''
#include <stdio.h>
#include <stdint.h>
#include <assert.h>
#include <string.h>
struct { struct { unsigned char eth[8]; } s_Lan[1]; uint32_t portProfile; } Const;
unsigned TabPort[33],writes,reset,fail;
unsigned char flashImage[sizeof Const];
#define _AdrFlashToRAM flashImage
void rotationReset(void){reset++;}
void Flash_in_progr_char_na_32(unsigned char *dst,unsigned char *p,unsigned n){
 assert(n==sizeof Const);writes++;
 if(!fail) for(unsigned i=0;i<n;i++)dst[i^3]=p[i];
}
#include "port_profile.h"
''' + src[src.index('char *microRequest('):src.index('int WhichPageForGET(')] + r'''
int main(void){
 char b[820];
 for(int i=0;i<33;i++)TabPort[i]=i+1;
 Const.portProfile=0xffffffff;
 assert(!microMode());
 assert(strstr(microRequest("GET /micro HTTP/1.1",b,0),"value=0 checked"));
 assert(strlen(b)<819 && strstr(b,"</form>"));puts(strstr(b,"<!doctype"));
 assert(strstr(microRequest("GET /micro?m=1 HTTP/1.1",b,0),"400"));
 assert(strstr(microRequest("GET /micro?m=12 HTTP/1.1",b,1),"400"));
 assert(!writes);
 for(int i=0;i<2;i++)assert(strstr(microRequest("GET /micro?m=1 HTTP/1.1",b,1),"200"));
 assert(writes==1 && reset==1);
 memset(&Const,0,sizeof Const);
 for(unsigned i=0;i<sizeof Const;i++)((unsigned char*)&Const)[i]=flashImage[i^3];
 assert(microMode());
 assert(strstr(microRequest("GET /micro HTTP/1.1",b,0),"value=1 checked"));
 puts(strstr(b,"<!doctype"));
 unsigned list[]={5,6,7,8,9,10,28,21,22,23,24,25},count=0;
 for(unsigned i=0;i<33;i++){
   count+=panelVisible(i+1);
   assert(panelPort(i)==(i<12?list[i]:0));
   if(i<12)assert(panelVisible(list[i]));
 }
 assert(count==12 && panelVisible(25) && !panelVisible(33));
 fail=1;assert(strstr(microRequest("GET /micro?m=0 HTTP/1.1",b,1),"500") && microMode());
 fail=0;assert(strstr(microRequest("GET /micro?m=0 HTTP/1.1",b,1),"200") && !microMode());
 for(unsigned i=0;i<33;i++)assert(panelPort(i)==i+1 && panelVisible(i+1));
}
'''
with tempfile.TemporaryDirectory() as d:
 exe=Path(d)/'profile'
 subprocess.run(['gcc','-std=c11','-I',root/'Inc','-x','c','-','-o',exe],input=code,text=True,check=True)
 html=subprocess.check_output([exe],text=True)
 subprocess.run(['node','-e',r"""
const assert=require('node:assert/strict'),{chromium}=require('playwright');
(async()=>{
 const pages=require('fs').readFileSync(0,'utf8').trim().split('\n')
 const b=await chromium.launch({executablePath:'/usr/bin/chromium',args:['--no-sandbox']})
 try{
 const p=await b.newPage();p.setDefaultTimeout(3000)
 let profile=0;
 await p.route('**/*',r=>{
   const u=new URL(r.request().url());
   if(u.search){
     assert.equal(r.request().headers()['x-ir'],'1')
     profile=+u.searchParams.get('m')
     return r.fulfill({body:'OK'})
   }
   return r.fulfill({contentType:'text/html',body:pages[profile]})
 })
 for(const next of [1,0]){
   await p.goto('http://device/micro')
   assert.equal(await p.locator('input:checked').inputValue(),String(1-next))
   await p.locator('input').nth(next).check()
   await p.locator('button').click()
   await p.waitForURL('**/3main')
   assert.equal(profile,next)
 }
 }finally{await b.close()}
})().catch(e=>{console.error(e);process.exit(1)})
"""],cwd=root,input=html,text=True,check=True)
print('Micro / Full: flash, mode selection, port IDs and Chromium OK')
