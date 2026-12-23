#include "http_assets.h"
#pragma GCC push_options
#pragma GCC optimize ("Os")
static int firebaseField(const char **src,char *out,unsigned size,const char *allowed)
{
    const char *p=*src;
    unsigned n=0;
    while(*p!=','){
        unsigned c=(unsigned char)*p++;
        if(n+1>=size || c<33 || c>126 || c=='"' || c=='\\' ||
           (allowed && !((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||strchr(allowed,c)))) return 0;
        out[n++]=c;
    }
    out[n]=0;
    *src=p+1;
    return 1;
}

static int firebaseConfig(const char *p,struct GoogleSettings *cfg)
{
    memset(cfg,0,sizeof *cfg);
    cfg->tag=FB_TAG;
    if(!firebaseField(&p,cfg->host,sizeof cfg->host,".-") ||
       !firebaseField(&p,cfg->device,sizeof cfg->device,"-_") ||
       !firebaseField(&p,cfg->apiKey,sizeof cfg->apiKey,"-_") ||
       !firebaseField(&p,cfg->email,sizeof cfg->email,"@._+-") ||
       !firebaseField(&p,cfg->password,sizeof cfg->password,NULL)) return 0;
    const char *last=strchr(cfg->host,'.');
    if(!last || !((strstr(last,".firebasedatabase.app") &&
           !strcmp(strstr(last,".firebasedatabase.app"),".firebasedatabase.app")) ||
           (strstr(last,".firebaseio.com") && !strcmp(strstr(last,".firebaseio.com"),".firebaseio.com")))) return 0;
    if(!cfg->password[0] && firebaseValid(&GC)) memcpy(cfg->password,GC.password,sizeof cfg->password);
    char ip[16];
    if(!firebaseField(&p,ip,sizeof ip,".")) return 0;
    cfg->dns=smtp_ip((unsigned char*)ip);
    char *end;
    unsigned long period=strtoul(p,&end,10);
    if(end==p || *end!=',' || period>3600) return 0;
    cfg->interval=period;
    if(end[1]<'0' || end[1]>'3' || end[2]!='\r') return 0;
    cfg->flags=end[1]-'0';
    return firebaseValid(cfg);
}

char *firebaseHttp(const char *request,int header)
{
    static char data[370];
    const char *bad="HTTP/1.0 400 Bad Request\r\nConnection: close\r\n\r\n";
    if(!strncmp(request,"GET /firebase ",14)) return (char*)HttpFirebase;
    if(!header) return (char*)bad;
    if(!strncmp(request,"GET /firebase/set ",18)){
        const char *p=strstr(request,"\r\nX-Firebase: ");
        if(!p) p=strstr(request,"\r\nx-firebase: ");
        const char *stop=strstr(request,"\r\n\r\n");
        struct GoogleSettings next;
        if(!p || !stop || p>=stop || !firebaseConfig(p+14,&next)) return (char*)bad;
        if(smtps_busy) return "HTTP/1.0 503 Busy\r\nConnection: close\r\n\r\n";
        if(memcmp(&GC,&next,sizeof GC)){
            for(unsigned i=0;i<sizeof GC;i++){
                uint8_t old=((uint8_t*)&GC)[i];
                ((uint8_t*)&GC)[i]=((uint8_t*)&next)[i];
                ((uint8_t*)&next)[i]=old;
            }
            FlashWsadPrg((int)(uintptr_t)&GC,sizeof GC);
            const volatile uint8_t *flash=(void*)_AdrFlashToRAM;
            for(unsigned i=sizeof Const-sizeof GC;i<sizeof Const;i++){
                if(flash[i^3]!=((uint8_t*)&Const)[i]){
                    GC=next;
                    return "HTTP/1.0 500 Flash error\r\nConnection: close\r\n\r\n";
                }
            }
            memset(firebaseToken,0,sizeof firebaseToken);
            memset(&cloud,0,sizeof cloud);
        }
    }else if(strncmp(request,"GET /firebase/data ",19)) return (char*)bad;
    int valid=firebaseValid(&GC);
    unsigned ip=valid?GC.dns:0x08080808;
    snprintf(data,sizeof data,MB_HTTP_OK "Content-Type: application/json\r\nCache-Control: no-store\r\n\r\n"
        "[\"%s\",\"%s\",\"%s\",\"%s\",\"%u.%u.%u.%u\",%u,%u,\"%s\",%lu,%u]",
        valid?GC.host:"",valid?GC.device:"SANDWITCH001",valid?GC.apiKey:"",valid?GC.email:"",
        ip>>24,(ip>>16)&255,(ip>>8)&255,ip&255,valid?GC.interval:1,valid?GC.flags:0,
        (cloud.phase && cloud.phase!=FB_KEEP)?"Wymiana":cloud.result?cloud.result:"OFF",(unsigned long)cloud.successes,cloud.error);
    return data;
}
#pragma GCC pop_options
