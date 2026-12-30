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
#define _Size_wy 13
#define _Size_port 33
#define _Size__s_gpio 33
struct s_NazwyWyjsc {int id;};
struct s_timer {int id;};
struct s_termostat {int id;};
static struct {
    struct {int val;} s_GPIO[33];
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
''' + part('Src/lcd.c','static struct { uint8_t x,y,w,h,port; } buttons','static struct { uint8_t x,y,w,h,index') + part('Src/lcd.c','static void resetButtons','static void gridPosition') + part('Src/modem_uart.c','int lcdTouchTarget(int x,int y)','#endif') + part('Inc/lcd_output.inc','typedef union','static unsigned char *outputName') + part('Inc/lcd_output.inc','static void *outputData','static void clockText') + part('Inc/lcd_output.inc','static void outputAction','    }else if(field>=0)') + r'''
    }
}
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
int main(void){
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
            assert(pending.names.id==(mode==10?200:mode==11?300:100)+t_wy[i]);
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
    puts("OK: 13 output indices x 4 modes, jitter, cancellation, 2s/5s");
}
'''
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp)/'test'
    subprocess.run(['gcc','-I',root/'Inc','-x','c','-','-o',exe],input=code,text=True,check=True)
    subprocess.run([exe],check=True)
