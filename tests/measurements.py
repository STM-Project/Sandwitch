"""Run sensor conversion, timeout and alarm paths with simulated GPIO, ADC and 1-Wire."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]


def part(file, start, end=None):
    text = (root / file).read_text('latin1')
    pos = text.index(start)
    return text[pos:text.index(end, pos) if end else None]


def header(start, end):
    return part('Inc/modem_uart.h', start, end)


def ds(start, end):
    return part('Src/ds18b20.c', start, end)


code = r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "zdarzenia.h"
#include "we.h"
#undef TM_GPIO_GetInputPinValue
#define _Size__s_gpio _Size_port
#define _Size__s_Czujki_info (2*_Size_te)
#define dbg3(...)
''' + header('#define _Size_port ', '//#################################################') + header(
    '#define Size_probe_pt', '#define _Imp_IleVal'
) + header('#define _Size_sms_wsk', '#define _Size_buf_TME') + header(
    'struct __attribute__ ((packed))  s_wartosci', 'unsigned char wykres_nr;'
) + r'''
    uint32_t logicWe;
    uint64_t logicTemp;
} Var;
''' + header('struct __attribute__ ((packed))  s_nap_pt', 'struct __attribute__ ((packed))  s_telefon') + header(
    'struct __attribute__ ((packed))  s_wejscia', 'struct __attribute__ ((packed))  s_termostat'
) + r'''
static struct {
    struct s_Czujki_info s_Czujki[_Size__s_Czujki_info];
    struct s_nap_pt s_ADC_pt[_Size_pt];
    struct s_nap_TT s_ADC_TT[_Size_TT];
    struct s_wejscia s_WE[_Size_we];
    struct {uint8_t val;} s_GPIO[_Size_port];
    struct {uint16_t val;} s_WY[1];
} Const;
typedef int GPIO_TypeDef;
static uint8_t lifeLora[_Size_port], sms_wsk[_Size_sms_wsk], buf_p[256], data[6];
static unsigned adc, start_error, poll_error, polls, samples, switches, events[64], count;
static int16_t ttemp;
static void ZapisZdarzenia(int group,int kind,int index){
    assert(count<64);
    events[count++]=kind;
}
static void GPIO_PK(int n){ assert(n==0); switches++; }
#define HAL_OK 0
#define HAL_ADC_Start(h) (starts++,start_error)
static unsigned starts, adc_step;
#define HAL_ADC_GetValue(h) (adc+adc_step*samples++)
#define HAL_ADC_PollForConversion(h,t) (assert((t)>0 && (t)<=5),polls++,poll_error)
#define HAL_Delay(ms) ((void)0)
#define NrPortuNaPortZewn(p,g,pin) (*(g)=NULL,*(pin)=1)
#define TM_GPIO_SetPinAsInput(...) (now=0)
#define TM_GPIO_SetPinAsOutput(...)
#define TM_GPIO_SetPinLow(...)
#define TM_GPIO_SetPinHigh(...)

// Generate DHT22 ACK and the 40 low/high bit pairs. A line fault can
// interrupt either phase, including in the middle of a data byte.
static unsigned now, counter, fault, stuck;
static uint8_t payload[5]={2,48,0,240,34};  // 56% RH, 24.0 degrees
static int pin_read(void){
    unsigned t=now++;
    assert(t<6000);
    if(t>=fault) return stuck;
    if(t<170) return t<10 || t>=90;
    t-=170;
    for(unsigned i=0;i<40;i++){
        if(t<50) return 0;
        t-=50;
        unsigned width=payload[i/8]&(128u>>(i%8)) ? 70 : 26;
        if(t<width) return 1;
        t-=width;
    }
    return 0;
}
#define TM_GPIO_GetInputPinValue(g,p) pin_read()
#define __HAL_TIM_SET_COUNTER(h,v) (counter=now-(v))
#define __HAL_TIM_GET_COUNTER(h) (now-counter)
static void czekaj_us(int us){ counter=now; now+=us; }
static unsigned missing, byte_index;
static uint8_t scratch[]={0x91,0x01,0x4b,0x46,0x7f,0xff,0x0c,0x10,0x70};
#define reset_1wire(g,p) (byte_index=0,missing)
#define send_1wire(...)
#define receiver_1wire(g,p) scratch[byte_index++]
''' + part('Inc/gpio.h', '#define __Port_Ogoln_1 ', '#define P1_ogoln__0') + r'''
static void init_sensor_ports(void){
''' + part('Src/http.c', 't_te[0]=__Port_Ogoln_1;', 't_we[0]=__Port_Ogoln_1;') + r'''
}
''' + part('Src/modem_uart.c', 'int WyszukajNrCzujkiDlaPortu(int port)\n{', 'int HttpMobilePK(') + part(
    'Src/main.c', 'uint32_t Mediana_tt(', 'void ConvertParamNET()'
) + part('Src/we.c', 'static void inputRelay(') + part(
    'Src/dht11.c', 'static int read_dht11_dat(', '//float convertCtoF'
) + ds('void liczRC(', 'unsigned char receiver_1wire') + ds(
    'unsigned char DS18B20_odczyt_T(', 'void wartTemp_odwrotnie ('
) + part('Src/modem_uart.c', 'char pokaz_DHT11(int port)\n{', '/*\nvoid pokaz_temp()') + ds(
    'static uint64_t alarmInputMask(', 'int WyszukajNrCzujkiDlaPortu('
) + r'''
static void clear(void){
    memset(&Var,0,sizeof Var);
    memset(&Const,0,sizeof Const);
    memset(sms_wsk,0,sizeof sms_wsk);
    count=0;
}

static void test_adc(void){
    assert(Wpis_Pt1000(184)==0x7fff && Wpis_Pt1000(3905)==0x7fff);
    assert(Wpis_Pt1000(185)==-200 && Wpis_Pt1000(3904)==849);
    for(unsigned r=186;r<3905;r++) assert(Wpis_Pt1000(r)>=Wpis_Pt1000(r-1));
    for(unsigned i=0;i<_Size_pt;i++){
        t_pt[i]=Const.s_Czujki[i].addr_DS[8]=i+1;
        Const.s_Czujki[i].korekcja=2;
        starts=polls=samples=0;
        adc=1942-(Size_probe_pt-1);
        adc_step=2;
        assert(ADC_avr_pt(i)==-8 && Var.value[i]==-8);
        assert(starts==Size_probe_pt && polls==Size_probe_pt && samples==Size_probe_pt);
        adc_step=0;
        poll_error=1;
        assert(ADC_avr_pt(i)==0x7fff && Var.value[i]==0x7fff);
        assert(samples==Size_probe_pt);
        poll_error=0;
        adc=4095; assert(ADC_avr_pt(i)==0x7fff && Var.value[i]==0x7fff);
        // A disconnect during the batch invalidates the entire average.
        samples=0;
        adc=2120;
        adc_step=200;
        assert(ADC_avr_pt(i)==0x7fff && Var.value[i]==0x7fff);
        adc_step=0;
        adc=2335;
        assert(ADC_avr_pt(i)==102);
        assert(Var.value[i]==102 && Const.s_ADC_pt[i].val==102);
    }
    // Both 0-10 V channels, calibration steps, saturation and a single spike.
    unsigned cases[][2]={{0,0},{5,10},{10,20},{21,22},{512,154},{2048,546},{4095,1066}};
    for(unsigned i=0;i<_Size_TT;i++){
        for(unsigned k=0;k<sizeof cases/sizeof cases[0];k++){
            adc=cases[k][0];
            for(unsigned j=0;j<Size_probe_tt;j++) ADC_avr_TT(i);
            assert(Const.s_ADC_TT[i].val==cases[k][1]);
            adc=0;
            assert(ADC_avr_TT(i)==(int)cases[k][1]);
        }
    }
}

static void test_eol(void){
    clear();
    t_we[0]=t_eol[0]=1;
    t_wy[0]=28;
    Const.s_GPIO[0].val=13;
    Const.s_WE[0].pk=28;
    Const.s_WE[0].czas_reak=1;
    Var.eol[0]=0xffff; // power-on value must not be interpreted on ADC failure
    polls=samples=0;
    start_error=1;
    ADC_avr_eol(0); WejsciaSMS();
    assert(!polls && !samples && Var.wsk_we[0]==EOL_ADC_INVALID);
    start_error=0;
    poll_error=1;
    for(int i=0;i<3;i++){ ADC_avr_eol(0); WejsciaSMS(); }
    assert(polls==3 && !samples && !count && !switches && Var.eol[0]==0xffff);
    poll_error=0;
    adc=3400; ADC_avr_eol(0); WejsciaSMS();
    assert(Var.wsk_we[0]==1 && !count && !switches);
    adc=0; ADC_avr_eol(0); WejsciaSMS();
    assert(Var.delay_we[0]==2);
    poll_error=1;
    ADC_avr_eol(0); WejsciaSMS();
    assert(!switches && Var.delay_we[0]==2 && !count);
    poll_error=0;
    ADC_avr_eol(0); WejsciaSMS();
    assert(switches==1 && count==2 && events[0]==_WeZwa && events[1]==_WEPKON);
    poll_error=1;
    ADC_avr_eol(0);
    lifeLora[0]=1; Var.we[0]|=1;
    ADC_avr_eol(0);
    assert(!(Var.wsk_we[0]&EOL_ADC_INVALID) && (Var.we[0]&1));
    // Removing the relay while the hold timer is active must not cause
    // an out-of-range access or affect another output.
    Const.s_WE[0].pk=0;
    WejsciaSMS();
    assert(!Var.delay_wepk[0] && switches==1);
    for(unsigned port=2;port<256;port++){
        if(port==28) continue;
        Const.s_WE[0].pk=port;
        inputRelay(0,1);
        inputRelay(0,0);
    }
    assert(switches==1);
    Const.s_WE[0].pk=28;
    inputRelay(0,0);
    assert(switches==2 && !Const.s_WY[0].val);
}

static void test_temperature(void){
    clear();
    char addr[8]={0};
    assert(DS18B20_odczyt_T(addr,&ttemp,NULL,0)==3 && ttemp==401);
    scratch[0]=0x5e; scratch[1]=0xff; scratch[8]=0x6a;
    assert(DS18B20_odczyt_T(addr,&ttemp,NULL,0)==3 && ttemp==-162);
    scratch[8]^=1;
    assert(DS18B20_odczyt_T(addr,&ttemp,NULL,0)==4 && ttemp==0x7fff);
    scratch[0]=0x50; scratch[1]=5; scratch[8]=0x1c;
    assert(DS18B20_odczyt_T(addr,&ttemp,NULL,0)==2 && ttemp==0x7fff);
    missing=1;
    assert(DS18B20_odczyt_T(addr,&ttemp,NULL,0)==1 && ttemp==0x7fff);

    Const.s_GPIO[4].val=9;
    Const.s_Czujki[0].addr_DS[8]=Const.s_Czujki[1].addr_DS[8]=5;
    Const.s_Czujki[0].korekcja=2;
    Const.s_Czujki[1].korekcja=-1;
    now=0; fault=6000; pokaz_DHT11(5);
    assert(Var.value[0]==24*16+2 && Var.value[1]==56*16-1);
    payload[4]^=1;
    now=0; pokaz_DHT11(5);
    assert(Var.value[0]==0x7fff && Var.value[1]==0x7fff);
    // 0xff is legitimate data, not a byte timeout.
    payload[2]=128; payload[3]=255; payload[4]=177;
    now=0;
    assert(DHT22_read(buf_p,buf_p+90,NULL,0)==1);
    assert(!strcmp((char *)buf_p,"-25.5") && GetTemperature()==-255 && GetHumidity()==56);
    for(stuck=0;stuck<2;stuck++){
        for(fault=0;fault<=3200;fault+=100){
            now=0;
            assert(!DHT22_read(buf_p,buf_p+90,NULL,0) && now<=fault+400);
        }
    }
    now=0; fault=6000;
    assert(DHT22_read(buf_p,buf_p+90,NULL,0)==1);
}

static void test_alarms(void){
    clear();
    Const.s_GPIO[4].val=9;
    Const.s_Czujki[0]=(struct s_Czujki_info){
        .prog_min1=10,.prog_max1=30,.prog_min2=5,.prog_max2=40,
        .hist=4,.czas_reak=1,.addr_DS={[8]=5}
    };
    Const.s_Czujki[1]=Const.s_Czujki[0];
    Var.value[1]=0x7fff;
    Var.value[0]=32; sprawdz_prog_temp();
    assert(!count && !Var.delay_czujki[0]);
    Var.value[0]=33; sprawdz_prog_temp();
    assert(!count && Var.delay_czujki[0]==2);
    sprawdz_prog_temp();
    assert(count==1 && events[0]==_TempPowPmax1 && Var.logicTemp==16);
    Var.value[0]=29; sprawdz_prog_temp(); sprawdz_prog_temp();
    assert(count==1);
    Var.value[0]=43; sprawdz_prog_temp(); sprawdz_prog_temp();
    assert(count==2 && events[1]==_TempPowPmax2);
    Var.value[0]=20; sprawdz_prog_temp(); sprawdz_prog_temp();
    assert(count==4 && events[2]==_TempNorm1 && events[3]==_TempNorm2 && !Var.logicTemp);
    Var.value[1]=2; sprawdz_prog_temp(); sprawdz_prog_temp();
    assert(count==6 && events[4]==_TempPonPmin1 && events[5]==_TempPonPmin2);
    assert(Var.logicTemp==(1ull<<36) && sms_wsk[_Size_sms_wsk-1]==18);
    // Last free SMS slot, then a second alarm with no space left.
    sms_wsk[_Size_sms_wsk-1]=207;
    Var.value[1]=20; sprawdz_prog_temp(); sprawdz_prog_temp();
    assert(count==8 && events[6]==_TempNorm1 && events[7]==_TempNorm2);
    assert(sms_wsk[207]=='T' && sms_wsk[210]==210);
}

static void test_dht_mapping(void){
    // Both thresholds use each port's second sensor as humidity, whether
    // channels are consecutive in configuration or interleaved.
    for(int interleaved=0;interleaved<=1;interleaved++){
        clear();
        for(unsigned j=0;j<4;j++){
            unsigned port=5+(interleaved ? j%2 : j/2);
            Const.s_GPIO[port-1].val=9;
            Const.s_Czujki[j]=(struct s_Czujki_info){
                .prog_min1=10,.prog_max1=30,.prog_min2=5,.prog_max2=40,
                .hist=4,.czas_reak=1,.addr_DS={[8]=port}
            };
            Var.value[j]=20;
        }
        Var.value[3]=43;
        sprawdz_prog_temp(); sprawdz_prog_temp();
        assert(count==2 && Var.logicTemp==(1ull<<37));
        Var.value[0]=Var.value[1]=Var.value[2]=43;
        sprawdz_prog_temp(); sprawdz_prog_temp();
        assert(count==8 && Var.logicTemp==((3ull<<36)|(3ull<<4)));
        Var.value[3]=20;
        sprawdz_prog_temp(); sprawdz_prog_temp();
        assert(count==10 && Var.logicTemp==((1ull<<36)|(3ull<<4)));
    }

    clear();
    init_sensor_ports();
    uint64_t humidity=0;
    for(unsigned j=0;j<_Size_te;j++){
        unsigned port=t_te[j];
        assert(port>0 && port<=32 && !(humidity & (1ull<<(port+31))));
        humidity|=1ull<<(port+31);
        Const.s_GPIO[port-1].val=9;
        Const.s_Czujki[2*j].addr_DS[8]=Const.s_Czujki[2*j+1].addr_DS[8]=port;
        Var.value[2*j+1]=1;
    }
    sprawdz_prog_temp();
    assert(count==_Size_te && Var.logicTemp==humidity);
}

int main(void){
    test_adc();
    test_eol();
    test_temperature();
    test_alarms();
    test_dht_mapping();
    puts("Pt1000, voltage filter, EOL ADC failures, DS18B20, DHT22 and alarms OK");
}
'''
with tempfile.TemporaryDirectory() as work:
    exe = Path(work) / 'measurements'
    subprocess.run(['gcc', '-std=gnu11', '-Os', '-funsigned-char', '-fsanitize=undefined',
                    '-fno-sanitize-recover=all', '-I', root / 'Inc', '-x', 'c', '-', '-o', exe],
                   input=code, text=True, check=True)
    subprocess.run([exe], check=True, timeout=5)
