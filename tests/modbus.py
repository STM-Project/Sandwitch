"""Exercise the firmware Modbus endpoint with real packet and settings layouts."""
from pathlib import Path
import gzip
import tempfile
import subprocess

root = Path(__file__).resolve().parents[1]
def part(file, start, end):
    s = (root/file).read_text('latin1')
    i = s.index(start)
    return s[i:s.index(end,i)]

cfg = 'Inc/modem_uart.h'
code = r'''
#include <assert.h>
#include <stdint.h>
unsigned short PORT;
#include <arpa/inet.h>
#include <stdio.h>
static char buf_TME[1000];
#include <string.h>
#define FLASH_PAGE_SIZE 2048
''' + part('Inc/gpio.h','#define __Port_Ogoln_1 ', '#define P1_ogoln__0') + part(
    cfg,'#define _Size_port ', 'unsigned char b_sms['
) + part(cfg,'#define _IleLor ', '\n') + '\n' + part(
    cfg,'struct __attribute__ ((packed))  _IniGate','//############################# - Dynamiczna'
) + part('Inc/eth.h','#define HTONS(', '} tcpip_hdr;') + '} tcpip_hdr;\n' + part(
    'Src/eth.c','uint16_t netChecksum(', '\n}') + '\n}\n' + part(
    'Src/eth.c','uint16_t netChecksum_udp_tcp(', '\n}') + r'''
}
static struct {unsigned ip;} IpMyConfig={0xc0a80220};
static struct {unsigned CYCCNT;} cycles;
#define DWT (&cycles)
static unsigned tick,pk,pwm,saves,smtps_busy,frames;
#define HAL_GetTick() tick
static uint8_t flashImage[sizeof Const];
#define _AdrFlashToRAM flashImage
void FlashWsadPrg(int addr,int len){
    assert(len==8 && addr==(int)(uintptr_t)&Const.mbFlags);
    for(unsigned i=10240;i<sizeof Const;i++) flashImage[i^3]=((uint8_t*)&Const)[i];
    saves++;
}
int GPIO_PK(int i){assert(i==0);pk++;return 1;}
void GPIO_PWM(int i){assert(i==0);pwm++;}
int WyszukajNrCzujkiDlaPortu(int p){return p==2?0:-1;}
int WyszukajNrCzujkiDlaPortu_2(int p){return p==2?1:-1;}
void nicSend(unsigned n,uint8_t *frame){
    assert(n>=54 && n<=314 && !netChecksum(frame+14,20));
    assert(!netChecksum_udp_tcp(frame+34,n-34,0xc0a8*2+0x220+0x201+6+n-34));
    assert(!memcmp(frame,"client",6));
    frames++;
}
#include "http_assets.inc"
#include "session_capture.h"
#include "mb_server.inc"
#define ipGetConfig() (&IpMyConfig)
#define Update_table_for_IP(...)
#define googleDnsReceive(...)
#define tlsPort() 465
#define clockLanReceive(...)
#define icmpIpIn(...)
static unsigned smtpCount,httpCount;
#define smtp_input(...) (++smtpCount)
#define netstackTCPIPProcess(...) (++httpCount)
''' + part('Src/eth.c','static unsigned lanIpSize(', 'void SEND_arp_request(') + r'''
static void sendSegment(unsigned flags,unsigned seq,unsigned ack,const uint8_t *data,unsigned n){
    uint8_t *frame=Operation_DATA_SRAM;
    memset(frame,0,54);
    memcpy(frame+6,"client",6);
    tcpip_hdr *p=(void*)(frame+14);
    p->ip.vhl=0x45;
    p->ip.proto=IP_PROTO_TCP;
    p->ip.len=htons(40+n);
    p->ip.srcipaddr=htonl(0xc0a80201);
    p->ip.destipaddr=htonl(IpMyConfig.ip);
    p->ip.ipchksum=netChecksum(&p->ip,20);
    p->tcp.srcport=htons(32123);
    p->tcp.destport=htons(502);
    p->tcp.headlen=0x50;
    p->tcp.flags=flags;
    p->tcp.seqno=htonl(seq);
    p->tcp.ackno=htonl(ack);
    if(n) memcpy(frame+54,data,n);
    p->tcp.tcpchksum=htons(netChecksum_udp_tcp(frame+34,n+20,0xc0a8*2+0x220+0x201+26+n));
    netstackIPProcess(54+n,(void*)frame);
}
int main(void){
    PORT=80;PORT_MAIL_S=5789;
''' + part('Src/http.c','t_we[0]=__Port_Ogoln_1;', 't_pt[0]=__Port_Ogoln_1;') + r'''
    Const.mbFlags=~0u;
    assert(!mbPort());
    Const.s_GPIO[20].val=1;
    const char *set="GET /modbus?set=502,3,129 HTTP/1.1";
    assert(strstr(mbHttp(set,0),"400"));
    assert(strstr(mbHttp("GET /modbus?set=80,3,1 ",1),"400"));
    assert(strstr(mbHttp(set,1),"200") && mbPort()==502 && saves==1);
    smtps_busy=http_wstrz=1;
    assert(strstr(mbHttp(set,1),"503") && saves==1);
    assert(strstr(mbHttp("GET /modbus/data ",1),"192.168.2.32"));
    Const.s_GPIO[0].val=3;Const.s_ADC_pt[0].val=-8;
    Const.s_GPIO[1].val=9;Var.value[0]=344;Var.value[1]=800;
    Const.s_GPIO[2].val=13;Var.we[0]=4;Var.eol[0]=4;
    Const.s_GPIO[14].val=5;Const.s_ADC_TT[0].val=335;Const.s_TT[0].dd[33]=32769;
    Const.s_GPIO[16].val=7;Const.s_Imp[0].value[0]=0x12345678;
    assert((int16_t)mbMeasurement(33)==-80 && mbMeasurement(34)==215 && mbMeasurement(67)==500);
    assert(mbMeasurement(101)==3 && mbMeasurement(165)==335 && mbMeasurement(168)==65436);
    assert(mbMeasurement(171)==0x1234 && mbMeasurement(172)==0x5678);
    uint8_t q[]={0,9,0,0,0,6,1,5,0,7,255,0, 0,10,0,0,0,6,1,6,0,0,0,65},out[260];
    Const.logicEnabled=0xac004000;
    assert(mbAnswer(q,out)==9 && out[8]==2 && !pk);
    Const.logicEnabled=0;
    Const.s_Rot[0].ma[0]=1;
    assert(mbAnswer(q,out)==9 && !pk);
    Const.s_Rot[0].ma[0]=0;
    sendSegment(2,100,0,NULL,0);
    assert(frames==1 && mb.port==502);
    unsigned ack=mb.seq+1;
    sendSegment(16,101,ack,q,5);
    assert(mb.used==5 && !pk);
    // Interleave HTTP and SMTPS packets on the same NIC scratch frame.
    tcpip_hdr *packet=(void*)(Operation_DATA_SRAM+14);
    packet->ip.destipaddr=htonl(IpMyConfig.ip);
    packet->tcp.destport=htons(PORT);
    netstackIPProcess(54,(void*)Operation_DATA_SRAM);
    packet->tcp.destport=htons(PORT_MAIL_S);
    packet->tcp.srcport=htons(465);
    netstackIPProcess(54,(void*)Operation_DATA_SRAM);
    assert(httpCount==1 && smtpCount==1 && mb.used==5 && !memcmp(mb.rx,q,5));
    sendSegment(24,106,ack,q+5,19);
    assert(pk==1 && !pwm && mb.pending==12 && !memcmp(q,mb.tx,12));
    sendSegment(24,106,ack,q+5,19);
    assert(pk==1 && !pwm);
    tick=1100;mbService();assert(mb.retries==1 && pk==1);
    sendSegment(16,125,ack+12,NULL,0);
    assert(pwm==1 && Const.s_PWM[0].duty==65 && !memcmp(q+12,mb.tx,12));
    assert(smtps_busy && http_wstrz);
    q[7]=1;q[10]=0;q[11]=1;
    assert(mbAnswer(q,out)==10 && out[9]==1);
    q[7]=2;q[9]=2;assert(mbAnswer(q,out)==10 && out[9]==1);
    q[7]=3;q[9]=0;assert(mbAnswer(q,out)==11 && out[10]==65);
    q[7]=4;q[11]=125;assert(mbAnswer(q,out)==259);
    q[9]=102;assert(mbAnswer(q,out)==259);
    q[9]=103;assert(mbAnswer(q,out)==9 && out[8]==2);
    q[7]=6;q[9]=0;assert(mbAnswer(q,out)==9 && out[8]==3 && pwm==1);
    tick+=61000;mbService();assert(!mb.port);
    assert(strstr(sessionTrace,"[Modbus] TCP OK"));
    assert(strstr(sessionTrace,"[Modbus] Funkcja "));
    assert(strstr(sessionTrace,"[Modbus] Odpowiedz OK"));
    assert(strstr(sessionTrace,"[Modbus] Koniec sesji"));
    const char *response=mbHttp("GET /modbus HTTP/1.1",0);
    fwrite(response,1,HttpGzipLength(response),stdout);
    fputs("Modbus TCP: settings, measurements, output permissions, fragmentation, duplicate, retry and idle OK\n",stderr);
}
'''
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp)/'modbus'
    subprocess.run(['gcc','-std=c11','-I',root/'Inc','-I',root/'tests','-fsanitize=address,undefined','-no-pie',
                    '-fno-sanitize-recover=all','-x','c','-','-o',exe],input=code.encode(),check=True)
    headers, body = subprocess.check_output([exe]).split(b'\r\n\r\n', 1)
    assert b'Content-Encoding: gzip' in headers
    assert b'Content-Length: %d' % len(body) in headers
    html = gzip.decompress(body)
    assert html == (root/'tools/modbus.html').read_bytes().rstrip(b'\n')
    subprocess.run(['node','-e',r"""
const {chromium}=require('playwright'),assert=require('node:assert/strict');
(async()=>{
 const browser=await chromium.launch({executablePath:'/usr/bin/chromium',args:['--no-sandbox']});
 try{
 const page=await browser.newPage();
 page.setDefaultTimeout(8000);
 const html=require('fs').readFileSync(0,'utf8');
 let saved, reads=0;
 await page.route('http://device/**',route=>{
   const url=new URL(route.request().url());
   if(url.pathname==='/modbus'&&!url.search)return route.fulfill({contentType:'text/html',body:html});
   assert.equal(route.request().headers()['x-ir'],'1');
   if(url.pathname==='/modbus/data' && ++reads===1)return route.abort();
   saved=url.search;
   return route.fulfill({json:['192.168.2.32',502,saved?3:0,saved?128:0,128,saved?502:0]});
 });
 await page.goto('http://device/modbus');
 await page.check('#enabled');await page.check('#writes');
 assert.equal(await page.locator('#outputs input:disabled').count(),12);
 await page.check('#outputs input:enabled');await page.locator('#settings button').click();
 await page.waitForSelector('text=Zapisano');
 assert.equal(saved,'?set=502,3,128');
 console.log('Modbus web form OK');
 }finally{await browser.close()}
})().catch(err=>{console.error(err);process.exitCode=1});
"""],input=html,check=True)
