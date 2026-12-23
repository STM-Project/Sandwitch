#pragma GCC push_options
#pragma GCC optimize ("Os")
static const char firebasePage[]=MB_HTTP_OK "Content-Type: text/html; charset=utf-8\r\nCache-Control: no-store\r\n\r\n"
"<!doctype html><html lang=pl><meta name=viewport content='width=device-width,initial-scale=1'><title>Firebase · Sandwitch</title>"
"<style>body{background:#15191b;color:white;font:17px/1.5 Arial;max-width:620px;margin:2em auto;padding:0 12px}"
"fieldset{background:#383e41;border:0;border-radius:20px;padding:22px}label{display:block;margin:10px 0;color:#cbff66}"
"input:not([type=checkbox]){display:block;width:96%;font:inherit}button{padding:.35rem 1rem}</style>"
"<a href=/main>Menu</a><h2>Firebase · Ethernet</h2><p id=status></p>"
"<form id=settings><fieldset id=fields disabled>"
"<label><input id=enabled type=checkbox> Włącz Firebase</label>"
"<label>Adres Realtime Database<input id=host required></label>"
"<label>Identyfikator Sandwitcha<input id=device maxlength=23 required></label>"
"<label>Firebase Web API key<input id=api maxlength=39 required></label>"
"<label>E-mail konta urządzenia<input id=email type=email maxlength=38 required></label>"
"<label>Hasło konta urządzenia<input id=password type=password maxlength=45 autocomplete=new-password></label>"
"<label>Serwer DNS (IPv4)<input id=dns required></label>"
"<label>Odstęp (s)<input id=period type=number min=1 max=3600 required></label>"
"<label><input id=control type=checkbox> Zezwól na sterowanie z Firebase</label>"
"<button>Zapisz</button></fieldset></form>"
"<script>const id=k=>document.getElementById(k);"
"async function load(save){const status=id('status');try{let h={'X-IR':'1'};"
"if(save){let u=id('host').value.trim().replace(/^https:\\/\\//,'').replace(/\\/$/,'');"
"h['X-Firebase']=[u,id('device').value,id('api').value,id('email').value,id('password').value,id('dns').value,id('period').value,+id('enabled').checked+2*id('control').checked].join(',')}"
"let r=await fetch(save?'/firebase/set':'/firebase/data',{headers:h,cache:'no-store',signal:AbortSignal.timeout(6000)});"
"if(r.status===503){status.textContent='Trwa połączenie TLS. Ponów zapis.';return}if(!r.ok)throw Error();"
"let [host,device,api,email,dns,period,flags,state,count,error]=await r.json();"
"for(let [k,v] of Object.entries({host,device,api,email,dns,period}))id(k).value=v;"
"id('password').value='';id('password').placeholder='Puste pole zachowuje hasło';"
"id('enabled').checked=flags&1;id('control').checked=flags&2;id('fields').disabled=false;"
"status.textContent=(save?'Zapisano · ':'')+state+' · Raporty: '+count+(error?' · Błąd: '+error:'')}"
"catch{status.textContent='Błąd odczytu lub zapisu ustawień.'}}"
"id('settings').onsubmit=e=>{e.preventDefault();load(true)};load(false);</script>";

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
    if(!strncmp(request,"GET /firebase ",14)) return (char*)firebasePage;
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
