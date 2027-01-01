"""Simulate the active Fibocom SMS receive/response and delayed GPIO paths."""
from pathlib import Path
import tempfile
import subprocess

root=Path(__file__).resolve().parents[1]
def part(file,start,end):
    src=(root/file).read_text('latin1')
    start=src.index(start)
    return src[start:src.index(end,start)]

def gsm(start,end):
    return part('Src/modem_uart.c',start,end)

def http(start,end):
    return part('Src/http.c',start,end)

code=r'''
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <assert.h>
#define _Size__s_Czujki_info (2*_Size_te)
#define _Fibocom 1
#define _Ilosc_Tel 8
#define _Ilosc_Mail 8
#define _Size_sms_wsk (210+1)
#define _Dlg_buf_Mail 1000
#define dbg3(x)
#define dbg(x) do { assert(!strncmp((char *)x,"at+cmgs=",8)); sends++; } while(0)
#define AutomationDelay(x)
#define HAL_Delay(x)
#define HAL_GetTick() tick
#define ZapisZdarzenia(a,b,c) events++
#define ResumptionReceiveDataFromGSM() cleared++
#define GPIO_PK(i) do { last=(i); assert(last>=0 && last<_Size_wy); calls++; } while(0)
''' + part('Inc/modem_uart.h','#define _Size_port ', '//#################################################') + part(
    'Inc/gpio.h', '#define __Port_Ogoln_1 ', '#define P1_ogoln__0'
) + part('Inc/modem_uart.h','struct __attribute__ ((packed))  s_Czujki_info',
         'struct __attribute__ ((packed))  s_Maski') + r'''
struct {
    struct s_portyIO s_GPIO[_Size_port];
    struct {uint16_t val;} s_WY[1];
    struct s_Czujki_info s_Czujki[_Size__s_Czujki_info];
    struct s_termostat s_Term[_Size_wy];
    struct s_timer s_Tim[_Size_wy];
    struct s_NazwyWyjsc s_PK[_Size_wy];
    struct s_telefon s_Tel[1];
    struct s_siec_wifi s_Wifi[1];
    struct s_siec_lan s_Lan[2];
    struct s_wejscia s_WE[_Size_we];
    struct s_skrzynki s_Email[1];
    struct { uint16_t mail[2],sms[2]; } s_Ma[8];
    struct { uint8_t ma[8]; } s_Dzw[1];
} Const;
struct {
    int16_t value[_Size__s_Czujki_info];
    uint16_t we[2];
    uint8_t DzwMa[8];
} Var;
static int sends,events,calls,last,cleared,li_sms,ekran_tymczasowy;
static uint32_t tick;
static signed short ttemp;
static uint8_t buf_p[255],buf_sms[160],tel_nr[17],czas[7],delay_funkc[37];
static char *ptr1,*ptr2,zasieg_gsm[3]="26";
static void initPorts(void) {
''' + http("TabPort[0]=__Port_Ogoln_1;","t_pt[0]=__Port_Ogoln_1;") + r'''
}
''' + http("int WyszukujPortElement(unsigned char *tab","int WyszukajNrCzujkiDlaPortu(int port);") + gsm(
    'int WyszukajNrCzujkiDlaPortu(int port)\n{', 'int HttpMobilePK'
) + part('Src/ds18b20.c','void wartTemp (','void korekta_lcd(') + part(
    'Src/ds18b20.c','void wartTemp_Pt (','void wartTemp_odwrotnie_Pt_http ('
) + part('Src/ds18b20.c','void wartTemp_odwrotnie_Pt (','void start_DS18B20('
) + http('unsigned char wzor_wpisu_temp(', 'unsigned char wzor_wpisu_godzminsec('
) + gsm('static uint32_t sms_czas_pk[','void send_Http('
) + gsm('void send_SMS(char *tel)', 'void SendDataToModemWifi(') + r'''
static int start=1,wysylka_sms,wysylka_mail,dzwon,idx_email_GPRS,gsm_flag;
static int param_dzwon,koniec_dzwon,wybor_bitowy,i_sms[8],email,email_enc,smtps_busy;
static uint8_t sms_wsk[_Size_sms_wsk],b_mail[1000],b_sms[1280];
static int mails;
#include "zdarzenia.h"
''' + part('TLS/smtps.inc','unsigned smtp_port(void)','static uint32_t smtp_ip') + r'''
#include "mail_events.inc"
static int tlsStarts;
static void firebaseYieldIdle(void) {}
static int smtps_start(void) { ++tlsStarts; return 1; }
''' + gsm('int Wyslij_email_ENC()', 'int wyslij_email()') + r'''
static const uint8_t rtc[]={26,12,31,0,23,59,58};
#define wyslij_email() mails++
''' + gsm("void SygnalizacjaPK_dla_temp(", "void ZapiszFlashZewn(") + gsm(
    "int Wysylka_Mail_na_skrzynki(", "void WskazPortHttp("
) + r'''
#undef dbg
#define dbg3_roz(x)
#define dbg(x) assert(strlen((char *)x)==160 && (x)[159]==0x1a)
''' + gsm("void send_buf_sms()", "int odczyt_liczby_cgi(") + r'''
static void dispatch(void){

''' + gsm('  if(!smtps_busy && (wybor_bitowy&0x0800)', '  /*if((wybor_bitowy&0x8000)') + r'''
}
static void notifications(void) {
    li_sms=0;
    Const.s_GPIO[0].val=4;
    strcpy((char *)Const.s_WE[0].nazwa,"WE 100%");
    strcpy((char *)Const.s_WE[0].nazwa_zw,"ON");
    strcpy((char *)Const.s_Email[0].ip,"192.0.2.3");
    strcpy((char *)Const.s_Email[0].nad,"from@example.test");
    strcpy((char *)Const.s_Email[0].odb8,"to@example.test");
    strcpy((char *)Const.s_Email[0].port,"25");
    assert(!mailConfigured());
    assert(!Wyslij_email_ENC() && !Wyslij_email_ESP() && !Wyslij_email_GPRS());
    assert(!tlsStarts);
    strcpy((char *)Const.s_Email[0].port,"465");
    assert(mailConfigured());
    assert(Wyslij_email_ENC() && Wyslij_email_ESP() && Wyslij_email_GPRS());
    assert(tlsStarts==3);
    smtps_busy=1;
    assert(!Wyslij_email_ENC() && tlsStarts==3);
    smtps_busy=0;
    Const.s_Lan[0].param=0;
    Const.s_Ma[0].sms[0]=1;
    Const.s_Ma[7].mail[0]=1;
    Const.s_Dzw[0].ma[0]=1;
    sms_wsk[0]='T'; sms_wsk[1]=1; sms_wsk[2]=3;
    Const.s_Czujki[0].addr_DS[8]=0;
    sms_wsk[3]='W'; sms_wsk[4]=1; sms_wsk[5]=2;
    sms_wsk[_Size_sms_wsk-1]=6;
    queueMailEvent(_ZdaWeZwRo,_WeZwa,0,rtc);
    wyslij_zdarzenia();
    assert(!sms_wsk[_Size_sms_wsk-1]);
    assert(!strcmp((char *)b_sms,"\r\nWE 100% ON\x1a"));

    assert(wysylka_sms==1 && Var.DzwMa[0] && (wybor_bitowy&0x800));
    assert(!Wysylka_SMS_na_numery(1));
    assert(Wysylka_Mail_na_skrzynki(0)==8 && mails==1);
    assert(!strcmp((char*)b_mail,"\r\n31.12.26 23:59:58 P1 WE 100% ON"));
    mailEventAccepted();
    assert(!Wysylka_Mail_na_skrzynki(8));
    memset(buf_sms,'x',159);
    buf_sms[159]=0x1a;
    send_buf_sms();
}
static void batches(void){
    assert(!mailCount);
    wysylka_mail=0;
    wysylka_sms=0;
    for(int p=0;p<8;p++){
        strcpy((char*)mailAddress(p),"alarm@example.test");
        Const.s_Ma[p].mail[0]=1;
    }
    strcpy((char*)Const.s_WE[0].nazwa_ro,"OPEN");
    queueMailEvent(_ZdaWeZwRo,_WeRoz,0,rtc);
    Const.s_Ma[1].mail[0]=0;
    queueMailEvent(_ZdaWeZwRo,_WeZwa,0,rtc);
    assert(mailCount==2 && Wysylka_Mail_na_skrzynki(0)==1);
    assert(strstr((char*)b_mail,"OPEN") && strstr((char*)b_mail,"100% ON"));
    char first[1000];
    strcpy(first,(char*)b_mail);
    queueMailEvent(_ZdaWeZwRo,_WeRoz,0,rtc);
    assert(!strcmp(first,(char*)b_mail));
    mailEventAccepted();
    assert(mailBatchAccepted());
    ObslugaMail();
    assert(!mailBatchAccepted());
    assert(wysylka_mail==2 && strstr((char*)b_mail,"OPEN") && !strstr((char*)b_mail,"100% ON"));
    ObslugaMail(); // no DATA acknowledgement from recipient 2
    for(int p=3;p<=8;p++){
        assert(wysylka_mail==p);
        mailEventAccepted();
        ObslugaMail();
    }
    assert(mailCount==2 && !recipientReady(1));
    tick+=60000;
    assert(recipientReady(1));
    assert(Wysylka_Mail_na_skrzynki(0)==1);
    assert(!strcmp((char*)b_mail,"\r\n31.12.26 23:59:58 P1 WE 100% OPEN"));
    mailEventAccepted();
    ObslugaMail();
    assert(wysylka_mail==2);
    mailEventAccepted();
    ObslugaMail();
    assert(!mailCount);
    for(int p=1;p<8;p++) Const.s_Ma[p].mail[0]=0;
    for(int i=0;i<129;i++) queueMailEvent(_ZdaWeZwRo,_WeRoz,0,rtc);
    assert(mailCount==128);
    unsigned lines=0;
    while(mailWaiting()){
        assert(Wysylka_Mail_na_skrzynki(0)==1);
        assert(strlen((char*)b_mail)<1000);
        for(char *p=(char*)b_mail;*p;p++) lines+=*p=='\n';
        mailEventAccepted();
        ObslugaMail();
    }
    assert(lines==128 && !mailCount);
}
static void timers(void) {
    int j;
''' + gsm('for(j=0;j<_Size_wy;j++)\n\t  {\n\t    \t  if(flaga_pk_', 'if((wybor_bitowy&0x8000)>0)') + r'''
}
static void response(char *command, const char *prefix) {
    int before=sends;
    li_sms=0;
    sprawdz_SMS(command);
    assert(sends==before+1 && li_sms);
    size_t n=strnlen((char *)buf_sms,sizeof buf_sms);
    assert(n>0 && n<sizeof buf_sms && buf_sms[n-1]==0x1a);
    assert(!strncmp((char *)buf_sms,prefix,strlen(prefix)));
}
int main(void) {
    initPorts();
    assert(!smsSender("+CMT: \""));
    assert(!smsSender("+CMT: \"12345678901234567\""));
    assert(!smsSender("+CMT: \"123\r\n"));
    assert(smsSender("+CMT: \"+48123456789\",,,\r\n"));
    assert(!strcmp((char *)tel_nr,"+48123456789"));
    strcpy((char *)Const.s_Tel[0].tel1,(char *)tel_nr);
    for(int p=0; p<_Size_port; ++p) Const.s_GPIO[p].val=6;
    for(int j=0; j<_Size_wy; ++j) {
        Const.s_GPIO[t_wy[j]-1].val=0;
        sprintf((char *)Const.s_PK[j].nazwa,"Relay%02d",j);
        strcpy((char *)Const.s_PK[j].nazwa_on,"Start");
        strcpy((char *)Const.s_PK[j].nazwa_of,"Stop");
    }
    for(int j=0; j<_Size_wy; ++j) {
        char command[80];
        sprintf(command,"\r\n111 Z%d",t_wy[j]);
        response(command,"Port");
        assert(last==j && Const.s_WY[0].val==(1u<<j));
        sprintf(command,"\r\n111 W%d",t_wy[j]);
        response(command,"Port");
        assert(last==j && !Const.s_WY[0].val);
        tick=UINT32_MAX-400;
        sprintf(command,"\r\n111 %d 00:00:02",t_wy[j]);
        sprawdz_SMS(command);
        assert(flaga_pk_[j] && Const.s_WY[0].val==(1u<<j));
        tick+=1500;
        timers();
        assert(flaga_pk_[j] && Const.s_WY[0].val==(1u<<j));
        tick+=1000;
        timers();
        assert(!flaga_pk_[j] && !Const.s_WY[0].val);
    }
    assert(events==2*_Size_wy);
    int prior=calls;
    sprawdz_SMS("\r\n111 Z0");
    sprawdz_SMS("\r\n111 W99");
    sprawdz_SMS("\r\n111 39 01:10:00");
    sprawdz_SMS("\r\n111 We98");
    sprawdz_SMS("\r\n111 Wy99");
    sprawdz_SMS("\r\n111 T99");
    sprawdz_SMS("\r\n111 Rh99");
    assert(calls==prior);
    response("\r\nRelay00 Start","Port");
    assert(Const.s_WY[0].val==1);
    response("\r\nRelay00 Stop","Port");
    assert(!Const.s_WY[0].val);
    int output=WyszukujPortElement(t_wy,_Size_wy,28);
    response("\r\n111 Wy28:\r\nTxt: Test 100%\r\nON: ABC\r\nOFF: XYZ\r\n","111 Wy28:");
    assert(!strcmp((char *)Const.s_PK[output].nazwa,"Test 100%"));
    response("\r\n111 Wy28:\r\nTxt: 01234567890123456789012345678901\r\nON: ABC\r\nOFF: XYZ\r\n","111 Wy28:");
    assert(!strcmp((char *)Const.s_PK[output].nazwa,"Test 100%"));
    response("\r\n111 We1:\r\nTxt: Test\r\nON: ABC\r\nOFF: XYZ\r\nCzas zwloki: 01:02\r\nReaguje: on\r\n","111 We1:");
    assert(Const.s_WE[0].czas_reak==62);
    response("\r\n111 STA:\r\nssid: C%test\r\nhaslo: test123\r\naktyw: tak\r\n","111 STA:");
    assert(Const.s_Lan[0].param==4 && !strcmp((char *)Const.s_Wifi[0].ssid,"C%test"));
    response("\r\n111 LAN:\r\nIP: 192.0.2.10\r\nMaska: 255.255.255.0\r\nBrama: 192.0.2.1\r\nPort: 80\r\n","111 LAN:");
    assert(!strcmp((char *)Const.s_Lan[1].ip,"192.0.2.10"));
    Const.s_GPIO[0].val=2;
    response("\r\n111 Rap","WE: ");
    for(int mode=2;mode<=9;mode+=(mode==2?1:6)) {
        memset(Const.s_Czujki,0,sizeof Const.s_Czujki);
        for(int i=0;i<_Size_te;i++) {
            Const.s_GPIO[t_te[i]-1].val=mode;
            Const.s_Czujki[i].addr_DS[8]=t_te[i];
            if(mode==9) Const.s_Czujki[_Size_te+i].addr_DS[8]=t_te[i];
            Var.value[i]=20*16;
            Var.value[_Size_te+i]=51*16;
            response("\r\n111 RapTe","P1:");
            response("\r\n111 Rap","P1:");
            assert(strstr((char *)buf_sms,"\r\nWY: ") && strstr((char *)buf_sms,"GSM: 26\x1a"));
        }
    }
    response("\r\n111 T1","111 T1:");
    response("\r\n111 Rh1","111 Rh1:");
    response("\r\n111 Ti28","111 Ti28:");
    response("\r\n111 Te28","111 Te28:");
    response("\r\nplain","\r\nplain\x1a");
    li_sms=0;
    memset(Const.s_Tel,0,sizeof Const.s_Tel);
    strcpy((char*)Const.s_Email[0].ip,"192.0.2.3");
    strcpy((char*)Const.s_Email[0].nad,"from@example.test");
    strcpy((char*)Const.s_Email[0].port,"465");
    strcpy((char*)Const.s_Email[0].odb1,"recipient@example.test");
    strcpy((char*)Const.s_Email[0].odb4,"m");
    Const.s_Lan[0].param=0;
    Const.s_Ma[0].mail[0]=16;
    for(int h=4;h<=4+_Size_te;h+=_Size_te){
        assert(Const.s_Czujki[h].addr_DS[8]==5);
        sms_wsk[0]='T';sms_wsk[1]=h+1;sms_wsk[2]=3;sms_wsk[_Size_sms_wsk-1]=3;
        Var.value[h]=344;
        queueMailEvent(_ZdaTempWilg,_TempPowPmax1,h,rtc);
        Var.value[h]=0;
        wyslij_zdarzenia();
        assert(!wysylka_sms && (wybor_bitowy&0x800));
        dispatch();
        assert(wysylka_mail==1 && mails==1);
        assert(strstr((char*)b_mail,"Powyzej") && strstr((char*)b_mail,"(21.5)"));
        mailEventAccepted();
        ObslugaMail();assert(!wysylka_mail); mails=0;
    }
    strcpy((char*)Const.s_Tel[0].tel1,"+48123456789");
    Const.s_Email[0].odb1[0]=0;
    notifications();
    batches();
    puts("SMS and events: recipient masks, callbacks,  Fibocom header, names, 13 relay and timed outputs across tick wrap, settings, reports and missing sensors OK");
}
'''
with tempfile.TemporaryDirectory() as td:
    source=Path(td)/'sms.c'
    exe=Path(td)/'sms'
    source.write_text(code, encoding='latin1')
    subprocess.run(['gcc','-std=gnu11','-g','-O1','-no-pie','-fsanitize=address,undefined',
                    '-fno-sanitize-recover=all','-I',root/'Inc',source,'-o',exe],check=True)
    subprocess.run([exe],check=True)
