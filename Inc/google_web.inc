#pragma GCC push_options
#pragma GCC optimize ("Os")
static const char googlePage[]=MB_HTTP_OK "Content-Type: text/html; charset=utf-8\r\n\r\n"
"<!doctype html><html lang=pl><meta name=viewport content='width=device-width,initial-scale=1'><title>Google · Sandwitch</title>"
"<style>body{background:#15191b;color:white;font:17px/1.5 Arial;max-width:620px;margin:2em auto;padding:0 12px}"
"fieldset{background:#383e41;border:0;border-radius:20px;padding:22px}label{display:block;margin:12px 0;color:#cbff66}"
"input,select{font:inherit;color:#111;background:white;padding:5px;border:0;border-radius:4px}"
"input:not([type=checkbox]){display:block;width:96%}button,a{color:white;background:#126396;border:0;border-radius:9px;padding:10px;font:inherit}</style>"
"<a href=/main>Menu</a><h2>Arkusze Google · Ethernet</h2><p id=info></p><p id=msg></p><button type=button onclick=loadG(false)>Odczytaj ustawienia</button>"
"<form id=formG autocomplete=off><fieldset id=fields disabled>"
"<label><input id=onG type=checkbox> Włącz połączenie z Google</label>"
"<label>Adres wdrożenia /exec lub identyfikator<input id=deploy required></label>"
"<label>DEVICE_ID<input id=deviceG maxlength=32 required pattern='[A-Za-z0-9_\\-]+'></label>"
"<label>DEVICE_TOKEN<input id=secret type=password autocomplete=new-password pattern='[a-fA-F0-9]{64}'></label>"
"<label>Serwer DNS (IPv4)<input id=dnsG required></label>"
"<label>Odstęp między pomiarami i odczytami poleceń (s)<input id=period type=number min=10 max=3600 required></label>"
"<label><input id=panelG type=checkbox> Pełny panel portów (Apps Script v2)</label>"
"<label>Port pomiarowy <select id=sensorG></select></label>"
"<label>Odczyt <select id=channelG></select></label>"
"<label>Przekaźnik <select id=relayG></select></label>"
"<label><input id=controlG type=checkbox> Zezwól na sterowanie i zapis ustawień z Google</label>"
"<p>Pełny panel wymaga nowej wersji Apps Script. W trybie demonstracyjnym pole B2 steruje wybranym przekaźnikiem.</p>"
"<button>Zapisz</button></fieldset></form>"
"<script>let modes='',savedSensor=1;function channels(v){let m=+modes[+sensorG.value-1]||0;channelG.replaceChildren();"
"for(let i=1;i<=3;i++)if((m&i)===i)channelG.add(new Option(['','Temperatura','Wilgotność','Temperatura i wilgotność'][i],i));if((m&v)===v)channelG.value=v}"
"sensorG.onchange=()=>channels();function toggle(){sensorG.disabled=channelG.disabled=relayG.disabled=panelG.checked}panelG.onchange=toggle;"
"function ports(el,v,mask,start){el.replaceChildren();for(let i=0;i<mask.length;i++)if(+mask[i]||(el===relayG&&i+start===v))el.add(new Option('P'+(i+start),i+start));if([...el.options].some(o=>+o.value===v))el.value=v}"
"async function loadG(save){for(let attempt=0;attempt<3;attempt++){try{msg.textContent=save?'Zapisywanie...':'Odczyt ustawien...';let h={'X-IR':'1'};if(save){let id=deploy.value.trim().replace(/^https:\\/\\/script\\.google\\.com/,'').replace(/^\\/macros\\/s\\/([\\w-]+)\\/exec$/,'$1');"
"if(!/^[a-zA-Z0-9_-]{1,111}$/.test(id))throw Error();"
"h['X-Google']=[id,deviceG.value,secret.value,dnsG.value,period.value,relayG.value,+onG.checked+2*controlG.checked+4*panelG.checked,sensorG.value||savedSensor,channelG.value||1].join(',')}"
"let r=await fetch(save?'/google/set':'/google/data',{headers:h,cache:'no-store',signal:AbortSignal.timeout(6000)});"
"if(r.status===503){msg.textContent='Trwa TLS. Spróbuj zapisać za chwilę.';return}if(!r.ok)throw Error();let [id,d,dns,t,p,f,s,n,e,v,sp=1,ch=1,sm='1',rm='0000000100000']=await r.json();"
"deploy.value=id;deviceG.value=d;dnsG.value=dns;period.value=t;onG.checked=f&1;controlG.checked=f&2;panelG.checked=f&4;modes=sm;savedSensor=sp;ports(sensorG,sp,sm,1);channels(ch);ports(relayG,p,rm,21);toggle();"
"secret.value='';secret.required=!id;secret.placeholder=id?'Puste pole zachowuje token':'64 znaki';"
"info.textContent=s+' '+(e||'')+' · Udane wymiany: '+n+' · P'+p+' '+(v<0?'—':v?'ON':'OFF');"
"fields.disabled=false;msg.textContent=save?'Zapisano':'';return}catch{if(attempt<2){await new Promise(r=>setTimeout(r,1500));continue}msg.textContent='Brak odczytu lub blad zapisu. Sprawdz polaczenie i nacisnij Odczytaj ustawienia.'}}}"
"formG.onsubmit=e=>{e.preventDefault();loadG(true)};setTimeout(()=>loadG(false),1500)</script>";
_Static_assert(sizeof googlePage<4900,"Google page too large");

static int googleField(const char **src,char *dst,unsigned capacity,int hex)
{
    const char *p=*src;
    unsigned n=0;
    while(*p!=','){
        unsigned c=*p++;
        int digit=c>='0' && c<='9';
        int letter=(c|32)>='a' && (c|32)<=(hex?'f':'z');
        if(n+1>=capacity || (!digit && !letter && (hex || (c!='-' && c!='_')))) return 0;
        dst[n++]=c;
    }
    dst[n]=0;
    *src=p+1;
    return hex ? n==64 : n>0;
}

static int googleParse(const char *p,struct GoogleSettings *cfg)
{
    memset(cfg,0,sizeof *cfg);
    cfg->tag=GOOGLE_TAG;
    if(!googleField(&p,cfg->deployment,sizeof cfg->deployment,0) ||
       !googleField(&p,cfg->device,sizeof cfg->device,0)) return 0;
    if(*p==',' && googleValid(&GC)){
        memcpy(cfg->token,GC.token,sizeof GC.token);
        p++;
    }else if(!googleField(&p,cfg->token,sizeof cfg->token,1)) return 0;
    const char *end=strchr(p,',');
    unsigned char ip[16]={0};
    if(!end || end-p>=sizeof ip) return 0;
    memcpy(ip,p,end-p);
    cfg->dns=smtp_ip(ip);
    p=end+1;
    unsigned values[5]={0};
    unsigned fields=0;
    for(unsigned i=0;i<5;i++){
        if(*p<'0'||*p>'9') return 0;
        while(*p>='0' && *p<='9'){
            values[i]=values[i]*10+(*p++-'0');
            if(values[i]>(i?255:3600)) return 0;
        }
        fields=i+1;
        if(*p=='\r') break;
        if(i==4 || *p++!=',') return 0;
    }
    if(fields!=3 && fields!=5) return 0;
    if(fields==5){
        if(!values[3] || values[3]>20 || !values[4] || values[4]>3) return 0;
        if((values[2]&5)==1 && (googleSensorChannels(values[3])&values[4])!=values[4]) return 0;
        cfg->reserved[0]=values[3];
        cfg->reserved[1]=values[4];
    }
    cfg->interval=values[0];
    cfg->relay=values[1];
    cfg->flags=values[2];
    return googleValid(cfg) && (!(cfg->flags&1) || (cfg->flags & GOOGLE_PANEL) ||
        (panelVisible(cfg->relay) && !Const.s_GPIO[cfg->relay-1].val &&
         (!(cfg->flags&2) || mbWritable(cfg->relay))));
}

char *googleHttp(const char *request,int header)
{
    static char data[440];
    const char *bad="HTTP/1.0 400 Bad Request\r\nConnection: close\r\n\r\n";
    if(!strncmp(request,"GET /google ",12)) return (char*)googlePage;
    if(!header) return (char*)bad;
    if(!strncmp(request,"GET /google/set ",16)){
        const char *p=strstr(request,"\r\nX-Google: ");
        if(!p) p=strstr(request,"\r\nx-google: ");
        const char *stop=strstr(request,"\r\n\r\n");
        struct GoogleSettings next;
        if(!p || !stop || p>=stop || !googleParse(p+12,&next)) return (char*)bad;
        if(smtps_busy) return "HTTP/1.0 503 Busy\r\nConnection: close\r\n\r\n";
        if(memcmp(&GC,&next,sizeof GC)){
            // Keep the previous settings in the same stack buffer for rollback.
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
            memset(&cloud,0,sizeof cloud);
        }
    }else if(strncmp(request,"GET /google/data ",17)) return (char*)bad;
    int valid=googleValid(&GC);
    unsigned ip=valid?GC.dns:0x08080808;
    int i=valid?googleRelay():-1;
    const char *status=!valid || !(GC.flags&1) ? "OFF" : cloud.phase ? "Wymiana" :
                       cloud.result ? cloud.result : "Oczekiwanie";
    char sensors[21],relays[14];
    for(unsigned p=1;p<=20;p++) sensors[p-1]='0'+googleSensorChannels(p);
    for(unsigned p=21;p<=33;p++) relays[p-21]='0'+(panelVisible(p) && Const.s_GPIO[p-1].val==0);
    sensors[20]=relays[13]=0;
    snprintf(data,sizeof data,MB_HTTP_OK "Content-Type: application/json\r\n\r\n"
        "[\"%s\",\"%s\",\"%u.%u.%u.%u\",%u,%u,%u,\"%s\",%u,%u,%d,%u,%u,\"%s\",\"%s\"]",
        valid?GC.deployment:"",valid?GC.device:"",ip>>24,(ip>>16)&255,(ip>>8)&255,ip&255,
        valid?GC.interval:60,valid?GC.relay:28,valid?GC.flags:0,status,
        (unsigned)cloud.successes,cloud.error,i<0?-1:(Const.s_WY[0].val>>i)&1,
        valid && GC.reserved[0]?GC.reserved[0]:1,valid && GC.reserved[1]?GC.reserved[1]:1,sensors,relays);
    return data;
}
#pragma GCC pop_options
