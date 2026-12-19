"""Run firmware CGI, scheduler and output dispatch with a simulated RTC and GPIO."""
from pathlib import Path
import tempfile
import subprocess

root=Path(__file__).resolve().parents[1]
def part(file,start,end=None):
    text=(root/file).read_text('latin1')
    pos=text.index(start)
    return text[pos:text.index(end,pos) if end else None]

def http(start,end):
    return part('Src/http.c',start,end)

code=r'''
#include <stdio.h>
#include <stdint.h>
#include <assert.h>
#include <string.h>
#define _Size_wy 13
#define _Size_ir 7
#define _Size__s_gpio 33
#define _Size__s_Czujki_info 1
#define __Port_PK_6 33
#define GPIO_TypeDef int
#define GPIO_PIN_SET 1
#define GPIO_PIN_RESET 0
#define dbg3(...)
#define ZapisZdarzenia(...)
#define RTC_BKP_DR5 5
#define RTC_BKP_DR6 6
#define RTC_BKP_DR7 7
#define HAL_RTCEx_BKUPWrite(h,k,v) backup[k]=(v)
#define HAL_RTCEx_BKUPRead(h,k) backup[k]
#define NrPortuNaPortZewn(...)
#define HAL_GPIO_WritePin(a,b,c) relay[p]=(c)
static uint16_t backup[8];
static uint32_t ms;
static uint32_t HAL_GetTick(void){return ms;}
static uint8_t clockData[7]={26,12,18,0,23,58};
void PobierzCzas(uint8_t *t){memcpy(t,clockData,7);}
''' +part('Inc/modem_uart.h','struct __attribute__ ((packed))  s_Rotacja','struct __attribute__ ((packed))  s_Dzwonienie')+r'''
struct {struct {int val;} s_GPIO[33],s_WY[1]; struct {int addr_DS[9];} s_Czujki[1]; struct {int nr_temp;} s_Term[13]; struct s_Rotacja s_Rot[1]; uint32_t portProfile;} Const;
struct {short value[1];} Var;
unsigned char t_wy[]={28,29,30,31,32,33,24,25,26,27,21,22,23},t_ir[]={21,22,23,24,25,26,27},TabPort[]={1},NrRot;
''' + (root/'Inc/port_profile.h').read_text().replace('#pragma once','') +r'''
short RotCzasNext;
int wstrz, relay[13],slot[7],calls;
int ir_replay(unsigned s){assert(s<14);slot[s/2]=s;calls++;return 1;}
''' +http('int WyszukujPortElement(unsigned char *tab','int WyszukajNrCzujkiDlaPortu(')+http('int GPIO_PK(int p)\n{','\n/*')+part('Src/irda.c','extern int GPIO_PK(int p);')+r'''
void field(char *var,char *buf_p){
 if(0){}
''' +http('else if(strstr(var,"s_Rplan_001"))','else if(ptr=strstr(var,"s_xxROTxx"))')+r'''
}
int main(void){
 for(int i=0;i<33;i++)Const.s_GPIO[i].val=5;
 Const.s_GPIO[27].val=Const.s_GPIO[28].val=0;
 Const.s_GPIO[20].val=Const.s_GPIO[21].val=Const.s_GPIO[22].val=8;
 Const.s_GPIO[32].val=11;
 relay[1]=7;
 struct s_Rotacja *r=Const.s_Rot;
 r->intrv=1;r->sta=1439;
 field("n_s_Rplan_001","001000000000000000000000000000001004000");
 assert(RotacjaOnCzyOFF());
 Rotacja();assert(!calls);
 clockData[5]=59;Rotacja();Rotacja();
 assert(calls==2 && relay[0] && slot[0]==0 && slot[1]==3);
 clockData[2]++;clockData[4]=clockData[5]=0;Rotacja();
 assert(!relay[0] && slot[0]==1 && slot[1]==2 && NrRot==2);
 nextMinute=0;NrRot=0;Redudancja0_po_RST();Rotacja();
 assert(NrRot==2 && calls==6);
 clockData[5]=3;Rotacja();assert(NrRot==0 && calls==8);
 Const.s_GPIO[0].val=2;r->min=160;r->max=480;r->hist=16;r->reak=2;
 Rotacja();assert(!wstrz);
 Const.s_Czujki[0].addr_DS[8]=1;
 Var.value[0]=500;Rotacja();ms=1999;Rotacja();assert(!wstrz);
 Var.value[0]=320;Rotacja();ms=2100;Var.value[0]=500;Rotacja();
 ms=4100;Rotacja();assert(wstrz==HOT && relay[5] && slot[0]==0 && slot[1]==2);
 Var.value[0]=100;Rotacja();ms+=2000;Rotacja();
 assert(wstrz==COLD && !relay[5] && slot[0]==1 && slot[1]==3);
 Var.value[0]=320;Rotacja();ms+=2000;Rotacja();
 assert(!wstrz && slot[0]==0 && slot[1]==3 && relay[1]==7 && !slot[2]);
 r->dob=2;r->sta=3;rotationReset();Rotacja();assert(NrRot==0);
 clockData[2]++;Rotacja();assert(NrRot==0);
 clockData[2]++;Rotacja();assert(NrRot==2);
 r->sta=45;rotationReset();Var.value[0]=500;Rotacja();ms+=2000;Rotacja();
 assert(wstrz==HOT && NrRot==8);
 relay[5]=wstrz=0;Redudancja0_po_RST();Rotacja();assert(wstrz==HOT && relay[5]);
 Var.value[0]=320;Rotacja();ms+=2000;Rotacja();
 assert(!wstrz && slot[0]==1 && slot[1]==3);
 memset(r->ma,0,13);assert(!RotacjaOnCzyOFF());
 Const.portProfile=MICRO_TAG;r->ma[1]=2;assert(!RotacjaOnCzyOFF());
 field("n_s_Rplan_001","001000000000000000000000000000001004000");
 assert(r->ma[1]==2 && !member(1) && member(0) && member(10));
 Const.s_GPIO[4].val=2;Const.s_Czujki[0].addr_DS[8]=5;Var.value[0]=500;
 Rotacja();ms+=2000;Rotacja();assert(wstrz==HOT && relay[1]==7);
 Const.portProfile=0;assert(member(1));
 puts("Rotation CGI, mixed IR/relay, midnight, restart, skipped stages, alarm and daily OK");
}
'''
with tempfile.TemporaryDirectory() as d:
    exe=Path(d)/'rotation'
    subprocess.run(['gcc','-std=c11','-fsanitize=undefined','-fno-sanitize-recover=all','-x','c','-','-o',exe],input=code,text=True,check=True)
    subprocess.run([exe],check=True)
