"""Run firmware LAN parsers on the host without an ENC28J60 or a live server."""
from pathlib import Path
import base64
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
eth, http, header = [(root / name).read_text('latin1')
                     for name in ('Src/eth.c', 'Src/http.c', 'Inc/eth.h')]


def part(text, first, after):
    start = text.index(first)
    return text[start:text.index(after, start)]


code = r'''
#include <assert.h>
#include <arpa/inet.h>
#include <stdio.h>
#include <string.h>
#define _Size_wy 13
#define _Size_pwm 3
#define _Size__s_pwm _Size_pwm
struct {
    struct { unsigned char login[31], haslo[31]; } s_Log[1];
    struct { unsigned short freq; unsigned char duty; } s_PWM[_Size_pwm];
} Const;
static int i,j,scroll,updates,flashes;
#define GPIO_PWM(index) do { assert((index) < _Size_pwm); ++updates; } while (0)
#define FlashWsadPrg(addr,size) (++flashes)
#define dbg3(x)
#define korekcja_plus_spacja(data,n)
#define CGI_Wpis(k,v)
#define _Size_port 33
''' + part(http,'static int portMode(', 'char *CGI_Wpis2(') + r'''
static int modes,saves;
static void CGI_Wpis2(char *key,unsigned char *more,const char *value){
    char *name=strstr(key,"n_GPIO_val_");
    if(name) {
        uint8_t index,mode;
        assert(portMode(name,value,&index,&mode));
        assert(index==modes && mode==index%14);
        ++modes;
    }
    if(strstr(key,"n_109_zapisz")) ++saves;
}
''' + part(header,'#define HTONS(', '#define HTTP_task_LEN') + r'''
#define MAX_FRAMELEN 1530
#define netChecksum(a,b) 0
#define netChecksum_udp_tcp(a,b,c) 0
#define arpIpOut(a,b)
#define debugPrintHexTable(a,b)
#define HAL_Delay(ms) assert((ms)==200)
static int email_enc=1,smtps_busy,delay_funkc[32];
static struct {unsigned ip,netmask,gateway;} IpMyConfig;
static unsigned sent, wireLen;
static unsigned char wire[MAX_FRAMELEN];
static void nicSend(unsigned n, unsigned char *data){
    assert(n<=sizeof wire);
    ++sent;
    wireLen=n;
    memcpy(wire,data,n);
}
'''
code += part(header, '#define HTTP_task_LEN', '} tcpip_hdr;') + '} tcpip_hdr;\n'
code += part(http, 'static const char cb64[]=', '*out_buf++ = 0;') + '*out_buf++ = 0;\n}\n'
code += part(http, 'unsigned char korekcja_formatu_GET(', 'unsigned char wzor_wpisu_temp(')
code += part(eth, 'unsigned short wybierz_cyfry(', 'unsigned char clear_struct_HTTP(')
code += part(eth, 'static int httpBasicAuthorized(', 'void netstackTCPIPProcess(')
code += part(eth, 'static unsigned lanIpSize(', 'void netstackIPProcess(')
code += part(eth, 'void ipSend_http(', 'void tcpSend11_2(')
code += part(eth, 'static unsigned char waitingFrame', 'static int isPageRequest(')
code += part(eth, 'static void clearSmtpRetry(', '// SysTick counts milliseconds')
code += '#define TOKEN "' + base64.b64encode(b'a'*30+b':'+b'b'*30).decode() + '"\n'
code += r'''
static void packets(void) {
    unsigned char frame[1514]={0};
    struct netEthIpHeader *p=(void *)frame;
    struct netTcpHeader *tcp=(void *)(frame+34);
    p->ip.vhl=0x45;
    p->ip.proto=IP_PROTO_TCP;
    p->ip.len=htons(40);
    tcp->headlen=0x50;
    for(unsigned n=0;n<54;++n) assert(!lanIpSize(n,p));
    assert(lanIpSize(60,p)==54); // Ignore Ethernet padding.
    p->ip.ipoffset=htons(0x4000);
    p->ip.len=htons(1500);
    tcp->headlen=0x80; // TCP options.
    assert(lanIpSize(sizeof frame,p)==sizeof frame);
    assert(!lanIpSize(1513,p));
    p->ip.len=htons(51);
    assert(!lanIpSize(65,p));
    tcp->headlen=0x40;
    assert(!lanIpSize(65,p));
    tcp->headlen=0x50;
    p->ip.ipoffset=htons(0x2000);
    assert(!lanIpSize(65,p));
    p->ip.ipoffset=htons(1);
    assert(!lanIpSize(65,p));
    p->ip.ipoffset=0;
    p->ip.proto=IP_PROTO_UDP;
    p->ip.len=htons(76);
    assert(lanIpSize(90,p)==90); // SNTP.
    p->ip.proto=IP_PROTO_ICMP;
    p->ip.len=htons(28);
    assert(lanIpSize(60,p)==42);
    p->ip.len=htons(27);
    assert(!lanIpSize(60,p));
}

static void web(void) {
    unsigned char scratch[150];
    memset(Const.s_Log->login,'a',30);
    memset(Const.s_Log->haslo,'b',30);
    #define GET "GET /lan HTTP/1.1\r\nAuthorization: Basic "
    assert(httpBasicAuthorized(GET TOKEN "\r\n\r\n", scratch));
    assert(!httpBasicAuthorized(GET TOKEN "X\r\n\r\n", scratch));
    assert(!httpBasicAuthorized(GET "short\r\n\r\n", scratch));
    assert(!httpBasicAuthorized("GET /lan HTTP/1.1\r\n\r\nAuthorization: Basic " TOKEN "\r\n", scratch));

    assert(wybierz_cyfry("port=65535&")==65535 && !wybierz_cyfry("none"));
    unsigned char data[LAN_CGI_CAPACITY],src[LAN_CGI_CAPACITY+2];
    assert(copy_cgiii("A+B%26C%3D2&",data)==1 && !strcmp(data,"A B&C=2"));
    assert(copy_cgiii("x HTTP/1.1",data)==0 && !strcmp(data,"x"));
    assert(copy_cgiii("part",data)==2);
    memset(src,'a',sizeof src);
    src[LAN_CGI_CAPACITY]='&';
    assert(copy_cgiii(src,data)==3);
    src[LAN_CGI_CAPACITY-1]='&';
    assert(copy_cgiii(src,data)==1 && strlen(data)==LAN_CGI_CAPACITY-1);
    assert(lanOutputIndex("001 ")==0 && lanOutputIndex("013 ")==12);
    assert(lanOutputIndex("000 ")<0 && lanOutputIndex("014 ")<0 && lanOutputIndex("0")<0);
    unsigned char set[]="GET /lpc.cgi/n_pwm3=87&n_115_zapisz= HTTP/1.1";
    unsigned char other[]="GET /lpc.cgi/n_pwm4=55&n_115_zapisz= HTTP/1.1";
    CGI_callback(set,NULL);
    CGI_callback(other,NULL);
    assert(updates==1 && flashes==1 && Const.s_PWM[2].duty==87);
    char request[800]="GET /lpc.cgi/", first[800],second[800];
    for(int i=0;i<33;i++) sprintf(request+strlen(request),"n_GPIO_val_%03d=%02d&",i+1,i%14);
    strcat(request,"n_109_zapisz= HTTP/1.1");
    for(int split=13;split<=strlen(request)-9;split++){
        modes=saves=0;
        strcpy(first,request);first[split]=0;strcpy(second,request+split);
        CGI_callback(first,NULL);
        CGI_callback(second,NULL);
        if(modes!=33 || saves!=1) fprintf(stderr,"split=%d modes=%d saves=%d near=%.25s\n",split,modes,saves,request+split-6);
        assert(modes==33 && saves==1 && !HTTP[ux].get_query[0]);
    }
}

static void retries(void) {
    // The second half always sets the storage limit, even with TCP options.
    unsigned char frame[2900], mail[1060];
    memset(mail,'M',sizeof mail);
    for(unsigned opts=0;opts<=12;opts+=12) {
        for(unsigned n=200;n<=2800;++n){
            memset(frame,'H',sizeof frame);
            if(opts) memcpy(frame+54,"\x01\x01\x08\x0A",4);
            sent=0;
            tcpSend_http(0,0,80,9000,n+opts,frame+54,0,0,0);
            unsigned first=54+opts+n/2, second=first+(n%2);
            if(second+2>sizeof buf_retrans2) assert(!sent);
            else {
                assert(sent==2 && wireLen==second);
                assert(buf_retrans[0]*256+buf_retrans[1]==first);
                assert(buf_retrans2[0]*256+buf_retrans2[1]==second);
            }
        }
    }

    waitingLength=400;
    waitingSlot=2;
    memset(waitingFrame,'Q',waitingLength);
    saveSmtpRetry(mail,sizeof mail);
    assert(waitingLength==400 && waitingFrame[399]=='Q');
    cancelWaiting(2);
    smtpLanRetry();
    assert(delay_funkc[28]==1 && wireLen==sizeof mail && !memcmp(wire,mail,wireLen));
    saveSmtpRetry(mail,64);
    waitingLength=1000;
    memset(waitingFrame,'Q',waitingLength);
    saveSmtpRetry(mail,sizeof mail);
    assert(!waitingLength && !waitingFrame[0]);
    smtpLanRetry();
    assert(wireLen==sizeof mail && !memcmp(wire,mail,wireLen));
    clearSmtpRetry();
    sent=0;
    smtpLanRetry();
    assert(!sent && !delay_funkc[28] && !waitingFrame[MAX_FRAMELEN-1]);
}

int main(void) {
    for(unsigned n=0;n<65536;n++){
        assert(HTONS(n)==htons(n));
        uint32_t seq=0xffff0000u+n;
        assert(HTONL(HTONL(seq)+137u)==htonl(htonl(seq)+137u));
    }
    unsigned calls=0;
    assert(HTONS(++calls)==htons(1) && calls==1);
    packets();
    web();
    retries();
    unsigned char status[1460];
    memset(status,'x',sizeof status);
    for(unsigned n=0;n<=sizeof status;++n){
        assert(smtpReply(status,n)==n);
        unsigned saved=n<_SIZE__Net_pam_podr?n:_SIZE__Net_pam_podr-1;
        assert(strlen(&Operation_DATA_SRAM[_Net_pam_podr])==saved);
    }
    puts("LAN packet lengths, SMTP status, HTTP login, CGI fields and outputs OK");
}
'''
with tempfile.TemporaryDirectory() as tmp:
    path = Path(tmp)
    (path/'lan.c').write_text(code, 'latin1')
    subprocess.run(['gcc', '-O1', '-fno-strict-aliasing', '-no-pie',
                    '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    'lan.c', '-o', 'lan'], cwd=tmp, check=True)
    subprocess.run([path/'lan'], cwd=tmp, check=True, timeout=10)
