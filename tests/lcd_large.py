"""Check 2x2 sensor and digital tile bounds, including partial redraws."""
from pathlib import Path
import tempfile,subprocess
src=(Path(__file__).resolve().parents[1]/'Src/st7735/st7735.c').read_text('latin1')
def section(start,end):
    a=src.index(start)
    return src[a:src.index(end,a)]
code=r'''
#include <stdint.h>
#include <assert.h>
#include <string.h>
#include "fonts.h"
#define ST7735_COLOR565(...) 0
#define ST7735_BLUE 31
#define ST7735_WHITE 65535
#define ST7735_GREEN 32
#define ST7735_WIDTH 320
#define ST7735_HEIGHT 240
static int X,Y,large,limit=90,lastFont;
static void check(int x,int y,int w,int h,int color){
    assert(x>=X && x+w<=X+155 && y>=Y && y+h<=Y+limit && w>=0 && h>=0);
}
#define ST7735_DrawRectangle check
#define ST7735_FillRectangle check
''' + section('typedef struct {\n    uint16_t first;', '__attribute__((optimize("O2")))') + r'''
static void ST7735_WriteString(int x,int y,const char *s,int font,int fg,int bg){
    if(font==Font_16x26 && !strcmp(s,"C")) assert(x+16<=X+149);
    lastFont=font;
    if(font==Font_24x48 || font==Font_16x26) large++;
    check(x,y,ranges[font-1].width*strlen(s),ranges[font-1].height,bg);
}
''' + section('// Each tile contains','uint32_t DrawWindowTempSmallZegar') + section('uint32_t DrawSensor(', 'void DrawImageStart') .split('#include "ui_version.h"')[0] + r'''
int main(){
    char caption[]="123456789012345678901234567890";
    for(X=0;X<=165;X+=165)for(Y=15;Y<=135;Y+=120){
        char counters[][24]={"-- ","0.004 kWh","999.99 m3","123456789 W","4294967295.12 units","4294967295.12345 units"};
        for(int k=0;k<6;k++){
            large=0;
            DrawMeasurement(X,Y,90,counters[k]);
            assert(large==(k<4));
        }
        for(int h=30;h<=90;h+=20){
            if(h==70) continue;
            char volts[][20]={"0.0 V","-32767.99 units","9.9 V","12.34 mV"};
            for(int i=0;i<4;i++){
                large=0;
                limit=h==30?19:h-14;
                DrawMeasurement(X,Y,h,volts[i]);
                limit=90;
                if(i==0)assert(large==(h!=30));
            }
        }
        for(int h=30;h<=90;h+=20){
            if(h==70) continue;
            limit=h;
            for(int n=1;n<=20;n++){
                char label[21];memset(label,'W',n);label[n]=0;
                DrawWindowPK(X,Y,155,h,label,0,caption,0);
                if(n<=6)assert(lastFont==(h==90?Font_24x48:h==50?Font_16x26:Font_11x18));
                DrawWindowWE(X,Y,155,h,label,0,caption);
            }
            char max[]="4294967295.12345 units";
            DrawMeasurement(X,Y,h,max);
        }
        char samples[][8]={"+21.7","-12.5","+125"," 45 %","-100 "," --.-"};
        for(int i=0;i<6;i++){
            large=0;
            uint32_t pos=DrawSensor(X,Y,155,90,samples[i],0,caption,i==4);
            DrawSensor(pos>>16,pos&65535,155,90,samples[i],0,NULL,i==4);
            assert(large==(i==3?4:6) && lastFont==Font_16x26);
        }
        for(int n=0;n<=20;n++)for(int space=-1;space<n;space++){
            char s[21]; memset(s,'A',n);s[n]=0;
            if(space>=0)s[space]=' ';
            large=0;
            DrawWindowPK(X,Y,155,90,s,0,caption,0);
            DrawWindowPK(X,Y,155,90,s,0,caption,1);
            DrawWindowWE(X,Y,155,90,s,0,caption);
            if(n<=18)assert(large>=3);
        }
    }
}
'''
with tempfile.TemporaryDirectory() as d:
    exe=Path(d)/'tiles'
    subprocess.run(['cc','-I',Path(__file__).resolve().parents[1]/'Src/st7735','-fsanitize=address,undefined','-no-pie','-x','c','-','-o',exe],input=code,text=True,check=True)
    subprocess.run([exe],check=True)
