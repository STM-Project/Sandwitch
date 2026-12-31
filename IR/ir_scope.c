#include "smtps.h"
#include "ir_scope.h"
#include "http_assets.h"
#include "irda.h"
#include "flash_in.h"
#include "modem_uart.h"
#include "port_profile.h"
extern char *microRequest(const char *,char *,int);
extern char *firebaseHttp(const char *,int);
extern char *mbHttp(const char *,int);
#include <stdio.h>
#include <string.h>

extern void NrPortuNaPortZewn(int port, GPIO_TypeDef **gpio, uint16_t *pin);
extern void base64_encode(char *,char *,int);

#define N 151
#define SLOTS 6
#define GAP 13000
#include "../TLS/shared.h"
Workspace workspace;
#define ring workspace.scope.frames
#define rx workspace.scope.echo
static unsigned token;
static volatile unsigned seq, active, ticks, lease;
static volatile uint32_t edge;
static volatile unsigned edges_per_tick;
static char reply[820];
static const char hex[]="0123456789abcdef";

// One slot is being written, five are available to a slow HTTP client.
static void finish(void)
{
    volatile Frame *f=&ring[seq%SLOTS];
    if(f->count>=3 && f->count<=N && (f->count&1)){
        f->seq=seq+1;
        seq++;
    }
    active=0;
}

// Separate loopback capture spans the entire transmission, including AC gaps.

static volatile unsigned measuring, started, received, clipped;
static unsigned owner;
static unsigned suspendedSeq;
static volatile unsigned learning;
static unsigned learnSlot, learnId, learnResult;
static uint32_t learnStart;

// IR requests are excluded while the Ethernet TLS client owns this buffer.
char *googleRedirectBuffer(void){ return reply; }
int scopeBusy(void){ return lease || learning; }
void scope_suspend(void)
{
    uint32_t mask=__get_PRIMASK();
    __disable_irq();
    EXTI->IMR &= ~TSOP_GPIO_nr;
    // Keep HTTP cursors monotonic, but forget all slots before TLS can reuse them.
    suspendedSeq=seq;
    lease=active=measuring=owner=token=learning=learnResult=0;
    __set_PRIMASK(mask);
}

void EXTI2_IRQHandler(void)
{
    EXTI->PR=TSOP_GPIO_nr;
    // Mask a noisy input until SysTick, even if the receiver is absent.
    if(!lease || ++edges_per_tick>24){
        if(measuring) clipped=1;
        EXTI->IMR &= ~TSOP_GPIO_nr;
        active=0;
        return;
    }
    uint32_t now=DWT->CYCCNT;
    unsigned high=!!(TSOP_GPIO->IDR & TSOP_GPIO_nr);
    unsigned dt=(now-edge)/ticks;
    if(measuring){
        if(learning && (received&1) && dt>=65000u) return;
        if(!started){
            if(high) return;
            started=1;
        } else if(received<1024 && high!=(received&1) && dt && dt<=65535){
            rx[received++]=dt;
        } else clipped=1;
        edge=now;
        return;
    }
    if(active && dt>=GAP) finish();
    volatile Frame *f=&ring[seq%SLOTS];
    if(!active){
        if(high) return;
        f->start=HAL_GetTick();
        f->count=0;
        active=1;
    } else if(f->count<N && dt>=60 && high!=(f->count&1)){
        f->us[f->count++]=dt;
    } else f->count=N+1; // discard glitches and partial frames
    edge=now;
}

void ir_tick(void)
{
    if(!lease) return;
    uint32_t mask=__get_PRIMASK();
    __disable_irq();
    // SysTick can preempt EXTI2 between updating a slot and its timestamp,
    // or between detecting excessive edges and masking the input.
    if(active && DWT->CYCCNT-edge>=ticks*GAP && !NVIC_GetActive(EXTI2_IRQn)) finish();
    if(edges_per_tick<=24) edges_per_tick=0;
    else if(!NVIC_GetActive(EXTI2_IRQn)){
        EXTI->PR=TSOP_GPIO_nr;
        EXTI->IMR |= TSOP_GPIO_nr;
        edges_per_tick=0;
    }
    if(!--lease){
        EXTI->IMR &= ~TSOP_GPIO_nr;
        active=0;
    }
    __set_PRIMASK(mask);
}

static void cycle_clock(void)
{
    ticks=SystemCoreClock/1000000;
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

static void listen(void)
{
    if(!lease){
        active=0;
        edges_per_tick=0;
        cycle_clock();
        GPIO_InitTypeDef input = {0};
        input.Pin=TSOP_GPIO_nr;
        input.Mode=GPIO_MODE_INPUT;
        input.Pull=GPIO_PULLUP;
        HAL_GPIO_Init(TSOP_GPIO,&input);
        __HAL_RCC_AFIO_CLK_ENABLE();
        AFIO->EXTICR[0]=(AFIO->EXTICR[0]&~AFIO_EXTICR1_EXTI2)|AFIO_EXTICR1_EXTI2_PB;
        EXTI->RTSR |= TSOP_GPIO_nr;
        EXTI->FTSR |= TSOP_GPIO_nr;
        EXTI->PR=TSOP_GPIO_nr;
        HAL_NVIC_SetPriority(EXTI2_IRQn,2,0);
        HAL_NVIC_EnableIRQ(EXTI2_IRQn);
    }
    lease=5000;
    EXTI->IMR |= TSOP_GPIO_nr;
}

static unsigned ports(void)
{
    unsigned mask=0;
    for(unsigned i=0;i<_Size_ir;i++)
        if(panelVisible(t_ir[i]) && t_ir[i] && t_ir[i]<=_Size__s_gpio && Const.s_GPIO[t_ir[i]-1].val==8)
            mask|=1u<<i;
    return mask;
}

// Keep interrupts enabled for simultaneous optical feedback and UART reception.
static int emit(unsigned channel,const uint16_t *data,unsigned n,unsigned hz,int feedback)
{
    GPIO_TypeDef *gpio=NULL;
    uint16_t pin=0;
    NrPortuNaPortZewn(t_ir[channel],&gpio,&pin);
    if(!gpio || !pin) return 0;
    // Autonomous TX has priority. Never learn our own output.
    if(!feedback && (lease || learning)) scope_suspend();
    if(feedback) listen();
    else cycle_clock();
    // Avoid driving a pin if a debugger has disabled the cycle counter.
    uint32_t probe=DWT->CYCCNT;
    __NOP();
    if(DWT->CYCCNT==probe || active) return 0;
    unsigned period=SystemCoreClock/hz;
    if(feedback==2){
        received=started=clipped=0;
        measuring=1;
    }
    uint32_t end=DWT->CYCCNT;
    for(unsigned i=0;i<n;i++){
        uint32_t start=end;
        end+=ticks*data[i];
        if(!(i&1)){
            while((int32_t)(end-DWT->CYCCNT)>0){
                gpio->BSRR=pin;
                while((int32_t)(DWT->CYCCNT-start)<(int32_t)(period/3)) {}
                gpio->BRR=pin;
                start+=period;
                while((int32_t)(DWT->CYCCNT-start)<0) {}
                if((int32_t)(DWT->CYCCNT-start)>(int32_t)period) start=DWT->CYCCNT;
            }
        } else while((int32_t)(end-DWT->CYCCNT)>0) {}
    }
    if(feedback==2){
        while((uint32_t)(DWT->CYCCNT-end)<ticks*2500) {}
        measuring=0;
    }
    return 1;
}

static int transmit(const char *p, int feedback)
{
    unsigned channel=*p++-'0';
    if(channel>=_Size_ir || !(ports() & (1u<<channel))) return 0;
    if(p[0]<'3'||p[0]>'4'||p[1]<'0'||p[1]>'9') return 0;
    unsigned khz=10*(p[0]-'0')+p[1]-'0';
    if(khz<36 || khz>40) return 0;
    p+=2;
    uint16_t data[N];
    unsigned n=0,total=0;
    while(*p!=' '){
        if(n==N) return 0;
        unsigned v=0;
        for(int i=0;i<4;i++){
            const char *q=strchr(hex,*p);
            if(!*p++ || !q) return 0;
            v=v*16+(q-hex);
        }
        total+=v;
        if(v<60 || v>=GAP || total>150000) return 0;
        data[n++]=v;
    }
    if(n<3 || !(n&1)) return 0;
    return emit(channel,data,n,khz*1000,feedback);
}

// Ordered chunks of 16-bit hex durations. Only a separate final command emits.
#include "ir_flash.inc"

static int ac_packet(const char *p)
{
    uint16_t *data=workspace.scope.upload;
    static unsigned count, sum;
    unsigned fields[4]={0};
    for(unsigned j=0;j<4;j++) for(int i=0;i<4;i++){
        const char *q=strchr(hex,*p);
        if(!*p++ || !q) return 0;
        fields[j]=16*fields[j]+(q-hex);
    }
    unsigned id=(fields[0]<<16)|fields[1],offset=fields[2],hz=fields[3];
    if(!id) return 0;
    if(!offset && !hz){ token=id; count=sum=0; }
    if(id!=token || offset!=count) return 0;
    if(hz){
        unsigned ch=*p-'0';
        int test=ch<_Size_ir && p[1]=='x';
        int save=ch<_Size_ir && (p[1]=='n' || p[1]=='f');
        if(ch>=_Size_ir || p[1+test+save]!=' ' || !(ports()&(1u<<ch)) ||
           hz<36000 || hz>40000 || count<3 || !(count&1)) return 0;
        token=0;
        if(save) return ir_store(2*ch+(p[1]=='f'),data,count,hz);
        if(!test) return emit(ch,data,count,hz,0);
        owner=0;
        if(!emit(ch,data,count,hz,2)) return 0;
        owner=id;
        return 1;
    }
    unsigned n=count,total=sum;
    while(*p!=' '){
        unsigned v=0;
        for(int i=0;i<4;i++){
            const char *q=strchr(hex,*p);
            if(!*p++ || !q) return 0;
            v=v*16+(q-hex);
        }
        total+=v;
        if(n>=1024 || v<60 || (!(n&1) && v>32000) || total>800000) return 0;
        data[n++]=v;
    }
    if(n==count) return 0;
    count=n;
    sum=total;
    return 1;
}

#define OK "HTTP/1.0 200 OK\r\nCache-Control: no-store\r\nConnection: close\r\nContent-Type: text/plain\r\n\r\n"
// Capture in EXTI, commit in the main loop, never wait inside HTTP.
void ir_learn_service(void)
{
    if(!learning) return;
    uint32_t mask=__get_PRIMASK();
    __disable_irq();
    unsigned n=received;
    int complete=started && (DWT->CYCCNT-edge)/ticks>=65000u;
    if(!complete && !clipped && lease && HAL_GetTick()-learnStart<10000u){
        __set_PRIMASK(mask);
        return;
    }
    measuring=learning=0;
    __set_PRIMASK(mask);
    if(!complete || clipped || n<19 || n>IR_LIMIT || !(n&1) ||
       !(ports()&(1u<<(learnSlot/2)))) return;
    unsigned total=0;
    for(unsigned i=0;i<n;i++){
        unsigned v=rx[i];
        if(v<60 || (!(i&1) && v>32000) || (total+=v)>800000) return;
    }
    learnResult=ir_store(learnSlot,(const uint16_t *)rx,n,38000);
}

static char *learn_request(const char *p)
{
    if(p[0]!='2' || p[1]<'1' || p[1]>'7' ||
       (p[2]!='n' && p[2]!='f') || p[3]!=' ') return OK "!";
    unsigned ch=p[1]-'1';
    if(!(ports()&(1u<<ch)) || t_ir[ch]!=21+ch || learning) return OK "!";
    scope_suspend();
    listen();
    uint32_t mask=__get_PRIMASK();
    __disable_irq();
    lease=11000;
    active=started=received=clipped=0;
    learnSlot=2*ch+(p[2]=='f');
    learnStart=HAL_GetTick();
    learning=measuring=1;
    __set_PRIMASK(mask);
    learnId=learnId%9999+1;
    sprintf(reply,OK "%04u",learnId);
    return reply;
}

static char *read_frame(unsigned after)
{
    unsigned latest=seq;
    if(after<suspendedSeq) after=suspendedSeq;
    if(after>=latest) return OK "-";
    unsigned id=latest-after>5 ? latest-4 : after+1;
    volatile Frame *f=&ring[(id-1)%SLOTS];
    unsigned n=f->count;
    if(f->seq!=id || n>N) return OK "-";
    char *dst=reply+sprintf(reply,OK "%lu,%lu,", (unsigned long)id,(unsigned long)f->start);
    for(unsigned i=0;i<n;i++){
        unsigned v=f->us[i];
        for(int j=12;j>=0;j-=4) *dst++=hex[(v>>j)&15];
    }
    *dst=0;
    return seq-id<5 ? reply : OK "-";
}

char *ir_request(const char *r)
{
    char plain[64],auth[112]="\r\nAuthorization: Basic ";
    int len=snprintf(plain,sizeof plain,"%.30s:%.30s",Const.s_Log[0].login,Const.s_Log[0].haslo);
    base64_encode(plain,auth+strlen(auth),len);
    strcat(auth,"\r\n");
    const char *stop=strstr(r,"\r\n\r\n"),*a=strstr(r,auth);
    if(!stop || !a || a>=stop)
        return "HTTP/1.0 401 Unauthorized\r\nWWW-Authenticate: Basic realm=\"Sandwitch\"\r\nConnection: close\r\n\r\n";
    if(!strncmp(r,"GET /firebase",13) || !strncmp(r,"GET /modbus",11)){
        const char *key=strstr(r,"\r\nX-IR: 1\r\n");
        if(!key) key=strstr(r,"\r\nx-ir: 1\r\n");
        if(key && key<stop && (!strncmp(r,"GET /firebase/set ",18) || !strncmp(r,"GET /modbus?set=",16)))
            firebaseYieldIdle();
        if(r[5]=='f') return firebaseHttp(r,key && key<stop);
        return mbHttp(r,key && key<stop);
    }
    firebaseYieldIdle();
    if(smtps_busy) return "HTTP/1.0 503 Busy\r\nCache-Control: no-store\r\nConnection: close\r\n\r\nTrwa SMTPS";
    if(!strncmp(r,"GET /ir/klima ",14)) return (char *)HttpClimate;
    if(!strncmp(r,"GET /ir ",8)) return (char *)HttpScope;
    const char *h=strstr(r,"\r\nX-IR: 1\r\n");
    if(!h) h=strstr(r,"\r\nx-ir: 1\r\n");
    if(!strncmp(r,"GET /lcd ",9)) return (char *)HttpFavorites;
    if(!strncmp(r,"GET /lcd?",9)) return favHttp(r+9,h && h<stop);
    if(!strncmp(r,"GET /micro",10)) return microRequest(r,reply,h && h<stop);
    if(h && h<stop){
        if(!strncmp(r,"GET /ir/learn/",14)) return learn_request(r+14);
        if(!strncmp(r,"GET /ir/status/",15)){
            char id[8];
            sprintf(id,"%04u ",learnId);
            if(strncmp(r+15,id,5)) return OK "!";
            return learning?OK "WAIT":learnResult?OK "OK":OK "!";
        }
        if(learning) return OK "!";
        if(!strncmp(r,"GET /ir/echo/",13)){
            const char *p=r+13;
            unsigned id=0,off=0;
            for(int i=0;i<12;i++){
                const char *q=strchr(hex,*p);
                if(!*p++ || !q) return OK "!";
                if(i<8) id=id*16+(q-hex);
                else off=off*16+(q-hex);
            }
            if(*p!=' ' || !id || id!=owner || off>received || clipped) return OK "!";
            char *dst=reply+sprintf(reply,OK "%u,",received);
            for(unsigned i=off;i<received && i<off+160;i++){
                unsigned v=rx[i];
                for(int j=12;j>=0;j-=4) *dst++=hex[(v>>j)&15];
            }
            *dst=0;
            return reply;
        }
        if(!strncmp(r,"GET /ir/ac/",11) && ac_packet(r+11)) return OK "OK";
        if(!strncmp(r,"GET /ir/start ",14) || !strncmp(r,"GET /ir/ports ",14)){
            if(r[8]=='s') listen();
            unsigned mask=ports();
            char *out=reply+sprintf(reply,OK "%u,%u",seq,mask);
            // At most seven 30-byte names. Hex preserves commas and CP1250.
            for(unsigned i=0;i<_Size_ir;i++){
                if(!(mask & (1u<<i))) continue;
                const unsigned char *name=Const.s_GPIO[t_ir[i]-1].nazwa;
                *out++=',';
                for(unsigned j=0;j<30 && name[j] && name[j]!=0xff;j++){
                    *out++=hex[name[j]>>4];
                    *out++=hex[name[j]&15];
                }
            }
            *out=0;
            return reply;
        }
        if(!strncmp(r,"GET /ir/r",9)){
            const char *p=r+9;
            unsigned after=0;
            while(*p>='0' && *p<='9' && p-r<19) after=after*10+(*p++-'0');
            if(*p==' '){ listen(); return read_frame(after); }
        }
        if(!strncmp(r,"GET /ir/t",9) || !strncmp(r,"GET /ir/x",9)){
            unsigned before=seq;
            uint32_t sent=HAL_GetTick();
            if(transmit(r+9,r[8]=='x')){
                sprintf(reply,OK "%u,%lu",before,(unsigned long)sent);
                return reply;
            }
        }
    }
    return "HTTP/1.0 400 Bad Request\r\nConnection: close\r\n\r\n";
}
