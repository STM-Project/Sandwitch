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
#define _Size_we 18
struct __attribute__((packed)) s_termostat {int16_t prog,hist; uint16_t nr_temp,czas_reak; uint8_t akt;};
struct __attribute__((packed)) s_timer {
    uint32_t godzON1,godzON2,godzON3,godzON4,godzOF1,godzOF2,godzOF3,godzOF4;
    uint8_t akt;
};
static struct { uint8_t wsk_termost[13]; uint16_t delay_termost[13]; } Var;
static unsigned char t_we[_Size_we];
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
        uint8_t reserved[2];
    } google;
    unsigned mbPort;
    struct {unsigned val; unsigned char nazwa[30];} s_GPIO[33];
    struct {uint16_t val;} s_WY[1];
    struct {unsigned char nazwa[30];} s_PK[13],s_WE[_Size_we],s_Czujki[36];
    struct {unsigned duty;} s_PWM[3];
    struct {unsigned char jm[6];} s_TT[2];
    struct {unsigned char jedn[6];} s_Imp[4];
    struct s_timer s_Tim[13];
    struct s_termostat s_Term[13];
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
static unsigned mbMeasurement(unsigned a){return a==33 ? 215 : 32767;}
static int panelVisible(unsigned p){return 1;}
static int mbOutput(unsigned p){return p==28 ? 0 : p<21 ? -1 : (p-20)%13;}
static int mbWritable(unsigned p){return p==28 || p==21;}
char KolorTemp(int i){assert(i>=0);return '1';}
static int WyszukajNrCzujkiDlaPortu(unsigned p){return -1;}
static int WyszukajNrCzujkiDlaPortu_2(unsigned p){return -1;}
static void GPIO_PWM(int i){assert(!i);}
static int GPIO_PK(int i){assert(!i);return 1;}
void SEND_arp_request(unsigned long ip,unsigned char *frame){assert(0);}
#define arpMatchIp(addr) 1
#define udpSend(...)
#include "google.inc"
#include "google_web.inc"
void check_google_panel(void){
    GC.flags=7;
    strcpy(GC.deployment,"example");
    strcpy(GC.device,"test");
    Const.s_GPIO[0].val=3;
    memcpy(Const.s_GPIO[0].nazwa,"Room",4);
    Const.s_GPIO[20].val=1;
    Const.s_GPIO[27].val=0;
    Const.s_GPIO[28].val=10;
    Const.s_GPIO[29].val=11;
    char *frame=workspace.tls.output;
    for(unsigned port=2; port<=16; ++port)
        memset(Const.s_GPIO[port-1].nazwa,'A',30);
    int n=googlePanelPost(frame);
    char *body=strstr(frame,"\r\n\r\n")+4;
    assert(n>0 && strstr(body,"&full=1&batch=1&rows="));
    assert(atoi(strstr(frame,"Content-Length: ")+16)==n-(body-frame)+33*192);
    unsigned port=1;
    while(cloud.port<=33){
        unsigned bytes=googlePanelBody(frame);
        assert(bytes && bytes<sizeof workspace.tls.output && bytes%192==0);
        for(unsigned offset=0; offset<bytes; offset+=192,port++){
            assert((unsigned)atoi(frame+offset)==port);
            assert(memchr(frame+offset,'.',192));
        }
    }
    assert(port==34);
    const char *replies[]={"1,1,28,1","2,2,21,75","3,3,30,320,16,5",
                           "4,4,29,127,86400,0,0,0,3600,0,0,0"};
    for(unsigned i=0; i<4; i++){
        const char *reply=replies[i];
        assert(googlePanelReply(reply,reply+strlen(reply)));
        assert(cloud.commandId==i+1 && cloud.commandResult==1);
    }
    assert(Const.s_WY[0].val==1 && Const.s_PWM[0].duty==75);
    assert(Const.s_Term[10].prog==320 && Const.s_Term[10].hist==16);
    assert(Const.s_Tim[9].godzON1==86400 && Const.s_Tim[9].godzOF1==3600);
    const char *batch="B;42,2,21,60;42,1,28,0;42,3,30,432,32,18;42,4,29,127,86400,1,2,3,3600,4,5,6";
    assert(googlePanelReply(batch,batch+strlen(batch)));
    assert(cloud.commandId==42 && cloud.commandResult==1 && cloud.failedPort==0);
    assert(!Const.s_WY[0].val && Const.s_PWM[0].duty==60);
    assert(Const.s_Term[10].prog==432 && Const.s_Term[10].czas_reak==18);
    assert(Const.s_Tim[9].godzON2==1 && Const.s_Tim[9].godzOF4==6);
    const char *invalid="B;43,2,21,90;43,1,29,1";
    assert(googlePanelReply(invalid,invalid+strlen(invalid)));
    assert(cloud.commandResult==3 && cloud.failedPort==29 && Const.s_PWM[0].duty==60);
    const char *duplicate="2,2,21,0";
    cloud.commandId=2;
    assert(googlePanelReply(duplicate,duplicate+strlen(duplicate)));
    assert(Const.s_PWM[0].duty==60);
    const char *bad="5,2,21,101", *blocked="6,1,29,0", *truncated="7,4,29,127";
    assert(googlePanelReply(bad,bad+strlen(bad)) && cloud.commandResult==2);
    assert(googlePanelReply(blocked,blocked+strlen(blocked)) && cloud.commandResult==3);
    assert(!googlePanelReply(truncated,truncated+strlen(truncated)));
    struct GoogleSettings simple;
    Const.s_GPIO[1].val=9;
    Const.s_GPIO[20].val=0;
    assert(googleParse("test,dev,0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"
                       ",8.8.8.8,1,21,3,2,3\r", &simple));
    assert(simple.interval==1 && simple.relay==21 && simple.reserved[0]==2 && simple.reserved[1]==3);
    Const.s_GPIO[1].val=3;
    assert(!googleParse("test,dev,0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"
                        ",8.8.8.8,60,21,3,2,3\r", &simple));
    memset(Const.s_GPIO,0,sizeof Const.s_GPIO);
    Const.s_WY[0].val=0;
    memset(&cloud,0,sizeof cloud);
    memset(&GC,0,sizeof GC);
    memset(&workspace,0,sizeof workspace);
}
void start_cloud_mode(unsigned flags){
    now+=61000;
    char request[220];
    snprintf(request,sizeof request,"GET /google/set HTTP/1.1\r\nX-Google: test,dev,"
        "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"
        ",8.8.8.8,60,28,%u\r\n\r\n",flags);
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
void start_cloud(void){start_cloud_mode(3);}
void prepare_tls_batch(void){
    for(unsigned port=29;port<=32;port++) Const.s_GPIO[port-1].val=10;
}
void check_tls_batch(void){
    for(unsigned port=29;port<=32;port++){
        const struct s_timer *timer=&Const.s_Tim[mbOutput(port)];
        assert(timer->godzON1==86400 && timer->godzOF4==21600);
    }
}
int cloud_ack(void){return cloud.commandId==42 && cloud.commandResult==1;}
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
