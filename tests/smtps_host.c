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
} Const={.s_Email={{"192.0.2.1","login@test","secret","to@test"}}};
struct {uint32_t ip;} IpMyConfig={0xc0000202};
int email_enc,adr_flash_read,adr_flash_2,RapAddr,delay_funkc[32],wybor_bitowy,debug_smtp,retremail,wysylka_mail;
char email_tytul[40]="Test",info_email[71],b_mail[8000],buf_rx2[4000];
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
#include "smtps.inc"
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
