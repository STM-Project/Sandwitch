"""Exercise the actual IR handlers during TLS ownership, replay and TSOP noise."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
src = (root / 'IR/ir_scope.c').read_text()
flash = (root / 'tests/ir_flash.c').read_text()
code = flash[:flash.index('static unsigned ports(void)')] + r'''
#include <stdio.h>
static char buf_TME[1000];
typedef struct { unsigned IDR, PR, IMR, RTSR, FTSR, EXTICR[4], CYCCNT,
                          DEMCR, CTRL, BSRR, BRR; } GPIO_TypeDef;
typedef struct { unsigned Pin, Mode, Pull; } GPIO_InitTypeDef;
static GPIO_TypeDef dev;
static unsigned ms, primask, exti_active;
static int smtps_busy;
static void firebaseYieldIdle(void){}
static GPIO_TypeDef *clock_read(void){ dev.CYCCNT++; return &dev; }
#define DWT clock_read()
#define EXTI (&dev)
#define TSOP_GPIO (&dev)
#define AFIO (&dev)
#define CoreDebug (&dev)
#define TSOP_GPIO_nr 4
#define SystemCoreClock 1000000u
#define CoreDebug_DEMCR_TRCENA_Msk 1
#define DWT_CTRL_CYCCNTENA_Msk 1
#define GPIO_MODE_INPUT 1
#define GPIO_PULLUP 1
#define AFIO_EXTICR1_EXTI2 1
#define AFIO_EXTICR1_EXTI2_PB 1
#define HAL_GPIO_Init(...)
#define HAL_NVIC_SetPriority(...)
#define HAL_NVIC_EnableIRQ(...)
#define NVIC_GetActive(irq) (exti_active)
#define __HAL_RCC_AFIO_CLK_ENABLE()
#define __NOP() ((void)0)
#define __get_PRIMASK() (primask)
#define __set_PRIMASK(m) (primask=(m))
#define __disable_irq() (primask=1)
#define _Size__s_gpio 33
static unsigned t_ir[]={21,22,23,24,25,26,27};
#define panelVisible(p) 1
static struct {
    struct { unsigned val; unsigned char nazwa[31]; } s_GPIO[33];
    struct { char login[31], haslo[31]; } s_Log[1];
} Const;
static unsigned HAL_GetTick(void){ return ms; }
static void NrPortuNaPortZewn(int port, GPIO_TypeDef **gpio, uint16_t *pin){
    assert(port==21);
    *gpio=&dev;
    *pin=1;
}
static void base64_encode(char *plain,char *dst,int len){ strcpy(dst,"abc"); }
static char *microRequest(const char *r,char *o,int h){ return ""; }
static char *firebaseHttp(const char *r,int h){return "";}
static char *mbHttp(const char *r,int h){return h?"mb":"no-header";}
#define HttpClimate ""
#define HttpScope ""
#define HttpFavorites ""
#define favHttp(q,h) ""
''' + src[src.index('#define N 151'):] + r'''
#define GET(path) ir_request("GET /ir/" path " HTTP/1.1\r\nAuthorization: Basic abc\r\nX-IR: 1\r\n\r\n")
static void edges(unsigned n) {
    for(unsigned i=0;i<n;i++) {
        dev.IDR=(i&1)?TSOP_GPIO_nr:0;
        dev.CYCCNT+=559;
        EXTI2_IRQHandler();
    }
}
int main(void){
    assert(strstr(ir_request("GET /modbus HTTP/1.1\r\n\r\n"),"401"));
    assert(!strcmp(ir_request("GET /modbus/data HTTP/1.1\r\nAuthorization: Basic abc\r\nX-IR: 1\r\n\r\n"),"mb"));
    Const.s_GPIO[20].val=8;
    const uint16_t raw[]={9000,4500,560};
    assert(ir_store(0,raw,3,38000) && erased==1);
    assert(!strcmp(GET("learn/21n"),OK "0001"));
    edges(22);
    assert(received==21 && learning);
    assert(!strcmp(GET("status/0001"),OK "WAIT"));
    // Rotation takes priority over an unfinished capture. No local echo
    // may replace the code already programmed for port 21.
    assert(ir_replay(0) && dev.BSRR && dev.BRR);
    assert(!learning && !(dev.IMR & TSOP_GPIO_nr));
    dev.CYCCNT+=70000;
    ir_learn_service();
    assert(!strcmp(GET("status/0001"),OK "!") && erased==1);

    // SysTick preempts the edge handler while its previous timestamp
    // still looks old. Only the handler may publish the frame in that gap.
    GET("start");
    edges(4);
    dev.CYCCNT+=14000;
    exti_active=1;
    ir_tick();
    assert(active && !seq && !edges_per_tick);
    exti_active=0;
    ir_tick();
    assert(!active && !strcmp(GET("r0"),OK "1,0,023002300230"));
    // A browser polling from frame 1 should immediately see frame 2 after
    // rotation, while a second client must not see the pre-suspend frame.
    assert(ir_replay(0));
    assert(!strcmp(GET("r0"),OK "-"));
    ms=100;
    edges(4);
    dev.CYCCNT+=14000;
    ir_tick();
    assert(!strcmp(GET("r1"),OK "2,100,023002300230"));
    assert(!strcmp(GET("r0"),OK "2,100,023002300230"));

    // Simulate ownership transfer at smtps_start(), then a pending EXTI
    // interrupt, SysTick, an HTTP poll and a rotation during the TLS session.
    assert(!strcmp(GET("ac/1234567800000000019001900190"),OK "OK"));
    GET("start");
    edges(4);
    assert(active);
    smtps_busy=1;
    primask=1;
    scope_suspend();
    assert(primask==1 && !(dev.IMR & TSOP_GPIO_nr));
    primask=0;
    memset(&workspace,0xa5,sizeof workspace);
    edges(2);
    ir_tick();
    ir_learn_service();
    assert(strstr(GET("r0"),"503 Busy"));
    dev.BSRR=dev.BRR=0;
    assert(ir_replay(0) && dev.BSRR && dev.BRR);
    for(size_t i=0;i<sizeof workspace;i++) assert(((unsigned char *)&workspace)[i]==0xa5);
    memset(&workspace,0,sizeof workspace);
    smtps_busy=0;
    assert(strstr(GET("ac/12345678000394700n"),"400 Bad Request") && erased==1);
    assert(!strcmp(GET("r0"),OK "-"));

    // An unpopulated or noisy TSOP cannot monopolize EXTI indefinitely.
    // Interrupt the storm handler after it hit the threshold but before
    // it masked the pin. The next tick must still know to re-enable it.
    exti_active=1;
    edges_per_tick=25;
    ir_tick();
    dev.IMR &= ~TSOP_GPIO_nr;
    exti_active=0;
    ir_tick();
    assert(dev.IMR & TSOP_GPIO_nr);
    edges(25);
    assert(!(dev.IMR & TSOP_GPIO_nr));
    ir_tick();
    assert((dev.IMR & TSOP_GPIO_nr) && !primask);
    edges(4);
    dev.CYCCNT+=14000;
    ir_tick();
    assert(!strcmp(GET("r2"),OK "3,100,023002300230"));
    assert(!strcmp(GET("r0"),OK "3,100,023002300230"));
    // Snapshot the five latest frames after wrapping the six-slot ring.
    for(unsigned i=0;i<7;i++) {
        ms+=100;
        edges(4);
        dev.CYCCNT+=14000;
        ir_tick();
    }
    assert(!strcmp(GET("r0"),OK "6,400,023002300230"));
    assert(!strcmp(GET("r9"),OK "10,800,023002300230"));
    for(unsigned i=0;i<5000;i++) ir_tick();
    assert(!(dev.IMR & TSOP_GPIO_nr) && !lease && !primask);
    // A final interrupted edge may have finished arming a partial frame
    // after lease expiry. Starting a new lease must discard it.
    active=1;
    GET("start");
    assert(!active);
    puts("IR replay, learning interruption, SMTPS exclusion and TSOP storm recovery OK");
}
'''
with tempfile.TemporaryDirectory() as d:
    exe = Path(d) / 'ir_concurrency'
    subprocess.run(['tar', 'xf', root / 'TLS/bearssl-0.6.tar.xz', '--strip-components=1'],
                   cwd=d, check=True)
    subprocess.run(['gcc', '-std=c11', '-fsanitize=undefined', '-fno-sanitize-recover=all',
                    '-I', root / 'IR', '-I', Path(d) / 'inc', '-x', 'c', '-', '-o', exe],
                   input=code, text=True, check=True)
    subprocess.run([exe], check=True, timeout=5)
