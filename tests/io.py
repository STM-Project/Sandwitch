"""Run production input, gate, PWM and pulse-counter paths with simulated STM32 peripherals."""
from pathlib import Path
import tempfile
import subprocess

root = Path(__file__).resolve().parents[1]


def part(file, start, end=None):
    text = (root / file).read_text('latin1')
    pos = text.index(start)
    return text[pos:] if end is None else text[pos:text.index(end, pos)]


def main(start, end):
    return part('Src/main.c', start, end)


def header(start, end):
    return part('Inc/modem_uart.h', start, end)


source = r'''
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#define _Size__s_gpio _Size_port
#define _Size__s_Czujki_info (2*_Size_te)
#define _Imp_IleVal 5
#define _Ilosc_Tel 5
#define _Ilosc_Mail 5
#define dbg3(x) ((void)0)
''' + header('#define _Size_port ', '//#################################################') + header(
    '#define MAX_SIGOUT', '#define Size_probe_pt'
) + header('struct __attribute__ ((packed))  _IniGate', '//-------------- Zmienne zapisywalne') + header(
    'struct __attribute__ ((packed))  s_IniGate', 'struct  __attribute__ ((packed)) Zmienne_zapisywalne'
) + header('struct __attribute__ ((packed))  s_wejscia', 'struct __attribute__ ((packed))  s_termostat') + header(
    'struct __attribute__ ((packed))  s_Impuls', 'struct __attribute__ ((packed))  s_KodAutoryz'
) + part('Inc/gpio.h', '#define __Port_Ogoln_1 ', '#define P1_ogoln__0') + r'''
static struct {
    struct s_Logic Logic[MAX_SIGOUT];
    struct s_wejscia s_WE[_Size_we];
    struct s_Impuls s_Imp[_Size_imp];
    struct {uint8_t val;} s_GPIO[_Size_port];
    struct {uint16_t val;} s_WY[1];
    struct {uint16_t freq; uint8_t duty;} s_PWM[_Size_pwm];
} Const;
static void initPorts(void) {
''' + part('Src/http.c','t_we[0]=__Port_Ogoln_1;','t_ir[0]=__Port_PWM_1;') + r'''
}
#define _Size_sms_wsk (210+1)
''' + main('int8_t ResetGateLogic(', 'void ResetFlash(') + main(
    'int8_t GateLogicOperat(', 'void Start_GPIO('
) + r'''
static void testLogic(void) {
    for(int c=0;c<MAX_SIGOUT;c++) {
        ResetGateLogic(c);
        struct s_IniGate *g=&Const.Logic[c].InitGate[3];
        for(int p=0;p<8;p++) g->NameInputSignal[p]=p+1;
        for(int n=0;n<256;n++) {
            Var.Logic[c].IGate[3].binaryInputSignal=n;
            for(int bit=0;bit<8;bit++) {
                g->inputBuffer[bit]=NOT;
                unsigned v=n^(1u<<bit);
                int expect[]={0,v!=0,v==255,v==0,v!=255,__builtin_parity(v)};
                for(int op=NONE;op<=XOR;op++) {
                    g->logicalOperation=op;
                    assert(GateLogicOperat(c,INIT_GATE,3)==expect[op]);
                }
                g->inputBuffer[bit]=BUFFER;
            }
        }
        // Digital (active low), timer 33, DS, Pt, DHT temperature and humidity.
        static const int ports[]={1,33,3,4,5,65};
        for(int j=0;j<6;j++) g->NameInputSignal[j]=ports[j];
        g->NameInputSignal[6]=g->NameInputSignal[7]=0;
        g->logicalOperation=AND;
        Const.Logic[c].AddGate[1].logicalOperation=OR;
        Const.Logic[c].FinGate[0].logicalOperation=XOR;
    }
    Const.s_GPIO[0].val=4; Const.s_GPIO[32].val=10;
    Const.s_GPIO[2].val=2; Const.s_GPIO[3].val=3; Const.s_GPIO[4].val=9;
    Var.logicTi=1u<<12;
    Var.logicTemp=(1ull<<2)|(1ull<<3)|(1ull<<4)|(1ull<<36);
    for(int open=0;open<=1;open++) {
        Var.logicWe=open;
        RewriteLogicInputs();
        FunctionLogicOperation();
        assert(Var.logicWe==(unsigned)open);
        for(int c=0;c<MAX_SIGOUT;c++)
            assert(Var.Logic[c].FGate[0].binaryOutputSignal==!open);
    }
}
static void testStaleReferences(void) {
    // Invalid/stale configuration bytes must never escape a signal table.
    for(int id=0;id<=255;id++) {
        Const.Logic[29].InitGate[3].NameInputSignal[7]=id;
        Const.Logic[29].AddGate[1].NameInputSignal[3]=id;
        Const.Logic[29].FinGate[0].NameInputSignal[1]=id;
        RewriteLogicInputs();
        FunctionLogicOperation();
    }
}

static int events, relayChanges, lastRelay, adc;
static uint8_t lifeLora[_Size_port], sms_wsk[_Size_sms_wsk];
static char buf_p[255];
#define ZapisZdarzenia(...) (++events)
static void GPIO_PK(int index) {
    assert(index>=0 && index<_Size_wy);
    ++relayChanges;
    lastRelay=index;
}
typedef struct {uint16_t IDR;} GPIO_TypeDef;
static GPIO_TypeDef inputs[_Size_port];
static void NrPortuNaPortZewn(int port, GPIO_TypeDef **p, uint16_t *pin) {
    assert(port>=1 && port<=_Size_port);
    *p=&inputs[port-1];
    *pin=1;
}
#define GPIO_PIN_RESET 0
#define HAL_OK 0
#define HAL_ADC_Start(h) HAL_OK
#define HAL_ADC_PollForConversion(h,t) HAL_OK
#define HAL_ADC_GetValue(h) adc
''' + part('Inc/we.h','#define EOL_ADC_INVALID','#endif') + part(
    'Src/we.c', 'void ServiceWE('
) + main('void ADC_avr_eol(', 'void ConvertParamNET(') + r'''
static void testInputs(void) {
    memset(&Var,0,sizeof Var);
    memset(&Const,0,sizeof Const);
    for(int n=0;n<_Size_we;n++) {
        int p=t_we[n]-1;
        Const.s_GPIO[p].val=4;
        inputs[p].IDR=1;
        ServiceWE(n);
        assert((Var.we[n/16]&(1u<<(n%16))) && (Var.logicWe&(1u<<p)));
        lifeLora[p]=1;
        inputs[p].IDR=0;
        ServiceWE(n);
        assert(Var.logicWe&(1u<<p));
        lifeLora[p]=0;
        ServiceWE(n);
        assert(!(Var.we[n/16]&(1u<<(n%16))) && !(Var.logicWe&(1u<<p)));
    }
    for(int n=0;n<_Size_eol;n++) {
        unsigned mask=1u<<n;
        for(adc=0;adc<=4095;adc++) {
            ADC_avr_eol(n);
            assert(!!(Var.eol[0]&mask)==(adc>3755));
            if(adc<=3755) assert(!!(Var.we[0]&mask)==(adc>3277));
        }
    }
    memset(&Const,0,sizeof Const);
    memset(&Var,0,sizeof Var);
    Const.s_GPIO[0].val=13; // EOL input on port 1 controls relay on port 33.
    Const.s_WE[0].pk=33;
    Const.s_WE[0].czas_reak=1;
    Const.s_WE[0].czas_przyt=3;
    adc=3500; ADC_avr_eol(0); WejsciaSMS();
    assert(!events && !relayChanges);
    adc=1000; ADC_avr_eol(0); WejsciaSMS();
    assert(!events && !relayChanges);
    WejsciaSMS();
    assert(relayChanges==1 && lastRelay==5 && Const.s_WY[0].val==(1u<<5));
    assert(sms_wsk[0]=='W' && sms_wsk[1]==1 && sms_wsk[2]==2);
    adc=3500; ADC_avr_eol(0); WejsciaSMS(); WejsciaSMS();
    assert(relayChanges==1 && sms_wsk[5]==1);
    WejsciaSMS();
    assert(relayChanges==2 && !Const.s_WY[0].val);
    adc=4095; ADC_avr_eol(0); WejsciaSMS(); WejsciaSMS();
    assert(relayChanges==3 && sms_wsk[8]==3);
    sms_wsk[210]=210;
    unsigned before=events;
    adc=3500; ADC_avr_eol(0); WejsciaSMS(); WejsciaSMS();
    assert(events>before && sms_wsk[210]==210 && !Var.delay_we[0]);
}

static uint32_t counters[4], backup[20];
static uint8_t fakeTime[7]={26,1,1,2,11,45,0};
#define RTC_BKP_DR11 0
#define HAL_RTCEx_BKUPWrite(h,index,value) (backup[index]=(value))
#define PobierzCzas(p) memcpy((p),fakeTime,7)
#define stan_licznika_Tim1_Etr() counters[0]
#define stan_licznika_Tim2_Etr() counters[1]
#define stan_licznika_Tim3_Etr() counters[2]
#define stan_licznika_Tim4_Etr() counters[3]
''' + part('Inc/wejscia_licznikowe.h','uint32_t Impl_do_Rej', '#endif') + part(
    'Src/wejscie_licznikowe.c','void LicznikRej()', 'void ZapisFlashLicznikow()'
) + part('Src/wejscie_licznikowe.c','void PrzeliczLicznikRej(', 'void OdczytFlashLicznikowStart(') + part(
    'Src/modem_uart.c', 'static void formatImpulse(', 'void Autoryzacja()'
) + r'''
static void testCounters(void) {
    memset(&Const,0,sizeof Const);
    memset(&Var,0,sizeof Var);
    for(int n=0;n<_Size_imp;n++) {
        Const.s_GPIO[t_imp[n]-1].val=7;
        Const.s_Imp[n].licz=1000;
        Const.s_Imp[n].wart=1;
        strcpy((char *)Const.s_Imp[n].jedn,"kWh");
        Var.wsk_etr[n]=0xff;
        Var.month_etr[n]=1;
        counters[n]=1234+n;
    }
    ObslugaLicznikow();
    for(int n=0;n<_Size_imp;n++)
        for(int p=0;p<_Imp_IleVal;p++)
            assert(Const.s_Imp[n].value[p]==counters[n] && backup[5*n+p]==counters[n]);
    char b[64];
    PrzeliczLicznik_wstep(0,0,b); assert(!strcmp(b,"1.234 kWh"));
    PrzeliczLicznikKolejny(0,1,b); assert(!strcmp(b,"         1.234  "));
    PrzeliczLicznikRej(0,4294967295u,b); assert(!strcmp(b,"   4294967.295  "));
    fakeTime[4]=12; fakeTime[5]=0; ObslugaLicznikow();
    assert(znkZap && Impl_do_Rej[0][1]==1234 && !Const.s_Imp[0].value[1]);
    counters[0]++; ObslugaLicznikow();
    assert(!znkZap && Const.s_Imp[0].value[1]==1 && Const.s_Imp[0].value[2]==1235);
    fakeTime[3]=1; fakeTime[4]=0; ObslugaLicznikow();
    assert(!Const.s_Imp[0].value[2] && !Const.s_Imp[0].value[3]);
    assert(Const.s_Imp[0].value[0]==1235 && Const.s_Imp[0].value[4]==1235);
    Const.s_Imp[0].licz=1;
    Const.s_Imp[1].prog1_dzies[1]=0; Const.s_Imp[1].prog1_ulam[1]=230;
    Const.s_Imp[1].value[1]=229; sprawdz_prog_Etr(); assert(!Var.etrwsk[1][1]);
    Const.s_Imp[1].value[1]=231; sprawdz_prog_Etr(); assert(Var.etrwsk[1][1]);
    static const unsigned divisors[]={1,10,11,100,101,1000,1001,10000,10001,65535,99999,100000};
    for(unsigned n=0;n<sizeof divisors/sizeof *divisors;n++) {
        unsigned d=divisors[n],scale=10;
        while(scale<d) scale*=10;
        Const.s_Imp[0].licz=d;
        Const.s_Imp[0].wart=d;
        Const.s_Imp[0].value[0]=UINT32_MAX;
        uint32_t w,f;
        assert(PrzeliczEtrValue(0,0,&w,&f) && w==UINT32_MAX && f==0);
        Const.s_Imp[0].wart=1;
        Const.s_Imp[0].value[0]=d-1;
        assert(PrzeliczEtrValue(0,0,&w,&f) && !w && f==((uint64_t)(d-1)*scale)/d);
        PrzeliczLicznikKolejny(0,2,b); assert(strlen(b)==16);
    }
    Const.s_Imp[0].licz=0;
    PrzeliczLicznikRej(0,1,b); assert(strlen(b)==16 && strstr(b,"--"));
    Const.s_Imp[0].licz=100001; PrzeliczLicznik_wstep(0,0,b); assert(!strcmp(b,"-- kWh"));
    Const.s_Imp[0].licz=1; Const.s_Imp[0].wart=2;
    PrzeliczLicznikRej(0,UINT32_MAX,b); assert(strlen(b)==16 && strstr(b,"--"));
    ZerujparametryLicznikow(1);
    for(int n=0;n<5;n++) assert(!Const.s_Imp[1].value[n] && !backup[5+n]);
}

typedef struct {
    int Instance;
    struct {int Prescaler, CounterMode, Period, ClockDivision,
                AutoReloadPreload, RepetitionCounter;} Init;
} TIM_HandleTypeDef;
typedef struct {int ClockSource;} TIM_ClockConfigTypeDef;
typedef struct {int MasterOutputTrigger,MasterSlaveMode;} TIM_MasterConfigTypeDef;
typedef struct {int OCMode,Pulse,OCPolarity,OCNPolarity,OCFastMode,
                    OCIdleState,OCNIdleState;} TIM_OC_InitTypeDef;
typedef struct {int OffStateRunMode,OffStateIDLEMode,LockLevel,DeadTime,
                BreakState,BreakPolarity,AutomaticOutput;} TIM_BreakDeadTimeConfigTypeDef;
enum { TIM3=3,TIM4=4,TIM8=8,TIM_CHANNEL_1,TIM_CHANNEL_2,TIM_CHANNEL_4,
       TIM_COUNTERMODE_UP,TIM_CLOCKDIVISION_DIV1,TIM_AUTORELOAD_PRELOAD_DISABLE,
       TIM_CLOCKSOURCE_INTERNAL,TIM_TRGO_RESET,TIM_MASTERSLAVEMODE_DISABLE,
       TIM_OCMODE_PWM1,TIM_OCPOLARITY_HIGH,TIM_OCNPOLARITY_HIGH,TIM_OCFAST_DISABLE,
       TIM_OCIDLESTATE_RESET,TIM_OCNIDLESTATE_RESET,TIM_OSSR_DISABLE,TIM_OSSI_DISABLE,
       TIM_LOCKLEVEL_OFF,TIM_BREAK_DISABLE,TIM_BREAKPOLARITY_HIGH,TIM_AUTOMATICOUTPUT_DISABLE };
#define HAL_TIM_Base_Init(h) HAL_OK
#define HAL_TIM_ConfigClockSource(h,c) HAL_OK
#define HAL_TIM_PWM_Init(h) HAL_OK
#define HAL_TIMEx_MasterConfigSynchronization(h,c) HAL_OK
#define HAL_TIMEx_ConfigBreakDeadTime(h,c) HAL_OK
#define HAL_TIM_MspPostInit(h) ((void)0)
#define _Error_Handler(file,line) assert(0)
static int pulse, port, channel, starts, period;
static int HAL_TIM_PWM_ConfigChannel(TIM_HandleTypeDef *h, TIM_OC_InitTypeDef *p, int c) {
    assert(p->OCMode==TIM_OCMODE_PWM1 && p->OCPolarity==TIM_OCPOLARITY_HIGH);
    assert(h->Init.Prescaler==0 && h->Init.CounterMode==TIM_COUNTERMODE_UP);
    port=h->Instance; channel=c; pulse=p->Pulse; period=h->Init.Period;
    return HAL_OK;
}
static void HAL_TIM_PWM_Start(TIM_HandleTypeDef *h, int c) {
    assert(h->Instance==port && c==channel);
    starts++;
}
void PWM_1(int,int);
void PWM_2(int,int);
void PWM_3(int,int);
''' + part('Src/pwm.c','TIM_HandleTypeDef htim8;', 'void PWM_1_DeInit(') + r'''
static void testPwm(void) {
    static const int timers[]={TIM4,TIM8,TIM3};
    static const int channels[]={TIM_CHANNEL_4,TIM_CHANNEL_1,TIM_CHANNEL_2};
    for(int p=0;p<_Size_pwm;p++) {
        assert(t_pwm[p]==21+p);
        Const.s_GPIO[t_pwm[p]-1].val=1;
        for(int hz=1000;hz<=64000;hz*=2) {
            Const.s_PWM[p].freq=hz;
            for(int duty=0;duty<=100;duty++) {
                Const.s_PWM[p].duty=duty;
                starts=0; GPIO_PWM(p);
                assert(starts==1 && port==timers[p] && channel==channels[p]);
                assert(period==64000000/hz-2 && pulse==period*duty/100);
            }
        }
        Const.s_GPIO[t_pwm[p]-1].val=0;
        starts=0; GPIO_PWM(p); assert(!starts);
    }
}

static int etr;
#define Init_Tim1_Etr() (etr=1)
#define Init_Tim2_Etr() (etr=2)
#define Init_Tim3_Etr() (etr=3)
#define Init_Tim4_Etr() (etr=4)
static void applyMode(int port) {
    int p=port-1,wybor2_bitowy=0x10;
    if(0) {}
''' + part('Src/http.c','else if(Const.s_GPIO[p].val==1)   //Sterowanie PWM',
         'else if(Const.s_GPIO[p].val==6)  //-----') + r'''
}
static void testTimerSharing(void) {
    // The configuration page protects TIM3 and TIM4 from double ownership.
    for(int p=0;p<3;p+=2) {
        int input=p==0 ? 20 : 19;
        int output=21+p;
        Const.s_GPIO[input-1].val=7;
        Const.s_GPIO[output-1].val=1;
        starts=etr=0;
        applyMode(output);
        assert(!starts && Const.s_GPIO[output-1].val==6);
        applyMode(input);
        assert(etr==(p==0 ? 4 : 3));
        Const.s_GPIO[output-1].val=1;
        etr=0;
        applyMode(input);
        assert(!etr && Const.s_GPIO[input-1].val==6);
        applyMode(output);
        assert(starts==1);
    }
}
int main(void) {
    initPorts();
    testLogic();
    testStaleReferences();
    testInputs();
    testCounters();
    testPwm();
    testTimerSharing();
    puts("30 gate banks, 18 dry contacts, 14 EOL inputs, SMS/relay delays, 4 counters, 3 PWM channels OK");
}
'''
with tempfile.TemporaryDirectory() as work:
    c = Path(work) / 'io.c'
    c.write_text(source, 'latin1')
    out = Path(work) / 'io'
    subprocess.run(['cc', '-I',root/'Inc', '-std=gnu11', '-O1', '-g', '-fsanitize=address,undefined',
                    '-fno-sanitize-recover=all', '-no-pie', str(c), '-o', str(out)], check=True)
    subprocess.run([str(out)], check=True, timeout=15)
