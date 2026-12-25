// Firebase REST client. Reuses the Ethernet TCP/TLS owner also used by SMTPS.
#pragma GCC push_options
#pragma GCC optimize ("Os")
#include <strings.h>
#include <stdlib.h>
extern void SEND_arp_request(unsigned long, unsigned char *);
extern int scopeBusy(void);
#define FB_TAG 0x46423131u
#define GC Const.google
_Static_assert(sizeof GC==224, "Preserve the UI42 settings layout");
enum { FB_IDLE, FB_DNS, FB_READY, FB_TRANSFER, FB_KEEP };
enum { FB_LOGIN, FB_COMMAND, FB_STATE };
enum { FB_ROW = 192, FB_REPLY = 1024, FB_PORTS = 33 };
static struct {
    uint32_t last, started, dnsTime, address, successes, commandId, authorized;
    uint16_t query, line, status, error, previousPort, bodySize, tokenLength;
    uint32_t remaining;
    uint8_t phase, operation, retries, part, chunked, body, port, commandResult, failedPort, tokenState, suffix;
    uint8_t responseClose, reused;
    const char *result;
} cloud;
// ID token stays in RAM only; no service credentials or token are sent to the browser.
static char firebaseToken[1400];

static const char *firebaseHost(void)
{
    return cloud.operation==FB_LOGIN ? "identitytoolkit.googleapis.com" : GC.host;
}

static int firebaseValid(const struct GoogleSettings *cfg)
{
    return cfg->tag==FB_TAG && cfg->flags<=3 && cfg->interval>=1 &&
           cfg->interval<=3600 && cfg->dns && cfg->host[0] && cfg->device[0] &&
           cfg->apiKey[0] && cfg->email[0] && cfg->password[0];
}

static void firebaseClose(void)
{
    if(!googleActive) return;
    if(mail.connected){
        sessionLog("Firebase","Zamkniecie TCP",0);
        segment(0x14,NULL,0);
    }
    memset(&workspace,0,sizeof workspace);
    memset(&mail,0,sizeof mail);
    PORT_MAIL_S=cloud.previousPort;
    googleActive=smtps_busy=0;
}

void firebaseYieldIdle(void)
{
    if(cloud.phase!=FB_KEEP) return;
    // Closing TLS sends a TCP reset using the Ethernet packet buffer.
    unsigned char header[54];
    unsigned char *frame=Operation_DATA_SRAM+_Net_stack_start;
    memcpy(header,frame,sizeof header);
    firebaseClose();
    memcpy(frame,header,sizeof header);
    cloud.phase=FB_IDLE;
    cloud.last=HAL_GetTick();
}

static void googleEnd(const char *reason,unsigned error)
{
    sessionLog("Firebase",reason,error);
    if(cloud.operation==FB_LOGIN || error==401 || error==403) cloud.tokenLength=0;
    firebaseClose();
    cloud.phase=FB_IDLE;
    cloud.result=reason;
    cloud.error=error;
}

static void firebaseResolve(unsigned operation)
{
    cloud.operation=operation;
    cloud.phase=FB_DNS;
    cloud.retries=0;
}

static void firebaseTransportEnd(const char *reason,unsigned error)
{
    if(cloud.reused){
        sessionLog("Firebase",reason,error);
        sessionLog("Firebase","Ponowne polaczenie",0);
        firebaseClose();
        cloud.reused=0;
        firebaseResolve(cloud.operation);
    }else googleEnd(reason,error);
}

static void firebaseResetHttp(void)
{
    cloud.line=cloud.status=cloud.remaining=cloud.bodySize=0;
    cloud.chunked=cloud.body=cloud.part=cloud.tokenState=0;
    cloud.port=1;
    cloud.suffix=0;
    cloud.responseClose=0;
    mail.pos=mail.length=0;
}

static void firebaseConnect(void)
{
    sessionLog("Firebase","TCP LAN",443);
    cloud.previousPort=PORT_MAIL_S;
    scope_suspend();
    googleActive=smtps_busy=1;
    memset(&workspace,0,sizeof workspace);
    memset(&mail,0,sizeof mail);
    cloud.phase=FB_TRANSFER;
    cloud.reused=0;
    firebaseResetHttp();
    mail.peer=cloud.address;
    if(!init_tls(firebaseHost())){
        googleEnd("Sprawdz RTC",0);
        return;
    }
    br_hmac_drbg_generate(&workspace.tls.client.eng.rng,&mail.tx,sizeof mail.tx);
    do {
        PORT_MAIL_S=49152+(mail.tx&16383);
        if(PORT_MAIL_S!=PORT && PORT_MAIL_S!=Const.mbPort && PORT_MAIL_S!=cloud.previousPort) break;
        mail.tx++;
    } while(1);
    mail.progress=HAL_GetTick();
    mail.sent=mail.progress-2000;
}

#include "google_panel.inc"
static int googleCommandFields(const char *p, const char *end, int32_t *fields)
{
    unsigned count=0;
    while(p < end && count < 12){
        int negative = *p == '-';
        if(negative) p++;
        int32_t value=0;
        unsigned digits=0;
        while(p < end && *p >= '0' && *p <= '9' && digits < 9){
            value = value*10 + (*p++ - '0');
            digits++;
        }
        if(!digits) return 0;
        fields[count++] = negative ? -value : value;
        if(p == end) break;
        if(*p++ != ',' || p == end) return 0;
    }
    if(p != end || count < 4 || fields[0] <= 0) return 0;
    unsigned code = fields[1];
    return code >= 1 && code <= 4 && count == (code == 4 ? 12 : code == 3 ? 6 : 4);
}

static int googlePanelReply(const char *p, const char *end)
{
    if(end-p == 1 && *p == '0') return 1;
    int batch=end-p > 2 && p[0]=='B' && p[1]==';';
    if(batch) p+=2;
    uint32_t id=0;
    unsigned result=1, failed=0;
    for(unsigned apply=0; apply<2; apply++){
        unsigned seen=0;
        const char *part=p;
        while(part<end){
            const char *stop=memchr(part,';',end-part);
            if(!stop) stop=end;
            else if(!batch || stop+1==end) return 0;
            int32_t fields[12];
            if(!googleCommandFields(part,stop,fields) || (id && (uint32_t)fields[0]!=id) ||
               fields[2]<21 || fields[2]>33) return 0;
            id=fields[0];
            unsigned port=fields[2], mask=1u<<(port-21);
            if(seen & mask) return 0;
            seen|=mask;
            if(id != cloud.commandId && result==1){
                result=googlePanelCommand(fields[1],port,fields+3,!apply);
                if(result!=1) failed=port;
            }
            part=stop==end ? end : stop+1;
        }
        if(!id) return 0;
        if(result!=1 || id==cloud.commandId) break;
    }
    if(id!=cloud.commandId){
        cloud.commandId=id;
        cloud.commandResult=result;
        cloud.failedPort=failed;
    }
    return 1;
}


static unsigned firebasePrefix(char *out)
{
    return sprintf(out,"{\"seq\":%lu,\"ts\":{\".sv\":\"timestamp\"},\"ack\":%lu,\"result\":%u,\"failed\":%u,\"ports\":{",
        (unsigned long)(cloud.successes+1),(unsigned long)cloud.commandId,cloud.commandResult,cloud.failedPort);
}

static unsigned firebaseRows(char *out)
{
    char *start=out;
    while(cloud.port<=FB_PORTS && out-start+256<sizeof workspace.tls.output){
        unsigned port=cloud.port++;
        out+=sprintf(out,"%s\"P%u\":\"",port==1?"":",",port);
        char *end=googlePanelRow(out,port);
        unsigned len=end-out;
        if(len>FB_ROW) return 0;
        memset(end,'~',FB_ROW-len);
        out+=FB_ROW;
        *out++='"';
    }
    if(cloud.port>FB_PORTS){
        *out++='}';
        *out++='}';
        cloud.suffix=1;
    }
    return out-start;
}

static void googleWrite(void)
{
    if(cloud.phase==FB_KEEP) return;
    if(mail.pos!=mail.length){write_app();return;}
    char *out=workspace.tls.output;
    unsigned n=0;
    if(cloud.operation==FB_LOGIN){
        if(cloud.part) return;
        char json[220];
        unsigned len=snprintf(json,sizeof json,"{\"email\":\"%s\",\"password\":\"%s\",\"returnSecureToken\":true}",GC.email,GC.password);
        if(len>=sizeof json){googleEnd("Konfiguracja Firebase",0);return;}
        n=sprintf(out,"POST /v1/accounts:signInWithPassword?key=%s HTTP/1.1\r\nHost: %s\r\n"
            "Content-Type: application/json\r\nContent-Length: %u\r\nConnection: close\r\n\r\n%s",
            GC.apiKey,firebaseHost(),len,json);
        memset(json,0,sizeof json);
    }else if(cloud.part==0){
        int state=cloud.operation==FB_STATE;
        n=sprintf(out,"%s /devices/%s/%s.json?%sauth=",state?"PUT":"GET",GC.device,
            state?"state":"command",state?"print=silent&":"");
    }else if(cloud.part==1){
        n=cloud.tokenLength/2;
        memcpy(out,firebaseToken,n);
    }else if(cloud.part==2){
        unsigned offset=cloud.tokenLength/2;
        n=cloud.tokenLength-offset;
        memcpy(out,firebaseToken+offset,n);
    }else if(cloud.part==3){
        if(cloud.operation==FB_STATE){
            char prefix[128];
            unsigned prefixLen=firebasePrefix(prefix);
            // 33 two-digit keys, minus nine single-digit keys and the first comma.
            unsigned bodyLen=prefixLen+FB_PORTS*(FB_ROW+9)-10+2;
            n=sprintf(out," HTTP/1.1\r\nHost: %s\r\nConnection: %s\r\nContent-Type: application/json\r\n"
                "Content-Length: %u\r\n\r\n%s",GC.host,GC.interval<=3?"keep-alive":"close",bodyLen,prefix);
        }else n=sprintf(out," HTTP/1.1\r\nHost: %s\r\nConnection: keep-alive\r\nAccept: application/json\r\n\r\n",GC.host);
    }else if(cloud.operation==FB_STATE && !cloud.suffix){
        n=firebaseRows(out);
    }else return;
    if(!n || n>=sizeof workspace.tls.output){googleEnd("Zadanie Firebase",0);return;}
    if(!cloud.part) sessionLog("Firebase",cloud.operation==FB_LOGIN ? "POST logowanie" :
        cloud.operation==FB_COMMAND ? "GET polecenie" : "PUT stan",0);
    if(cloud.part<4) cloud.part++;
    mail.pos=0;
    mail.length=n;
    write_app();
}

static int firebaseTokenByte(unsigned c)
{
    static const char key[]="\"idToken\"";
    if(cloud.tokenState<sizeof key-1){
        cloud.tokenState=c==key[cloud.tokenState] ? cloud.tokenState+1 : c=='"';
    }else if(cloud.tokenState==sizeof key-1){
        if(c==':') cloud.tokenState++;
        else if(c!=' ' && c!='\r' && c!='\n' && c!='\t') return 0;
    }else if(cloud.tokenState==sizeof key){
        if(c=='"') cloud.tokenState++;
        else if(c!=' ' && c!='\r' && c!='\n' && c!='\t') return 0;
    }else if(cloud.tokenState==sizeof key+1){
        if(c=='"'){cloud.tokenState++;return cloud.tokenLength>0;}
        if(!((c>='a' && c<='z') || (c>='A' && c<='Z') || (c>='0' && c<='9') ||
             c=='.' || c=='_' || c=='-') || cloud.tokenLength>=sizeof firebaseToken) return 0;
        firebaseToken[cloud.tokenLength++]=c;
    }
    return 1;
}

static int firebaseCommand(const char *p, const char *end)
{
    if(end-p<13 || *p++!='E') return 0;
    uint32_t expires=0;
    for(unsigned i=0;i<10;i++){
        unsigned digit=*p++-'0';
        if(digit>9 || expires>UINT32_MAX/10 ||
           (expires==UINT32_MAX/10 && digit>UINT32_MAX%10)) return 0;
        expires=10*expires+digit;
    }
    if(*p++!=';') return 0;
    if(expires<=tlsUtc) return 1;
    return googlePanelReply(p,end);
}

static void firebaseApply(void)
{
    unsigned operation=cloud.operation;
    if(operation==FB_LOGIN){
        if(cloud.tokenState!=sizeof "\"idToken\""+2){googleEnd("Token Firebase",0);return;}
        cloud.authorized=HAL_GetTick();
    }else if(operation==FB_COMMAND){
        const char *body=workspace.tls.output;
        unsigned n=cloud.bodySize;
        while(n && (body[n-1]==' ' || body[n-1]=='\r' || body[n-1]=='\n')) n--;
        if(!(n==4 && !memcmp(body,"null",4)) &&
           !(n>=2 && body[0]=='"' && body[n-1]=='"' && firebaseCommand(body+1,body+n-1))){
            googleEnd("Polecenie Firebase",0);return;
        }
    }
    if(operation==FB_STATE){
        cloud.successes++;
        sessionLog("Firebase","Zapis stanu OK",cloud.successes);
        if(GC.interval<=3 && !cloud.responseClose && !mail.peerFin){
            sessionLog("Firebase","Keep-alive",0);
            cloud.phase=FB_KEEP;
            cloud.reused=0;
            cloud.result="OK";
            cloud.error=0;
        }else googleEnd("OK",0);
    }else if(operation==FB_COMMAND && !cloud.responseClose && !mail.peerFin){
        // The entire GET response has been consumed. Keep TCP and TLS state.
        cloud.operation=FB_STATE;
        cloud.reused=1;
        firebaseResetHttp();
    }else{
        firebaseClose();
        firebaseResolve(operation==FB_LOGIN && (GC.flags&2) ? FB_COMMAND : FB_STATE);
    }
}

static void googleRead(const unsigned char *data,size_t size)
{
    if(cloud.phase==FB_KEEP){googleEnd("HTTP Firebase",0);return;}
    char *buf=workspace.tls.output;
    while(size && googleActive){
        size--;
        unsigned c=*data++;
        if(!c) goto bad;
        if(cloud.body==2){
            if(cloud.operation==FB_LOGIN){
                if(!firebaseTokenByte(c)) goto bad;
            }else if(cloud.bodySize>=FB_REPLY) goto bad;
            else buf[cloud.bodySize++]=c;
            if(!--cloud.remaining){
                if(!cloud.chunked){firebaseApply();return;}
                cloud.body=3;
            }
            continue;
        }
        unsigned offset=cloud.body ? FB_REPLY : 0;
        char *line=buf+offset;
        if(c!='\n'){
            if(cloud.line>=sizeof workspace.tls.output-offset-1) goto bad;
            line[cloud.line++]=c;
            continue;
        }
        if(cloud.line && line[cloud.line-1]=='\r') cloud.line--;
        line[cloud.line]=0;
        cloud.line=0;
        if(!cloud.body){
            if(!cloud.status){
                if(strncmp(line,"HTTP/1.1 ",9) && strncmp(line,"HTTP/1.0 ",9)) goto bad;
                cloud.responseClose=line[7]=='0';
                cloud.status=atoi(line+9);
                sessionLog("Firebase",cloud.status==401 || cloud.status==403 ?
                    "Blad autoryzacji HTTP" : "HTTP",cloud.status);
                if(cloud.status!=200 && cloud.status!=204) goto bad;
            }else if(!*line){
                if(cloud.status==204 && cloud.operation==FB_STATE && cloud.suffix && mail.pos==mail.length){
                    firebaseApply();return;
                }
                if(cloud.status!=200 || cloud.operation==FB_STATE || mail.pos!=mail.length) goto bad;
                if(cloud.chunked) cloud.body=1;
                else if(cloud.remaining) cloud.body=2;
                else goto bad;
            }else if(!strncasecmp(line,"Connection:",11)){
                const char *value=line+11;
                while(*value){
                    value+=strspn(value," ,\t");
                    unsigned len=strcspn(value," ,\t");
                    if(len==5 && !strncasecmp(value,"close",5)) cloud.responseClose=1;
                    value+=len;
                }
            }else if(!strncasecmp(line,"Content-Length:",15)){
                cloud.remaining=strtoul(line+15,NULL,10);
                if(cloud.remaining>8192) goto bad;
            }else if(!strncasecmp(line,"Transfer-Encoding:",18)){
                if(strcasecmp(line+18," chunked")) goto bad;
                cloud.chunked=1;
            }
        }else if(cloud.body==3){
            if(*line) goto bad;
            cloud.body=1;
        }else if(cloud.body==4){
            // Ignore optional trailers until the terminating empty line.
            if(!*line){firebaseApply();return;}
        }else{
            char *end;
            unsigned long n=strtoul(line,&end,16);
            if(end==line || (*end && *end!=';') || n>8192 ||
               (cloud.operation!=FB_LOGIN && n>FB_REPLY-cloud.bodySize)) goto bad;
            cloud.remaining=n;
            cloud.body=n ? 2 : 4;
        }
    }
    return;
bad:
    googleEnd("HTTP Firebase",cloud.status);
}
static void googleDnsSend(void)
{
    cloud.dnsTime=HAL_GetTick();
    cloud.retries++;
    sessionLog("Firebase","DNS, proba",cloud.retries);
    uint32_t target=IpMyConfig.gateway;
    if((GC.dns & IpMyConfig.netmask)==(IpMyConfig.ip & IpMyConfig.netmask)) target=GC.dns;
    if(arpMatchIp(target)<0){
        SEND_arp_request(target,Operation_DATA_SRAM);
        return;
    }
    uint8_t *q=Operation_DATA_SRAM+42;
    memset(q,0,12);
    mbPut(q,++cloud.query);
    q[2]=1;
    q[5]=1;
    unsigned n=12;
    const char *name=firebaseHost();
    while(*name){
        unsigned len=strcspn(name,".");
        q[n++]=len;
        memcpy(q+n,name,len);
        n+=len;
        name+=len;
        if(*name) name++;
    }
    memcpy(q+n,"\0\0\1\0\1",5);
    udpSend(IpMyConfig.ip,GC.dns,53052,53,n+5,q,0);
}

static unsigned skipDnsName(const uint8_t *p,unsigned n,unsigned i)
{
    while(i<n){
        unsigned len=p[i++];
        if(!len) return i;
        if(len>=192) return i+1;
        if(len>63) break;
        i+=len;
    }
    return n+1;
}

static void googleDnsReceive(const uint8_t *frame,unsigned length)
{
    if((cloud.phase!=FB_DNS) || !cloud.retries || length<54) return;
    const struct netEthIpHeader *hdr=(const void*)frame;
    const uint8_t *q=frame+42;
    unsigned n=length-42;
    if(htonl(hdr->ip.srcipaddr)!=GC.dns || htonl(hdr->ip.destipaddr)!=IpMyConfig.ip ||
       mbGet(frame+34)!=53 || mbGet(frame+36)!=53052 || mbGet(frame+38)!=n+8 ||
       mbGet(q)!=cloud.query || (mbGet(q+2)&0x820f)!=0x8000 || mbGet(q+4)!=1) return;
    unsigned i=skipDnsName(q,n,12)+4;
    for(unsigned a=0;a<mbGet(q+6);a++){
        i=skipDnsName(q,n,i);
        if(i+10>n) return;
        unsigned len=mbGet(q+i+8);
        if(i+10+len>n) return;
        if(mbGet(q+i)==1 && mbGet(q+i+2)==1 && len==4){
            unsigned ip=mbGet(q+i+10)*65536u+mbGet(q+i+12);
            if(!ip) return;
            cloud.address=ip;
            sessionLog("Firebase","DNS OK",0);
            cloud.phase=FB_READY;
            cloud.retries=0;
            return;
        }
        i+=10+len;
    }
}


static void googlePoll(void)
{
    if(!firebaseValid(&GC) || !(GC.flags&1)) return;
    uint32_t now=HAL_GetTick();
    if(cloud.phase==FB_KEEP){
        if(delay_funkc[14] || delay_funkc[17] || (wybor_bitowy&0x0800)){
            firebaseYieldIdle();
            return;
        }
        if(now-cloud.last<GC.interval*1000u || http_wstrz) return;
        if(now-cloud.authorized<3300000 && IpMyConfig.ip && IpMyConfig.gateway){
            cloud.last=cloud.started=now;
            cloud.phase=FB_TRANSFER;
            cloud.operation=(GC.flags&2) ? FB_COMMAND : FB_STATE;
            cloud.reused=1;
            firebaseResetHttp();
            return;
        }
        // The next cycle must use a fresh login or wait for Ethernet.
        firebaseClose();
        cloud.phase=FB_IDLE;
    }
    if(cloud.phase==FB_IDLE){
        if(cloud.result && now-cloud.last<GC.interval*1000u) return;
        if(!IpMyConfig.ip || !IpMyConfig.gateway || smtps_busy || email_enc || http_wstrz || scopeBusy()) return;
        cloud.last=cloud.started=now;
        if(now-cloud.authorized>=3300000) cloud.tokenLength=0;
        firebaseResolve(!cloud.tokenLength ? FB_LOGIN : (GC.flags&2) ? FB_COMMAND : FB_STATE);
        cloud.query=now^DWT->CYCCNT;
    }
    if(now-cloud.started>=45000){googleEnd("Timeout Firebase",0);return;}
    if(smtps_busy || email_enc || http_wstrz || scopeBusy()) return;
    if(cloud.phase==FB_READY) firebaseConnect();
    else if(cloud.phase==FB_DNS && (!cloud.retries || now-cloud.dnsTime>=2500)){
        if(cloud.retries>=3) googleEnd("DNS Firebase",0);
        else googleDnsSend();
    }
}
#pragma GCC pop_options
