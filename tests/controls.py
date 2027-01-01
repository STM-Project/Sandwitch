"""Run firmware timers, thermostats and port mapping with simulated RTC, GPIO and storage."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]


def part(file, start, end):
    text = (root / file).read_text('latin1')
    pos = text.index(start)
    return text[pos:text.index(end, pos)]


def header(start, end):
    return part('Inc/modem_uart.h', start, end)


def http(start, end):
    return part('Src/http.c', start, end)


def modem(start, end):
    return part('Src/modem_uart.c', start, end)


code = r'''
#include <stdio.h>
#include <stdint.h>
#include <assert.h>
#include <string.h>
#define dbg3(...)
#define ZapisZdarzenia(...) (++events)
#define FlashWsadPrg(...) (++writes)
#define _Size__s_gpio _Size_port
#define _Size__s_Czujki_info (2*_Size_te)
''' + header('#define _Size_port ', '//#################################################') + part(
    'Inc/gpio.h', '#define __Port_Ogoln_1 ', '#define P1_ogoln__0'
) + header('struct __attribute__ ((packed))  s_termostat', 'struct __attribute__ ((packed))  s_pozostale') + header(
    'struct __attribute__ ((packed))  s_NazwyWyjsc', 'struct __attribute__ ((packed))  s_Maski'
) + r'''
struct {
    struct {uint8_t val;} s_GPIO[_Size_port];
    struct {uint16_t val;} s_WY[1];
    struct {uint8_t addr_DS[9];} s_Czujki[_Size__s_Czujki_info];
    struct s_termostat s_Term[_Size_wy];
    struct s_timer s_Tim[_Size_wy];
    struct s_NazwyWyjsc s_PK[_Size_wy];
} Const;
''' + header('struct __attribute__ ((packed))  s_wartosci', 'unsigned char wsk_etr[') + r'''
    uint32_t logicTi;
} Var;
static int writes, calls, events, last, wybor_bitowy;
static uint8_t buf_p[255], clockData[7], delay_funkc[37], buf_sms[160];
static char buf_rx2[64], HttpPort='1';
static uint32_t tick, startTick;
static uint32_t HAL_GetTick(void){return tick;}
static void HAL_Delay(unsigned ms){
    tick += ms+1;
    clockData[6]=(tick-startTick)/1000;
    if(tick-startTick>=4800) strcpy(buf_rx2,"SEND OK\r\n+IPD,2,3:GET");
}
static int messages;
static char tel_nr[16];
static void send_SMS(char *tel) {
    size_t n = strnlen((char *)buf_sms, sizeof buf_sms);
    assert(n > 0 && n < sizeof buf_sms && buf_sms[n-1] == 0x1a);
    messages++;
}
static void PobierzCzas(uint8_t *t) { memcpy(t, clockData, 7); }
static void GPIO_PK(int i) {
    assert(i >= 0 && i < _Size_wy);
    calls++;
    last = i;
}
static void initPorts(void) {
''' + http('t_we[0]=__Port_Ogoln_1;', 't_pt[0]=__Port_Ogoln_1;') + r'''
}
''' + http('int WyszukujPortElement(unsigned char *tab', '// Hex keeps user text') + modem(
    'int WyszukajNrCzujkiDlaPortu(int port)\n{', 'int HttpMobilePK'
) + part('Src/main.c', 'uint8_t computeDayOfWeek(', 'void UstawCzas(') + modem(
    'int podaj_dzien(int rok,', 'void WgrajMacENC()'
) + part('Src/gpio.c', 'static int timerState(', 'void Led(int i)') + part(
    'Src/ds18b20.c', 'void ObslugaTermostatu(void)', 'void SysTick__prg_temp'
) + part('Src/ds18b20.c', 'void wartTemp_odwrotnie (', 'void korekta_lcd(') + part(
    'Src/ds18b20.c', 'void wartTemp_odwrotnie_Pt (', 'void start_DS18B20('
) + modem('void Wyslij_SMS_Termostat(int nr_T)', 'void Wyslij_SMS_WE(') + modem(
    'static int smsTimerParse(', '/*\nint strncmp_moj('
) + r'''
static void clear(void) {
    memset(&Var, 0, sizeof Var);
    memset(&Const, 0, sizeof Const);
    memset(clockData, 0, sizeof clockData);
    calls = events = writes = 0;
}
static void testDates(void) {
    int weekday = 5; // Friday, 1 Jan 2010
    static const int length[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    for(int y=10; y<=99; ++y) {
        for(int m=1; m<=12; ++m) {
            int n = length[m-1] + (m == 2 && y%4 == 0);
            for(int d=1; d<=n; ++d) {
                assert(podaj_dzien(y,m,d) == weekday);
                weekday = weekday % 7 + 1;
            }
            assert(podaj_dzien(y,m,n+1) == 0);
        }
    }
    assert(!podaj_dzien(0,0,0) && !podaj_dzien(100,1,1));
    assert(!podaj_dzien(26,0,1) && !podaj_dzien(26,13,1) && !podaj_dzien(26,1,0));
}
static void testPortMapping(void) {
    clear();
    Const.s_GPIO[2].val = 3;
    assert(thermostatUsesPt(3));
    assert(!thermostatUsesPt(0) && !thermostatUsesPt(0x83) && !thermostatUsesPt(65535));
    for(int i=0; i<_Size_wy; i++) {
        memset(Var.wsk_termost, 1, sizeof Var.wsk_termost);
        memset(Var.delay_termost, 1, sizeof Var.delay_termost);
        int m = t_wy[i]-1;
        Const.s_GPIO[m].val = 11;
        Var.gpio[m] = 11;
        resetPortDelay(m);
        assert(Var.wsk_termost[i] && Var.delay_termost[i]);
        Var.gpio[m] = 0;
        resetPortDelay(m);
        for(int j=0; j<_Size_wy; j++) {
            assert(!!Var.wsk_termost[j] == (j!=i));
            assert(!!Var.delay_termost[j] == (j!=i));
        }
    }
    for(int i=0; i<_Size_we; i++) {
        memset(Var.wsk_we, 1, sizeof Var.wsk_we);
        memset(Var.delay_we, 1, sizeof Var.delay_we);
        memset(Var.delay_wepk, 1, sizeof Var.delay_wepk);
        int m = t_we[i]-1;
        Const.s_GPIO[m].val = i%2 ? 4 : 13;
        resetPortDelay(m);
        for(int j=0; j<_Size_we; j++) {
            assert(!!Var.wsk_we[j] == (j!=i));
            assert(!!Var.delay_we[j] == (j!=i));
            assert(!!Var.delay_wepk[j] == (j!=i));
        }
    }
}
static void testTimers(void) {
    for(int i=0; i<_Size_wy; i++) {
        clear();
        Const.s_GPIO[t_wy[i]-1].val = 10;
        Const.s_Tim[i] = (struct s_timer){3601,3603,3605,3607,3602,3604,3606,3608,129};
        clockData[4]=1;
        clockData[6]=1;
        ObslugaTimer(); // unset date
        clockData[0]=26; clockData[1]=12; clockData[2]=20; // Sunday
        ObslugaTimer();
        assert(!calls && !events && !writes);
        clockData[2]=21; // Monday
        for(int s=1; s<=8; s++) {
            clockData[6]=s;
            ObslugaTimer();
            ObslugaTimer(); // repeated processing must not repeat writes
            assert(calls==s && events==s && writes==0 && last==i);
            assert(Const.s_WY[0].val == ((s&1)<<i));
            assert(Var.logicTi == (uint32_t)((s&1)<<(t_wy[i]-21)));
        }
    }
}
static void testTimerRecovery(void) {
    clear();
    Const.s_GPIO[t_wy[0]-1].val=10;
    struct s_timer *timer=&Const.s_Tim[0];
    *timer=(struct s_timer){.godzON1=23*3600,.godzOF1=3600,.akt=129};
    assert(timerState(timer,1,23*3600+2));
    assert(timerState(timer,2,3600+2)); // Tuesday is not enabled.
    timer->akt=131;
    assert(timerState(timer,2,1800));
    assert(!timerState(timer,2,3602));
    assert(!timerState(timer,0,1800));
    timer->godzON1=86400;
    timer->godzOF1=86400;
    assert(!timerState(timer,1,0)); // OFF wins, no transient ON.
    timer->godzOF1=2;
    assert(timerState(timer,1,0));
    assert(!timerState(timer,1,3));
    timer->godzON1=0;
    assert(!timerState(timer,1,0));
    timer->godzON1=1;
    clockData[0]=26;clockData[1]=12;clockData[2]=21;
    clockData[6]=1;ObslugaTimer();
    clockData[6]=4;ObslugaTimer();
    assert(calls==2 && events==2 && !writes && !Const.s_WY[0].val);
    assert(smsTimerParse("ON1: 1439:59","ON1:")==86399);
    assert(smsTimerParse("ON1: 00:00","ON1:")==86400);
    assert(smsTimerParse("ON1: --:--","ON1:")==0);
    assert(smsTimerParse("ON1: 15:99","ON1:")==-1);
}

static void testThermostats(int i) {
    clear();
    const int m=t_wy[i]-1;
    Const.s_GPIO[m].val=11;
    Const.s_Term[i]=(struct s_termostat){.prog=220,.hist=10};
    Const.s_Czujki[0].addr_DS[8]=5;
    Var.value[0]=230;
    ObslugaTermostatu();
    assert(!calls); // disabled
    Const.s_Term[i].nr_temp=5;
    ObslugaTermostatu();
    assert(calls==1 && last==i && Const.s_WY[0].val==(1<<i));
    for(int v=225; v>=215; --v) {
        Var.value[0]=v;
        ObslugaTermostatu();
        assert(calls==1 && Const.s_WY[0].val==(1<<i));
    }
    Var.value[0]=214;
    ObslugaTermostatu();
    assert(calls==2 && !Const.s_WY[0].val);
    Const.s_Term[i].nr_temp=0x85;
    ObslugaTermostatu(); // no humidity sample
    assert(calls==2 && !Var.delay_termost[i]);
    int second=_Size__s_Czujki_info-1;
    Const.s_Czujki[second].addr_DS[8]=5;
    Const.s_Term[i].czas_reak=2;
    Var.value[second]=230;
    ObslugaTermostatu();
    assert(Var.delay_termost[i] && calls==2);
    Var.value[second]=0x7fff;
    ObslugaTermostatu();
    assert(!Var.delay_termost[i] && calls==2);
    Var.value[second]=230;
    ObslugaTermostatu();
    tick+=1999;
    ObslugaTermostatu();
    assert(calls==2);
    tick++;
    ObslugaTermostatu();
    assert(calls==3 && events==3 && Const.s_WY[0].val==(1<<i));
    Var.value[second]=210;
    ObslugaTermostatu();
    Const.s_Czujki[second].addr_DS[8]=0;
    ObslugaTermostatu();
    ObslugaTermostatu();
    assert(calls==3 && Const.s_WY[0].val==(1<<i));
}
static int rotations;
void AutomationService(void);
void Rotacja(void){rotations++; AutomationService();}
''' + (root/'Inc/automation.inc').read_text() + r'''
''' + part('Src/http.c','// ESP notifications share','static unsigned char wifiPoll;') + r'''
static void testWait(void){
    clear();
    tick=startTick=UINT32_MAX-1500u;
    memset(buf_p,0xab,sizeof buf_p);
    clockData[0]=26;clockData[1]=12;clockData[2]=21;
    Const.s_GPIO[t_wy[0]-1].val=10;
    Const.s_Tim[0]=(struct s_timer){.godzON1=1,.godzOF1=3,.akt=129};
    Const.s_GPIO[t_wy[1]-1].val=11;
    Const.s_Term[1]=(struct s_termostat){.prog=220,.nr_temp=5,.czas_reak=2};
    Const.s_Czujki[0].addr_DS[8]=5;
    Var.value[0]=230;
    AutomationService();
    assert(!rotations);
    AutomationStart();
    AutomationDelay(5000);
    assert(rotations==21 && calls==3 && events==3 && Const.s_WY[0].val==2);
    tick=startTick=UINT32_MAX-1500u;
    clockData[6]=0;
    buf_rx2[0]=0;
    rotations=calls=events=0;
    Var.value[0]=210;
    AutomationStart();
    assert(wifiWait("SEND OK",5000)==ESP_READY);
    assert(!strcmp(buf_rx2,"SEND OK\r\n+IPD,2,3:GET"));
    assert(calls==3 && events==3 && !Const.s_WY[0].val);
    for(unsigned j=0;j<sizeof buf_p;j++) assert(buf_p[j]==0xab);
}
static void testSMS(void) {
    clear();
    Const.s_Tim[0].godzON1=3599;
    Wyslij_SMS_Timer(1);
    assert(strstr((char *)buf_sms, "ON1: 59:59\r\nON2: --:--"));
    memset(&Const.s_PK[0], 'T', sizeof Const.s_PK[0]);
    Const.s_Tim[0]=(struct s_timer){86399,86398,86397,86396,86395,86394,86393,86392,127};
    Wyslij_SMS_Timer(1);
    assert(strstr((char *)buf_sms, "ON: 1439:59 1439:58 1439:57 1439:56"));
    assert(strstr((char *)buf_sms, "OFF: 1439:55 1439:54 1439:53 1439:52"));
    assert(strstr((char *)buf_sms, "Po 1 Wt 1 Sr 1 Cz 1 Pi 1 So 1 Ni 1"));
    Wyslij_SMS_Termostat(1);
    Const.s_Term[0].nr_temp=0x85;
    Wyslij_SMS_Termostat(1);
    Const.s_GPIO[4].val=3;
    Const.s_Term[0]=(struct s_termostat){.prog=32766,.hist=32766,.nr_temp=5,.czas_reak=65535};
    Wyslij_SMS_Termostat(1);
    assert(strstr((char *)buf_sms, "Czas zwloki: 1092:15"));
    assert(messages==5);
}
int main(void) {
    initPorts();
    testDates();
    testPortMapping();
    testTimers();
    testTimerRecovery();
    for(int i=0;i<_Size_wy;i++) testThermostats(i);
    testWait();
    testSMS();
    puts("OK: 2010-2099, 13 timer channels, thermostat hysteresis/delay, sensor loss, port mapping, SMS");
}
'''

with tempfile.TemporaryDirectory() as directory:
    binary = Path(directory) / 'controls'
    subprocess.run(['cc', '-std=gnu11', '-O1', '-fsanitize=undefined', '-fno-sanitize-recover=all',
                    '-x', 'c', '-', '-o', binary], input=code, text=True, check=True)
    subprocess.run([binary], check=True)
