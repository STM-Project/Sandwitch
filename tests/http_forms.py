"""Simulate ESP forms, Wi-Fi ACK timeouts, table bounds and a reset on the host."""
from pathlib import Path
import tempfile
import subprocess

root = Path(__file__).resolve().parents[1]
src, header, irq = [(root/f).read_text('latin1') for f in
                   ('Src/http.c','Inc/modem_uart.h','Src/stm32f1xx_it.c')]


def part(start, end, source=src):
    i=source.index(start)
    return source[i:source.index(end,i)]


code = r'''
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#define _Size_port 33
#define _Size_wy 13
#define _Size_we 18
#define _Size_imp 4
#define _Size__s_Czujki_info 36
#define _Size__s_Lan 2
#define HTTP_TT_ERROR 1703
''' + part('#define MAX_SIGOUT','enum operInLogic',header) + part('enum operInLogic','enum operOutLogic',header) + \
part('enum operOutLogic','#define Size_probe_pt',header) + \
part('struct __attribute__ ((packed))  s_LogicOutputName','struct __attribute__ ((packed))  s_Logic\n',header) + \
part('struct __attribute__ ((packed))  s_Logic\n','};',header) + r'''
};
#define _Ilosc_Tel 8
''' + part('struct __attribute__ ((packed))  s_telefon','struct __attribute__ ((packed))  s_siec_lan',header) + r'''
static int microMode(void){return 0;}
static struct {
    struct s_telefon s_Tel[1];
    struct {uint8_t ma[8];} s_Dzw[1];
    struct {uint8_t sms[8];} s_Rap[1];
    struct {uint16_t sms[2];} s_Ma[8];
    struct s_LogicOutputName OutNameLogic[1];
    struct s_Logic Logic[MAX_SIGOUT];
    struct {uint8_t addr_DS[9];} s_Czujki[36];
    struct {unsigned val;} s_GPIO[33],s_WY[1];
    struct {unsigned ma[13];} s_Rot[1];
    uint32_t logicEnabled;
} Const;
struct GateBits {uint8_t binaryInputSignal,binaryOutputSignal;};
static struct {uint32_t logicWe,logicTi;uint64_t logicTemp;
    struct {struct GateBits IGate[4],AGate[2],FGate[1];} Logic[30];} Var;
static int t_wy[]={28,29,30,31,32,33,24,25,26,27,21,22,23};
static int calls,hidden,frames,failed;
static int panelVisible(int p){return p!=hidden;}
static int ir_saved(int slot){assert(slot==4);return frames;}
int GPIO_PK(int p){assert(p==7);calls++;return !failed;}
''' + (root/'Inc/logic_output.h').read_text().replace('#pragma once','') + part('int8_t GateLogicOperat(', 'void Start_GPIO(', (root/'Src/main.c').read_text('latin1')) + r'''
static void cycle(void){RewriteLogicInputs();FunctionLogicOperation();logicOutputs();}

static char HttpPort='1',w,last[41];
static int saves,fields;
''' + part('static int indexedPage(', 'char *microRequest(') + part('static void readSetting(', 'void dopelnij_nazwy(') + \
part('unsigned char korekcja_formatu_GET(', 'unsigned char wzor_wpisu_temp(') + \
part('void Wprowaz_Temp_i_Wilg(', 'int GPIO_PK(int p)') + part('int Cgi_liczba(', 'void TransPrgPtDS(') + \
part('static int portMode(', 'char *CGI_Wpis2(') + part('static void copySetting(', '#define SAVE_SETTING') + r'''
static void CGI_Wpis(char *key,char *value) {
    char *ptr,*var=key,*buf_p=value;
    int k,i;
    if(0){}
''' + part('  else if(ptr=strstr(var,"s_nrtel"))','// ----------- Usatw Rotacje') + r'''
    else {
    assert(validSetting(key));
    if(!fields) assert(!strcmp(key,"s_PK_nazwa_013") && !strcmp(value,"Pokoj 50%"));
    else assert(!strcmp(key,"s_Wifi_haslo_002") && !strcmp(value,"a%+@!"));
    copySetting((unsigned char *)last,sizeof last,value);
    fields++;
    }
}
static char *CGI_Wpis2(char *action,char *more,const char *lan){
    assert(!strcmp(action,"n_109_zapisz=") && !lan);
    saves++; *more=0; return action;
}
''' + part('static char *wifiForm(', 'void SendHttpData(') + r'''
static char buf_rx2[10000],HttpReload[300],buf_p[255];
static int hiwdg,i,it2,wybor_bitowy=0x400,elapsed,feeds,timers,mode,commands,licz_htt;
static int FragmentPagePacketCounter,li_WifiCipsend[2];
#define HTTP_Len_Reload 6
static int ticks;
static void dbg3(const char *s){if(!strcmp(s,"\033[38;5;245mi\033[0m")) ticks++;}
static void AutomationService(void){++timers;}
static uint32_t HAL_GetTick(void){return UINT32_MAX-250u+(uint32_t)elapsed;}
static void HAL_Delay(int t){
    elapsed+=t+1;
    if(mode==10 && elapsed>=4800) strcpy(buf_rx2,"\r\nSEND OK\r\n+IPD,2,22:GET /lan HTTP/1.1\r\n");
    if(mode==13 && elapsed>=2100) strcpy(buf_rx2,"\r\nOK\r\n > ");
    if(mode==12 && elapsed>=690) strcpy(buf_rx2,"\r\nOK\r\n");
}
static void HAL_IWDG_Refresh(int *h){assert(h==&hiwdg); ++feeds;}
static void ResumptionReceiveDataFromWifi(void){buf_rx2[0]=0;it2=0;}
static void SendDataToModemWifi(char *s){
    if(mode==11 || mode==12) {assert(!strcmp(s,"AT\r\n")); commands++; return;}
    if(!strcmp(s,"AT+CIPCLOSE=1\r\n")) {strcpy(buf_rx2,"1,CLOSED");return;}
    assert(!strcmp(s,"AT+CIPSEND=1,3\r\n"));
    if(mode==1 || mode==13) return;
    strcpy(buf_rx2,mode==2?"\r\nERROR\r\n":"\r\n>");
}
static void HttpDataSendService(void){
    assert(FragmentPagePacketCounter++==999);
    if(mode==6) {strcpy(buf_rx2,"\r\n1,CLOSED\r\n");return;}
    if(mode==7) {strcpy(buf_rx2,"\r\nWIFI DISCONNECT\r\n");return;}
    if(mode==8) {strcpy(buf_rx2,"\r\nbusy p...\r\n");return;}
    if(mode==9) {strcpy(buf_rx2,"\r\nlink is not valid\r\n");return;}
    if(mode==10) {strcpy(buf_rx2,"\r\n3,CLOSED\r\n");return;}
    if(mode!=3) strcpy(buf_rx2,mode==4?"\r\nSEND FAIL":"\r\nSEND OK\r\n+IPD,2,22:GET /lan HTTP/1.1\r\n");
}
static int HttpCommandSendService(void){
    commands++; strcpy(buf_rx2,mode==5?"3,CLOSED":"1,CLOSED");return 1;
}
static int resets;
#define RstWifi() (++resets)
#define HAL_UART_Abort(x) ((void)0)
''' + part("void InitUartWifiHttp(void)\n{","void InitUartGSM(void)",(root/"Src/modem_uart.c").read_text("latin1")) + part('static void queueWifiReads(', 'void HttpPageStartSend(') + part('int HttpRefreshSend(', 'void NrPageToString(') + r'''
#define RCC_CSR_PORRSTF (1u<<27)
static struct {uint32_t CSR;} r;
static struct {uint32_t CFSR,HFSR;} s;
#define RCC (&r)
#define SCB (&s)
#define __HAL_RCC_CLEAR_RESET_FLAGS() (r.CSR=0)
#define __DSB()
''' + part('#define FAULT_MARK','/* USER CODE END 0 */',irq) + part('void HardFault_Handler(void)','/* USER CODE END HardFault_IRQn 0 */',irq) + r'''
}
int main(void){
    const char *q="GET /lpc.cgi?n_s_PK_nazwa_013=Pokoj+50%25&n_s_Wifi_haslo_002=a%25%2B%40%21&n_109_zapisz= HTTP/1.1";
    char msg[512];
    for(int n=13;n<strlen(q);++n) {
        sprintf(msg,"\r\n+IPD,1,%d:%.*s\r\n+IPD,1,%zu:%s\r\nn_s_ignore=\r\n",n,n,q,strlen(q)-n,q+n);
        saves=fields=0;
        Http_cgi(msg);
        assert(saves==1 && fields==2 && !strcmp(last,"a%+@!"));
    }
    for(int n=0;n<strlen(q);++n){
        sprintf(msg,"\r\n+IPD,1,123:%.*s",n,q);
        saves=fields=0;
        Http_cgi(msg); assert(!saves && !fields);
    }
    strcpy(msg,"+IPD,1,40:GET /lpc.cgi?n_s_abc=\r\n+IPD,3,44:123&n_109_zapisz= HTTP/1.1\r\n");
    Http_cgi(msg); assert(!fields && !saves);
    strcpy(msg,"+IPD,1,56:GET /lpc.cgi?n_s_01234567890123456789012345678901234567890123456789_001=X&n_109_zapisz= HTTP/1.1\r\n");
    Http_cgi(msg); assert(!fields && !saves);
    for(int n=0;n<1000;n++){
        sprintf(msg,"%03d HTTP/1.1",n);
        assert(indexedPage(msg,500,13)==((n && n<=13)?500+n:HTTP_TT_ERROR));
        sprintf(msg,"n_s_Tim_godzON1_%03d",n);
        assert(validSetting(msg)==(n>=1 && n<=13));
    }
    uint8_t index,port_mode;
    for(int n=0;n<35;n++) for(int m=0;m<16;m++) {
        sprintf(msg,"n_GPIO_val_%03d=%02d&n_109_zapisz=",n,m);
        int valid=portMode(msg,NULL,&index,&port_mode);
        assert(valid==(n && n<=33 && m<=13));
        if(valid) assert(index==n-1 && port_mode==m);
    }
    assert(!portMode("n_GPIO_val_001=x",NULL,&index,&port_mode));
    assert(!portMode("n_GPIO_val_001=08a",NULL,&index,&port_mode));
    assert(!portMode("n_GPIO_val_001","08a",&index,&port_mode));
    assert(!portMode("n_GPIO_val_","08",&index,&port_mode));
    assert(indexedPage("01",500,13)==HTTP_TT_ERROR);
    assert(indexedPage("0012",500,13)==HTTP_TT_ERROR);
    assert(!validSetting("s_Lan_ip_000") && validSetting("s_Lan_ip_002"));
    assert(!validSetting("s_Czujki_nazwa_001"));
    for(int n=0;n<35;n++) Const.s_Czujki[n].addr_DS[8]=1;
    Wprowaz_Temp_i_Wilg(5);
    assert(!Const.s_Czujki[35].addr_DS[8]);
    Const.s_Czujki[0].addr_DS[8]=0;
    Wprowaz_Temp_i_Wilg(5);
    assert(Const.s_Czujki[35].addr_DS[8]==5 && Const.s_Czujki[0].addr_DS[8]==5);
    char out[51]; unsigned char field[6]="50%";
    copySetting(field,6,"very long"); readSetting(out,field,6);
    assert(!strcmp(out,"50%"));
    copySetting(field,6,"100%s"); readSetting(out,field,6);
    assert(!strcmp(out,"100%s"));
    strcpy(msg,"%26%23261%3B%26%23379%3B%2B%3D%26%2");
    while(korekcja_formatu_GET((unsigned char *)msg,strlen(msg))) {}
    assert(!strcmp(msg,"aZ+=&%2"));
    CGI_Wpis("GET /lpc.cgi/A117?n_s_nrtel1_000","+48123456789");
    assert(!strcmp((char *)Const.s_Tel[0].tel1,"+48123456789"));
    strcpy(msg,"+IPD,1,80:GET /lpc.cgi/A117?n_s_nrtel1_001=%2B48987654321&n_s_nrtel8_001=%2B48111111111&n_109_zapisz= HTTP/1.1\r\n");
    saves=0;Http_cgi(msg);
    assert(saves==1 && !strcmp((char *)Const.s_Tel[0].tel1,"+48987654321"));
    assert(!strcmp((char *)Const.s_Tel[0].tel8,"+48111111111"));
    CGI_Wpis("s_nrtel8_001","invalid");
    assert(!strcmp((char *)Const.s_Tel[0].tel8,"+48111111111"));
    Const.s_GPIO[0].val=4;
    struct s_Logic rule={0};
#define LINK(g) rule.g[0].NameInputSignal[0]=1; rule.g[0].inputBuffer[0]=BUFFER; rule.g[0].logicalOperation=OR
    LINK(InitGate); LINK(AddGate); LINK(FinGate);
    char packet[186]="040";
    assert(sizeof rule==91);
    for(unsigned i=0;i<sizeof rule;i++) sprintf(packet+3+2*i,"%02u",((uint8_t*)&rule)[i]);
    Const.Logic[4]=rule;
    assert(logicRequest("04")==1);
    cycle();assert(!calls);
    sprintf(msg,"+IPD,1,75:GET /lpc.cgi/A117?n_s_LG=%.50s\r\n+IPD,1,146:%s HTTP/1.1\r\n",packet,packet+50);
    assert(HttpLogicParser(msg)==2);
    cycle();cycle();assert(calls==1 && Const.s_WY[0].val==128);
    Var.logicWe=1;
    Const.s_Rot[0].ma[7]=1; cycle();assert(!logicRequest(packet));
    Const.s_Rot[0].ma[7]=0; hidden=25;cycle();hidden=0;
    Const.s_GPIO[24].val=1;cycle();assert(!logicRequest(packet));
    Const.s_GPIO[24].val=8;cycle();assert(calls==1);
    packet[2]='8';assert(logicRequest(packet)==2);
    cycle();assert(calls==1);
    frames=3;failed=1;cycle();assert(calls==2 && Const.s_WY[0].val==128);
    failed=0;cycle();assert(calls==3 && !Const.s_WY[0].val);
    packet[184]=0;assert(!logicRequest(packet) && logicMode(4)==2);
    packet[184]='0';assert(logicRequest(packet)==2 && !logicMode(4));
    queueWifiReads("+IPD,2,23:GET /mobile/pk001 HTTP/1.1\r\n+IPD,3,10:GET /lpc.cgi HTTP/1.1\r\n");
    assert(!HttpReload[0]);
    for(mode=0;mode<=10;mode++) {
        elapsed=commands=feeds=timers=0;
        ResumptionReceiveDataFromWifi();
        if(mode!=0 && mode!=5 && mode!=10) HttpReload[0]=1;
        wifiPoll=1;
        ticks=0;
        int error=HttpRefreshSend(3);
        wifiPoll=0;
        int sent=mode==0 || mode==5 || mode==10;
        assert(ticks==sent);
        if(error) assert(!HttpReload[0]);
        assert(error==(mode==1 || mode==3 || mode==7));
        assert(commands==sent && feeds==sent);
        if(mode==1) assert(elapsed==3000);
        else if(mode==3) assert(elapsed==5001 && timers==1667);
        else if(mode==5) assert(elapsed==1002);
        else if(mode==8) assert(elapsed==101);
        else if(mode==10) assert(elapsed==4800);
        else assert(elapsed==0);
        if(sent) assert(strstr(buf_rx2,"GET /lan ") && it2==strlen(buf_rx2));
    }
    strcpy(buf_rx2,"\r\n+IPD,2,3,192.168.1.2,8080:>OK");
    assert(wifiReply(">")==ESP_WAIT);
    strcat(buf_rx2,"\r\nOK\r >");
    assert(wifiReply(">")==ESP_READY);
    mode=13; elapsed=commands=feeds=0;
    ResumptionReceiveDataFromWifi();
    assert(!HttpRefreshSend(3) && elapsed==2100 && feeds==1 && commands==1);
    mode=11; elapsed=commands=0; InitUartWifiHttp();
    assert(elapsed==1200 && commands==3 && resets==1);
    mode=12; elapsed=commands=0; InitUartWifiHttp();
    assert(elapsed==690 && commands==2 && resets==1 && licz_htt==20);
    s.CFSR=0x82;s.HFSR=1u<<30;
    HardFault_Handler(); r.CSR=1u<<29; CaptureResetStatus();
    assert(!r.CSR && bootFlags==1u<<29 && bootCfsr==0x82 && bootHfsr==1u<<30);
    bootCfsr=bootHfsr=0; CaptureResetStatus(); assert(!bootCfsr && !bootHfsr);
    HardFault_Handler();r.CSR=RCC_CSR_PORRSTF;CaptureResetStatus();assert(!bootCfsr && !bootHfsr);
}
'''
with tempfile.TemporaryDirectory() as work:
    exe=Path(work)/'forms'
    subprocess.run(['gcc','-std=c11','-fsanitize=address,undefined','-no-pie','-fno-sanitize-recover=all',
                    '-x','c','-','-o',str(exe)],input=code,text=True,check=True)
    subprocess.run([exe],check=True,timeout=10)
print('OK ESP form splits, redirects, timer service, GET limits, logic, sensor allocation, simulated reset flags')
