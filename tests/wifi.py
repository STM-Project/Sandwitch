"""Run the ESP07 UART callbacks and Wi-Fi HTTP dispatch on the host."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1] / "Src"
src = (root / "modem_uart.c").read_text("latin1")
main = (root / "main.c").read_text("latin1")
irq = (root / "stm32f1xx_it.c").read_text("latin1")
assert "timer_main" not in src + main + irq


def part(start, end):
    pos = src.index(start)
    return src[pos:src.index(end, pos)]


tick = src[src.index("void SysTick__modem_GSM()"):]
assert "gsmOffNotice=1" in tick and "dbg3(" not in tick and "HAL_Delay(" not in tick
assert "if(gsmOffNotice)" in src

test = r'''
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#define _Size_buf_rx 500
#define _Size_buf_rx3 22
#define _Size_BufWifi 10000 - 4000
#define _Size_wy 13
#define _Size__s_pwm 3
#define _IleLor 10
#define HAL_UART_STATE_READY 1
#define HAL_UART_STATE_BUSY_RX 2
#define UART4 4
#define USART1 1
#define USART3 3
typedef struct { int Instance, RxState; } UART_HandleTypeDef;
static UART_HandleTypeDef huart1={USART1,1},huart3={USART3,1},huart4={UART4,1};
static int licz_htt=20;
static int mask=0, it, it2, it3, rearmed;
static uint32_t __get_PRIMASK(void){return mask;}
static void __disable_irq(void){mask=1;}
static void __set_PRIMASK(uint32_t value){mask=value;}
static char Received[2],Received2[2],Received3[2],buf_rx[500],buf_rx2[10000],buf_rx3[22];
static void HAL_UART_Receive_DMA(UART_HandleTypeDef *h, char *bytes, int len){
    assert(len==1 && bytes==Received2 && h==&huart1);
    if(h->RxState==HAL_UART_STATE_READY){h->RxState=HAL_UART_STATE_BUSY_RX; ++rearmed;}
}
#define HAL_UART_Receive_IT(h,p,n) ((void)0)
static int i,j,wybor_bitowy,wybor2_bitowy;
static char buf_p[255],buf_TME[255],*ptr,*ptr1;
static struct {
    struct {char ip[16];} s_Lan[1];
    struct {unsigned short freq; unsigned char duty;} s_PWM[_Size__s_pwm];
    struct {unsigned short x[_IleLor], y[_IleLor];} s_Map[1];
} Const;
''' + part("void HAL_UART_RxCpltCallback(", "void ResumptionReceiveDataFromGSM(") + \
    part("void ResumptionReceiveDataFromWifi(", "void ResumptionReceiveDataFromDebug(") + \
    part("static void wifiScanRows(", "void show_hex(") + \
    part("static int espBootSeen(", "void modem_uart()") + \
    part("int liczba_char_na_int()", "char *strstr_hex(") + \
    part("int odczyt_liczby_cgi(", "extern uint8_t computeDayOfWeek") + r'''
static int http_wstrz,WhichPage,WhichPage_p,HttpPort,delay_funkc[40],email,wskk,scroll;
static int saves,requests,elapsed,toggles,last,refreshes,mapwrites,posts;
#define dbg3(x) ((void)0)
#define AutomationDelay HAL_Delay
static void AutomationService(void){}
static void HAL_Delay(int ms){elapsed+=ms;}
static int WhichPageForGET(const char *p){
    if(strstr(p,"GET /mobile/pk")) return 17;
    if(strstr(p,"GET /SensLora.txt")) return 77;
    return 8;
}
#define HTTP_TT_OK 100
#define HTTP_TT_ERROR 101
#define wifiTranslationPost(p) (++posts)
#define HttpPageStartSend() (++requests)
#define Http_cgi(p) (++saves)
#define HttpRefreshSend(sz) (++refreshes,0)
#define HttpMobilePK(id) (++toggles,last=(id))
#define ZapiszFlash() (++mapwrites)
#define wybierz_cyfry(p) atoi(p)
#define SprawdzZadanieGET() ((void)0)
#define queue_email_test() ((void)0)
#define zmiana_ekranu() ((void)0)
#define HttpDynTME() ((void)0)
#define InitUartWifiHttp() ((void)0)
#define FlashWsadPrg(a,b) ((void)0)
static int pwmApplied;
static void GPIO_PWM(int channel){ assert(channel==2); ++pwmApplied; }
#define Flash_in_progr_char_na_32(a,b,c) ((void)0)
#define FunctionLogicOperation() ((void)0)
#define HttpLogicParser(p) 2
#define HTTP_task_LEN 8
static int replay_packet[HTTP_task_LEN],li_WifiCipsend[2]={1,0},czujki_timer,tim_retr_lora;
static uint32_t ticksMs,irTicks,schedulerTicks,delayTicks;
#define HAL_GetTick() ticksMs
static int start=1,txBusy,txCalls;
#define HAL_BUSY 2
#define __get_IPSR() 0
#define ZapisSesjiLogGSM(a,b,c) ((void)0)
static int HAL_UART_Transmit(UART_HandleTypeDef *h, uint8_t *p, size_t n, unsigned timeout){
    assert(h==&huart4 && n==2 && !memcmp(p,"AT",2) && timeout==100);
    ++txCalls;
    if(txBusy>0){--txBusy; ++ticksMs; return HAL_BUSY;}
    return 0;
}
''' + part("void dbg(char* txt)", "void dbg2(char* txt)") + r'''
#define HAL_IncTick() (++ticksMs)
#define ir_tick() (++irTicks)
#define SysTick__modem_GSM() (++schedulerTicks)
#define FunctionDelayService() (++delayTicks)
#define HAL_SYSTICK_IRQHandler() ((void)0)
static int readyIn;
static int TM_NRF24L01_DataReady(void){
    if(readyIn==0) return 1;
    --readyIn; ++ticksMs;
    return 0;
}
static void TM_NRF24L01_GetData(char *p){*p='Y';}
''' + main[main.index("int NRF_odbierz("):main.index("void NRF_Start()", main.index("int NRF_odbierz("))] + \
    irq[irq.index("void SysTick_Handler(void)"):irq.index("void RTC_IRQHandler(void)")] + r'''
''' + part('static int wifiHttpPending(void)', 'void TasksRealize(void)') + r'''
static void dispatch(void){
''' + part('/* A probe OK', 'if(licz_htt<10000)') + r'''
    if(delay_funkc[31] && strstr(buf_rx2,"\r\nOK")) ResumptionReceiveDataFromWifi();
    dispatchWifiHttp:

''' + part(r'if(ptr=strstr(buf_rx2,"\r\n+IPD,"))' + "\n  {", 'omin_ipd:') + r'''
    omin_ipd: ;
    }
}
static void scan(void){
''' + part('if(ptr=strstr(&buf_rx2[0],"+CWLAP:"))', 'if(ptr=strstr(&buf_rx2[0],"+CIFSR:"))') + r'''
    SearchWifiFunction();
}
static void get(const char *path){
    sprintf(buf_rx2,"\r\n+IPD,4,500:GET /%s HTTP/1.1\r\n\r\n",path);
    dispatch();
}
int main(void){
    ticksMs=UINT32_MAX-100;
    txBusy=501; dbg("AT"); assert(txCalls==500 && txBusy==1);
    dbg("AT"); assert(txCalls==502);
    mask=1; txBusy=5; dbg("AT"); assert(txCalls==503);
    mask=0; ticksMs=0;
    for(int n=0;n<1000;++n) SysTick_Handler();
    assert(!schedulerTicks && !delayTicks && ticksMs==1000 && irTicks==1000);
    SysTick_Handler();
    assert(schedulerTicks==1 && delayTicks==1 && ticksMs==1001 && irTicks==1001);
    assert(czujki_timer==1 && li_WifiCipsend[0]==2 && !li_WifiCipsend[1]);
    for(int n=0;n<HTTP_task_LEN;n++) assert(replay_packet[n]==191);
    for(int timeout=1;timeout<=3000;timeout+=13) {
        char data=0;
        ticksMs=UINT32_MAX-3; readyIn=timeout-1;
        assert(NRF_odbierz(&data,timeout)==1 && data=='Y');
        data=0; ticksMs=UINT32_MAX-3; readyIn=timeout;
        assert(NRF_odbierz(&data,timeout)==0 && !data);
    }
    // DMA abort recovery does not reset another UART or clobber the TX payload.
    buf_rx2[6000]='X';
    it2=4; buf_rx2[0]='A';
    HAL_UART_ErrorCallback(&huart3);
    assert(it2==4 && !rearmed);
    HAL_UART_ErrorCallback(&huart1);
    assert(it2==0 && !buf_rx2[0] && rearmed==1);
    licz_htt=0;
    memcpy(buf_rx2,"\xe0\xe0",2);it2=2;
    HAL_UART_ErrorCallback(&huart1);
    assert(espBootSeen(buf_rx2,it2));
    assert(espBootSeen("\0noise\r\nready\r\n",15));
    assert(!espBootSeen("ready\r",6));
    for(unsigned mode=0;mode<=12;mode+=4){
        assert(lcdMayStart(0x20,0,mode,10000,5000));
        assert(lcdMayStart(0,1,mode,3,30000));
        assert(lcdMayStart(0x10,1,mode,20,8000));
        assert(lcdMayStart(0,1,mode,0,2000)==(mode==0));
    }
    licz_htt=20;it2=0;
    for(int n=0;n<12000;++n){
        Received2[0]='Z'; huart1.RxState=HAL_UART_STATE_READY;
        HAL_UART_RxCpltCallback(&huart1);
        assert(it2>=0 && it2<6000 && buf_rx2[6000]=='X');
    }
    assert(rearmed==12001);
    mask=1; ResumptionReceiveDataFromWifi();
    assert(mask==1 && it2==0 && buf_rx2[6000]=='X');
    mask=0; ResumptionReceiveDataFromWifi(); assert(!mask);
    assert(!wifiIpField(",\"192.168.1.1") && !wifiIpField(",\"192.%d\""));
    assert(!wifiIpField(",\"123.123.123.1234\""));
    assert(wifiIpField(",\"192.168.137.32\"\r\n") && !strcmp(buf_p,"192.168.137.32"));

    const char *report="+CWLAP:(3,\"50%_abc\",-100,\"ab:cd:ef:12:34:56\",11,0)\r\n"
                       "+CWLAP:(4,\"01234567890123456789012345678901\",-42,6)\r\n";
    for(size_t n=0;n<=strlen(report);++n){
        char *p=malloc(n+1); memcpy(p,report,n); p[n]=0;
        ResumptionReceiveDataFromWifi(); wifiScanRows(p); free(p);
    }
    assert(!strcmp(buf_rx2,"WPA2_PSK") && !strcmp(buf_rx2+14,"-100"));
    assert(!strcmp(buf_rx2+19,"11") && !strcmp(buf_rx2+22,"50%_abc"));
    assert(!strcmp(buf_rx2+64+22,"01234567890123456789012345678901"));
    for(int len=999;len<=1001;++len){
        strcpy(buf_rx2,report);
        memset(buf_rx2+strlen(report),'x',len-strlen(report)); buf_rx2[len]=0;
        scan();
        assert(strstr(buf_rx2+6000,"50%_abc") && strlen(buf_rx2+6000)<4000);
    }

    // Every truncated prefix must be inert, including the final missing LF.
    elapsed=0;
    const char *line="\r\n+IPD,2,500:GET /mobile/pk013 HTTP/1.1\r\n";
    for(size_t n=0;n<strlen(line);++n){
        memcpy(buf_rx2,line,n); buf_rx2[n]=0;
        dispatch();
        assert(!toggles && !requests && !elapsed);
    }
    strcpy(buf_rx2,"\r\nOK\r\n");
    delay_funkc[31]=5;
    assert(wifiProbeExpired());
    strcat(buf_rx2,line);
    ticksMs=UINT32_MAX-1000u;
    http_wstrz=1;
    assert(!wifiProbeExpired());
    ticksMs+=2999;
    assert(!wifiProbeExpired());
    ticksMs++;
    assert(wifiProbeExpired());
    assert(!wifiProbeExpired());
    dispatch();
    assert(!toggles && strstr(buf_rx2,line) && delay_funkc[31]==5);
    http_wstrz=0; dispatch(); assert(toggles==1 && last==12 && HttpPort=='2');
    get("mobile/pk000"); get("mobile/pk014"); get("mobile/pk257"); get("mobile/pk00A");
    assert(toggles==1 && !delay_funkc[31]);
    get("mobile/pk001"); assert(toggles==2 && last==0);
    get(""); assert(WhichPage==15 && HttpPort=='4');
    strcpy(buf_rx2,"\r\n+IPD,0,500:GET /main HTTP/1.1\r\n");
    dispatch(); assert(WhichPage==8 && HttpPort=='0');
    strcpy(buf_rx2,"\r\n+IPD,3,200:GET /lpc.cgi?n_a=1\r\n+IPD,3,30:&n_109_zapisz= HTTP/1.1\r\n");
    dispatch(); assert(saves==1 && HttpPort=='3');
    elapsed=0; get("lpc.cgi?obsolete"); assert(saves==1 && elapsed<100);
    WhichPage=1669; get("lpc.cgi/n_GPIO_val_021=08&n_109_zapisz="); assert(saves==2);
    WhichPage=15;
    get("lpc.cgi/n_pwm3=87&n_115_zapisz="); assert(Const.s_PWM[2].duty==87 && pwmApplied==1);
    get("lpc.cgi/n_pwm0=55&n_115_zapisz="); get("lpc.cgi/n_pwm9=55&n_115_zapisz=");
    get("lpc.cgi/n_pwm3=101&n_115_zapisz=");
    get("lpc.cgi/n_115_zapisz="); assert(Const.s_PWM[2].duty==87 && pwmApplied==1);
    assert(odczyt_liczby_cgi("1234.99")==1234 && !odczyt_liczby_cgi("12345&"));
    get("SensLora.txt?7_3_"); assert(!mapwrites && !Const.s_Map[0].x[0]);
    get("SensLora.txt?7_3_2_4_3_9_4_4_5_5_6_6_7_7_8_8_9_9_10_10_");
    assert(mapwrites==1 && Const.s_Map[0].x[0]==7 && Const.s_Map[0].y[9]==10);
    strcpy(buf_rx2,"\r\n+IPD,2,32:POST /tt-save HTTP/1.1\r\n\r\n");
    dispatch(); assert(posts==1 && WhichPage==HTTP_TT_OK && HttpPort=='2');
    puts("SysTick, nRF wrap, ESP UART, scan, IP, partial/queued HTTP, relay, PWM, map and saves OK");
}
'''
with tempfile.TemporaryDirectory() as work:
    c = Path(work) / "wifi.c"
    c.write_text(test, "latin1")
    out = Path(work) / "wifi"
    subprocess.run(["cc", "-std=gnu11", "-O1", "-g", "-fsanitize=address,undefined",
                    "-fno-sanitize-recover=all", "-no-pie", str(c), "-o", str(out)], check=True)
    subprocess.run([str(out)], check=True, timeout=10)
