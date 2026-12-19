"""Feed Chromium's actual PNG upload form to the LAN handler on simulated AT25SF."""
from pathlib import Path
import base64
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]


def part(file, start, end=None):
    text = (root/file).read_text('latin1')
    pos = text.index(start)
    return text[pos:text.index(end,pos) if end else None]


code = r'''
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <stdlib.h>
#define _Size_WskFragmentPage 4000
#define _Size_BufWifi 6000
#define _IleLor 10
#define NRF_Start()
#define NRF_Stop()
#define dbg3(x)
#define HAL_Delay(x)
''' + part('Inc/define.h','#define _Temp_Flash_Size','//-------------------') + r'''
static uint8_t flash[_Zda_Flash_3_Size],buf_rx2[10000],buf_p[255];
static uint32_t adr_flash_Obraz,saves;
static struct {struct {int x[10],y[10],resX,resY;} s_Map[1];} Const;
static void ZapiszFlash(void){++saves;}
static void AT25SF_3_BlockErase(uint32_t p){
    assert(p>=(_Obraz_Start) && !(p%4096) && p+4096<=sizeof flash);
    memset(flash+p,255,4096);
}
static void AT25SF_3_PageProgram(uint32_t p,uint8_t *src,uint32_t n){
    assert(p>=(_Obraz_Start) && p+n<=sizeof flash && n && (p%256)+n<=256);
    for(unsigned i=0;i<n;++i) flash[p+i]&=src[i];
}
static void AT25SF_3_ReadArray(uint32_t p,uint8_t *dest,uint32_t n){
    assert(p>=(_Obraz_Start) && p+n<=sizeof flash);
    memcpy(dest,flash+p,n);
}
''' + part('Src/md5.c','/* Data structure') + part('Src/modem_uart.c','char ASCII_to_hex (','void init_ENC()') + part('Src/zdarzenia.c','void ZapiszFlash_3_Zewn(uint32_t* adres','\n}') + '\n}\n' + part('Src/eth.c','static int saveMapChunk(', '// One shared renderer.') + r'''
int main(int argc,char **argv){
    unsigned char *map=flash+(_Obraz_Start);
    memset(flash,0xa5,sizeof flash);
    for(int i=1;i<argc;i++){
        FILE *f=fopen(argv[i],"rb");
        char request[1600]={0};
        size_t n=fread(request,1,sizeof request,f);
        assert(n<sizeof request && feof(f));
        fclose(f);
        if(i==1){
            char truncated[1600];
            char *data=strstr(request,"name=\"file\"\r\n\r\n")+15;
            for(size_t k=sizeof("POST /uploader.php_")-1;k<(data-request)+36;k++){
                memcpy(truncated,request,k);truncated[k]=0;
                assert(!saveMapChunk(truncated));
            }
            char old=*data;
            *data='?';assert(!saveMapChunk(request));*data=old;
            assert(!saves && *map==0xa5);
        }
        assert(saveMapChunk(request));
        if(i+1<argc) assert(!saves && !map[0] && !map[1] && !map[2]);
    }
    unsigned n=(map[0]<<16)|(map[1]<<8)|map[2];
    assert(saves==1 && n>=36 && n<=_Obraz_Size && map[-1]==0xa5);
    fwrite(map+3,1,n,stdout);
}
'''
browser = r'''
const fs=require('node:fs'), {chromium}=require('playwright'),assert=require('node:assert/strict');
(async()=>{
    const b=await chromium.launch({executablePath:'/usr/bin/chromium',args:['--no-sandbox']});
    try{
        const page=await b.newPage();
        const errors=[];
        page.on('pageerror',e=>errors.push(String(e)));
        let count=0;
        await page.route('http://board.test/**',async route=>{
            const r=route.request();
            if(r.method()==='GET') return route.fulfill({contentType:'text/html',body:fs.readFileSync('map.html','utf8')});
            const header='POST '+new URL(r.url()).pathname+' HTTP/1.1\r\nContent-Type: '+r.headers()['content-type']+'\r\n\r\n';
            fs.writeFileSync(String(++count),Buffer.concat([Buffer.from(header),r.postDataBuffer()]));
            await route.fulfill({status:200,body:'Dziekuje'});
        });
        await page.goto('http://board.test/upload');
        await page.setInputFiles('input',{name:'map.png',mimeType:'image/png',buffer:fs.readFileSync('input.png')});
        await page.waitForFunction(()=>document.querySelector('#demo').textContent==='100',null,{timeout:6000});
        assert.deepEqual(errors,[]);
        assert.equal(count,Math.ceil(fs.readFileSync('input.png').toString('base64').length/680));
    }finally{await b.close()}
})().catch(e=>{console.error(e);process.exit(1)});
'''
html = part('Inc/http.h', 'static const char HttpUpload_1', '// One copy shared')
html = '#include <stdio.h>\n'+html+'\nint main(void){fputs(HttpUpload_1,stdout);fputs(HttpUpload_2,stdout);fputs(HttpUpload_3,stdout);}'
with tempfile.TemporaryDirectory() as work:
    path=Path(work)
    for name,src in [('form',html),('store',code)]:
        subprocess.run(['gcc','-funsigned-char','-std=c11','-fsanitize=address,undefined','-no-pie',
                        '-fno-sanitize-recover=all','-x','c','-','-o',path/name],
                       input=src.encode('latin1'),check=True)
    (path/'map.html').write_bytes(subprocess.check_output([path/'form']).replace(b'v_SizeImg',b'245760   '))
    for length in (75,510,511,1020,3500):
        payload=b'\x89PNG\r\n\x1a\n'+bytes(i%256 for i in range(length-8))
        (path/'input.png').write_bytes(payload)
        subprocess.run(['node','-e',browser],cwd=path,check=True,timeout=20)
        encoded=base64.b64encode(payload)
        parts=[str(i+1) for i in range((len(encoded)+679)//680)]
        assert subprocess.check_output([path/'store',*parts],cwd=path,timeout=5)==encoded
print('LAN PNG form, 1-7 chunks, sector boundary and interrupted first upload OK')
