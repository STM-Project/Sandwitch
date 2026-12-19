"""Exercise the actual port-status email generator, sensor lookup and formatters."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
modem = (root/'Src/modem_uart.c').read_text('latin1')
sensors = (root/'Src/ds18b20.c').read_text('latin1')


def function(text, signature):
    start = text.index(signature)
    return text[start:text.index('\n}', start) + 2] + '\n'


code = r'''
#include <stdio.h>
#include <string.h>
#include <assert.h>
#define _Size_we 18
#define _Size_wy 13
#define _Size__s_gpio 33
#define _Size__s_Czujki_info 36
#define _Size_BufWifi 6000
#define _Size_WskFragmentPage 4000
static unsigned char t_we[_Size_we], t_wy[_Size_wy], buf_p[255];
static char buf_rx2[_Size_BufWifi+_Size_WskFragmentPage];
static char *const report = buf_rx2 + _Size_BufWifi;
static struct {
    struct { unsigned char val; } s_GPIO[_Size__s_gpio];
    struct { unsigned char addr_DS[9], nazwa[31]; } s_Czujki[_Size__s_Czujki_info];
    struct { unsigned char nazwa[31], nazwa_zw[21], nazwa_ro[21]; } s_WE[_Size_we];
    struct { unsigned char nazwa[31], nazwa_of[21], nazwa_on[21]; } s_PK[_Size_wy];
    struct { unsigned short val; } s_WY[1];
} Const;
static struct { short value[_Size__s_Czujki_info]; unsigned short we[2]; } Var;
'''
for signature in ('void wartTemp_odwrotnie (', 'void wartTemp_odwrotnie_Pt_http (',
                  'void korekta_lcd(', 'void korekta_Pt_lcd('):
    code += function(sensors, signature)
for name in ('WyszukajNrCzujkiDlaPortu', 'WyszukajNrCzujkiDlaPortu_2'):
    code += function(modem, 'int '+name+'(int port)\n{')
code += function(modem, 'int RaportStanu(int *part_len, int rodz)\n{')
code += r'''
static void mixed(void){
    int pos=0;
    assert(RaportStanu(&pos,1)==1 && !strcmp(report,"Brak konfiguracji\r\n"));
    assert(pos==strlen(report));
    const char *names[]={"Room 100%","Humidity","DS","Pt"};
    for (int i=0;i<4;i++) {
        Const.s_Czujki[i].addr_DS[8]=i<2?3:i-1;
        strcpy((char *)Const.s_Czujki[i].nazwa,names[i]);
    }
    Const.s_GPIO[0].val=2; Const.s_GPIO[1].val=3; Const.s_GPIO[2].val=9;
    Var.value[0]=12*16; Var.value[1]=47*16; Var.value[2]=8*16; Var.value[3]=132;
    t_we[17]=4; Const.s_GPIO[3].val=4; Var.we[1]=2;
    strcpy((char *)Const.s_WE[17].nazwa,"Door");
    strcpy((char *)Const.s_WE[17].nazwa_ro,"Open");
    t_wy[0]=5; t_wy[1]=6; t_wy[2]=7; t_wy[3]=255;
    Const.s_GPIO[4].val=10; Const.s_GPIO[5].val=11; Const.s_GPIO[6].val=0;
    Const.s_WY[0].val=5;
    for(int i=0;i<3;i++){
        strcpy((char *)Const.s_PK[i].nazwa,i==0?"IR":i==1?"OC":"Relay");
        strcpy((char *)Const.s_PK[i].nazwa_on,"ON");
        strcpy((char *)Const.s_PK[i].nazwa_of,"OFF");
    }
    for(int type=0;type<=1;type++){
        pos=0;
        assert(RaportStanu(&pos,type)==1 && pos==strlen(report));
        char expected[256];
        sprintf(expected,"+12.0   Room 100%%\r\n 47 %c   Humidity\r\n +8.0   DS\r\n"
                         "+132    Pt\r\nOpen   Door\r\nON   IR\r\nOFF   OC\r\nON   Relay\r\n",type?'%':' ');
        assert(!strcmp(expected,report));
    }
}

static void pages(int rows){
    memset(&Const,0,sizeof Const);
    memset(&Var,0,sizeof Var);
    memset(t_we,0,sizeof t_we);
    memset(t_wy,0,sizeof t_wy);
    memset(buf_rx2,'Z',sizeof buf_rx2);
    char expected[2048]={0};
    for (int i=0; i<rows; ++i) {
        char *value,*name;
        if(i<_Size_we) {
            t_we[i]=i+1;
            Const.s_GPIO[i].val=4;
            value=(char *)Const.s_WE[i].nazwa_zw; name=(char *)Const.s_WE[i].nazwa;
        } else {
            int k=i-_Size_we;
            t_wy[k]=i+1;
            value=(char *)Const.s_PK[k].nazwa_of; name=(char *)Const.s_PK[k].nazwa;
        }
        sprintf(value,"%020d",i);
        sprintf(name,"port%026d",i);
        sprintf(expected+strlen(expected),"%s   %s\r\n",value,name);
    }
    int pos=0, parts=0,done;
    do{
        int prev=pos;
        done=RaportStanu(&pos,0);
        unsigned len=pos-prev;
        assert(len>0 && len<=855 && len==strlen(report));
        assert(!memcmp(expected+prev,report,len));
        memset(report,'?',856); // Wi-Fi sends a command between these two calls.
        int again=prev;
        assert(RaportStanu(&again,0)==done && again==pos);
        assert(!memcmp(expected+prev,report,len));
        assert(buf_rx2[_Size_BufWifi-1]=='Z' && report[856]=='Z');
        assert(++parts<=3);
    }while(!done);
    assert(pos==strlen(expected) && parts==(rows+14)/15);
}

int main(void){
    mixed();
    for(int n=1;n<=31;++n) pages(n);
    puts("Status mail: sensors, literal %, GPIO states and all 1-31 line splits OK");
}
'''
with tempfile.TemporaryDirectory() as tmp:
    path = Path(tmp)
    (path/'report.c').write_text(code, 'latin1')
    subprocess.run(['gcc', '-O1', '-no-pie', '-fsanitize=address,undefined',
                    '-fno-sanitize-recover=all', 'report.c', '-o', 'report'], cwd=tmp, check=True)
    subprocess.run([path/'report'], cwd=tmp, check=True, timeout=10)
