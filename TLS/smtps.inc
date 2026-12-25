// Integrated here to use the ENC stack's packet storage and ARP implementation.
#include "shared.h"
#include "roots.h"
#include <stdio.h>
extern void PobierzCzas(uint8_t *);
extern void base64_encode(char *,char *,int);
extern int RaportStanu(int *,int), OdczytZdarzenSmtp(int *), OdczytRejTempSmtp(int);
#pragma GCC push_options
#pragma GCC optimize ("Os")
unsigned smtp_port(void)
{
    const unsigned char *p=Const.s_Email[0].port;
    unsigned val=0;
    for(unsigned i=0;i<6;i++){
        if(!p[i]) return val<=65535?val:0;
        if(p[i]<'0'||p[i]>'9') return 0;
        val=10*val+p[i]-'0';
    }
    return 0;
}
static uint32_t smtp_ip(const unsigned char *p)
{
    uint32_t result=0;
    for(unsigned i=0;i<4;i++){
        unsigned octet=0,count=0;
        while(*p>='0' && *p<='9'){
            octet=octet*10+*p++-'0';
            if(++count>3 || octet>255) return 0;
        }
        if(!count || *p++!=(i<3?'.':0)) return 0;
        result=result*256+octet;
    }
    return result;
}
#define engine (&workspace.tls.client.eng)
int smtps_busy;
#ifdef GOOGLE_CLIENT
static int googleActive;
static uint32_t tlsUtc;
static void firebaseTransportEnd(const char *,unsigned);
static void googleRead(const unsigned char *,size_t);
static void googleWrite(void);
#else
#define googleActive 0
#define firebaseTransportEnd(a,b) ((void)0)
#define googleRead(a,b) ((void)0)
#define googleWrite() ((void)0)
#endif
static unsigned tlsPort(void){return googleActive ? 443 : 465;}
char smtps_log[512];

void queue_email_test(void)
{
    // An active transfer owns both buffers until it finishes.
    if(smtp_port()==465 && !smtps_busy){
        smtps_log[0]=0;
        info_email[0]=0;
    }
    delay_funkc[14]=1;
}

static struct {
    uint32_t peer, tx, next, sent, progress;
    // TCP window <= 65535, pending <= 512, SMTP codes <= 999.
    uint16_t pending, window, code, pos, length;
    uint8_t connected, accepted, stage, digits, multi;
    uint8_t body, last, newline, stuffed, peerFin, synCount, arpPending, tlsReady;
    char user[41], pass[41], recipient[41], title[40];
} mail;
_Static_assert(sizeof workspace.tls.output <= UINT16_MAX, "Check SMTP output counters");
static const char *const stages[]={
    "Powitanie", "EHLO", "AUTH LOGIN", "Login", "Haslo", "MAIL FROM",
    "RCPT TO", "DATA", "Tresc", "QUIT"
};
static void note(const char *what,unsigned n)
{
    sessionLog("SMTPS",n==535 ? "Blad autoryzacji" : what,n);
    size_t off=strlen(smtps_log);
    if(n) snprintf(info_email,sizeof info_email,"SMTPS %s %u",what,n);
    else snprintf(info_email,sizeof info_email,"SMTPS %s",what);
    snprintf(smtps_log+off,sizeof smtps_log-off,"%s\r\n",info_email);
}
static void finish_mail(const char *reason,unsigned n)
{
    if(googleActive){firebaseTransportEnd(reason,n);return;}
    if(mail.accepted){
        if(!strncmp(mail.title,"Pomi",4)){Const.s_Rap[0].start_po=adr_flash_read; delay_funkc[6]=1;}
        if(!strncmp(mail.title,"RejZ",4)){Const.s_Rap[0].start_zd=RapAddr>adr_flash_2?adr_flash_2:RapAddr; delay_funkc[6]=1;}
        note("Przyjeto",250);
    }else note(reason,n);
    memset(&workspace,0,sizeof workspace);
    memset(&mail,0,sizeof mail);
    smtps_busy=email_enc=0;
    delay_funkc[13]=delay_funkc[28]=0;
    wybor_bitowy&=~0x1000;
    if(wysylka_mail) delay_funkc[17]=1;
}
int smtp_hostname(const char *s)
{
    unsigned label=0,dot=0;
    for(unsigned i=0;i<=64;i++){
        unsigned ch=s[i];
        if(!ch || ch=='.'){
            if(!label || s[i-1]=='-') return 0;
            if(!ch) return dot;
            dot=1; label=0;
        }else{
            if(!((ch>='a'&&ch<='z')||(ch>='A'&&ch<='Z')||
                 (ch>='0'&&ch<='9')||(label && ch=='-'))) return 0;
            if(++label>63) return 0;
        }
    }
    return 0;
}
static int init_tls(const char *host)
{
    static const unsigned char seed[32]={
#include "seed.inc"
    };
    static uint32_t serial;
    uint8_t t[7];
    PobierzCzas(t);
    unsigned y=t[0],m=t[1],d=t[2];
    if(y<24||y>99||m<1||m>12||!d||d>31||t[4]>23||t[5]>59||t[6]>59) return 0;
    // BearSSL counts UTC days from year zero. The Sandwitch RTC uses Polish local time.
    static const unsigned short before[]={0,31,59,90,120,151,181,212,243,273,304,334};
    unsigned day=730485+y*365+(y+3)/4+before[m-1]+(m>2 && y%4==0)+d-1;
    unsigned sec=t[4]*3600+t[5]*60+t[6];
    int summer=m>3 && m<=10;
    if((m==3||m==10) && (int)d-(int)((day+6)%7)>=25 && ((day+6)%7 || t[4]>=(m==3?3:2))) summer=m==3;
    sec+=86400-3600*(1+summer);
    if(sec<86400) day--; else sec-=86400;
#ifdef GOOGLE_CLIENT
    tlsUtc=(day-719528u)*86400u+sec;
#endif
    br_ssl_client_context *client=&workspace.tls.client;
    br_x509_minimal_context *cert=&workspace.tls.cert;
    static const uint16_t suites[]={BR_TLS_ECDHE_RSA_WITH_AES_128_GCM_SHA256,BR_TLS_ECDHE_ECDSA_WITH_AES_128_GCM_SHA256};
    br_ssl_client_zero(client);
    br_x509_minimal_init(cert,&br_sha256_vtable,roots,sizeof roots/sizeof roots[0]);
    br_ssl_engine_set_suites(engine,suites,2);
    br_ssl_engine_set_rsavrfy(engine,br_rsa_i31_pkcs1_vrfy);
    br_ssl_engine_set_ec(engine,&br_ec_all_m31);
    br_ssl_engine_set_ecdsa(engine,br_ecdsa_i31_vrfy_asn1);
    br_x509_minimal_set_rsa(cert,br_ssl_engine_get_rsavrfy(engine));
    br_x509_minimal_set_ecdsa(cert,br_ssl_engine_get_ec(engine),br_ssl_engine_get_ecdsa(engine));
    br_ssl_engine_set_hash(engine,br_sha256_ID,&br_sha256_vtable);
    br_x509_minimal_set_hash(cert,br_sha256_ID,&br_sha256_vtable);
    br_ssl_engine_set_hash(engine,br_sha384_ID,&br_sha384_vtable);
    br_x509_minimal_set_hash(cert,br_sha384_ID,&br_sha384_vtable);
    br_ssl_engine_set_x509(engine,&cert->vtable);
    br_ssl_engine_set_prf_sha256(engine,&br_tls12_sha256_prf);
    br_ssl_engine_set_default_aes_gcm(engine);
    br_ssl_engine_set_versions(engine,BR_TLS12,BR_TLS12);
    br_x509_minimal_set_time(cert,day,sec);
    br_ssl_engine_inject_entropy(engine,seed,32);
    br_ssl_engine_set_buffer(engine,workspace.tls.buf,googleActive ? sizeof workspace.tls.buf : 837,0);
    // Mix the private build seed with per-device and per-session inputs.
    uint32_t unique[]={0,0,0,day,sec,
                       ++serial,HAL_GetTick(),DWT->CYCCNT,SysTick->VAL};
    HAL_GetUID(unique);
    br_ssl_engine_inject_entropy(engine,unique,sizeof unique);
    br_ssl_engine_inject_entropy(engine,mail.pass,strlen(mail.pass));
    br_ssl_engine_add_flags(engine,BR_OPT_NO_RENEGOTIATION);
    return br_ssl_client_reset(client,host,0);
}
static uint32_t pseudo(unsigned len)
{
    uint32_t a=IpMyConfig.ip,b=mail.peer;
    return (a>>16)+(a&65535)+(b>>16)+(b&65535)+IP_PROTO_TCP+len;
}
static void segment(unsigned flags,const void *bytes,unsigned n)
{
    struct netTcpHeader *tcp=(void *)&Operation_DATA_SRAM[_Net_stack_start+34];
    memset(tcp,0,20);
    tcp->srcport=htons(PORT_MAIL_S);
    tcp->destport=htons(tlsPort());
    tcp->seqno=htonl(mail.tx);
    tcp->ackno=htonl(mail.next);
    tcp->flags=flags;
    tcp->headlen=0x50;
    tcp->wnd=htons(536);
    if(n) memcpy((uint8_t*)tcp+20,bytes,n);
    tcp->tcpchksum=htons(netChecksum_udp_tcp((void*)tcp,20+n,pseudo(20+n)));
    ipSend(IpMyConfig.ip,mail.peer,IP_PROTO_TCP,20+n,(void*)tcp,0);
}
static int address_ok(const char *s)
{
    return strchr(s,'@') && !strpbrk(s,"<> \r\n");
}
static const unsigned char *smtpRecipient(unsigned who)
{
    const struct s_skrzynki *box=&Const.s_Email[0];
    const unsigned char *to[]={box->odb1,box->odb2,box->odb3,box->odb4,box->odb5,box->odb6,box->odb7,box->odb8};
    return to[who>=1 && who<=8?who-1:0];
}
int smtps_start(void)
{
    const struct s_skrzynki *box=&Const.s_Email[0];
    if(smtps_busy) return 0;
    smtps_busy=email_enc=1;
    scope_suspend();
    strcpy(smtps_log,"HTTP/1.0 200 OK\r\nContent-Type: text/plain\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n");
    delay_funkc[13]=delay_funkc[28]=debug_smtp=retremail=0;
    memcpy(mail.user,box->nad,40);
    memcpy(mail.pass,box->has,40);
    memcpy(mail.title,email_tytul,39);
    unsigned who=!strcmp(mail.title,"Test")?1:wysylka_mail;
    if(!strcmp(mail.title,"Zdarzenie")) note("Zdarzenie, odbiorca",who);
    else if(!strcmp(mail.title,"Test")) note("Test, odbiorca",who);
    memcpy(mail.recipient,smtpRecipient(who),40);
    if(!smtp_hostname((char *)Const.smtp_host) || !*box->ip || !memchr(box->ip,0,sizeof box->ip) || !address_ok(mail.user) ||
       !address_ok(mail.recipient) || !*mail.pass){
        finish_mail("Sprawdz ustawienia LAN",0); return 0;
    }
    mail.peer=smtp_ip(box->ip);
    if(!mail.peer || !init_tls((char *)Const.smtp_host)){
        finish_mail("Sprawdz IP i RTC",0); return 0;
    }
    RapAddr=!strncmp(mail.title,"RejZ",4) ? Const.s_Rap[0].start_zd : 0;
    br_hmac_drbg_generate(&engine->rng,&mail.tx,sizeof mail.tx);
    PORT_MAIL_S=49152+(mail.tx&16383);
    mail.progress=HAL_GetTick();
    mail.sent=mail.progress-2000;
    note("TCP LAN",465);
    return 1;
}

// BearSSL owns unacknowledged ciphertext. Commit only the TCP-acknowledged prefix.
_Static_assert(_Net_stack_start==0 && sizeof Operation_DATA_SRAM>=3500,"Check TLS scratch");
static void smtp_input(unsigned len,tcpip_hdr *p)
{
    unsigned ip=htons(p->ip.len),h=(p->tcp.headlen>>4)*4,flags=p->tcp.flags;
    if(p->ip.vhl!=0x45 || ip+14>len || ip+14>640 || h<20 || ip<20+h || (htons(p->ip.ipoffset)&0x3fff) ||
       htonl(p->ip.srcipaddr)!=mail.peer || htonl(p->ip.destipaddr)!=IpMyConfig.ip ||
       netChecksum_udp_tcp((void*)&p->tcp,ip-20,pseudo(ip-20))) return;
    uint32_t seqno=htonl(p->tcp.seqno),ack=htonl(p->tcp.ackno);
    if(flags&4){
        if(mail.connected?seqno==mail.next:ack==mail.tx+1) finish_mail("TCP RST",0);
        return;
    }
    if(!(flags&16)) return;
    if(!mail.connected){
        if(!(flags&2)||ack!=mail.tx+1) return;
        mail.next=seqno+1; mail.tx=ack;
        mail.connected=1;
        mail.window=htons(p->tcp.wnd);
        mail.progress=HAL_GetTick();
        if(googleActive) sessionLog("Firebase","TLS handshake",0);
        else note("TLS handshake",0);
        segment(16,NULL,0); return;
    }
    if(flags&2){ segment(16,NULL,0); return; }
    unsigned delta=ack-mail.tx;
    if(delta>mail.pending) return;
    mail.window=htons(p->tcp.wnd);
    if(delta){
        br_ssl_engine_sendrec_ack(engine,delta);
        memset(Operation_DATA_SRAM+640,0,3500-640);
        mail.pending-=delta;
        mail.tx=ack;
        mail.progress=HAL_GetTick();
    }
    unsigned n=ip-20-h,skip=mail.next-seqno;
    if(!n && !(flags&1)) return;
    while(skip<n){
        size_t room;
        unsigned char *dst=br_ssl_engine_recvrec_buf(engine,&room);
        if(!dst || !room) break;
        if(room>n-skip) room=n-skip;
        memcpy(dst,(uint8_t*)&p->tcp+h+skip,room);
        br_ssl_engine_recvrec_ack(engine,room);
        // No key material may remain in an Ethernet transmit buffer.
        memset(Operation_DATA_SRAM+640,0,3500-640);
        skip+=room; mail.next+=room;
        mail.progress=HAL_GetTick();
    }
    segment(16,NULL,0);
    if((flags&1) && skip==n){
        if(googleActive && (br_ssl_engine_current_state(engine)&BR_SSL_RECVAPP)) mail.peerFin=1;
        else finish_mail("TCP FIN",0);
    }
}
static void body_part(void)
{
    const char *source;
    unsigned limit=sizeof workspace.tls.output;
    // Reports use the page generator's scratch space. Yield to an active
    // page and retry at the next poll. Test and event mail need no scratch.
    int report=!strncmp(mail.title,"Rapo",4);
    int events=!strncmp(mail.title,"RejZ",4);
    int readings=!strncmp(mail.title,"Pomi",4);
    if(report || events || readings){
        if(http_wstrz) return;
        source=(char *)&buf_rx2[_Size_BufWifi];
        buf_rx2[_Size_BufWifi]=0;
        if(report) mail.last=RaportStanu(&RapAddr,1)==1;
        else if(readings) mail.last=OdczytRejTempSmtp(0)==2;
        else {
            mail.last=(unsigned)RapAddr>=adr_flash_2 || OdczytZdarzenSmtp(&RapAddr)!=1;
            if((unsigned)RapAddr>=adr_flash_2) mail.last=1;
        }
    }
    else {
        mail.last=1;
        source="";
        if(!strcmp(mail.title,"Test")) source="E-mail testowy";
        else if(wysylka_mail>=1 && wysylka_mail<=8){
            source=(char *)b_mail;
            if(limit>_Dlg_buf_Mail) limit=_Dlg_buf_Mail;
        }
    }
    unsigned n=strnlen(source,limit);
    if(n>=limit){finish_mail("Za dlugi fragment",n);return;}
    memcpy(workspace.tls.output,source,n);
    mail.pos=0;mail.length=n;
}
static void response(unsigned code)
{
    static const uint16_t expected[]={220,250,334,334,235,250,250,354,250,221};
    unsigned stage=mail.stage;
    if(expected[stage]!=code && !(stage==6 && code==251)){
        finish_mail(stages[stage],code);return;
    }
    note(stages[stage],code);
    char *out=workspace.tls.output;
    switch(stage){
        case 0: strcpy(out,"EHLO sandwitch\r\n"); break;
        case 1: strcpy(out,"AUTH LOGIN\r\n"); break;
        case 2: case 3:{
            char *value=stage==2?mail.user:mail.pass;
            base64_encode(value,out,strlen(value));
            strcat(out,"\r\n"); break;
        }
        case 4: sprintf(out,"MAIL FROM:<%s>\r\n",mail.user); break;
        case 5: sprintf(out,"RCPT TO:<%s>\r\n",mail.recipient); break;
        case 6: strcpy(out,"DATA\r\n"); break;
        case 7:
            sprintf(out,"From: %s\r\nTo: %s\r\nSubject: Sandwitch %s\r\nContent-Type: text/plain; charset=windows-1250\r\n\r\n",
                    mail.user,mail.recipient,mail.title);
            mail.body=1;break;
        case 8: if(!strcmp(mail.title,"Zdarzenie")) mailEventAccepted();
                mail.accepted=1;strcpy(out,"QUIT\r\n");break;
        case 9: segment(17,NULL,0);finish_mail("QUIT",code);return;
    }
    mail.stage++;
    mail.pos=0;mail.length=strlen(out);
}
// SMTP status lines may span records. Never retain reply text or AUTH payloads in the log.
static void parse_response(const unsigned char *src,size_t len)
{
    while(len--){
        unsigned ch=*src++;
        if(mail.digits<3){
            if(ch<'0'||ch>'9'){finish_mail("SMTP format",0);return;}
            mail.code=10*mail.code+ch-'0';mail.digits++;
        }else if(mail.digits==3){
            if(ch!='-' && ch!=' ' && ch!='\r'){finish_mail("SMTP format",0);return;}
            mail.multi=ch=='-';mail.digits++;
        }else if(ch=='\n'){
            unsigned code=mail.code;
            mail.code=mail.digits=0;
            if(!mail.multi){
                if(len || mail.pos<mail.length || mail.body){finish_mail("SMTP kolejnosc",code);return;}
                response(code);return;
            }
        }
    }
}
static void write_app(void)
{
    if(mail.pos==mail.length){
        if(!mail.body) return;
        if(!mail.last) body_part();
        else{
            strcpy(workspace.tls.output,"\r\n.\r\n");mail.length=5;mail.pos=mail.body=0;
        }
        if(!smtps_busy || mail.pos==mail.length) return;
    }
    size_t room,n=0;
    unsigned char *p=br_ssl_engine_sendapp_buf(engine,&room);
    while(n<room && mail.pos<mail.length){
        unsigned char ch=workspace.tls.output[mail.pos];
        if(mail.body && mail.newline && ch=='.' && !mail.stuffed){
            p[n++]='.';mail.stuffed=1;continue;
        }
        mail.stuffed=0;mail.newline=ch=='\n';
        p[n++]=ch;mail.pos++;
    }
    if(n){
        br_ssl_engine_sendapp_ack(engine,n);
        br_ssl_engine_flush(engine,0);
    }
}
extern void SEND_arp_request(unsigned long, unsigned char *);

// Both Ethernet TLS clients share this connection setup. Never rely on
// arpIpOut's broadcast fallback for an unresolved next hop.
static void tlsConnectPoll(uint32_t now)
{
    uint32_t mask=IpMyConfig.netmask;
    uint32_t target=((mail.peer ^ IpMyConfig.ip) & mask) ? IpMyConfig.gateway : mail.peer;
    if(!target){finish_mail("Brak bramy LAN",0);return;}
    uint32_t elapsed=now-mail.sent;
    if(!mail.arpPending && elapsed<2000) return;
    int missing=arpMatchIp(target)<0;
    if(missing && mail.arpPending && elapsed<2000) return;

    // Refresh a possibly stale entry after the first unanswered SYN.
    if(missing || (!mail.arpPending && mail.synCount==1)){
        unsigned char *frame=Operation_DATA_SRAM+_Net_stack_start;
        memset(frame,0,60);
        sessionLog(googleActive?"Firebase":"SMTPS","ARP",0);
        SEND_arp_request(target,frame);
        mail.arpPending=1;
        mail.sent=now;
        return;
    }
    if(mail.arpPending && elapsed<100) return;
    mail.arpPending=0;
    mail.synCount++;
    sessionLog(googleActive?"Firebase":"SMTPS","TCP SYN",mail.synCount);
    mail.sent=now;
    segment(2,NULL,0);
}

void smtps_poll(void)
{
    if(!smtps_busy) return;
    uint32_t now=HAL_GetTick();
    unsigned state=br_ssl_engine_current_state(engine);
    if(state&BR_SSL_CLOSED){
        int err=br_ssl_engine_last_error(engine);
        finish_mail(err==BR_ERR_X509_BAD_SERVER_NAME?"BearSSL nazwa serwera":
                    err==BR_ERR_X509_EXPIRED?"Certyfikat lub data RTC":
                    err==BR_ERR_X509_NOT_TRUSTED?"Nieznane CA":"BearSSL",err);
        return;
    }
    if(mail.peerFin && !(state&BR_SSL_RECVAPP)){
        finish_mail("TCP FIN",0);
        return;
    }
    if(now-mail.progress>=30000){
        if(mail.connected && mail.stage) note(stages[mail.stage],0);
        if(!mail.connected)
            finish_mail(mail.synCount ? "Timeout TCP SYN" : "Timeout ARP",mail.synCount);
        else finish_mail(mail.stage?"Timeout SMTP":"Timeout TLS/220",0);
        return;
    }
    if(!mail.connected){
        tlsConnectPoll(now);
        return;
    }
    size_t len;
    if(!mail.tlsReady && (state & (BR_SSL_SENDAPP|BR_SSL_RECVAPP))){
        mail.tlsReady=1;
        sessionLog(googleActive?"Firebase":"SMTPS","TLS OK",0);
    }
    if(state&BR_SSL_SENDREC){
        if(mail.pending && now-mail.sent<1500) return;
        unsigned char *p=br_ssl_engine_sendrec_buf(engine,&len);
        if(len>512) len=512;
        if(len>mail.window) len=mail.window;
        if(mail.pending) len=mail.pending;
        if(len){mail.pending=len;mail.sent=now;segment(24,p,len);}
    }else if(state&BR_SSL_RECVAPP){
        unsigned char *p=br_ssl_engine_recvapp_buf(engine,&len);
        if(googleActive) googleRead(p,len);
        else parse_response(p,len);
        if(smtps_busy) br_ssl_engine_recvapp_ack(engine,len);
    }else if(state&BR_SSL_SENDAPP){
        if(googleActive) googleWrite();
        else write_app();
    }
}
#undef engine
#pragma GCC pop_options
