"""Host test for shared LCD profiles, HTTP parsing and touch editor."""
from pathlib import Path
import tempfile, subprocess

root=Path(__file__).resolve().parents[1]
def part(file,start,end=None):
    text=(root/file).read_text('latin1')
    pos=text.index(start)
    return text[pos:text.index(end,pos) if end else None]

cfg='Inc/modem_uart.h'
code=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "hr2046.h"
#define _Size_WskFragmentPage 4000
#define _Size_BufWifi 0
char buf_rx2[4000];
''' + part('Inc/gpio.h','#define __Port_Ogoln_1 ', '#define P1_ogoln__0') + part(
    cfg,'#define _Size_port ', 'unsigned char b_sms['
) + part(cfg,'#define _IleLor ', '\n') + '\n' + part(
    cfg,'struct __attribute__ ((packed))  _IniGate','//############################# - Dynamiczna'
) + part('Src/http.c','int WyszukujPortElement(unsigned char','int WyszukajNrCzujkiDlaPortu(') + part(
    'Src/modem_uart.c','int WyszukajNrCzujkiDlaPortu(int port)\n{','int HttpMobilePK'
) + part('Src/lcd.c','enum { CLOCK_SENSOR','static void drawClock') + r'''
static int saves,fail,editing,lcdPagePending,ekran_bit;
int saveSettingsRange(int addr,int size){saves++;return !fail;}
static char labelSave[16];
#define box(x,y,w,h,s,a) do{if((x)==103)strcpy(labelSave,s);}while(0)
#define editorText(...)
#define ST7735_FillScreen(...)
#include "fav_editor.inc"
''' + part('Inc/favorites.inc','#include "port_profile.h"','void favDraw') + part('Inc/favorites.inc','char *favHttp') + r'''
int main(){
    memset(&Const.favorites,255,sizeof Const.favorites);
    favInit(0);
    for(int dir=-1;dir<=1;dir+=2){
        int p=FAV_BASE,mask=0;
        for(int i=0;i<5;i++){mask|=1<<(p-FAV_BASE);p=favNext(p,dir);}
        assert(mask==31 && p==FAV_BASE);
    }
    for(int i=0;i<33;i++) Const.s_GPIO[i].val=6;
    t_wy[0]=28;Const.s_GPIO[27].val=0;
    Const.s_GPIO[0].val=9;
    Const.s_Czujki[0].addr_DS[8]=Const.s_Czujki[1].addr_DS[8]=1;
    FavPage a;
    favRead(0,&a);
    assert(a.cell[0]==901 && a.cell[1]==1401 && a.cell[4]==28);
    assert(strstr(favHttp("data ",1),"1401 P1"));
    const char *q="save=0,4,2,4,28,901,1401,0,0,0,0,0,0,0,0,0,0,0 ";
    assert(strstr(favHttp(q,0),"ERR") && !saves);
    assert(strstr(favHttp(q,1),"\r\n\r\nOK") && saves==1);
    assert(strstr(favHttp(q,1),"ERR") && saves==1);
    favInit(0);
    assert(Const.s_Poz[0].ekran==7);
    favAction(TOUCH_FAV);
    assert(selectedPage==4 && lcdEdit.pages[selectedPage].cell[2]==1401);
    favAction(158);favAction(180);favAction(172);
    assert(editing && !strcmp(labelSave,"Zapisz"));
    favAction(173);
    assert(!editing && saves==2 && !Const.favorites.page[4].cell[0]);
    assert(strstr(favHttp("save=2,0,1,1,28,28,0,0,0,0,0,0,0,0,0,0,0,0 ",1),"ERR"));
    assert(strstr(favHttp("save=4294967298,0,1,1,28,0,0,0,0,0,0,0,0,0,0,0,0,0 ",1),"ERR"));
    assert(!favSave(1,&a,0,2));
    a.layout=3;
    assert(!favSave(0,&a,0,2));
    a.layout=0;
    fail=1;
    assert(!favSave(0,&a,0,2) && Const.favorites.boot==4 && Const.favorites.revision==2);
    fail=0;
    favAction(TOUCH_FAV);
    favAction(favEditorHit(251,10));
    assert(lcdEdit.pages[selectedPage].layout==3 && favCount(3)==14);
    for(int k=0;k<14;k++)assert(favEditorHit(80+160*(k%2),46+24*(k/2))==158+k);
    favAction(171);favAction(183);favAction(172);
    assert(Const.favorites.page[4].cell[13]==28);
    assert(strstr(favHttp("save=3,3,3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,28 ",1),"OK"));
    assert(Const.favorites.page[3].cell[13]==28);
    favAction(173);
    favAction(TOUCH_FAV);
    int baseline=saves;
    for(int i=0;i<5;i++){
        favAction(151+i);
        if(i) favAction(156);
        else {favAction(158);favAction(180);}
        assert(!strcmp(labelSave,"Zapisz !"));
    }
    assert(layoutDirty==31 && saves==baseline);
    favAction(157);
    Favorites snapshot=Const.favorites;
    fail=1;favAction(172);fail=0;
    assert(editing && !memcmp(&snapshot,&Const.favorites,sizeof snapshot));
    favAction(172);
    assert(editing && selectedPage==4 && !layoutDirty && saves==baseline+2);
    assert(Const.favorites.boot==1 && Const.favorites.revision==snapshot.revision+1);
    for(int i=0;i<5;i++) assert(Const.favorites.page[i].manual &&
        !memcmp(&Const.favorites.page[i],&lcdEdit.pages[i],sizeof(FavPage)));
    snapshot=Const.favorites;
    favAction(172);
    favAction(157);favAction(151);favAction(158);favAction(181);favAction(153);favAction(156);
    assert(!strcmp(labelSave,"Zapisz !"));
    favAction(173);
    assert(!editing && saves==baseline+2 && !memcmp(&snapshot,&Const.favorites,sizeof snapshot));
    Const.s_GPIO[0].val=6;
    favRead(4,&a);
    assert(!a.cell[1] && !a.cell[2]);
    favInit(1);
    assert(!Const.favorites.boot && !Const.favorites.page[4].manual);
    t_TT[0]=15;t_TT[1]=16;
    Const.s_GPIO[14].val=Const.s_GPIO[15].val=5;
    favRead(3,&a);
    assert(a.cell[0]==515 && a.cell[1]==516);
    assert(favOption(515,NULL)==0 && favOption(516,NULL)==1);
    assert(strstr(favHttp("data ",1),"516 P16 0-10V"));
    unsigned char *old=(unsigned char*)&Const.favorites+8;
    Const.favorites.tag=0x46415631u;
    old[90]=3;old[4*18+14]=28;old[4*18+16]=1;old[4*18+17]=1;
    favInit(0);
    assert(Const.favorites.boot==3 && Const.favorites.page[4].cell[7]==28);
    puts("Five pages, LCD/HTTP, validation, rollback, defaults OK");
}
'''
with tempfile.TemporaryDirectory() as tmp:
    exe=Path(tmp)/'profiles'
    subprocess.run(['gcc','-I',root/'Inc','-x','c','-','-o',exe],input=code,text=True,check=True)
    subprocess.run([exe],check=True)
