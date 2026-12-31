"""Compare all TFT address windows and pixel bytes with the original bitmaps."""
from pathlib import Path
import runpy
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
generator = runpy.run_path(str(root/'tools/build_fonts.py'))
assert generator['generate']() == generator['target'].read_text()
directory = root/'Src/st7735'
spi = (directory/'st7735.c').read_text('latin1')
code = r'''
#include <assert.h>
#include <stddef.h>
#include "fonts.h"
#define ST7735_COLOR565(r,g,b) (((r & 248)<<8)|((g & 252)<<3)|(b>>3))
#define lcdByte SPI_Transmit
#define GPIO_PIN_4 16u
#define lcdPatternRun(...) ((void)0)
static struct { uint32_t BSRR; } mockPort;
#define GPIOB (&mockPort)
#define GPIO_PIN_6 64u
#define ST7735_WIDTH 160
#define ST7735_HEIGHT 128
#define dbg3(x)
static unsigned width,height,count,windows,selected;
static uint32_t bitmap[64];
static void ST7735_Select(void){assert(!selected++);}
static void ST7735_Unselect(void){assert(!--selected);}
static void ST7735_SetAddressWindow(int x,int y,int x1,int y1){
    assert(selected && x==3 && y==5 && x1==2+width && y1==4+height);
    assert(!count && !windows++);
}
#define HAL_GPIO_WritePin(port,pin,state) assert(selected && windows==1)
static void SPI_Transmit(uint8_t byte){
    static unsigned len;
    static uint8_t data[2];
    data[len++]=byte;
    if(len<2) return;
    len=0;
    assert(selected && count<width*height);
    int set=bitmap[count/width] & (0x80000000u >> (count%width));
    unsigned expected=set?0x1234:0xabcd;
    if(width>=24){
        unsigned x=count%width,y=count/width;
        unsigned mask=0x80000000u>>x;
        int vertical=(y && (bitmap[y-1]&mask))!=!!set ||
                     (y+1<height && (bitmap[y+1]&mask))!=!!set;
        int horizontal=(x && (bitmap[y]&(mask<<1)))!=!!set ||
                       (x+1<width && (bitmap[y]&(mask>>1)))!=!!set;
        if(vertical && horizontal){
            unsigned other=set?0xabcd:0x1234;
            unsigned r=(3*(expected>>11)+(other>>11))/4;
            unsigned g=(3*((expected>>5)&63)+((other>>5)&63))/4;
            unsigned b=(3*(expected&31)+(other&31))/4;
            expected=(r<<11)|(g<<5)|b;
        }
    }
    assert((data[0]*256u+data[1])==expected);
    count++;
}
''' + spi[spi.index('#define LCD_LOW'):spi.index('#undef LCD_LOW')] + spi[spi.index('#include "font_rows.inc"'):spi.index('void ST7735_DrawRectangle(')] + r'''
int main(void){
    const uint16_t colors[]={0,0x2104,0x001f,0x630c,0x2125,0x1082,0x663f,0x6bce,0x96a0,0xffff};
    for(unsigned i=0;i<sizeof colors/sizeof *colors;i++){
        const uint32_t *seq=lcdPattern(colors[i]);
        assert(seq);
        for(unsigned j=0;j<16;j++){
            unsigned data=colors[i]&(0x8000u>>j)?GPIO_PIN_4:GPIO_PIN_4<<16;
            assert(seq[j]==((GPIO_PIN_6<<16)|data));
        }
    }
    const uint16_t *small[]={Font7x10, Font11x18, Font16x26};
    int widths[]={7,11,16,32,24}, heights[]={10,18,26,64,48};
    for(int f=0; f<5; ++f) {
        width=widths[f]; height=heights[f];
        for(unsigned c=1;c<256;c++) {
            char text[]={(char)c,0};
            unsigned glyph=c-32;
            if(glyph>=(f>=3?32:95)) glyph=0;
            for(unsigned i=0; i<height; ++i) {
                unsigned k=glyph*height+i;
                if(f==2 && c==127){
                    unsigned ring[]={60,102,195,195,195,195,102,60};
                    bitmap[i]=i<8?ring[i]<<19:0;
                } else if(f==4 && !(c>='0' && c<='9') && c!='+' && c!='-' && c!='.'){
                    unsigned index=c>=32 && c<=126?c-32:0;
                    unsigned bits=Font16x26[index*26+i*26/48];
                    bitmap[i]=0;
                    for(unsigned j=0;j<24;j++)
                        if(bits & (0x8000u>>(j*2/3)))bitmap[i]|=0x80000000u>>j;
                } else if(f==4){
                    unsigned row=glyph*64+i/3*4+(i%3==2?3:i%3);
                    bitmap[i]=0;
                    for(unsigned j=0;j<24;j++){
                        unsigned col=j/3*4+(j%3==2?3:j%3);
                        if(Font32x64[row*4+col/8] & (128u>>(col%8)))
                            bitmap[i]|=0x80000000u>>j;
                    }
                } else if(f==3){
                    bitmap[i]=0;
                    for(int j=0;j<4;j++) bitmap[i]=bitmap[i]<<8|Font32x64[k*4+j];
                } else bitmap[i]=(uint32_t)small[f][k]<<16;
            }
            windows=count=0;
            ST7735_WriteString(3,5,text,f==4?Font_24x48:f+1,0x1234,0xabcd);
            assert(!selected && count==width*height && windows==1);
        }
    }
    width=9; height=12; windows=count=0;
    unsigned pct[]={194,290,292,296,200,16,32,38,73,137,137,262};
    for(unsigned i=0;i<height;i++) bitmap[i]=pct[i]<<23;
    ST7735_WriteString(3,5,"%",Font_Percent9,0x1234,0xabcd);
    assert(!selected && count==width*height && windows==1);
}
'''
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp)/'fonts'
    subprocess.run(['gcc','-std=c11','-fsanitize=undefined,address','-fno-sanitize-recover=all',
                    '-no-pie','-I',str(directory),'-x','c','-','-o',str(exe)],
                   input=code,text=True,check=True)
    subprocess.run([exe],check=True)
print('OK TFT 6 sizes including PWM percent, invalid characters, address windows and pixel stream')
