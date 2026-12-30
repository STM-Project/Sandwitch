// gcc -IInc tests/touch_calibration.c -o /tmp/cal && /tmp/cal
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include "hr2046.h"
struct TouchFit { int16_t ax,bx,ay,by; uint32_t tag; };
static struct {struct TouchFit touchFit; struct {int ekran;} s_Poz[1];} Const;
static int editing,ekran_bit,lcdPagePending,ekran_tymczasowy,wifiLcdRestartUntil,ok,writes;
static unsigned tick;
#define HAL_GetTick() tick
#define ST7735_FillScreen(...)
#define ST7735_DrawRectangle(...)
#define ST7735_FillRectangle(...)
#define editorText(...)
#define box(...)
#define dbg3(...)
#define saveSettingsRange(a,b) (++writes,ok)
#include "lcd_calibration.inc"
static void run(int error){
    ekran_bit=1;
    lcdPagePending=0;
    Const.s_Poz[0].ekran=1;
    calAction(TOUCH_CAL_START);
    for(int i=0;i<5;i++){
        assert(calPhase==i+1);
        calAction(calHit(calX(i)+7+(i==4?error:0),calY(i)-5));
    }
}
int main(void){
    run(24);
    assert(calPhase==7 && !writes);
    calAction(calHit(220,190));
    assert(!calPhase && !writes);
    run(0);
    assert(calPhase==6);
    calAction(calHit(60,190));
    assert(calPhase==8 && writes==1 && !Const.touchFit.tag);
    ok=1;
    calAction(calHit(60,190));
    assert(!calPhase && writes==2);
    int x=167,y=115;
    touchMap(&x,&y);
    assert(x==160 && y==120);
    run(0);
    tick=60001;
    calAction(0);
    assert(!calPhase && writes==2);
    for(int i=0;i<5;i++){
        samples[i][0]=calX(i)*9/10+15;
        samples[i][1]=calY(i)*9/10+12;
    }
    assert(fitTouch() && candidate.ax>4096 && candidate.ay>4096);
    puts("Calibration OK");
}
