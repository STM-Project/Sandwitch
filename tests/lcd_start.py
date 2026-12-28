"""Check ILI9341 startup command order with a simulated panel."""
from pathlib import Path
import subprocess
import tempfile

source = Path('Src/ili9341/core.c').read_text(encoding='latin1')
code = r'''
#include <stdint.h>
#include <assert.h>
#include "commands.h"
static unsigned ms, released, sleepOut, enabled, configured, selected, screen_width, screen_height;
#define TFT_CS_RESET (selected=1)
#define TFT_CS_SET (selected=0)
#define TFT_RST_RESET assert(!selected)
#define TFT_RST_SET do { assert(ms>=20); released=ms; } while(0)
#define HAL_Delay(delay) (ms+=(delay))
static unsigned command;
void dmaSendCmdCont(uint8_t c){
    assert(selected && released && ms-released>=120);
    command=c;
}
void dmaSendDataCont8(uint8_t *data,unsigned count){
    assert(selected);
    if(command==LCD_PIXEL_FORMAT){
        assert(count==1 && *data==0x55);
        configured=1;
    }
}
void dmaSendCmd(uint8_t c){
    assert(!selected && configured);
    if(c==LCD_SLEEP_OUT) sleepOut=ms;
    else {
        assert(c==LCD_DISPLAY_ON && sleepOut && ms-sleepOut>=120);
        enabled=1;
    }
}
''' + source[source.index('void LCD_exitStandby()'):source.index('void LCD_setAddressWindow(')] + r'''
int main(void){
    LCD_init();
    LCD_setOrientation(ORIENTATION_LANDSCAPE);
    assert(!enabled);
    LCD_show();
    assert(enabled && !selected && screen_width==320 && screen_height==240);
}
'''
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp)/'panel'
    subprocess.run(['gcc','-ISrc/ili9341','-x','c','-','-o',exe],input=code,text=True,check=True)
    subprocess.run([exe],check=True)
print('ILI9341 startup timing, pixel format and orientation OK')

main = Path('Src/main.c').read_text(encoding='latin1').split('int main(void)',1)[1]
assert main.index('MX_GPIO_Init();') < main.index('LCD_init();') < main.index('DrawImageStart();') < main.index('LCD_show();') < main.index('MX_DMA_Init();')
assert main.index('bootStage(0);') < main.index('ir_learn_service();')
trace = r'''
#include <stdint.h>
#include <assert.h>
#include <string.h>
#define _LCD_TFT
#define RCC_CSR_PORRSTF (1u<<27)
#define __DSB() ((void)0)
static uint32_t bootFlags, writes;
static const char *last;
#define ST7735_WriteString(x,y,text,font,fg,bg) do { last=(text); ++writes; } while(0)
#include "lcd_boot.inc"
int main(void){
    bootStage(9);
    assert(!writes && interruptedStage()==9);
    bootFlags=RCC_CSR_PORRSTF;
    assert(!interruptedStage());
    bootFlags=0;
    bootMessage(interruptedStage(),"Reset");
    assert(writes==2 && !strcmp(last,"Odczyt Flash"));
    bootRecord=LCD_BOOT_TAG | 200;
    assert(!interruptedStage());
    bootStage(0);
    bootMessage(activeStage,"Error");
    assert(!interruptedStage() && !bootRecord && writes==2);
}
'''
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp)/'trace'
    subprocess.run(['gcc','-IInc','-x','c','-','-o',exe],input=trace,text=True,check=True)
    subprocess.run([exe],check=True)
print('LCD first, silent normal boot, reset markers and invalid SRAM OK')
