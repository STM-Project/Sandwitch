// Hardware stand-ins. Exercise the firmware TCP state machine against a local TLS peer.
#include <arpa/inet.h>
#include <assert.h>
#include <string.h>
#include <time.h>
#include <openssl/evp.h>
#include "shared.h"
struct netEthHeader {unsigned char dummy[14];};
#include "tcp.h"
#define _Size_BufWifi 0
#define _Dlg_buf_Mail 1000
#define _Net_stack_start 0
#define IP_PROTO_TCP 6
Workspace workspace;
int http_wstrz;
void scope_suspend(void){}
struct s_skrzynki { unsigned char ip[17],nad[41],has[41],odb1[41],odb2[41],odb3[41],odb4[41],odb5[41],odb6[41],odb7[41],odb8[41],port[6]; };
struct {
    struct s_skrzynki s_Email[1];
    struct {int param;} s_Lan[1];
    struct {int start_zd,start_po;} s_Rap[1];
    unsigned char smtp_host[65];
    struct GoogleSettings {
        uint32_t tag,dns;
        uint16_t interval;
        uint8_t relay,flags;
        char deployment[112],device[33],token[65];
    } google;
    unsigned mbPort;
    struct {unsigned val;} s_GPIO[33],s_WY[1];
} Const={.s_Email={{"192.0.2.1","login@test","secret","to@test"}}};
struct {uint32_t ip,gateway,netmask;} IpMyConfig={0xc0000202};
int email_enc,adr_flash_read,adr_flash_2,RapAddr,delay_funkc[32],wybor_bitowy,debug_smtp,retremail,wysylka_mail;
char email_tytul[40]="Test",info_email[71],b_mail[1000],buf_rx2[4000];
uint8_t Operation_DATA_SRAM[3500] __attribute__((aligned(4))),wire[1600];
unsigned wire_len,PORT_MAIL_S,now;
struct tick{unsigned CYCCNT,VAL;} tick,*DWT=&tick,*SysTick=&tick;
uint32_t HAL_GetTick(void){return now;}
void HAL_GetUID(uint32_t *p){memset(p,0,12);}
void PobierzCzas(uint8_t *t){
    time_t ts=time(NULL)+120;
    struct tm *tm=localtime(&ts);
    uint8_t a[]={tm->tm_year-100,tm->tm_mon+1,tm->tm_mday,0,tm->tm_hour,tm->tm_min,tm->tm_sec};
    memcpy(t,a,7);
}
void base64_encode(char *v,char *out,int n){EVP_EncodeBlock((void*)out,(void*)v,n);}
int RaportStanu(int *n,int mode){memset(buf_rx2,'A',830);buf_rx2[830]=0;return (*n)++;}
int OdczytZdarzenSmtp(int *n){return 2;}
int OdczytRejTempSmtp(int n){return 2;}
void ipSend(uint32_t src,uint32_t dst,unsigned proto,unsigned n,void *tcp,int id){
    wire_len=n;memcpy(wire,tcp,n);
}
#define GOOGLE_CLIENT
unsigned acceptedEvents;
void mailEventAccepted(void){acceptedEvents++;}
#include "smtps.inc"
#define PORT 80
#define MB_HTTP_OK "HTTP/1.0 200 OK\r\n"
static uint8_t flashImage[sizeof Const];
#define _AdrFlashToRAM flashImage
void FlashWsadPrg(int addr,int len){
    for(unsigned i=0;i<sizeof Const;i++) flashImage[i^3]=((uint8_t*)&Const)[i];
}
static int scopeBusy(void){return 0;}
static char *googleRedirectBuffer(void){static char path[820];return path;}
static unsigned mbGet(const uint8_t *p){return 256*p[0]+p[1];}
static void mbPut(uint8_t *p,unsigned v){p[0]=v>>8;p[1]=v;}
static int mbMeasurement(unsigned a){assert(a==33);return 215;}
static int panelVisible(unsigned p){return 1;}
static int mbOutput(unsigned p){return p-28;}
static int mbWritable(unsigned p){return p==28;}
static int GPIO_PK(int i){assert(!i);return 1;}
void SEND_arp_request(unsigned long ip,unsigned char *frame){assert(0);}
#define arpMatchIp(addr) 1
#define udpSend(...)
#include "google.inc"
#include "google_web.inc"
void start_cloud(void){
    now+=61000;
    const char *request="GET /google/set HTTP/1.1\r\nX-Google: test,dev,"
        "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"
        ",8.8.8.8,60,28,3\r\n\r\n";
    assert(strstr(googleHttp(request,0),"400"));
    char *result=googleHttp(request,1);
    assert(strstr(result,"200") && !strstr(result,"0123456789abcdef"));
    IpMyConfig.gateway=0xc0000201;
    googlePoll();
    for(int count=0;count<2;count++){
        uint8_t *frame=Operation_DATA_SRAM,*q=frame+42;
        struct netEthIpHeader *hdr=(void*)frame;
        hdr->ip.srcipaddr=htonl(GC.dns);
        hdr->ip.destipaddr=htonl(IpMyConfig.ip);
        mbPut(frame+34,53);mbPut(frame+36,53052);
        mbPut(q+2,0x8180);mbPut(q+6,1);
        unsigned n=skipDnsName(q,128,12)+4;
        memcpy(q+n,"\xc0\x0c\0\1\0\1\0\0\0\1\0\4\xc0\0\2\1",16);
        mbPut(frame+38,n+24);
        googleDnsReceive(frame,n+58);
        googlePoll();
    }
    assert(googleActive && cloud.phase==POST_GOOGLE);
}
int cloud_state(void){return Const.s_WY[0].val;}
void follow_google(void){assert(cloud.phase==READY_GET);googlePoll();}

void check_shared_page(void){
    http_wstrz=1;
    strcpy(buf_rx2,"active page");
    strcpy(mail.title,"Raport");
    body_part();
    assert(!mail.last && !mail.length && !strcmp(buf_rx2,"active page"));
    strcpy(mail.title,"Test");
    body_part();
    assert(mail.last && mail.length && !strcmp(buf_rx2,"active page"));
    memset(&workspace,0,sizeof workspace);
    memset(&mail,0,sizeof mail);
    http_wstrz=0;
    assert(smtpRecipient(1)==Const.s_Email[0].odb1);
    assert(smtpRecipient(8)==Const.s_Email[0].odb8);
    assert(smtp_ip(Const.s_Email[0].ip)==0xc0000201);
}
void check_released(void){
    static const Workspace clean;
    assert(!smtps_busy && !email_enc && !memcmp(&workspace,&clean,sizeof clean));
    assert(!mail.connected && !mail.stage && !mail.pending && !*mail.pass);
}
int begin(const char *host,const char *title){
    strcpy((char*)Const.smtp_host,host);
    strcpy((char*)Const.s_Email[0].port,"465");
    strcpy(smtps_log,"previous session");
    strcpy(info_email,"previous status");
    smtps_busy=1;
    queue_email_test();
    assert(delay_funkc[14]==1 && !strcmp(smtps_log,"previous session"));
    smtps_busy=0;
    queue_email_test();
    assert(!*smtps_log && !*info_email && delay_funkc[14]==1);
    delay_funkc[14]=0;
    strcpy(email_tytul,title);
    return smtps_start();
}
int poll_wire(unsigned char *out){
    now+=10;wire_len=0;smtps_poll();
    memcpy(out,wire,wire_len);return wire_len;
}
unsigned receive(uint32_t seq,uint32_t ack,int flags,char *src,unsigned n){
    uint8_t buf[1600]={0};tcpip_hdr *p=(void*)buf;
    p->ip.len=htons(n+40);p->ip.vhl=0x45;
    p->ip.srcipaddr=htonl(mail.peer);p->ip.destipaddr=htonl(IpMyConfig.ip);
    p->tcp.seqno=htonl(seq);p->tcp.ackno=htonl(ack);p->tcp.wnd=htons(512);
    p->tcp.headlen=0x50;p->tcp.flags=flags;
    memcpy(buf+40,src,n);
    p->tcp.tcpchksum=htons(netChecksum_udp_tcp(buf+20,n+20,pseudo(n+20)));
    smtp_input(54+n,p);
    return mail.next;
}
