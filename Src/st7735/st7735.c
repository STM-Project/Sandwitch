#include <string.h>
/* vim: set ai et ts=4 sw=4: */
#include "stm32f1xx_hal.h"
#include "st7735.h"
#include "fonts.h"
#include "testimg.h"
#include "lcd.h"
#include "enc28j60.h"
#include "eth.h"

#define DELAY 0x80

// based on Adafruit ST7735 library for Arduino
static const uint8_t
  init_cmds1[] = {            // Init for 7735R, part 1 (red or green tab)
    15,                       // 15 commands in list:
    ST7735_SWRESET,   DELAY,  //  1: Software reset, 0 args, w/delay
      150,                    //     150 ms delay
    ST7735_SLPOUT ,   DELAY,  //  2: Out of sleep mode, 0 args, w/delay
      255,                    //     500 ms delay
    ST7735_FRMCTR1, 3      ,  //  3: Frame rate ctrl - normal mode, 3 args:
      0x01, 0x2C, 0x2D,       //     Rate = fosc/(1x2+40) * (LINE+2C+2D)
    ST7735_FRMCTR2, 3      ,  //  4: Frame rate control - idle mode, 3 args:
      0x01, 0x2C, 0x2D,       //     Rate = fosc/(1x2+40) * (LINE+2C+2D)
    ST7735_FRMCTR3, 6      ,  //  5: Frame rate ctrl - partial mode, 6 args:
      0x01, 0x2C, 0x2D,       //     Dot inversion mode
      0x01, 0x2C, 0x2D,       //     Line inversion mode
    ST7735_INVCTR , 1      ,  //  6: Display inversion ctrl, 1 arg, no delay:
      0x07,                   //     No inversion
    ST7735_PWCTR1 , 3      ,  //  7: Power control, 3 args, no delay:
      0xA2,
      0x02,                   //     -4.6V
      0x84,                   //     AUTO mode
    ST7735_PWCTR2 , 1      ,  //  8: Power control, 1 arg, no delay:
      0xC5,                   //     VGH25 = 2.4C VGSEL = -10 VGH = 3 * AVDD
    ST7735_PWCTR3 , 2      ,  //  9: Power control, 2 args, no delay:
      0x0A,                   //     Opamp current small
      0x00,                   //     Boost frequency
    ST7735_PWCTR4 , 2      ,  // 10: Power control, 2 args, no delay:
      0x8A,                   //     BCLK/2, Opamp current small & Medium low
      0x2A,  
    ST7735_PWCTR5 , 2      ,  // 11: Power control, 2 args, no delay:
      0x8A, 0xEE,
    ST7735_VMCTR1 , 1      ,  // 12: Power control, 1 arg, no delay:
      0x0E,
    ST7735_INVOFF , 0      ,  // 13: Don't invert display, no args, no delay
    ST7735_MADCTL , 1      ,  // 14: Memory access control (directions), 1 arg:
      ST7735_ROTATION,        //     row addr/col addr, bottom to top refresh
    ST7735_COLMOD , 1      ,  // 15: set color mode, 1 arg, no delay:
      0x05 },                 //     16-bit color

#if (defined(ST7735_IS_128X128) || defined(ST7735_IS_160X128))
  init_cmds2[] = {            // Init for 7735R, part 2 (1.44" display)
    2,                        //  2 commands in list:
    ST7735_CASET  , 4      ,  //  1: Column addr set, 4 args, no delay:
      0x00, 0x00,             //     XSTART = 0
      0x00, 0x7F,             //     XEND = 127
    ST7735_RASET  , 4      ,  //  2: Row addr set, 4 args, no delay:
      0x00, 0x00,             //     XSTART = 0
      0x00, 0x7F },           //     XEND = 127
#endif // ST7735_IS_128X128

#ifdef ST7735_IS_160X80
  init_cmds2[] = {            // Init for 7735S, part 2 (160x80 display)
    3,                        //  3 commands in list:
    ST7735_CASET  , 4      ,  //  1: Column addr set, 4 args, no delay:
      0x00, 0x00,             //     XSTART = 0
      0x00, 0x4F,             //     XEND = 79
    ST7735_RASET  , 4      ,  //  2: Row addr set, 4 args, no delay:
      0x00, 0x00,             //     XSTART = 0
      0x00, 0x9F ,            //     XEND = 159
    ST7735_INVON, 0 },        //  3: Invert colors
#endif

  init_cmds3[] = {            // Init for 7735R, part 3 (red or green tab)
    4,                        //  4 commands in list:
    ST7735_GMCTRP1, 16      , //  1: Magical unicorn dust, 16 args, no delay:
      0x02, 0x1c, 0x07, 0x12,
      0x37, 0x32, 0x29, 0x2d,
      0x29, 0x25, 0x2B, 0x39,
      0x00, 0x01, 0x03, 0x10,
    ST7735_GMCTRN1, 16      , //  2: Sparkles and rainbows, 16 args, no delay:
      0x03, 0x1d, 0x07, 0x06,
      0x2E, 0x2C, 0x29, 0x2D,
      0x2E, 0x2E, 0x37, 0x3F,
      0x00, 0x00, 0x02, 0x10,
    ST7735_NORON  ,    DELAY, //  3: Normal display on, no args, w/delay
      10,                     //     10 ms delay
    ST7735_DISPON ,    DELAY, //  4: Main screen turn on, no args w/delay
      100 };                  //     100 ms delay






// PB4 data, PB6 clock. Only touch these two pins, even across IRQs.
// At 64 MHz two NOPs plus each APB2 GPIO write pace the ILI9341 clock.
static inline __attribute__((always_inline)) void lcdBit(unsigned one)
{
    GPIOB->BSRR = ((uint32_t)GPIO_PIN_6 << 16) |
                  (one ? GPIO_PIN_4 : ((uint32_t)GPIO_PIN_4 << 16));
    __NOP(); __NOP();
    GPIOB->BSRR = GPIO_PIN_6;
    __NOP(); __NOP();
}

static inline __attribute__((always_inline)) void lcdByte(uint8_t data)
{
    lcdBit(data & 128); lcdBit(data & 64);
    lcdBit(data & 32);  lcdBit(data & 16);
    lcdBit(data & 8);   lcdBit(data & 4);
    lcdBit(data & 2);   lcdBit(data & 1);
}

__attribute__((optimize("O2")))
uint8_t SPI_Transmit(uint8_t data)
{
    lcdByte(data);
    GPIOB->BSRR = (uint32_t)GPIO_PIN_6 << 16;
    return 0;
}

// The editor uses a fixed RGB565 palette. Precompute clock-low/data
// writes in Flash and stream each pixel MSB first without per-bit tests.
#define LCD_LOW(c,b) (((uint32_t)GPIO_PIN_6<<16) | (((c)&(1u<<(b))) ? GPIO_PIN_4 : ((uint32_t)GPIO_PIN_4<<16)))
#define LCD_QUAD(c,b) LCD_LOW(c,b+3),LCD_LOW(c,b+2),LCD_LOW(c,b+1),LCD_LOW(c,b)
#define LCD_WORD(c) {LCD_QUAD(c,12),LCD_QUAD(c,8),LCD_QUAD(c,4),LCD_QUAD(c,0)}
static const uint32_t *lcdPattern(uint16_t c)
{
    static const uint32_t pattern[][16]={
        LCD_WORD(0x2125),LCD_WORD(0x1082),LCD_WORD(0x663f),
        LCD_WORD(0x6bce),LCD_WORD(0x96a0),LCD_WORD(0xffff)
    };
    switch(c){
    case 0x2125:return pattern[0];
    case 0x1082:return pattern[1];
    case 0x663f:return pattern[2];
    case 0x6bce:return pattern[3];
    case 0x96a0:return pattern[4];
    case 0xffff:return pattern[5];
    default:return NULL;
    }
}
#undef LCD_WORD
#undef LCD_QUAD
#undef LCD_LOW

__attribute__((optimize("O2"),noinline))
static void lcdPatternRun(const uint32_t *data,unsigned count)
{
    while(count--){
#define CLOCK_PIXEL_BIT(i) GPIOB->BSRR=data[i]; __NOP(); __NOP(); GPIOB->BSRR=GPIO_PIN_6; __NOP()
        CLOCK_PIXEL_BIT(0); CLOCK_PIXEL_BIT(1); CLOCK_PIXEL_BIT(2); CLOCK_PIXEL_BIT(3);
        CLOCK_PIXEL_BIT(4); CLOCK_PIXEL_BIT(5); CLOCK_PIXEL_BIT(6); CLOCK_PIXEL_BIT(7);
        CLOCK_PIXEL_BIT(8); CLOCK_PIXEL_BIT(9); CLOCK_PIXEL_BIT(10); CLOCK_PIXEL_BIT(11);
        CLOCK_PIXEL_BIT(12); CLOCK_PIXEL_BIT(13); CLOCK_PIXEL_BIT(14); CLOCK_PIXEL_BIT(15);
#undef CLOCK_PIXEL_BIT
    }
    __NOP();
}

// Constant colours let GCC remove the bit tests inside the fill loops.
__attribute__((optimize("O2"), noinline))
static void lcdSolid(uint16_t color, uint32_t count)
{
    const uint32_t *pattern=lcdPattern(color);
    if(pattern) lcdPatternRun(pattern,count);
    else if (color == ST7735_BLACK) {
        while (count--) { lcdByte(0); lcdByte(0); }
    } else if (color == ST7735_COLOR565(0x20,0x20,0x20)) {
        while (count--) { lcdByte(0x21); lcdByte(0x04); }
    } else if (color == ST7735_BLUE) {
        while (count--) { lcdByte(ST7735_BLUE >> 8); lcdByte(ST7735_BLUE & 255); }
    } else if (color == ST7735_COLOR565(0x60,0x60,0x60)) {
        while (count--) { lcdByte(color >> 8); lcdByte(color); }
    } else {
        while (count--) {
            SPI_Transmit(color >> 8);
            SPI_Transmit(color);
        }
    }
    GPIOB->BSRR = (uint32_t)GPIO_PIN_6 << 16;
}

static void ST7735_Select() {
    HAL_GPIO_WritePin(ST7735_CS_GPIO_Port, ST7735_CS_Pin, GPIO_PIN_RESET);
}

void ST7735_Unselect() {
    HAL_GPIO_WritePin(ST7735_CS_GPIO_Port, ST7735_CS_Pin, GPIO_PIN_SET);
}

static void ST7735_Reset() {
    HAL_GPIO_WritePin(ST7735_RES_GPIO_Port, ST7735_RES_Pin, GPIO_PIN_RESET);
    HAL_Delay(5);
    HAL_GPIO_WritePin(ST7735_RES_GPIO_Port, ST7735_RES_Pin, GPIO_PIN_SET);
}

static void ST7735_WriteCommand(uint8_t cmd) {
    HAL_GPIO_WritePin(ST7735_DC_GPIO_Port, ST7735_DC_Pin, GPIO_PIN_RESET);
     SPI_Transmit(cmd);
}

static void ST7735_WriteData(uint8_t* buff, size_t buff_size) {
    HAL_GPIO_WritePin(ST7735_DC_GPIO_Port, ST7735_DC_Pin, GPIO_PIN_SET);
    int ix;
    for(ix=0;ix<buff_size;ix++) SPI_Transmit(buff[ix]);
}





static void ST7735_ExecuteCommandList(const uint8_t *addr) {
    uint8_t numCommands, numArgs;
    uint16_t ms;

    numCommands = *addr++;
    while(numCommands--) {
        uint8_t cmd = *addr++;
        ST7735_WriteCommand(cmd);

        numArgs = *addr++;
        // If high bit set, delay follows args
        ms = numArgs & DELAY;
        numArgs &= ~DELAY;
        if(numArgs) {
            ST7735_WriteData((uint8_t*)addr, numArgs);
            addr += numArgs;
        }

        if(ms) {
            ms = *addr++;
            if(ms == 255) ms = 500;
            HAL_Delay(ms);
        }
    }
}

static void ST7735_SetAddressWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
    // column address set
    ST7735_WriteCommand(ST7735_CASET);
    uint8_t data[] = { x0>>8, x0 + ST7735_XSTART, x1>>8, x1 + ST7735_XSTART };

   // ST7735_WriteData(data, sizeof(data));
    HAL_GPIO_WritePin(ST7735_DC_GPIO_Port, ST7735_DC_Pin, GPIO_PIN_SET);
    SPI_Transmit(x0>>8);
    SPI_Transmit(x0>>0);
    SPI_Transmit(x1>>8);
    SPI_Transmit(x1>>0);

    // row address set
    ST7735_WriteCommand(ST7735_RASET);
    data[1] = y0 + ST7735_YSTART;
    data[3] = y1 + ST7735_YSTART;

   // ST7735_WriteData(data, sizeof(data));
    HAL_GPIO_WritePin(ST7735_DC_GPIO_Port, ST7735_DC_Pin, GPIO_PIN_SET);
    SPI_Transmit(y0>>8);
    SPI_Transmit(y0>>0);
    SPI_Transmit(y1>>8);
    SPI_Transmit(y1>>0);

    // write to RAM
    ST7735_WriteCommand(ST7735_RAMWR);
}

void ST7735_Init() {
    ST7735_Select();
    ST7735_Reset();
    ST7735_ExecuteCommandList(init_cmds1);
    ST7735_ExecuteCommandList(init_cmds2);
    ST7735_ExecuteCommandList(init_cmds3);
    ST7735_Unselect();
}

void ST7735_DrawPixel(uint16_t x, uint16_t y, uint16_t color) {
    if((x >= ST7735_WIDTH) || (y >= ST7735_HEIGHT))
        return;

    ST7735_Select();

    ST7735_SetAddressWindow(x, y, x+1, y+1);
    uint8_t data[] = { color >> 8, color & 0xFF };
    ST7735_WriteData(data, sizeof(data));

    ST7735_Unselect();
}

#include "font_rows.inc"

typedef struct {
    uint16_t first;
    uint8_t width, height, count;
} GlyphRange;

static const GlyphRange ranges[] = {
    {0, 7, 10, 95}, {95, 11, 18, 95}, {190, 16, 26, 95}, {285, 32, 64, 32},
    [Font_Percent9-1] = {0, 9, 12, 1},
    [Font_24x48-1] = {285, 24, 48, 32}
};

__attribute__((optimize("O2")))
static void ST7735_WriteCharClipped(uint16_t x, uint16_t y, unsigned char ch,
                             const GlyphRange *face, uint16_t color, uint16_t bgcolor, unsigned visibleWidth)
{
    // Stream all rows of this glyph into one controller window.
    ST7735_SetAddressWindow(x, y, x+visibleWidth-1, y+face->height-1);
    HAL_GPIO_WritePin(ST7735_DC_GPIO_Port, ST7735_DC_Pin, GPIO_PIN_SET);
    const uint32_t *fgPattern=lcdPattern(color), *bgPattern=lcdPattern(bgcolor);
    unsigned glyph = ch - 32u;
    if(glyph >= face->count) glyph = 0;
    // The large bitmap contains digits only. Scale the 16x26 alphabet for labels.
    int letters=face->width==24 && !(ch>='0' && ch<='9') && ch!='+' && ch!='-' && ch!='.';
    if(letters && ch>=32 && ch<=126) glyph=ch-32;
    const uint8_t *run = glyphRun + glyphStart[(letters?190:face->first) + glyph];
    unsigned repeat = 0;
    uint32_t bits = 0;
    // Reuse the large digits at 3/4 scale without another bitmap or buffer.
    int scaled=face->width==24 && !letters;
    // One row of lookahead for corner smoothing on the two largest faces.
    unsigned rows=scaled?64:face->height;
    int smooth=face->width>=24;
    uint32_t above=0,current=0;
    for(unsigned i=0; i<rows+smooth; ++i) {
        if(i<rows){
            // Each run stores a row index in the low 9 bits and its repeat
            // count in the high 7 bits. Only the current row lives in RAM.
            if(face->width==9){
                static const uint16_t percent[12]={
                    0x6100,0x9100,0x9200,0x9400,0x6400,0x0800,
                    0x1000,0x1300,0x2480,0x4480,0x4480,0x8300};
                bits=ch=='%'?(uint32_t)percent[i]<<16:0;
                repeat=1;
            }else if(face->width==16 && ch==127){
                static const uint8_t degree[]={0x3c,0x66,0xc3,0xc3,0xc3,0xc3,0x66,0x3c};
                bits=i<8?(uint32_t)degree[i]<<19:0;
                repeat=1;
            }
            if(letters && i && i*26/48==(i-1)*26/48) ++repeat;
            if(!repeat) {
                unsigned code = *run++;
                if (code < 223) code = commonRuns[code];
                else if (code < 255) code = (code-223)*256u + *run++;
                else {
                    code = run[0]*256u + run[1];
                    run += 2;
                }
                unsigned row = code & 511u;
                repeat = code >> 9;
                bits = !letters && face->width >= 24 ? largeRow[row] : (uint32_t)smallRow[row] << 16;
            }
            --repeat;
            if(scaled && (i&3)==2) continue;
        }
        uint32_t edges=0;
        if(smooth){
            uint32_t below=i<rows?bits:0;
            if(face->width==24 && i<rows){
                below=0;
                for(unsigned j=0;j<24;j++){
                    unsigned col=scaled?(4*j+1)/3:j*2/3;
                    below|=((bits<<col)&0x80000000u)>>j;
                }
            }
            if(!i){ current=below; continue; }
            // Only blend where both axes change, keeping straight strokes sharp.
            edges=((current^above)|(current^below)) &
                  ((current^(current<<1))|(current^(current>>1)));
            above=current;
            current=below;
        }
        uint32_t line=smooth?above:bits;
        for(unsigned j=0; j<visibleWidth; ++j) {
            uint16_t pixel = ((line << j) & 0x80000000u) ? color : bgcolor;
            if((edges<<j)&0x80000000u){
                uint32_t other=pixel==color?bgcolor:color;
                pixel=((((pixel&0xf81fu)*3+(other&0xf81fu))>>2)&0xf81fu) |
                      ((((pixel&0x07e0u)*3+(other&0x07e0u))>>2)&0x07e0u);
            }
            if(fgPattern && bgPattern && (pixel==color || pixel==bgcolor)) lcdPatternRun(pixel==color?fgPattern:bgPattern,1);
            else if (pixel == ST7735_COLOR565(0x20,0x20,0x20)) {
                lcdByte(0x21); lcdByte(0x04);
            } else {
                SPI_Transmit(pixel >> 8);
                SPI_Transmit(pixel & 0xff);
            }
        }
    }
    GPIOB->BSRR = (uint32_t)GPIO_PIN_6 << 16;
}

static void ST7735_WriteChar(uint16_t x, uint16_t y, unsigned char ch,
                             const GlyphRange *face, uint16_t color, uint16_t bgcolor)
{
    ST7735_WriteCharClipped(x,y,ch,face,color,bgcolor,face->width);
}

void ST7735_WriteString(uint16_t x, uint16_t y, const char* str, int nr_font, uint16_t color, uint16_t bgcolor)
{
    if(nr_font < Font_7x10 || nr_font > Font_24x48) return;
    const GlyphRange *face = &ranges[nr_font-1];
    ST7735_Select();
    while(*str) {
        if(x + face->width >= ST7735_WIDTH) {
            x = 0;
            y += face->height;
            if(y + face->height >= ST7735_HEIGHT) {
                dbg3(".");
                break;
            }
            if(*str == ' ') {
                ++str;
                continue;
            }
        }
        ST7735_WriteChar(x, y, *str++, face, color, bgcolor);
        x += face->width;
    }
    ST7735_Unselect();
}

void ST7735_DrawRectangle(uint16_t xx, uint16_t yy, uint16_t w, uint16_t h, uint16_t color) {

    if (!w || !h) return;
    ST7735_FillRectangle(xx, yy, w, 1, color);
    ST7735_FillRectangle(xx, yy+h-1, w, 1, color);
    ST7735_FillRectangle(xx, yy, 1, h, color);
    ST7735_FillRectangle(xx+w-1, yy, 1, h, color);
}

void ST7735_FillRectangle(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color) {
    // clipping
    if((x >= ST7735_WIDTH) || (y >= ST7735_HEIGHT)) return;
    if((x + w - 1) >= ST7735_WIDTH) w = ST7735_WIDTH - x;
    if((y + h - 1) >= ST7735_HEIGHT) h = ST7735_HEIGHT - y;

    ST7735_Select();
    ST7735_SetAddressWindow(x, y, x+w-1, y+h-1);

    HAL_GPIO_WritePin(ST7735_DC_GPIO_Port, ST7735_DC_Pin, GPIO_PIN_SET);
    lcdSolid(color, (uint32_t)w * h);
    ST7735_Unselect();
}



// Each tile contains at most three opaque strings. Paint them directly,
// then fill only the uncovered bands, without a blank intermediate tile.
typedef struct { uint16_t left, top, right, bottom; } LcdBox;
typedef struct { LcdBox text[6]; unsigned count; } LcdTile;

static void tileText(LcdTile *tile, uint16_t x, uint16_t y, const char *s,
                     int font, uint16_t fg, uint16_t bg)
{
    const GlyphRange *face = &ranges[font-1];
    // Mirror WriteString's wrap rule, including the skipped leading space.
    unsigned col=x, row=y;
    for (const char *c=s; *c; ++c) {
        if (col+face->width >= ST7735_WIDTH) {
            col=0;
            row+=face->height;
            if (row+face->height >= ST7735_HEIGHT) break;
            if (*c==' ') continue;
        }
        LcdBox *last=tile->count ? &tile->text[tile->count-1] : NULL;
        if (last && last->right==col && last->top==row && last->bottom==row+face->height)
            last->right+=face->width;
        else if (tile->count < sizeof tile->text / sizeof tile->text[0])
            tile->text[tile->count++]=(LcdBox){col,row,col+face->width,row+face->height};
        col+=face->width;
    }
    ST7735_WriteString(x,y,s,font,fg,bg);
}

static void tileBackground(const LcdTile *tile, int x, int y, int w, int h)
{
    const int right=x+w-1, bottom=y+h-1;
    for (int top=y+1; top<bottom;) {
        int end=bottom;
        for (int left=x+1; left<right;) {
            int next=right, covered=left;
            for (unsigned i=0; i<tile->count; ++i) {
                LcdBox b=tile->text[i];
                if (b.top>top && b.top<end) end=b.top;
                if (b.bottom>top && b.bottom<end) end=b.bottom;
                if (top<b.top || top>=b.bottom) continue;
                if (b.left>left && b.left<next) next=b.left;
                if (b.left<=left && b.right>covered) covered=b.right;
            }
            if (covered>left) left=covered;
            else {
                ST7735_FillRectangle(left,top,next-left,end-top,ST7735_COLOR565(0x20,0x20,0x20));
                left=next;
            }
        }
        top=end;
    }
}

uint32_t DrawWindowTempSmallZegar(int x_start, int y_start, int width, int height, char *temp, int fontcolor, char *info)
{
	uint32_t xout,yout;
	char buf_p[82];  int i,j,len;  len=strlen(info);  if(len>(width/7)) len=width/7;
	for(i=0;i<len;i++) buf_p[i]=info[i];  buf_p[i]=0;
	if(7*strlen(info)>width){ buf_p[width/7-1]=0; j=3; }
	else   j= (width-7*len)/2;
	ST7735_DrawRectangle(x_start,   y_start,   width,   height,   ST7735_COLOR565(0x60,0x60,0x60));
    LcdTile tile={0};
    xout= x_start+(width-11*strlen(temp))/2;
    yout= y_start+1;
    tileText(&tile, xout    , yout,        temp,  Font_11x18, fontcolor, ST7735_COLOR565(0x20,0x20,0x20));
    tileText(&tile, x_start+j,     y_start+height-11, buf_p,  Font_7x10, ST7735_GREEN,  ST7735_COLOR565(0x20,0x20,0x20));
    tileBackground(&tile,x_start,y_start,width,height);
    return ( (xout<<16)&0xFFFF0000 | yout&0x0000FFFF );

}
void DrawWindowWESmall(int x_start, int y_start, int width, int height, char *txt, int fontcolor, char *info)
{
    DrawWindowWE(x_start,y_start,width,height,txt,fontcolor,info);
}

// With no name, x/y are the cached text coordinates for a partial refresh.
uint32_t DrawSensor(int x, int y, int w, int h, char *value, int color, const char *name, int pt)
{
    static const struct { uint8_t font, unit, dy, humidity, platinum, normal; } layout[] = {
        {Font_11x18, Font_7x10,  6, 38, 49, 60},
        {Font_16x26, Font_11x18, 6, 58, 70, 85},
        {Font_32x64, Font_16x26, 35, 125, 145, 175},
        {Font_24x48, Font_16x26, 21, 78, 97, 121}
    };
    int i = h == 30 ? 0 : h == 90 ? (w==320 ? 2 : 3) : 1;
    int font = layout[i].font, unit = layout[i].unit;
    int rh = !pt && value[4] == '%';
    if(i==0 && rh) unit=Font_Percent9;
    int dx = rh ? layout[i].humidity : pt ? layout[i].platinum : layout[i].normal;
    int dy = i==0 && rh ? 3 : layout[i].dy;
    char digits[6];
    if(i==3){
        // Fixed-width fields also erase stale digits when crossing 100 degrees.
        int len=rh?3:pt?4:5;
        int n=strlen(value);
        int pad=n<len?len-n:0;
        memset(digits,' ',pad);
        memcpy(digits+pad,value,len-pad);
        digits[len]=0;
        value=digits;
    }
    int tx = x, ty = y;
    if (name) {
        int width=i==3 ? dx+(rh?16:32) : ranges[font-1].width * (int)strlen(value);
        tx += (w-width)/2;
        ty += i==3 ? 14 : h == 30 ? 1 : i == 2 ? 8 : 8+(h-50)/2;
    }
    if (rh) value[3] = 0;
    // Keep digits intact and use the blank columns around the degree ring.
    int compact=i==3 && !rh;
    if(compact) --dx;
    const char *suffix = rh ? "%" : compact ? "\177" : "`C";
    uint16_t bg = ST7735_COLOR565(0x20,0x20,0x20), grey = ST7735_COLOR565(0x90,0x90,0x90);
    if (!name) {
        ST7735_WriteString(tx,ty,value,font,color,bg);
        ST7735_WriteString(tx+dx,ty+dy,suffix,unit,grey,bg);
        if(compact) ST7735_WriteString(tx+dx+12,ty+dy,"C",unit,grey,bg);
    } else {
        char label[46];
        int len = strlen(name), left = (w-7*len)/2;
        if (len > w/7) {
            len = w/7-1;
            left = 3;
        }
        memcpy(label,name,len);
        label[len] = 0;
        ST7735_DrawRectangle(x,y,w,h,ST7735_COLOR565(0x60,0x60,0x60));
        LcdTile tile = {0};
        tileText(&tile,tx,ty,value,font,color,bg);
        tileText(&tile,tx+dx,ty+dy,suffix,unit,grey,bg);
        if(compact) tileText(&tile,tx+dx+12,ty+dy,"C",unit,grey,bg);
        tileText(&tile,x+left,y+h-(h==30 ? 11 : 13),label,Font_7x10,ST7735_GREEN,bg);
        tileBackground(&tile,x,y,w,h);
    }
    return ((uint32_t)tx << 16) | (uint16_t)ty;
}

// ADC and impulse values arrive separated from their unit by one space.
void DrawMeasurement(int x,int y,int h,char *text)
{
    char *unit=strchr(text,' ');
    if(!unit) return;
    *unit++=0;
    int len=strlen(text);
    if(h!=90){
        int font=h==30?Font_11x18:Font_16x26;
        int unitFont=h==30?Font_7x10:Font_11x18;
        int width=len*ranges[font-1].width;
        int suffix=strlen(unit)*ranges[unitFont-1].width;
        if(width+suffix+4>151){
            unitFont=Font_7x10;
            suffix=strlen(unit)*7;
            while(font>Font_7x10 && width+suffix+4>151)
                width=len*ranges[(--font)-1].width;
        }
        int left=x+(155-width-suffix-4)/2;
        int top=y+((h==30?20:36)-ranges[font-1].height)/2;
        LcdTile strip={0};
        tileText(&strip,left,top,text,font,ST7735_WHITE,0x2104);
        tileText(&strip,left+width+4,top+ranges[font-1].height-ranges[unitFont-1].height,unit,unitFont,0x663f,0x2104);
        tileBackground(&strip,x,y,155,h==30?20:36);
        return;
    }
    int font=len<=6?Font_24x48:len<=9?Font_16x26:Font_11x18;
    const GlyphRange *face=&ranges[font-1];
    LcdTile tile={0};
    // Keep every decimal place for a 10-digit integer with a long fraction.
    if(len>13){
        char *point=strchr(text,'.');
        if(!point) return;
        char fraction[7];
        memcpy(fraction,point,strlen(point)+1);
        *point=0;
        tileText(&tile,x+(155-11*strlen(fraction))/2,y+29,fraction,font,ST7735_WHITE,0x2104);
    }
    tileText(&tile,x+(155-face->width*strlen(text))/2,
             y+(len>13?7:(54-face->height)/2),text,font,ST7735_WHITE,0x2104);
    tileText(&tile,x+(155-11*strlen(unit))/2,y+54,unit,Font_11x18,0x663f,0x2104);
    tileBackground(&tile,x,y,155,76);
}

// A 155 x 90 tile has room for two lines and a separate caption.
static void largeState(int x,int y,const char *txt,int color,const char *info,int output,int refresh)
{
    const int bg=output?ST7735_BLUE:0x2104;
    int len=strlen(txt);
    if(len>20) len=20;
    int font=len<=6?Font_24x48:len>18?Font_11x18:Font_16x26;
    int fw=ranges[font-1].width,fh=ranges[font-1].height;
    int lines=len>9?2:1,split=len;
    if(lines==2){
        int limit=145/fw;
        split=(len+1)/2;
        for(int i=1;i<len && i<=limit;i++)
            if(txt[i]==' ' && len-i-1<=limit){split=i;break;}
    }
    int top=y+38-lines*fh/2;
    if(!refresh){
        ST7735_DrawRectangle(x,y,155,90,0x632c);
        LcdTile tile={0};
        tile.text[tile.count++]=(LcdBox){x+5,y+9,x+150,y+67};
        char caption[22];
        int n=strlen(info);
        if(n>21) n=21;
        memcpy(caption,info,n);
        caption[n]=0;
        tileText(&tile,x+(155-7*n)/2,y+76,caption,Font_7x10,ST7735_GREEN,0x2104);
        tileBackground(&tile,x,y,155,90);
    }
    // Clear only the margins when the new state has a different length.
    ST7735_FillRectangle(x+5,y+9,145,top-y-9,bg);
    for(int row=0;row<lines;row++){
        int offset=row?split+(txt[split]==' '):0;
        int n=row?len-offset:split;
        char line[14];
        memcpy(line,txt+offset,n);
        line[n]=0;
        int left=(145-fw*n)/2;
        if(left) ST7735_FillRectangle(x+5,top,left,fh,bg);
        ST7735_WriteString(x+5+left,top,line,font,color,bg);
        if(145-left-fw*n) ST7735_FillRectangle(x+5+left+fw*n,top,145-left-fw*n,fh,bg);
        top+=fh;
    }
    ST7735_FillRectangle(x+5,top,145,y+67-top,bg);
}

static void drawState(int x,int y,int w,int h,const char *txt,int color,const char *info,int output,int refresh)
{
    if(h==90 && w==155){
        largeState(x,y,txt,color,info,output,refresh);
        return;
    }
    int bg=output?ST7735_BLUE:0x2104;
    int font=h==30?Font_11x18:Font_16x26;
    int n=strlen(txt);
    while(font>Font_7x10 && n*ranges[font-1].width>w-10) --font;
    int fw=n*ranges[font-1].width,fh=ranges[font-1].height;
    int left=(w-fw)/2,band=h==30?18:30,top=y+(h==30?1:3);
    if(!refresh){
        LcdTile tile={0};
        ST7735_DrawRectangle(x,y,w,h,0x632c);
        tile.text[tile.count++]=(LcdBox){x+5,top,x+w-5,top+band};
        char label[46];
        int len=strlen(info);
        if(len>(w-2)/7) len=(w-2)/7;
        memcpy(label,info,len);
        label[len]=0;
        tileText(&tile,x+(w-7*len)/2,y+h-(h==30?11:output?14:15),label,Font_7x10,ST7735_GREEN,0x2104);
        tileBackground(&tile,x,y,w,h);
    }
    int margin=(band-fh)/2;
    if(margin){
        ST7735_FillRectangle(x+5,top,w-10,margin,bg);
        ST7735_FillRectangle(x+5,top+margin+fh,w-10,margin,bg);
    }
    if(left>5) ST7735_FillRectangle(x+5,top+margin,left-5,fh,bg);
    ST7735_WriteString(x+left,top+margin,txt,font,color,bg);
    if(w-left-fw>5) ST7735_FillRectangle(x+left+fw,top+margin,w-left-fw-5,fh,bg);
}

void DrawWindowPK(int x,int y,int w,int h,const char *txt,int color,const char *info,int refresh)
{
    drawState(x,y,w,h,txt,color,info,1,refresh);
}

void DrawWindowWE(int x,int y,int w,int h,char *txt,int color,char *info)
{
    drawState(x,y,w,h,txt,color,info,0,0);
}

#include "ui_version.h"
void DrawImageStart()
{
	ST7735_DrawRectangle(0,   0,   ST7735_WIDTH,   ST7735_HEIGHT,   ST7735_COLOR565(0x60,0x60,0x60));
    ST7735_FillRectangle(0+1, 0+1, ST7735_WIDTH-2, ST7735_HEIGHT-2, ST7735_COLOR565(0x20,0x20,0x20));

    ST7735_WriteString(72, 10, "STM-Project",   Font_16x26, ST7735_MAGENTA, ST7735_COLOR565(0x20,0x20,0x20));
    ST7735_WriteString((ST7735_WIDTH - 11 * (sizeof("Sandwitch v" HTTP_UI_VERSION) - 1)) / 2, 50, "Sandwitch v" HTTP_UI_VERSION,   Font_11x18, ST7735_WHITE, ST7735_COLOR565(0x20,0x20,0x20));

    // Display test image 128x128 pixel by pixel
  /*  for(int x = 96; x < 96+240-1; x++) {
        for(int y = 99; y < 99+90-1; y++) {
           // uint16_t color565 = test_img_128x128[y-99][x-96];
        	uint16_t color565 = test_img_240x90[(y-99)*240+(x-96)];
            // fix endiness
            //color565 = ((color565 & 0xFF00) >> 8) | ((color565 & 0xFF) << 8);
            ST7735_DrawPixel(x, y, color565);
        }
    }*/
}

void DrawInfo(char *txt)
{
	ST7735_DrawRectangle(0,   0,   ST7735_WIDTH,   90,   ST7735_COLOR565(0x60,0x60,0x60));
    ST7735_FillRectangle(0+1, 0+1, ST7735_WIDTH-2, 90-2, ST7735_COLOR565(0x20,0x20,0x20));

    ST7735_WriteString(34, 5, txt,   Font_11x18, ST7735_YELLOW, ST7735_COLOR565(0x20,0x20,0x20));

}

void DrawInfoE(char *txt)
{
	ST7735_DrawRectangle(0,   0,   ST7735_WIDTH,   90,   ST7735_COLOR565(0x60,0x60,0x60));
    ST7735_FillRectangle(0+1, 0+1, ST7735_WIDTH-2, 90-2, ST7735_COLOR565(0x20,0x20,0x20));

    ST7735_WriteString(34, 5, txt,   Font_11x18, ST7735_YELLOW, ST7735_COLOR565(0x20,0x20,0x20));

}

// Startup log lines never wrap across the right frame.
static void lcd_log_line(const char *text, uint16_t color)
{
    const uint16_t bg=ST7735_COLOR565(0x20,0x20,0x20);
    uint16_t x=3;
    const GlyphRange *face=&ranges[Font_11x18-1];
    ST7735_FillRectangle(1,YlcdWpis,ST7735_WIDTH-2,face->height,bg);
    ST7735_Select();
    while(*text && x<ST7735_WIDTH-3) {
        unsigned width=ST7735_WIDTH-3-x;
        if(width>face->width) width=face->width;
        ST7735_WriteCharClipped(x,YlcdWpis,*text++,face,color,bg,width);
        x+=face->width;
    }
    ST7735_Unselect();
}

void lcd_factory_reset(void)
{
    ST7735_WriteString((ST7735_WIDTH-15*16)/2, 90, "Reset fabryczny",
                       Font_16x26, ST7735_RED, ST7735_COLOR565(0x20,0x20,0x20));
}

void lcd_ethernet_init(void)
{
	if(YlcdWpis==41)
	{
		EraseImageStart();
        YlcdWpis=81;

		if((ETHADDRESS[0]==enc28j60Read(MAADR5))&&\
		   (ETHADDRESS[1]==enc28j60Read(MAADR4))&&\
		   (ETHADDRESS[2]==enc28j60Read(MAADR3))&&\
		   (ETHADDRESS[3]==enc28j60Read(MAADR2))&&\
		   (ETHADDRESS[4]==enc28j60Read(MAADR1))&&\
		   (ETHADDRESS[5]==enc28j60Read(MAADR0))  )
		{
			 sprintf(buf_p,"LAN: %s",Const.s_Lan[1].ip);
			 lcd_log_line(buf_p, ST7735_COLOR565(0xAA,0xAA,0xAA));
			 YlcdWpis+=20;
			   sprintf(buf_p,"LAN: port %s",Const.s_Lan[1].port);
			   lcd_log_line(buf_p, ST7735_COLOR565(0xAA,0xAA,0xAA));
			   YlcdWpis+=20;
		}
		else
		{
			lcd_log_line("LAN: ERROR", ST7735_RED);
		    YlcdWpis+=20;
		}
	}
}

void lcd_tft(char *txt, int color)
{
    lcd_ethernet_init();
    if(YlcdWpis+18 > ST7735_HEIGHT) {
        EraseImageStart();
        YlcdWpis=81;
    }
	lcd_log_line(txt, color);
	YlcdWpis+=20;
}

void EraseImageStart()
{
    // Keep the title and version above the log area.
    ST7735_FillRectangle(1, 81, ST7735_WIDTH-2, ST7735_HEIGHT-82, ST7735_COLOR565(0x20,0x20,0x20));
}

void ST7735_FillScreen(uint16_t color) {
    ST7735_FillRectangle(0, 0, ST7735_WIDTH, ST7735_HEIGHT, color);
}

void ST7735_DrawImage(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t* data) {
    if((x >= ST7735_WIDTH) || (y >= ST7735_HEIGHT)) return;
    if((x + w - 1) >= ST7735_WIDTH) return;
    if((y + h - 1) >= ST7735_HEIGHT) return;

    ST7735_Select();
    ST7735_SetAddressWindow(x, y, x+w-1, y+h-1);
    ST7735_WriteData((uint8_t*)data, sizeof(uint16_t)*w*h);
    ST7735_Unselect();
}

void ST7735_InvertColors(bool invert) {
    ST7735_Select();
    ST7735_WriteCommand(invert ? ST7735_INVON : ST7735_INVOFF);
    ST7735_Unselect();
}


