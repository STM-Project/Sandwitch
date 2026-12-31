"""Simulate HR2046 samples through the LCD tile lookup and editor selection."""
from pathlib import Path
import tempfile
import subprocess

root = Path(__file__).resolve().parents[1]
def part(file, start, end=None):
    s = (root/file).read_text('latin1')
    pos = s.index(start)
    return s[pos:s.index(end,pos) if end else None]

code = r'''
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "hr2046.h"
#include "favorites.h"
#define favEditorHit(x,y) 0
#define _Size_wy 13
#define _Size_port 33
#define _Size__s_gpio 33
struct s_NazwyWyjsc {int id;};
struct s_timer {int id;};
struct s_Czujki_info {int id;};
struct s_termostat {int id;};
static struct {
    struct {int val; char nazwa[32];} s_GPIO[33];
    struct {unsigned char duty;} s_PWM[3];
    struct {int ekran;} s_Poz[1];
    struct s_NazwyWyjsc s_PK[13];
    struct s_timer s_Tim[13];
    struct s_termostat s_Term[13];
} Const;
static int t_wy[]={28,29,30,31,32,33,24,25,26,27,21,22,23};
static int editing,field,ekran_bit=1,lcdPagePending,ekran_tymczasowy,wifiLcdRestartUntil,calPhase;
static unsigned sensorCount;
#define calHit(x,y) 0
#define outputHit(x,y) 0
#define editorHit(x,y) 0
#define lcdSensorAt(x,y) (-1)
#define lcdManualOutput(i) 1
#define termDraft() ((void)0)
''' + part('Src/lcd.c','static struct { uint8_t x,y,w,h,port,mode; } buttons','static struct { uint8_t x,y,w,h,index') + part('Src/lcd.c','static void resetButtons','static void gridPosition') + part('Src/modem_uart.c','int lcdTouchTarget(int x,int y)','#endif') + part('Inc/lcd_output.inc','#include "lcd_edit_storage.h"' ,'static unsigned char *outputName') + part('Inc/lcd_output.inc','static void *outputData','static void clockText') + part('Inc/lcd_output.inc','static void outputAction','    }else if(field>=0)') + r'''
    }
}
#define _Size_pwm 3
static int t_pwm[]={21,22,23},writes;
typedef struct {unsigned CR1,ARR,CCR1,CCR2,CCR4;} TIM_TypeDef;
static TIM_TypeDef timers[3];
#define TIM4 (&timers[0])
#define TIM8 (&timers[1])
#define TIM3 (&timers[2])
#define TIM_CR1_CEN 1
#define ST7735_FillRectangle(x,y,w,h,c) assert((x)>=0 && (x)+(w)<=320 && (y)>=0 && (y)+(h)<=240)
#define ST7735_DrawRectangle ST7735_FillRectangle
enum {Font_7x10,Font_11x18,Font_16x26,Font_24x48,Font_Percent9};
static int pwmBottom,digitFont,digitBottom;
static void checkText(int x,int y,const char *s,int font){
    int widths[]={7,11,16,24,9},heights[]={7,14,20,41,11};
    assert(x>=0 && x+widths[font]*strlen(s)<320);
    if(strlen(s)==3){digitFont=font;digitBottom=y+heights[font];}
    if(strchr(s,'%')){
        assert(!strcmp(s,"%") && font==(digitFont==Font_11x18?Font_Percent9:digitFont==Font_24x48?Font_16x26:Font_11x18));
        pwmBottom=y+heights[font];
        assert(digitBottom==pwmBottom);
    }
}
#define ST7735_WriteString(x,y,s,f,c,b) checkText(x,y,s,f)
#define dbg3(x)
static char tabwsklcdwy[13];
void GPIO_PWM(int p){assert(0);}
int saveSettingsRange(int addr,int len){writes++;return 1;}
#include "lcd_pwm.inc"
static struct {int IDR, ODR, BRR, BSRR;} gpio={0,15};
#define GPIOE (&gpio)
#define GPIOD (&gpio)
#define GPIOB (&gpio)
#define GPIO_PIN_1 2
#define GPIO_PIN_3 8
#define PEN 1
#define CS 2
#define CLK 4
#define RAW_X_CMD 1
#define RAW_Y_CMD 2
#define halfClock()
#define __get_PRIMASK() 0
#define __disable_irq()
#define __set_PRIMASK(x)
#define dbg3(x)
static unsigned tick=100,pressed;
static int x0,y0;
#define HAL_GetTick() tick
int touchCanCalibrate(void){return 1;}
void touchMap(int *x,int *y){}
static int axis(int cmd,int *v){*v=cmd==1?y0:x0;return 1;}
#define pixel(val,a,b,c) (val)
''' + part('Src/hr2046.c','enum { PK_HOLD_MS') + r'''
static int gesture(int x,int y,int duration,int drift){
    tick+=100;
    unsigned start=tick;
    gpio.IDR=0; pressed=2; x0=x; y0=y;
    assert(!HR2046_Step());
    tick+=40; x0+=drift;
    int event=HR2046_Step();
    tick=start+duration;
    gpio.IDR=PEN;
    for(int i=0;i<4;i++,tick+=10) event+=HR2046_Step();
    return event;
}
static void openWhileHeld(int x,int y,int expected){
    tick+=100; gpio.IDR=0; pressed=2; x0=x; y0=y;
    assert(!HR2046_Step());
    tick+=expected==TOUCH_CAL_START?4990:1990;
    assert(!HR2046_Step());
    tick+=10;
    assert(HR2046_Step()==expected);
    tick+=3100;
    assert(!HR2046_Step());
    gpio.IDR=PEN;
    for(int i=0;i<5;i++){tick+=10;assert(!HR2046_Step());}
}
int main(void){
    Const.s_Poz[0].ekran=FAV_BASE;
    openWhileHeld(90,20,TOUCH_FAV);
    openWhileHeld(295,20,TOUCH_FAV);
    openWhileHeld(90,120,TOUCH_CAL_START);
    for(int p=0;p<5;p++){
        Const.s_Poz[0].ekran=FAV_BASE+p;
        for(int y=0;y<40;y++)
            assert((lcdTouchTarget(100,y)==TOUCH_FAV)==(!p && y>=5 && y<35));
    }
    Const.s_Poz[0].ekran=0;
    for(int dir=-1;dir<=1;dir+=2){
        int x=dir>0?40:280;
        assert(sampleGesture(1,x,120)==0);
        assert(sampleGesture(0,x+159*dir,120)==0);
        assert(sampleGesture(0,x+160*dir,120)==dir);
    }
    for(int mode=0;mode<=11;mode=mode==0?8:mode==8?10:mode+1){
        resetButtons();
        for(int i=0;i<13;i++){
            int p=t_wy[i];
            Const.s_GPIO[p-1].val=mode;
            Const.s_PK[i].id=100+p;
            Const.s_Tim[i].id=200+p;
            Const.s_Term[i].id=300+p;
            registerButton(i,i%2*165,i/2*35,155,30);
        }
        for(int i=0;i<13;i++){
            int x=i%2*165+75,y=i/2*35+15;
            if(mode<10){
                openWhileHeld(x,y,TOUCH_PK_HOLD+i);
                assert(gesture(x,y,100,0)==TOUCH_PK+i);
                assert(!gesture(x,y,1999,0));
                assert(gesture(x,y,4999,0)==TOUCH_PK_HOLD+i);
                assert(gesture(x,y,5000,0)==TOUCH_CAL_START);
                assert(!gesture(x,y,2100,100));
            }
            int event=gesture(x,y,mode>=10?100:2000,19);
            assert(event==(mode==10?TOUCH_TIMER:mode==11?TOUCH_THERM:TOUCH_PK_HOLD)+i);
            outputAction(event);
            assert(editing==-1-i && outputPort==t_wy[i] && outputMode==mode);
            assert(lcdEdit.output.pending.names.id==(mode==10?200:mode==11?300:100)+t_wy[i]);
            editing=0;
        }
    }
    // Six PKs above four OC/IR tiles, four inputs occupy the first two rows.
    resetButtons();
    for(int i=0;i<10;i++){
        Const.s_GPIO[t_wy[i]-1].val=i<6?0:8;
        registerButton(i,i%2*165,70+i/2*35,155,30);
    }
    for(int i=0;i<10;i++){
        int x=i%2*165+75,y=70+i/2*35+29;
        int event=gesture(x,y,2200,0);
        assert(event==TOUCH_PK_HOLD+i);
        outputAction(event);
        assert(namesPage && outputPort==t_wy[i] && outputMode==(i<6?0:8));
        editing=0;
    }
    resetButtons();
    for(int p=0;p<3;p++){
        int x=p==1?165:0,y=p==2?115:55,w=p==2?320:155,h=p==2?50:30;
        Const.s_GPIO[20+p].val=1;
        timers[p].CR1=1;timers[p].ARR=1000;
        pwmTile(1,10+p,x,y,w,h);
        assert(pwmBottom<=y+(h==30?21:27));
        assert(lcdTouchTarget(x,y)==TOUCH_PWM+10+p);
        assert(lcdTouchTarget(x+w-1,y+h-1)==TOUCH_PWM+10+p);
        int before=writes;
        gpio.IDR=0;pressed=2;x0=x+1;y0=y+h-1;tick+=100;
        assert(!HR2046_Step());
        x0=x+w/2;tick+=40;assert(!HR2046_Step());
        assert(previewDuty==50 && !Const.s_PWM[p].duty && writes==before);
        x0=x+w-1;tick+=40;assert(!HR2046_Step());
        assert(previewDuty==100 && writes==before);
        assert((p==0?TIM4->CCR4:p==1?TIM8->CCR1:TIM3->CCR2)==1000);
        gpio.IDR=PEN;
        for(int i=0;i<4;i++){tick+=15;assert(!HR2046_Step());}
        assert(writes==before+1 && Const.s_PWM[p].duty==100);
        assert(!gesture(x+w-1,y,100,0) && writes==before+1);
        assert(!gesture(x+w-1,y,100,-(w-1)) && writes==before+2);
        assert(Const.s_PWM[p].duty==0);
    }
    resetButtons();
    for(int p=0;p<3;p++){
        int x=p%2*165,y=p/2*120+15;
        pwmTile(1,10+p,x,y,155,90);
        for(int duty=0;duty<=100;duty++){
            Const.s_PWM[p].duty=duty;
            pwmTile(0,10+p,x,y,155,90);
            assert(pwmBottom==y+43);
        }
        int before=writes;
        assert(!gesture(x+154,y+89,100,-154));
        assert(Const.s_PWM[p].duty==0 && writes==before+1);
        assert(!gesture(x,y,100,154));
        assert(Const.s_PWM[p].duty==100 && writes==before+2);
    }
    puts("OK PWM 3 channels, live compare, one save on release");
    puts("OK: 13 output indices x 4 modes, jitter, cancellation, 2s/5s");
}
'''
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp)/'test'
    subprocess.run(['gcc','-I',root/'Inc','-x','c','-','-o',exe],input=code,text=True,check=True)
    subprocess.run([exe],check=True)
