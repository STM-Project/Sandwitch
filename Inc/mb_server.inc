// One Ethernet client. No pointers into HTTP, TLS or the receive frame survive dispatch.
#include "port_profile.h"
#include "we.h"
extern int GPIO_PK(int);
extern int WyszukajNrCzujkiDlaPortu(int);
extern int WyszukajNrCzujkiDlaPortu_2(int);
#define MB_TAG 0x4d420100u
#define MB_INVALID 0x7fffu
static struct {
    uint32_t peer,local,seq,next,last,sent;
    uint16_t remote,port,used,pending;
    unsigned char established,retries,closed,mac[6],rx[260],tx[260];
} mb;

_Static_assert(sizeof mb.rx==260 && _Size_we==18 && _Size_wy==13, "Check Modbus map");
static unsigned mbPort(void)
{
    if((Const.mbFlags & ~3u)!=MB_TAG || !(Const.mbFlags&1)) return 0;
    unsigned port=Const.mbPort;
    return port==PORT || port==PORT_MAIL_S ? 0 : port;
}
static unsigned mbGet(const unsigned char *p){return 256u*p[0]+p[1];}
static void mbPut(unsigned char *p,unsigned v){p[0]=v>>8;p[1]=v;}

static int mbOutput(unsigned port)
{
    for(int i=0;i<_Size_wy;i++) if(t_wy[i]==port) return i;
    return -1;
}

static int mbWritable(unsigned port)
{
    int i=mbOutput(port);
    if(port<21 || port>33 || i<0 || !panelVisible(port) || Const.s_Rot[0].ma[i]) return 0;
    unsigned mode=Const.s_GPIO[port-1].val;
    if(mode==1 && port<=23) return 1;
    if(mode!=0) return 0;
    return (Const.logicEnabled&0xfc000000u)!=0xac000000u ||
           !((Const.logicEnabled>>(2*(port-21)))&3);
}

static unsigned mbWord(uint32_t value,unsigned index)
{
    return index&1 ? value&65535 : value>>16;
}

static unsigned mbMeasurement(unsigned address)
{
    // Five banks indexed by physical port, including inactive slots.
    if(address<165){
        unsigned p=1+address%33, mode=Const.s_GPIO[p-1].val;
        if(!panelVisible(p)) return MB_INVALID;
        switch(address/33){
        case 0: return mode;
        case 1:
        case 2: {
            int humidity=address>=66;
            if(!humidity && mode==3 && p<=14){
                int16_t v=Const.s_ADC_pt[p-1].val;
                return v==MB_INVALID ? MB_INVALID : v*10;
            }
            if(mode!=9 && (humidity || mode!=2)) return MB_INVALID;
            int i=humidity ? WyszukajNrCzujkiDlaPortu_2(p) : WyszukajNrCzujkiDlaPortu(p);
            if(i<0 || Var.value[i]==MB_INVALID) return MB_INVALID;
            int v=Var.value[i]*10;
            return (v+(v<0?-8:8))/16;
        }
        case 3:
            if(mode==4 || mode==13){
                for(unsigned i=0;i<_Size_we;i++) if(t_we[i]==p){
                    if(mode==13 && (Var.wsk_we[i]&EOL_ADC_INVALID)) return MB_INVALID;
                    unsigned state=(Var.we[i/16]>>(i%16))&1;
                    if(mode==13 && p<=14) state|=((Var.eol[0]>>i)&1)<<1;
                    return state;
                }
            }
            if(p>=21 && (mode==0 || mode==10 || mode==11 || mode==8)){
                int i=mbOutput(p);
                if(i>=0) return (Const.s_WY[0].val>>i)&1;
            }
            return MB_INVALID;
        default:
            return p<=23 && p>=21 && mode==1 ? Const.s_PWM[p-21].duty : MB_INVALID;
        }
    }
    if(address<171){
        unsigned i=address<167 ? address-165 : (address-167)/2;
        if(!panelVisible(15+i) || Const.s_GPIO[14+i].val!=5)
            return address<167 ? MB_INVALID : mbWord(0x80000000u,address-167);
        unsigned v=Const.s_ADC_TT[i].val;
        if(address<167) return v;
        unsigned row=(v+4)/10; // IntToChar rounds only digits 6..9 up.
        if(row>99) row=99;
        unsigned whole=Const.s_TT[i].dd[row];
        int scaled=(whole&32767)*100+Const.s_TT[i].mm[row];
        return mbWord(whole&32768 ? -scaled : scaled,address-167);
    }
    unsigned offset=address-171, i=offset/14, word=offset%14;
    if(!panelVisible(17+i) || Const.s_GPIO[16+i].val!=7) return 65535;
    uint32_t value;
    if(word<10) value=Const.s_Imp[i].value[word/2];
    else value=word<12 ? Const.s_Imp[i].wart : Const.s_Imp[i].licz;
    return mbWord(value,word);
}

static unsigned mbAnswer(const uint8_t *q,uint8_t *out)
{
    unsigned fn=q[7],error=1;
    memcpy(out,q,8);
    if(mbGet(q+4)!=6) goto exception;
    unsigned start=mbGet(q+8),value=mbGet(q+10);
    if(fn>=1 && fn<=4){
        unsigned limit=fn==1?13:fn==2?18:fn==3?3:227;
        error=3;
        if(!value || value>(fn<=2?2000:125)) goto exception;
        error=2;
        if(start+value>limit) goto exception;
        unsigned bytes=fn<=2?(value+7)/8:2*value;
        mbPut(out+4,3+bytes);
        out[8]=bytes;
        memset(out+9,0,bytes);
        for(unsigned j=0;j<value;j++){
            unsigned a=start+j;
            if(fn<=2){
                unsigned p=fn==1?21+a:t_we[a];
                unsigned state=mbMeasurement(99+p-1);
                if(state!=MB_INVALID && (state&1)) out[9+j/8]|=1u<<(j%8);
            }else mbPut(out+9+2*j,mbMeasurement(fn==3?152+a:a));
        }
        return bytes+9;
    }
    if(fn==5 || fn==6){
        error=2;
        if(start>=(fn==5?13:3) || !(Const.mbFlags&2) || !(Const.mbMask&(1u<<start))) goto exception;
        unsigned p=21+start;
        if(!mbWritable(p) || Const.s_GPIO[p-1].val!=(fn==6)) goto exception;
        error=3;
        if(fn==5){
            if(value && value!=0xff00) goto exception;
            int i=mbOutput(p);
            unsigned old=Const.s_WY[0].val;
            unsigned bit=1u<<i;
            Const.s_WY[0].val=value ? old|bit : old&~bit;
            if(!GPIO_PK(i)){
                Const.s_WY[0].val=old;
                error=4;
                goto exception;
            }
        }else{
            if(value>100) goto exception;
            if(Const.s_PWM[start].duty!=value){
                Const.s_PWM[start].duty=value;
                GPIO_PWM(start);
            }
        }
        memcpy(out+8,q+8,4);
        return 12;
    }
exception:
    mbPut(out+4,3);
    out[7]=fn|128;
    out[8]=error;
    return 9;
}

static uint32_t mbPseudo(uint32_t local,uint32_t peer,unsigned size)
{
    return (local>>16)+(local&65535)+(peer>>16)+(peer&65535)+6+size;
}

// Reuse the NIC scratch frame only during synchronous transmission.
// Never call the HTTP/SMTP send paths or consume their retry slots.
static void mbSend(unsigned flags,unsigned length)
{
    uint8_t *frame=&Operation_DATA_SRAM[_Net_stack_start];
    struct netEthIpHeader *hdr=(void *)frame;
    struct netTcpHeader *tcp=(void *)(frame+34);
    memset(frame,0,54);
    memcpy(frame,mb.mac,6);
    hdr->eth.src=ArpMyAddr.ethaddr;
    hdr->eth.type=htons(ETHTYPE_IP);
    hdr->ip.vhl=0x45;
    hdr->ip.len=htons(40+length);
    hdr->ip.ttl=64;
    hdr->ip.proto=IP_PROTO_TCP;
    hdr->ip.srcipaddr=htonl(mb.local);
    hdr->ip.destipaddr=htonl(mb.peer);
    hdr->ip.ipchksum=netChecksum(&hdr->ip,20);
    tcp->srcport=htons(mb.port);
    tcp->destport=mb.remote;
    tcp->seqno=htonl(mb.seq);
    tcp->ackno=htonl(mb.next);
    tcp->flags=flags;
    tcp->headlen=0x50;
    tcp->wnd=htons(sizeof mb.rx-mb.used);
    if(length) memcpy(frame+54,mb.tx,length);
    tcp->tcpchksum=htons(netChecksum_udp_tcp(frame+34,20+length,mbPseudo(mb.local,mb.peer,20+length)));
    nicSend(54+length,frame);
    mb.sent=HAL_GetTick();
}

static void mbService(void)
{
    if(!mb.port) return;
    uint32_t now=HAL_GetTick();
    if(mb.port!=mbPort() || mb.local!=IpMyConfig.ip || now-mb.last>60000u){
        mb.port=0;
        return;
    }
    if((mb.pending || !mb.established) && now-mb.sent>=1000u){
        if(++mb.retries>4) mb.port=0;
        else mbSend(mb.established?0x18:0x12,mb.pending);
    }
}

static void mbReceive(tcpip_hdr *packet)
{
    struct netTcpHeader *tcp=&packet->tcp;
    unsigned size=htons(packet->ip.len)-20, header=(tcp->headlen>>4)*4;
    uint32_t peer=htonl(packet->ip.srcipaddr),local=IpMyConfig.ip;
    if(!local || htonl(packet->ip.destipaddr)!=local || !peer || !tcp->srcport ||
       netChecksum(&packet->ip,20) ||
       netChecksum_udp_tcp((void *)tcp,size,mbPseudo(local,peer,size))) return;
    uint32_t seq=htonl(tcp->seqno),ack=htonl(tcp->ackno),now=HAL_GetTick();
    unsigned flags=tcp->flags, n=size-header;
    if(mb.port && (mb.peer!=peer || mb.remote!=tcp->srcport)) return;
    if((flags&0x17)==2){
        if(mb.port && (mb.established || seq+1!=mb.next)) return;
        if(!mb.port){
            memset(&mb,0,sizeof mb);
            mb.peer=peer;
            mb.local=local;
            mb.remote=tcp->srcport;
            mb.port=mbPort();
            mb.next=seq+1;
            mb.seq=now*64001u+DWT->CYCCNT;
            memcpy(mb.mac,(uint8_t*)packet-8,6);
        }
        mb.last=now;
        mbSend(0x12,0);
        return;
    }
    if(!mb.port) return;
    if(flags&4){if(seq==mb.next) mb.port=0;return;}
    if(!(flags&16) || (flags&2)) return;
    if(seq!=mb.next){
        mbSend(mb.established?0x10:0x12,mb.pending);
        return;
    }
    if(!mb.established){
        if(ack!=mb.seq+1) return;
        mb.seq=ack;
        mb.established=1;
        mb.retries=0;
    }
    if(ack-mb.seq>mb.pending) return;
    if(ack!=mb.seq){
        mb.pending-=ack-mb.seq;
        memmove(mb.tx,mb.tx+(ack-mb.seq),mb.pending);
        mb.seq=ack;
        mb.retries=0;
    }
    mb.last=now;
    if((mb.closed && n) || n>sizeof mb.rx-mb.used){mbSend(0x10,mb.pending);return;}
    memcpy(mb.rx+mb.used,(uint8_t*)tcp+header,n);
    mb.used+=n;
    mb.next+=n;
    if(flags&1){mb.next++;mb.closed=1;}
    if(!mb.pending && mb.used>=6){
        unsigned total=6+mbGet(mb.rx+4);
        if(mbGet(mb.rx+2) || total<8 || total>sizeof mb.rx){
            mbSend(0x14,0);
            mb.port=0;
            return;
        }
        if(mb.used>=total){
            mb.pending=mbAnswer(mb.rx,mb.tx);
            mb.used-=total;
            memmove(mb.rx,mb.rx+total,mb.used);
            mb.retries=0;
            mbSend(0x18,mb.pending);
            return;
        }
    }
    if(mb.closed && !mb.pending){
        mbSend(0x11,0);
        mb.port=0;
    }else if(n) mbSend(0x10,mb.pending);
}

#define MB_HTTP_OK "HTTP/1.0 200 OK\r\nCache-Control: no-store\r\nConnection: close\r\n"
static const char mbPage[]=MB_HTTP_OK "Content-Type: text/html; charset=utf-8\r\n\r\n"
"<!doctype html><html lang=pl><meta name=viewport content='width=device-width,initial-scale=1'><title>Modbus TCP</title>"
"<style>body{background:#14191c;color:#eee;font:16px/1.6 Arial;max-width:760px;margin:2em auto;padding:0 12px}"
"fieldset{background:#30383d;border:0;border-radius:12px;padding:18px}label{display:inline-block;margin:5px}"
"button,a{color:white;background:#126396;border:0;border-radius:8px;padding:10px}td{padding:4px 12px;border-bottom:1px solid #546069}</style>"
"<a href=/main>Menu</a><h2>Modbus TCP · Ethernet</h2><p id=statusLine></p><button type=button onclick=sync('/modbus/data')>Odczytaj ustawienia</button>"
"<form id=settings><fieldset disabled id=controls><label><input id=enabled type=checkbox> Włącz Modbus TCP</label>"
"<label>Port TCP <input id=portNo type=number min=1 max=65535 required></label><br>"
"<label><input id=writes type=checkbox> Zezwalaj na sterowanie wybranymi wyjściami</label>"
"<div id=outputs></div><p>Zapis tylko dla ręcznych wyjść i PWM bez rotacji. Używaj w zaufanej sieci LAN.</p>"
"<button>Zapisz</button> <output id=result></output></fieldset></form>"
"<h3>Adresy od zera · P = numer portu</h3><table><tr><th>FC<th>Adres<th>Wartość"
"<tr><td>01 / 05<td>P − 21<td>Stan / sterowanie ON/OFF (21–33)"
"<tr><td>02<td>0–17<td>Wejścia 1–14, 17–20"
"<tr><td>03 / 06<td>P − 21<td>PWM 0–100% (21–23)"
"<tr><td>04<td>P − 1<td>Tryb portu"
"<tr><td>04<td>32 + P<td>Temperatura ×10, int16"
"<tr><td>04<td>65 + P<td>Wilgotność ×10"
"<tr><td>04<td>98 + P<td>Stan wejścia lub wyjścia, bit 1 sabotaż EOL"
"<tr><td>04<td>131 + P<td>PWM %"
"<tr><td>04<td>165, 166<td>Napięcie ×100 V (15, 16)"
"<tr><td>04<td>167, 169<td>Po translacji ×100, int32"
"<tr><td>04<td>171, 185, 199, 213<td>Liczniki 17–20, po 7 wartości uint32</table>"
"<p>Liczniki: suma, godzina, dzień, tydzień, miesiąc, mnożnik i dzielnik. Impulsy × mnożnik / dzielnik. Najpierw starsze słowo."
" Brak danych: 32767, dla translacji 0x80000000, dla liczników 0xFFFFFFFF. Jeden klient, bezczynność 60 s.</p>"
"<script>const boxes=[];async function sync(url){for(let attempt=0;attempt<3;attempt++){try{controls.disabled=true;statusLine.textContent='Odczyt lub zapis ustawien...';"
"const r=await fetch(url,{headers:{'X-IR':'1'},cache:'no-store',signal:AbortSignal.timeout(6000)});if(!r.ok)throw Error();"
"const [ip,port,flags,mask,available,active]=await r.json();"
"statusLine.textContent=ip+' · '+(active?'włączony':'wyłączony');"
"portNo.value=port;enabled.checked=flags&1;writes.checked=flags&2;"
"outputs.replaceChildren();boxes.length=0;for(let i=0;i<13;i++){const l=document.createElement('label'),b=document.createElement('input');"
"b.type='checkbox';b.disabled=!(available>>i&1);b.checked=!b.disabled&&(mask>>i&1);l.append(b,' P'+(21+i));outputs.append(l);boxes.push(b)}"
"controls.disabled=false;result.textContent=url.includes('?')?'Zapisano':'';return"
"}catch{if(attempt<2){await new Promise(r=>setTimeout(r,1500));continue}statusLine.textContent='Blad polaczenia lub ustawien. Nacisnij Odczytaj ustawienia.';controls.disabled=!boxes.length}}}"
"settings.onsubmit=e=>{e.preventDefault();const mask=boxes.reduce((v,b,i)=>v|(b.checked<<i),0);"
"sync('/modbus?set='+[portNo.value,+enabled.checked+2*writes.checked,mask].join(','))};setTimeout(()=>sync('/modbus/data'),1500)</script>";

_Static_assert(sizeof mbPage<=4000, "Modbus HTTP response too large");
char *mbHttp(const char *request,int header)
{
    static char data[192];
    if(!strncmp(request,"GET /modbus ",12)) return (char *)mbPage;
    const char *bad="HTTP/1.0 400 Bad Request\r\nConnection: close\r\n\r\n";
    if(!header) return (char *)bad;
    if(!strncmp(request,"GET /modbus?set=",16)){
        const char *p=request+16;
        unsigned v[3]={0};
        for(unsigned i=0;i<3;i++){
            if(*p<'0'||*p>'9') return (char *)bad;
            while(*p>='0' && *p<='9'){
                v[i]=v[i]*10+(*p++-'0');
                if(v[i]>65535) return (char *)bad;
            }
            if(*p++!=(i==2?' ':',')) return (char *)bad;
        }
        if(!v[0] || v[0]==PORT || v[0]==PORT_MAIL_S || v[1]>3 || v[2]>8191) return (char *)bad;
        if(smtps_busy) return "HTTP/1.0 503 Busy\r\nConnection: close\r\n\r\n";
        if(Const.mbFlags!=(MB_TAG|v[1]) || Const.mbPort!=v[0] || Const.mbMask!=v[2]){
            uint32_t flags=Const.mbFlags;
            uint16_t port=Const.mbPort,mask=Const.mbMask;
            Const.mbFlags=MB_TAG|v[1];
            Const.mbPort=v[0];
            Const.mbMask=v[2];
            // Touch only the last configuration page.
            unsigned offset=(uint8_t*)&Const.mbFlags-(uint8_t*)&Const;
            FlashWsadPrg((int)(uintptr_t)&Const.mbFlags,8);
            const volatile uint8_t *flash=(void*)_AdrFlashToRAM;
            for(unsigned i=offset-offset%FLASH_PAGE_SIZE;i<sizeof Const;i++){
                if(flash[i^3]!=((uint8_t*)&Const)[i]){
                    Const.mbFlags=flags;
                    Const.mbPort=port;
                    Const.mbMask=mask;
                    return "HTTP/1.0 500 Flash error\r\nConnection: close\r\n\r\n";
                }
            }
            mb.port=0;
        }
    }else if(strncmp(request,"GET /modbus/data ",17)) return (char *)bad;
    unsigned valid=(Const.mbFlags&~3u)==MB_TAG;
    unsigned available=0,ip=IpMyConfig.ip;
    for(unsigned i=0;i<13;i++) if(mbWritable(21+i)) available|=1u<<i;
    snprintf(data,sizeof data,MB_HTTP_OK "Content-Type: application/json\r\n\r\n"
        "[\"%u.%u.%u.%u\",%u,%u,%u,%u,%u]",ip>>24,(ip>>16)&255,(ip>>8)&255,ip&255,
        valid?Const.mbPort:502,valid?Const.mbFlags&3:0,valid?Const.mbMask:0,available,mbPort());
    return data;
}
