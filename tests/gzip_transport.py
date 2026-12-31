"""Host test of firmware packet sizing and binary copying, without STM32 HAL."""
from pathlib import Path
import tempfile
import subprocess

root = Path(__file__).resolve().parents[1]
http = (root/'Src/http.c').read_text('latin1')
eth = (root/'Src/eth.c').read_text('latin1')

def block(source, start, end):
    a = source.index(start)
    return source[a:source.index(end,a)]

test = r'''
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "http_assets.h"
#include "http_assets.inc"
static int wifiPoll;
static int WhichFragmentPage,WhichPage,HttpCount,FragmentPagePacketCounter,FragmentPagePacketNumber;
static int PacketLen=1480,HttpPort='1',li_WifiCipsend[1],announced,sent;
static char *FragmentPagePointer,*HttpPagesBuffer[2],buf_p[128];
#define dbg3(x)
#define load_page(x)
#define HttpWhichPage() 0
#define _Size_BufWifi 0
#define buf_rx2 buf_p
static void SendDataToModemWifi(char *s){
    assert(sscanf(s,"AT+CIPSEND=1,%d",&announced)==1);
}
static void SendHttpData(char *p,int n){
    assert(n==announced && n>0 && n<=PacketLen);
    assert(p==HttpPagesBuffer[0]+sent);
    sent+=n;
}
''' + block(http,'void HttpPageStartSend(void)\n{','int ok=wifiSendPage();') + '}\n' + block(http,'void HttpDataSendService(void)   //','int HttpCommandSendService(void)    //') + '''
static void next(void){
''' + block(http[http.index('int HttpCommandSendService(void)    //'):], 'if(FragmentPagePacketCounter<(FragmentPagePacketNumber-1))','if(HttpPagesBuffer[WhichFragmentPage+1]!=0)').rsplit('else',1)[0] + '''
}
#define NETSTACK_BUFFERSIZE 2900
int ux,WskPagesFrag[1],Cgi_Query_p=500;
const char *WskPage[1];
static void window(unsigned char *pk5,unsigned short *p1,unsigned char *p2,unsigned char *p3){
''' + block(eth,'int bytes=HttpGzipLength','if(HTTP[ux].txt_jpg == 1 &&') + '''
    assert(0);
}
int main(void){
    const char *pages[]={HttpScope,HttpClimate,HttpJs,HttpPlotJs,HttpFavorites,HttpMap,HttpUpload,HttpModbus,HttpFirebase,"ordinary text"};
    for(int i=0;i<10;i++){
        HttpPagesBuffer[0]=(char*)pages[i];
        int len=HttpFragmentLength(pages[i]);
        sent=0;
        HttpPageStartSend();
        do {
            HttpDataSendService();
            next();
        } while(FragmentPagePacketCounter<FragmentPagePacketNumber);
        assert(sent==len);
        if(i==9){assert(len==13);continue;}
        WskPage[0]=pages[i];
        WskPagesFrag[0]=0;
        unsigned char buf[2400],state,flags;
        int offset=0;
        do{
            unsigned short n=0;
            window(buf,&n,&state,&flags);
            assert(n && n<=2400 && offset+n<=len && !memcmp(buf,pages[i]+offset,n));
            offset+=n;
            assert(flags==(offset==len?9:8));
        }while(state!=4);
        assert(offset==len);
    }
}
'''
with tempfile.TemporaryDirectory() as d:
    exe = Path(d)/'transport'
    subprocess.run(['cc','-I',root/'Inc','-x','c','-','-o',exe],input=test.encode(),check=True)
    subprocess.run([exe],check=True)
