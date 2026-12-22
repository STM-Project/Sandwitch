// Ethernet client for the H753 Google Apps Script. Only one TLS owner at a time.
#pragma GCC push_options
#pragma GCC optimize ("Os")
#include <strings.h>
#include <stdlib.h>
extern void SEND_arp_request(unsigned long, unsigned char *);
extern int scopeBusy(void);
extern char *googleRedirectBuffer(void);
#define GOOGLE_TAG 0x474f4f31u
#define GOOGLE_PANEL 4u
#define GOOGLE_REPLY_LIMIT 1024u
#define GC Const.google
#define GENGINE (&workspace.tls.client.eng)
#define REDIRECT_HOST "script.googleusercontent.com"
static const char *const googleHosts[]={"script.google.com",REDIRECT_HOST};
enum GooglePhase { IDLE_GOOGLE, DNS_POST, DNS_GET, READY_POST, POST_GOOGLE, READY_GET, GET_GOOGLE };
static struct {
    enum GooglePhase phase;
    uint32_t last, started, dnsTime, address[2], successes;
    uint32_t commandId;
    uint8_t commandResult, port, failedPort;
    uint16_t query, line, status, error, previousPort;
    uint16_t remaining, bodySize;
    uint8_t retries, sent, chunked, body, location;
    char nonce[33];
    const char *result;
} cloud;

static int googleValid(const struct GoogleSettings *cfg)
{
    return cfg->tag==GOOGLE_TAG && cfg->flags<=7 && cfg->relay>=21 && cfg->relay<=33 &&
           cfg->interval>=1 && cfg->interval<=3600 && cfg->dns &&
           cfg->deployment[0] && cfg->device[0] && !cfg->deployment[111] && !cfg->device[32] &&
           cfg->token[63] && !cfg->token[64];
}

static unsigned googleSensorChannels(unsigned port)
{
    if(port < 1 || port > 20 || !panelVisible(port)) return 0;
    unsigned mode=Const.s_GPIO[port-1].val;
    return mode==9 ? 3 : (mode==2 || mode==3) ? 1 : 0;
}

static int googleRelay(void)
{
    if(!panelVisible(GC.relay) || Const.s_GPIO[GC.relay-1].val!=0) return -1;
    return mbOutput(GC.relay);
}

static void googleEnd(const char *reason,unsigned error)
{
    if(googleActive){
        if(mail.connected) segment(0x14,NULL,0);
        memset(&workspace,0,sizeof workspace);
        memset(&mail,0,sizeof mail);
        memset(googleRedirectBuffer(),0,820);
        PORT_MAIL_S=cloud.previousPort;
        googleActive=smtps_busy=0;
    }
    cloud.phase=IDLE_GOOGLE;
    cloud.result=reason;
    cloud.error=error;
}

static void googleConnect(unsigned redirect)
{
    if(redirect && mail.connected) segment(0x14,NULL,0);
    memset(&mail,0,sizeof mail);
    memset(&workspace,0,sizeof workspace);
    cloud.phase=redirect ? GET_GOOGLE : POST_GOOGLE;
    cloud.sent=cloud.line=cloud.status=cloud.chunked=cloud.body=0;
    cloud.location=cloud.remaining=cloud.bodySize=0;
    mail.peer=cloud.address[redirect];
    if(!init_tls(googleHosts[redirect])){
        googleEnd("Sprawdz RTC",0);
        return;
    }
    br_hmac_drbg_generate(&GENGINE->rng,&mail.tx,sizeof mail.tx);
    do {
        PORT_MAIL_S=49152+(mail.tx&16383);
        if(PORT_MAIL_S!=PORT && PORT_MAIL_S!=Const.mbPort && PORT_MAIL_S!=cloud.previousPort) break;
        mail.tx++;
    } while(1);
    mail.progress=HAL_GetTick();
    mail.sent=mail.progress-2000;
}

#include "google_panel.inc"

// A fixed wire width gives Content-Length before any measurements are read.
// The unused part of each row is padded after its terminating dot.
enum { GOOGLE_ROW_WIDTH = 192, GOOGLE_PANEL_PORTS = 33 };

static int googlePanelPost(char *out)
{
    enum { capacity = sizeof workspace.tls.output };
    int header = snprintf(out, capacity, "POST /macros/s/%s/exec HTTP/1.1\r\nHost: script.google.com\r\n"
        "Content-Type: application/x-www-form-urlencoded\r\nContent-Length: 0000\r\n"
        "Connection: close\r\n\r\n", GC.deployment);
    if(header < 0 || header >= capacity) return 0;
    int length = snprintf(out+header, capacity-header, "token=%s&device=%s&nonce=%s&v=2&ack=%lu&result=%u&failed=%u&next=1&full=1&batch=1&rows=",
        GC.token, GC.device, cloud.nonce, (unsigned long)cloud.commandId, cloud.commandResult, cloud.failedPort);
    if(length < 0 || length >= capacity-header) return 0;
    unsigned size = length + GOOGLE_ROW_WIDTH*GOOGLE_PANEL_PORTS;
    char *field = strstr(out, "Content-Length: ") + sizeof "Content-Length: " - 1;
    for(int i=3; i>=0; i--){ field[i] = '0' + size%10; size /= 10; }
    cloud.port=1;
    return header+length;
}

static unsigned googlePanelBody(char *out)
{
    // At most 120 characters of encoded names, or one name and the timer
    // fields (eight uint32 values) or counter fields. Each row fits in 192 B.
    unsigned used=0;
    while(cloud.port <= GOOGLE_PANEL_PORTS && used+GOOGLE_ROW_WIDTH < sizeof workspace.tls.output){
        char *end=googlePanelRow(out+used,cloud.port++);
        unsigned width=end-(out+used);
        if(width > GOOGLE_ROW_WIDTH) return 0;
        memset(end,'~',GOOGLE_ROW_WIDTH-width);
        used+=GOOGLE_ROW_WIDTH;
    }
    return used;
}

// Reply: STM32CLOUD2:<nonce>:0 or :id,operation,port,values.
// IDs are positive integers of at most nine digits. A repeated ID returns
// the previous result without touching the outputs or Flash again.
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

static void googleWrite(void)
{
    if(cloud.sent){
        if(cloud.phase==POST_GOOGLE && (GC.flags & GOOGLE_PANEL) &&
           mail.pos==mail.length && cloud.port<=GOOGLE_PANEL_PORTS){
            unsigned length=googlePanelBody(workspace.tls.output);
            if(!length){googleEnd("Dane panelu",0);return;}
            mail.pos=0;
            mail.length=length;
        }
        write_app();
        return;
    }
    char *out=workspace.tls.output;
    int length;
    if(cloud.phase==POST_GOOGLE){
        unsigned char random[16];
        br_hmac_drbg_generate(&GENGINE->rng,random,sizeof random);
        for(unsigned j=0;j<16;j++) sprintf(cloud.nonce+2*j,"%02x",random[j]);
        if(GC.flags & GOOGLE_PANEL) length=googlePanelPost(out);
        else {
            unsigned port=GC.reserved[0] ? GC.reserved[0] : 1;
            unsigned channels=GC.reserved[1] ? GC.reserved[1] : 1;
            int temp=(channels&1) ? (int16_t)mbMeasurement(32+port) : 32767;
            unsigned humidity=(channels&2) ? mbMeasurement(65+port) : 32767;
            int i=googleRelay();
            if((!GC.reserved[0] && (temp < -800 || temp > 1500)) || i<0){
                googleEnd("Sprawdz czujnik i przekaznik",0);
                return;
            }
            char *form=out+700;
            int n=sprintf(form,"token=%s&device=%s&temperature10=%d&relayAck=%u&nonce=%s",
                GC.token,GC.device,temp,(Const.s_WY[0].val>>i)&1,cloud.nonce);
            if(GC.reserved[0])
                n+=sprintf(form+n,"&sensorPort=%u&channels=%u&humidity10=%u&relayPort=%u",
                    port,channels,humidity,GC.relay);
            length=snprintf(out,700,"POST /macros/s/%s/exec HTTP/1.1\r\nHost: script.google.com\r\n"
                "Content-Type: application/x-www-form-urlencoded\r\nContent-Length: %d\r\n"
                "Connection: close\r\n\r\n%s",GC.deployment,n,form);
            memset(form,0,400);
            if(length>=700){googleEnd("POST",0);return;}
        }
    }else{
        length=snprintf(out,1100,"GET %s HTTP/1.1\r\nHost: " REDIRECT_HOST "\r\nConnection: close\r\n\r\n",googleRedirectBuffer());
    }
    if(length<=0 || length>=1100){googleEnd("HTTP",0);return;}
    mail.length=length;
    cloud.sent=1;
    write_app();
}

// Line-by-line response processing keeps long Google headers out of RAM.
static void googleApply(void)
{
    char *s=workspace.tls.output;
    if(GC.flags & GOOGLE_PANEL){
        if(cloud.bodySize < 46 || memcmp(s,"STM32CLOUD2:",12) || memcmp(s+12,cloud.nonce,32) ||
           s[44] != ':' || !googlePanelReply(s+45,s+cloud.bodySize)){
            googleEnd("Odpowiedz Apps Script",0);
            return;
        }
        cloud.successes++;
        googleEnd("OK",0);
        return;
    }
    if(cloud.bodySize!=46 || memcmp(s,"STM32CLOUD1:",12) || memcmp(s+12,cloud.nonce,32) ||
       s[44]!=':' || (s[45]!='0' && s[45]!='1')){
        googleEnd("Odpowiedz Apps Script",0);
        return;
    }
    if(GC.flags&2){
        int i=googleRelay();
        if(i<0 || !mbWritable(GC.relay)){googleEnd("Blokada wyjscia",0);return;}
        unsigned bit=1u<<i, old=Const.s_WY[0].val;
        unsigned next=s[45]=='1' ? old|bit : old&~bit;
        if(next!=old){
            Const.s_WY[0].val=next;
            if(!GPIO_PK(i)){
                Const.s_WY[0].val=old;
                googleEnd("GPIO",0);
                return;
            }
        }
    }
    cloud.successes++;
    googleEnd("OK",0);
}

static int googleHeader(char *line)
{
    if(!cloud.status){
        if(strncmp(line,"HTTP/1.1 ",9) && strncmp(line,"HTTP/1.0 ",9)) return 0;
        cloud.status=atoi(line+9);
        return cloud.status==200 || (cloud.phase==POST_GOOGLE && (cloud.status==302 || cloud.status==303));
    }
    if(!*line){
        if(cloud.status!=200){
            if(!cloud.location) return 0;
            cloud.phase=READY_GET;
        }else if(cloud.chunked && !cloud.remaining) cloud.body=1;
        else if(!cloud.chunked && cloud.remaining) cloud.body=2;
        else return 0;
    }else if(!strncasecmp(line,"Location:",9)){
        char *url=line+9;
        while(*url==' ') url++;
        static const char origin[]="https://" REDIRECT_HOST;
        if(cloud.location || strncmp(url,origin,sizeof origin-1)) return 0;
        char *path=url+sizeof origin-1;
        if(*path!='/' || strlen(path)>=820) return 0;
        for(char *p=path;*p;p++) if(*p<=32 || *p>=127 || *p=='#' || *p=='\\') return 0;
        strcpy(googleRedirectBuffer(),path);
        cloud.location=1;
    }else if(cloud.status==200 && !strncasecmp(line,"Content-Length:",15)){
        const char *start=line+15;
        char *end;
        unsigned long length=strtoul(start,&end,10);
        if(cloud.remaining || end==start || *end || length<46 ||
           length>((GC.flags & GOOGLE_PANEL) ? GOOGLE_REPLY_LIMIT : 46)) return 0;
        cloud.remaining=length;
    }else if(cloud.status==200 && !strncasecmp(line,"Transfer-Encoding:",18)){
        char *value=line+18;
        while(*value==' ') value++;
        if(strcasecmp(value,"chunked")) return 0;
        cloud.chunked=1;
    }
    return 1;
}

static void googleRead(const unsigned char *data,size_t size)
{
    char *buf=workspace.tls.output;
    while(size-- && googleActive && cloud.phase!=READY_GET){
        unsigned c=*data++;
        if(!cloud.sent || mail.pos!=mail.length || !c ||
           (cloud.phase==POST_GOOGLE && (GC.flags & GOOGLE_PANEL) && cloud.port<=GOOGLE_PANEL_PORTS)) goto bad;
        if(cloud.body==2){
            buf[cloud.bodySize++]=c;
            if(!--cloud.remaining){
                if(!cloud.chunked){googleApply();return;}
                cloud.body=3;
            }
            continue;
        }
        unsigned offset=cloud.body ? GOOGLE_REPLY_LIMIT : 128u;
        char *line=buf+offset;
        if(c!='\n'){
            if(cloud.line<sizeof workspace.tls.output-offset-1) line[cloud.line++]=c;
            else if(cloud.body || !strncasecmp(line,"Location:",9)) goto bad;
            continue;
        }
        if(cloud.line && line[cloud.line-1]=='\r') cloud.line--;
        line[cloud.line]=0;
        cloud.line=0;
        if(!cloud.body){
            if(!googleHeader(line)) goto bad;
        }else if(cloud.body==3){
            if(*line) goto bad;
            cloud.body=1;
        }else if(cloud.body==4){
            if(*line) goto bad;
            googleApply();
            return;
        }else{
            char *end;
            unsigned long n=strtoul(line,&end,16);
            if(end==line || *end || n>((GC.flags & GOOGLE_PANEL) ? GOOGLE_REPLY_LIMIT : 46u)-cloud.bodySize) goto bad;
            cloud.remaining=n;
            cloud.body=n ? 2 : 4;
        }
    }
    return;
bad:
    googleEnd("HTTP Google",cloud.status);
}

static void googleDnsSend(void)
{
    cloud.dnsTime=HAL_GetTick();
    cloud.retries++;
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
    const char *name=googleHosts[cloud.phase==DNS_GET];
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
    if((cloud.phase!=DNS_POST && cloud.phase!=DNS_GET) || !cloud.retries || length<54) return;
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
            cloud.address[cloud.phase==DNS_GET]=ip;
            cloud.phase=cloud.phase==DNS_POST ? DNS_GET : READY_POST;
            cloud.retries=0;
            return;
        }
        i+=10+len;
    }
}

static void googlePoll(void)
{
    if(!googleValid(&GC) || !(GC.flags&1)) return;
    uint32_t now=HAL_GetTick();
    if(cloud.phase==IDLE_GOOGLE){
        if(cloud.result && now-cloud.last<GC.interval*1000u) return;
        if(!IpMyConfig.ip || !IpMyConfig.gateway || smtps_busy || email_enc || http_wstrz || scopeBusy()) return;
        cloud.last=cloud.started=now;
        if(!(GC.flags & GOOGLE_PANEL)){
            int value=(int16_t)mbMeasurement(33);
            if(!GC.reserved[0] && (value < -800 || value>1500)){googleEnd("P1 poza zakresem",0);return;}
            if(googleRelay()<0){googleEnd("Tryb przekaznika",0);return;}
        }
        if(arpMatchIp(IpMyConfig.gateway)<0){
            SEND_arp_request(IpMyConfig.gateway,Operation_DATA_SRAM);
        }
        cloud.phase=DNS_POST;
        cloud.retries=0;
        cloud.query=now^DWT->CYCCNT;
    }
    if(now-cloud.started>=45000){googleEnd("Timeout Google",0);return;}
    if(cloud.phase==READY_GET){googleConnect(1);return;}
    if(smtps_busy || email_enc || http_wstrz || scopeBusy()) return;
    if(cloud.phase==READY_POST){
        cloud.previousPort=PORT_MAIL_S;
        googleActive=smtps_busy=1;
        scope_suspend();
        googleConnect(0);
    }else if(!cloud.retries || now-cloud.dnsTime>=2500){
        if(cloud.retries>=3) googleEnd("DNS",0);
        else googleDnsSend();
    }
}
#pragma GCC pop_options
