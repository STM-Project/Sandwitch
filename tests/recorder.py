"""Run firmware recorder and SMTP/GSM log functions against bounded AT25SF mocks."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
src = (root / "Src/zdarzenia.c").read_text("latin1")
uart = (root / "Src/modem_uart.c").read_text("latin1")
ds = (root / "Src/ds18b20.c").read_text("latin1")
defs = (root / "Inc/define.h").read_text("latin1")


def function(text, signature):
    start = text.index(signature)
    return text[start:text.index("\n}", start) + 2] + "\n"


code = r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "zdarzenia.h"
#define queueMailEvent(...) ((void)0)
''' + defs[defs.index('#define _Temp_Flash_Size'):defs.index('//-------------------', defs.index('#define _Obraz_Start'))] + r'''
#define _Size_BufWifi 6000
#define _Size_WskFragmentPage 4000
#define _Size__s_gpio 33
#define _Size__s_Czujki_info 36
#define _Size_wy 13
#define dbg3(...)
static uint8_t flash2[_Zda_Flash_2_Size], flash3[_Zda_Flash_3_Size], samples[1024];
static uint32_t adr_flash_2, adr_flash_3, adr_flash_3_end, adr_flash_SesjaSMTP;
static uint32_t adr_flash_read, sample_end, time, recorded;
static char buf_rx2[_Size_BufWifi+_Size_WskFragmentPage], buf_TME[1000];
static uint8_t buf_p[255], delay_funkc[37], t_wy[_Size_wy];
static int i, RapAddr, rok, mies, dzien, godz, min, sec, busy, erases, programs;
static int16_t ttemp;
static char a;
static struct {
    struct { int val; } s_GPIO[33], s_WY[1];
    struct { int ma[_Size_wy]; } s_Rot[1];
    struct { int param; } s_Lan[1];
    struct { unsigned start_zd; } s_Rap[1];
    struct { char nazwa[40], nazwa_on[20], nazwa_of[20]; } s_PK[_Size_wy];
    struct { char nazwa[40], nazwa_zw[20], nazwa_ro[20], nazwa_uszk[20]; } s_WE[33];
    struct { char nazwa[40]; uint8_t addr_DS[9]; int prog_max1,prog_max2,prog_min1,prog_min2; } s_Czujki[36];
} Const;
static char *out = buf_rx2 + _Size_BufWifi;

static void NRF_Start(void) { assert(!busy); busy=1; }
static void NRF_Stop(void) { assert(busy); busy=0; }
static void HAL_Delay(int ms) { assert(ms==100 || ms==200 || ms==500); }
static void IteracjaFlash_2_ZewnZapis(uint32_t addr) { recorded=addr; }
static void IteracjaFlashZewnOdczyt(uint32_t *addr) { *addr=sample_end; }
static void PobierzCzas(uint8_t *p) { memcpy(p,(uint8_t[]){25,12,31,0,23,59,58},7); }
static int panelVisible(int port) { return port!=27; }
static char hex_to_ASCII(unsigned n) { assert(n<16); return "0123456789ABCDEF"[n]; }

static void AT25SF_ReadArray(uint32_t p, uint8_t *dest, uint32_t n) {
    assert(p>=4096 && p+n<=4096+sample_end);
    memcpy(dest, samples+(p-4096), n);
}
void AT25SF_2_ReadArray(uint32_t p, uint8_t *dest, uint32_t n) {
    assert(p>=4096 && n && p+n<=sizeof flash2);
    if(!busy) assert(p+n<=4096+adr_flash_2);
    memcpy(dest, flash2+p, n);
}
void AT25SF_3_ReadArray(uint32_t p, uint8_t *dest, uint32_t n) {
    assert(n && p+n<=sizeof flash3);
    if(!busy) {
        if(p>=(_Log_GSM_Start)) assert(p+n<=(_Log_GSM_Start)+adr_flash_SesjaLogGSM);
        else assert(p>=2 && p+n<=2+adr_flash_SesjaSMTP);
    }
    memcpy(dest, flash3+p, n);
}
static void erase(uint8_t *flash, uint32_t p) {
    assert(!(p%4096) && p+4096<=_Zda_Flash_3_Size);
    erases++;
    memset(flash+p, 0xff, 4096);
}
static void AT25SF_2_BlockErase(uint32_t p) { erase(flash2,p); }
static void AT25SF_3_BlockErase(uint32_t p) { erase(flash3,p); }
static void program(uint8_t *flash, uint32_t p, uint8_t *data, uint32_t n) {
    assert(busy && n && (p&255)+n<=256 && p+n<=_Zda_Flash_3_Size);
    programs++;
    for(unsigned j=0;j<n;j++) flash[p+j]&=data[j];
}
void AT25SF_2_PageProgram(uint32_t p, uint8_t *data, uint32_t n) { program(flash2,p,data,n); }
void AT25SF_3_PageProgram(uint32_t p, uint8_t *data, uint32_t n) { program(flash3,p,data,n); }
''' + function(ds, "void wartTemp_odwrotnie (") + function(ds, "void wartTemp_odwrotnie_Pt (") + function(
    uart, "void ZamianaCzasuZFlash(uint32_t time)\n{"
) + uart[uart.index('int WyszukajNrCzujkiDlaPortu(int port)\n{'):uart.index('int HttpMobilePK(char ni)')] + uart[
    uart.index('int IloscCzujnikow()\n{'):uart.index('/*int OdczytPomiarowFlashZewn()')
] + function(uart, 'void debugPrintHexTable_(') + src[src.index("void AT25SF_2_ReadArray("):] + r'''
static void test_logs(void) {
    int lengths[]={1,799,800,801,999,1000,1001,2999,3000,3001,3199,3200,3201,8099};
    int (*readers[])(int*)={OdczytZdarzen,OdczytSesjiLogGSM,OdczytZdarzenSmtp,OdczytZdarzenSmtpGSM};
    for(int mode=0;mode<4;mode++) {
        int (*read_log)(int*)=readers[mode];
        int start=0;
        adr_flash_2=adr_flash_SesjaLogGSM=0;
        assert(read_log(&start)==(mode<2?0:2));
        if(mode>=2) assert(!strcmp(out,mode==2?"\r\n":"\r\n\x1a"));
        for(unsigned j=0;j<sizeof lengths/sizeof *lengths;j++) {
            int n=lengths[j];
            uint8_t *base=mode==1?flash3+(_Log_GSM_Start):flash2+4096;
            memset(base,'X',n);
            if(n>4000) base[mode<2?3111:911]='\n';
            adr_flash_2=adr_flash_SesjaLogGSM=n;
            int pos=0,rc;
            do {
                memset(buf_rx2,0xa5,sizeof buf_rx2);
                int old=pos;
                rc=read_log(&pos);
                int bytes=pos-old-(mode==2 && rc==2?2:0);
                assert(bytes>0 && old+bytes<=n && !memcmp(out,base+old,bytes));
                assert((uint8_t)out[-1]==0xa5);
                if(n>4000 && old==0) assert(bytes==(mode<2?3112:912));
                if(mode<2) assert(rc==1 && !out[bytes]);
                else {
                    assert(rc==(old+bytes==n?2:1));
                    assert(!strcmp(out+bytes,rc==2?(mode==2?"\r\n":"\r\n\x1a"):(mode==2?"":"\x1a")));
                    if(mode==2) assert(strlen(out)==pos-old);
                }
            } while(pos<n);
            if(mode<2) assert(!read_log(&pos));
            pos=n+40;
            assert(read_log(&pos)==(mode<2?0:2));
        }
    }
}

static void test_records(void) {
    memset(flash2,0xff,sizeof flash2);
    adr_flash_2=4090;
    strcpy(Const.s_PK[2].nazwa,"Boiler");
    strcpy(Const.s_PK[2].nazwa_on,"ON");
    strcpy(Const.s_PK[2].nazwa_of,"OFF");
    ZapisZdarzenia(_ZdaTimer,_TimON,2);
    ZapisZdarzenia(_ZdaTermost,_TermOFF,2);
    t_wy[0]=21; t_wy[1]=27; t_wy[2]=30;
    Const.s_GPIO[20].val=8; Const.s_WY[0].val=1;
    Const.s_Rot[0].ma[0]=Const.s_Rot[0].ma[1]=Const.s_Rot[0].ma[2]=1;
    ZapisZdarzenia(_ZdaRot,_RotKon,0);
    int pos=4090;
    assert(recorded==adr_flash_2 && OdczytZdarzen(&pos)==1);
    assert(strstr(out,"I25.12.31 23:59:58 - Timer: Boiler ON"));
    assert(strstr(out,"Termostat: Boiler OFF"));
    assert(strstr(out,"Rot: IR21:on   PK30:off") && !strstr(out,"27:"));
    assert(erases==1 && programs==4 && !busy);
}

static void test_sessions(void) {
    char text[4400];
    for(unsigned j=0;j<sizeof text;j++) text[j]='A'+j%26;
    memset(flash3,0xff,sizeof flash3);
    assert(!OdczytSesjiSMTP(1));
    adr_flash_SesjaSMTP=100;
    assert(!OdczytSesjiSMTP(1)); /* erased prefix */
    adr_flash_SesjaSMTP=1;
    assert(!OdczytSesjiSMTP(1));
    adr_flash_SesjaSMTP=0;
    ZapisSesjiSMTP(text,3,&adr_flash_SesjaSMTP);
    ZapisSesjiSMTP(text+3,sizeof text-3,&adr_flash_SesjaSMTP);
    assert(adr_flash_SesjaSMTP==sizeof text+4);
    Const.s_Lan[0].param=0x10;
    unsigned offset=0;
    while(OdczytSesjiSMTP(offset==0)) {
        unsigned n=strlen(out);
        assert(n && n<=1000 && offset+n<=sizeof text && !memcmp(text+offset,out,n));
        offset+=n;
    }
    assert(offset==sizeof text);
    Const.s_Lan[0].param=0;
    assert(OdczytSesjiSMTP(1) && strstr(out,"41 42 43 "));
    offset=3;
    while(OdczytSesjiSMTP(0)) {
        assert(strlen(out)<2000 && adr_flash_3>offset+4);
        char hex[9]; sprintf(hex,"0000 %02X ",text[offset]);
        assert(strstr(out,hex));
        offset=adr_flash_3-4;
    }
    assert(offset==sizeof text);
    int before=erases;
    adr_flash_SesjaSMTP=(_Sesja_SMTP_Size)-8;
    ZapisSesjiSMTP(text,5,&adr_flash_SesjaSMTP);
    assert(adr_flash_SesjaSMTP==(_Sesja_SMTP_Size)-8);
    ZapisSesjiSMTP(text,4,&adr_flash_SesjaSMTP);
    assert(adr_flash_SesjaSMTP==(_Sesja_SMTP_Size)-2);
    adr_flash_SesjaLogGSM=(_Log_GSM_Size)-3;
    ZapisSesjiLogGSM(text,4,&adr_flash_SesjaLogGSM);
    assert(adr_flash_SesjaLogGSM==(_Log_GSM_Size)-3);
    ZapisSesjiLogGSM(text,3,&adr_flash_SesjaLogGSM);
    assert(adr_flash_SesjaLogGSM==(_Log_GSM_Size) && erases==before && !busy);
}

static void test_samples(void) {
    uint32_t stamp=(25u<<26)|(12u<<22)|(31u<<17)|(23u<<12)|(59u<<6)|58u;
    uint8_t row[]={stamp>>24,stamp>>16,stamp>>8,stamp,1,88,0,35,1,64,3,32};
    Const.s_GPIO[0].val=2; Const.s_GPIO[1].val=3; Const.s_GPIO[2].val=9;
    for(int j=0;j<4;j++) Const.s_Czujki[j].addr_DS[8]=j<3?j+1:3;
    assert(IloscCzujnikow()+4==sizeof row);
    int n;
    RapAddr=100;
    assert(OdczytRejTempSmtp(0)==2 && !strcmp(out,"\r\n"));
    assert(OdczytRejTempSmtp(1)==2 && !strcmp(out,"\r\n\x1a"));
    assert(OdczytRejTempSmtpWifi(&n)==2 && n==2);
    for(int j=0;j<50;j++) memcpy(samples+j*sizeof row,row,sizeof row);
    sample_end=50*sizeof row+1;
    do {
        int rc=OdczytRejTempSmtpWifi(&n);
        assert(n==strlen(out) && strstr(out,"25.12.31  23:59:58") && strstr(out,"+21.5"));
        assert(strstr(out,"+35") && strstr(out,"+20.0") && strstr(out,"50"));
        if(rc==2) break;
    } while(1);
    assert(adr_flash_read==50*sizeof row);
    adr_flash_read=0; n=0;
    OdczytPomiarowFlashZewn_p_CSV(sizeof row,&n);
    assert(!strcmp(out,"25.12.31 23:59:58;21,5;35;20,0;50"));
    assert(!recorderHasRow(adr_flash_read-1,sizeof row));
    const struct { int16_t raw; const char *csv; } cases[]={
        {-24,"-1,5"}, {-8,"-0,5"}, {-16,"-1,0"}, {-1,"-0,1"}, {-880,"-55,0"},
        {0,"0,0"}, {4,"0,3"}, {8,"0,5"}, {20,"1,3"}, {1608,"100,5"},
        {2000,"125,0"}, {0x7fff,"null"}
    };
    for(unsigned j=0;j<sizeof cases/sizeof *cases;j++) {
        samples[4]=(uint16_t)cases[j].raw>>8;
        samples[5]=cases[j].raw;
        char expected[80];
        sprintf(expected,"25.12.31 23:59:58;%s;35;20,0;50", cases[j].csv);
        adr_flash_read=0; n=0;
        OdczytPomiarowFlashZewn_p_CSV(sizeof row,&n);
        assert(n==strlen(expected) && !strcmp(out,expected));
    }
}

int main(void) {
    test_logs();
    test_records();
    test_sessions();
    test_samples();
    puts("Recorder, flash boundaries, SMTP/GSM logs, TXT and CSV samples OK");
}
'''

with tempfile.TemporaryDirectory() as temp:
    exe = Path(temp) / "recorder"
    subprocess.run(["gcc", "-std=c11", "-fsanitize=undefined", "-fno-sanitize-recover=all",
                    "-I", root / "Inc", "-x", "c", "-", "-o", exe], input=code.encode(), check=True)
    subprocess.run([exe], check=True, timeout=10)
