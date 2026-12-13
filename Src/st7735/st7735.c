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






uint8_t SPI_Transmit(uint8_t data)
{
	unsigned char ttt,i,j;
    ttt=0;

	        for(i=0;i<8;i++)
			{
		       if((data&0x80)==0x80)  TM_GPIO_SetPinHigh(GPIOB, GPIO_PIN_4);    //SDI
		       else TM_GPIO_SetPinLow(GPIOB, GPIO_PIN_4);    //SDI

			   data = data << 1;

			   TM_GPIO_SetPinHigh(GPIOB, GPIO_PIN_6);    //SCK

			  // ttt = ttt << 1;


			   TM_GPIO_SetPinLow(GPIOB, GPIO_PIN_6);    //SCK


			}

	        return ttt;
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

static void ST7735_WriteChar(uint16_t x, uint16_t y, char ch, int nr_font, uint16_t color, uint16_t bgcolor) {
    uint32_t i, b, j;

   //ST7735_SetAddressWindow(x, y, x+font.width-1, y+font.height-1);

    if(nr_font==1)
    {
       font.data=Font7x10;
       font.width=7;
       font.height=10;
    }
    else   if(nr_font==2)
    {
       font.data=Font11x18;
       font.width=11;
       font.height=18;
    }
    else   if(nr_font==3)
    {
       font.data=Font16x26;
       font.width=16;
       font.height=26;
    }
    else   if(nr_font==4)
    {
       font.data=Font32x64;
       font.width=32;
       font.height=64;
    }
   /* else   if(nr_font==6)
    {
       font.data=Font24x48;
       font.width=24;
       font.height=48;
    }*/
    /*else   if(nr_font==7)
    {
       font.data=Font8x16;
       font.width=8;
       font.height=16;
    }*/


    if((nr_font==4)||(nr_font==5))
    {
    	uint8_t data1[10];  uint32_t znk;

        for(i = 0; i < font.height; i++) {


         if(nr_font==4){
        	data1[0] = Font32x64[(ch - 32) * (font.height*4) + (i*4) + 0];
        	data1[1] = Font32x64[(ch - 32) * (font.height*4) + (i*4) + 1];
        	data1[2] = Font32x64[(ch - 32) * (font.height*4) + (i*4) + 2];
        	data1[3] = Font32x64[(ch - 32) * (font.height*4) + (i*4) + 3];
         }

        	znk= (data1[0]<<24)&0xFF000000 | (data1[1]<<16)&0x00FF0000 | (data1[2]<<8)&0x0000FF00 | (data1[3]<<0)&0x000000FF;

          ST7735_SetAddressWindow(x, y+i, x+font.width-1, y+font.height-1);
          for(j = 0; j < font.width; j++) {
              if((znk << j) & 0x80000000)  {
                  uint8_t data[] = { color >> 8, color & 0xFF };
                  ST7735_WriteData(data, sizeof(data));
              } else {
                  uint8_t data[] = { bgcolor >> 8, bgcolor & 0xFF };
                  ST7735_WriteData(data, sizeof(data));
              }
          }
        }
    }
   /* else     if(nr_font==6)
    {
    	uint8_t data1[10];  uint32_t znk;

        for(i = 0; i < font.height; i++) {

         	data1[0] = Font24x48[(ch - 32) * (font.height*3) + (i*3) + 0];
         	data1[1] = Font24x48[(ch - 32) * (font.height*3) + (i*3) + 1];
         	data1[2] = Font24x48[(ch - 32) * (font.height*3) + (i*3) + 2];


        	znk= (data1[0]<<24)&0xFF000000 | (data1[1]<<16)&0x00FF0000 | (data1[2]<<8)&0x0000FF00 | (data1[3]<<0)&0x000000FF;

          ST7735_SetAddressWindow(x, y+i, x+font.width-1, y+font.height-1);
          for(j = 0; j < font.width; j++) {
              if((znk << j) & 0x80000000)  {
                  uint8_t data[] = { color >> 8, color & 0xFF };
                  ST7735_WriteData(data, sizeof(data));
              } else {
                  uint8_t data[] = { bgcolor >> 8, bgcolor & 0xFF };
                  ST7735_WriteData(data, sizeof(data));
              }
          }
        }
    }*/
    /*else     if(nr_font==7)
    {
    	uint8_t data1[10];  uint32_t znk;

        for(i = 0; i < font.height; i++) {

         	data1[0] = Font8x16[(ch - 32) * (font.height*1) + (i*1) + 0];

        	znk= data1[0];

          ST7735_SetAddressWindow(x, y+i, x+font.width-1, y+font.height-1);
          for(j = 0; j < font.width; j++) {
              if((znk << j) & 0x80)  {
                  uint8_t data[] = { color >> 8, color & 0xFF };
                  ST7735_WriteData(data, sizeof(data));
              } else {
                  uint8_t data[] = { bgcolor >> 8, bgcolor & 0xFF };
                  ST7735_WriteData(data, sizeof(data));
              }
          }
        }
    }*/
    else
    {
      for(i = 0; i < font.height; i++) {
        b = font.data[(ch - 32) * font.height + i];

        ST7735_SetAddressWindow(x, y+i, x+font.width-1, y+font.height-1);
        for(j = 0; j < font.width; j++) {
            if((b << j) & 0x8000)  {
                uint8_t data[] = { color >> 8, color & 0xFF };
                ST7735_WriteData(data, sizeof(data));
            } else {
                uint8_t data[] = { bgcolor >> 8, bgcolor & 0xFF };
                ST7735_WriteData(data, sizeof(data));
            }
        }
      }
    }
}

/*
Simpler (and probably slower) implementation:

static void ST7735_WriteChar(uint16_t x, uint16_t y, char ch, FontDef font, uint16_t color) {
    uint32_t i, b, j;

    for(i = 0; i < font.height; i++) {
        b = font.data[(ch - 32) * font.height + i];
        for(j = 0; j < font.width; j++) {
            if((b << j) & 0x8000)  {
                ST7735_DrawPixel(x + j, y + i, color);
            } 
        }
    }
}
*/

void ST7735_WriteString(uint16_t x, uint16_t y, const char* str, int nr_font, uint16_t color, uint16_t bgcolor) {
    ST7735_Select();

  if(nr_font==1)
  {
     font.data=Font7x10;
     font.width=7;
     font.height=10;
  }
  else   if(nr_font==2)
  {
     font.data=Font11x18;
     font.width=11;
     font.height=18;
  }
  else   if(nr_font==3)
  {
     font.data=Font16x26;
     font.width=16;
     font.height=26;
  }
  else   if(nr_font==4)
  {
     font.data=Font32x64;
     font.width=32;
     font.height=64;
  }
 /* else   if(nr_font==6)
  {
     font.data=Font24x48;
     font.width=24;
     font.height=48;
  }*/
 /* else   if(nr_font==7)
  {
     font.data=Font8x16;
     font.width=8;
     font.height=16;
  }*/


    while(*str) {
        if(x + font.width >= ST7735_WIDTH) {
            x = 0;
            y += font.height;
            if(y + font.height >= ST7735_HEIGHT) {  dbg3(".");
                break;
            }

            if(*str == ' ') {
                // skip spaces in the beginning of the new line
                str++;
                continue;
            }
        }

        ST7735_WriteChar(x, y, *str, nr_font, color, bgcolor);
        x += font.width;
       // if(*str=='.') x=x-2;
        str++;
           //  if(*str=='.') x=x-2;
       // else if(*str=='%') x=x+4;
    }

    ST7735_Unselect();
}

void ST7735_DrawRectangle(uint16_t xx, uint16_t yy, uint16_t w, uint16_t h, uint16_t color) {

    for(int x = xx; x < xx+w; x++) {
        ST7735_DrawPixel(x, yy, color);
        ST7735_DrawPixel(x, yy+h-1, color);
    }

    for(int y = yy; y < yy+h; y++) {
        ST7735_DrawPixel(xx, y, color);
        ST7735_DrawPixel(xx+w-1, y, color);
    }

}

void ST7735_FillRectangle(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color) {
    // clipping
    if((x >= ST7735_WIDTH) || (y >= ST7735_HEIGHT)) return;
    if((x + w - 1) >= ST7735_WIDTH) w = ST7735_WIDTH - x;
    if((y + h - 1) >= ST7735_HEIGHT) h = ST7735_HEIGHT - y;

    ST7735_Select();
    ST7735_SetAddressWindow(x, y, x+w-1, y+h-1);

    uint8_t data[] = { color >> 8, color & 0xFF };
    HAL_GPIO_WritePin(ST7735_DC_GPIO_Port, ST7735_DC_Pin, GPIO_PIN_SET);
    for(y = h; y > 0; y--) {
        for(x = w; x > 0; x--) {
            SPI_Transmit(data[0]);
            SPI_Transmit(data[1]);
        }
    }

    ST7735_Unselect();
}


uint32_t DrawWindowTempBig(int x_start, int y_start, int width, int height, char *temp, int fontcolor, char *info)
{
	uint32_t xout,yout;
	char buf_p[82];  int i,j,len;  len=strlen(info);  if(len>(width/7)) len=width/7;
	for(i=0;i<len;i++) buf_p[i]=info[i];  buf_p[i]=0;
	if(7*strlen(info)>width){ buf_p[width/7-1]=0; j=3; }
	else   j= (width-7*len)/2;
	ST7735_DrawRectangle(x_start,   y_start,   width,   height,   ST7735_COLOR565(0x60,0x60,0x60));
    ST7735_FillRectangle(x_start+1, y_start+1, width-2, height-2, ST7735_COLOR565(0x20,0x20,0x20));
    xout= x_start+(width-32*strlen(temp))/2;
    yout= y_start+8;

    if(temp[4]=='%') temp[3]=0;
    ST7735_WriteString(xout    , yout,        temp,  Font_32x64, fontcolor, ST7735_COLOR565(0x20,0x20,0x20));

    if(temp[4]=='%'){    buf_p[80]='%';buf_p[81]=0; ST7735_WriteString(xout+125, yout+35, &buf_p[80],   Font_16x26, ST7735_COLOR565(0x90,0x90,0x90), ST7735_COLOR565(0x20,0x20,0x20));  }
    else                                            ST7735_WriteString(xout+175, yout+35, "`C",   Font_16x26, ST7735_COLOR565(0x90,0x90,0x90), ST7735_COLOR565(0x20,0x20,0x20));

    ST7735_WriteString(x_start+j,     y_start+height-13, buf_p,  Font_7x10, ST7735_GREEN,  ST7735_COLOR565(0x20,0x20,0x20));
    return ( (xout<<16)&0xFFFF0000 | yout&0x0000FFFF );
}

uint32_t DrawWindowTempBigPt(int x_start, int y_start, int width, int height, char *temp, int fontcolor, char *info)
{
	uint32_t xout,yout;
	char buf_p[80];  int i,j,len;  len=strlen(info);  if(len>(width/7)) len=width/7;
	for(i=0;i<len;i++) buf_p[i]=info[i];  buf_p[i]=0;
	if(7*strlen(info)>width){ buf_p[width/7-1]=0; j=3; }
	else   j= (width-7*len)/2;
	ST7735_DrawRectangle(x_start,   y_start,   width,   height,   ST7735_COLOR565(0x60,0x60,0x60));
    ST7735_FillRectangle(x_start+1, y_start+1, width-2, height-2, ST7735_COLOR565(0x20,0x20,0x20));
    xout= x_start+(width-32*strlen(temp))/2;
    yout= y_start+8;

    ST7735_WriteString(xout    , yout,        temp,  Font_32x64, fontcolor, ST7735_COLOR565(0x20,0x20,0x20));
    ST7735_WriteString(xout+145, yout+35, "`C",   Font_16x26, ST7735_COLOR565(0x90,0x90,0x90), ST7735_COLOR565(0x20,0x20,0x20));

    ST7735_WriteString(x_start+j,     y_start+height-13, buf_p,  Font_7x10, ST7735_GREEN,  ST7735_COLOR565(0x20,0x20,0x20));
    return ( (xout<<16)&0xFFFF0000 | yout&0x0000FFFF );
}

uint32_t DrawWindowTempSmall(int x_start, int y_start, int width, int height, char *temp, int fontcolor, char *info)
{
	uint32_t xout,yout;
	char buf_p[82];  int i,j,len;  len=strlen(info);  if(len>(width/7)) len=width/7;
	for(i=0;i<len;i++) buf_p[i]=info[i];  buf_p[i]=0;
	if(7*strlen(info)>width){ buf_p[width/7-1]=0; j=3; }
	else   j= (width-7*len)/2;
	ST7735_DrawRectangle(x_start,   y_start,   width,   height,   ST7735_COLOR565(0x60,0x60,0x60));
    ST7735_FillRectangle(x_start+1, y_start+1, width-2, height-2, ST7735_COLOR565(0x20,0x20,0x20));
    xout= x_start+(width-11*strlen(temp))/2;
    yout= y_start+1;

    if(temp[4]=='%') temp[3]=0;
    ST7735_WriteString(xout    , yout,        temp,  Font_11x18, fontcolor, ST7735_COLOR565(0x20,0x20,0x20));

    if(temp[4]=='%'){    buf_p[80]='%';buf_p[81]=0; ST7735_WriteString(xout+38, yout+6, &buf_p[80],   Font_7x10, ST7735_COLOR565(0x90,0x90,0x90), ST7735_COLOR565(0x20,0x20,0x20));  }
    else                                            ST7735_WriteString(xout+60, yout+6, "`C",   Font_7x10, ST7735_COLOR565(0x90,0x90,0x90), ST7735_COLOR565(0x20,0x20,0x20));

    ST7735_WriteString(x_start+j,     y_start+height-11, buf_p,  Font_7x10, ST7735_GREEN,  ST7735_COLOR565(0x20,0x20,0x20));
    return ( (xout<<16)&0xFFFF0000 | yout&0x0000FFFF );

}
uint32_t DrawWindowTempSmallZegar(int x_start, int y_start, int width, int height, char *temp, int fontcolor, char *info)
{
	uint32_t xout,yout;
	char buf_p[82];  int i,j,len;  len=strlen(info);  if(len>(width/7)) len=width/7;
	for(i=0;i<len;i++) buf_p[i]=info[i];  buf_p[i]=0;
	if(7*strlen(info)>width){ buf_p[width/7-1]=0; j=3; }
	else   j= (width-7*len)/2;
	ST7735_DrawRectangle(x_start,   y_start,   width,   height,   ST7735_COLOR565(0x60,0x60,0x60));
    ST7735_FillRectangle(x_start+1, y_start+1, width-2, height-2, ST7735_COLOR565(0x20,0x20,0x20));
    xout= x_start+(width-11*strlen(temp))/2;
    yout= y_start+1;
    ST7735_WriteString(xout    , yout,        temp,  Font_11x18, fontcolor, ST7735_COLOR565(0x20,0x20,0x20));
    ST7735_WriteString(x_start+j,     y_start+height-11, buf_p,  Font_7x10, ST7735_GREEN,  ST7735_COLOR565(0x20,0x20,0x20));
    return ( (xout<<16)&0xFFFF0000 | yout&0x0000FFFF );

}
uint32_t DrawWindowTempSmallPt(int x_start, int y_start, int width, int height, char *temp, int fontcolor, char *info)
{
	uint32_t xout,yout;
	char buf_p[80];  int i,j,len;  len=strlen(info);  if(len>(width/7)) len=width/7;
	for(i=0;i<len;i++) buf_p[i]=info[i];  buf_p[i]=0;
	if(7*strlen(info)>width){ buf_p[width/7-1]=0; j=3; }
	else   j= (width-7*len)/2;
	ST7735_DrawRectangle(x_start,   y_start,   width,   height,   ST7735_COLOR565(0x60,0x60,0x60));
    ST7735_FillRectangle(x_start+1, y_start+1, width-2, height-2, ST7735_COLOR565(0x20,0x20,0x20));
    xout= x_start+(width-11*strlen(temp))/2;
    yout= y_start+1;

    ST7735_WriteString(xout    , yout,        temp,  Font_11x18, fontcolor, ST7735_COLOR565(0x20,0x20,0x20));
    ST7735_WriteString(xout+49, yout+6, "`C",   Font_7x10, ST7735_COLOR565(0x90,0x90,0x90), ST7735_COLOR565(0x20,0x20,0x20));

    ST7735_WriteString(x_start+j,     y_start+height-11, buf_p,  Font_7x10, ST7735_GREEN,  ST7735_COLOR565(0x20,0x20,0x20));
    return ( (xout<<16)&0xFFFF0000 | yout&0x0000FFFF );

}
void DrawWindowPKSmall(int x_start, int y_start, int width, int height, char *txt, int fontcolor, char *info)
{
	char buf_p[80];  int i,j,len;  len=strlen(info); if(len>(width/7)) len=width/7;
	for(i=0;i<len;i++) buf_p[i]=info[i];  buf_p[i]=0;
	if(7*strlen(info)>width){ buf_p[width/7-1]=0; j=3; }
	else   j= (width-7*len)/2;
	    char buf_p1[80];  int j1,len1;  len1=strlen(txt); if(len1>(width-2*5)/11) len1=(width-2*5)/11;
		for(i=0;i<len1;i++) buf_p1[i]=txt[i];  buf_p1[i]=0;
		if(11*strlen(txt)>width-2*5){ buf_p1[(width-2*5)/11-1]=0; j1=2+3; }
		else   j1= (width-2*5-11*len1)/2;
    ST7735_DrawRectangle(x_start,   y_start,   width,   height,   ST7735_COLOR565(0x60,0x60,0x60));
    ST7735_FillRectangle(x_start+1, y_start+1, width-2, height-2, ST7735_COLOR565(0x20,0x20,0x20));
    ST7735_FillRectangle(x_start+5, y_start+2, width-2*5, height/2+2, ST7735_BLUE);
    ST7735_WriteString(x_start+j1 ,   y_start+2,        buf_p1,             Font_11x18, fontcolor, ST7735_BLUE);
    ST7735_WriteString(x_start+j,   y_start+height-11, buf_p, Font_7x10, ST7735_GREEN,  ST7735_COLOR565(0x20,0x20,0x20));
}
void DrawWindowWESmall(int x_start, int y_start, int width, int height, char *txt, int fontcolor, char *info)
{
	char buf_p[80];  int i,j,len;  len=strlen(info);   if(len>(width/7)) len=width/7;
	for(i=0;i<len;i++) buf_p[i]=info[i];  buf_p[i]=0;
	if(7*strlen(info)>width){ buf_p[width/7-1]=0; j=3; }
	else   j= (width-7*len)/2;
      char buf_p1[80];  int j1,len1;  len1=strlen(txt); if(len1>(width-2*5)/11) len1=(width-2*5)/11;
	  for(i=0;i<len1;i++) buf_p1[i]=txt[i];  buf_p1[i]=0;
	  if(11*strlen(txt)>width-2*5){ buf_p1[(width-2*5)/11-1]=0; j1=2+3; }
	  else   j1= (width-2*5-11*len1)/2;
    ST7735_DrawRectangle(x_start,   y_start,   width,   height,   ST7735_COLOR565(0x60,0x60,0x60));
    ST7735_FillRectangle(x_start+1, y_start+1, width-2, height-2, ST7735_COLOR565(0x20,0x20,0x20));
    ST7735_WriteString(x_start+j1 ,   y_start+1,        buf_p1,             Font_11x18, fontcolor, ST7735_COLOR565(0x20,0x20,0x20));
    ST7735_WriteString(x_start+j,   y_start+height-11, buf_p, Font_7x10, ST7735_GREEN,  ST7735_COLOR565(0x20,0x20,0x20));
}



uint32_t DrawWindowTemp(int x_start, int y_start, int width, int height, char *temp, int fontcolor, char *info)
{
	uint32_t xout,yout;
	char buf_p[82];  int i,j,len;  len=strlen(info);  if(len>(width/7)) len=width/7;
	for(i=0;i<len;i++) buf_p[i]=info[i];  buf_p[i]=0;
	if(7*strlen(info)>width){ buf_p[width/7-1]=0; j=3; }
	else   j= (width-7*len)/2;
	ST7735_DrawRectangle(x_start,   y_start,   width,   height,   ST7735_COLOR565(0x60,0x60,0x60));
    ST7735_FillRectangle(x_start+1, y_start+1, width-2, height-2, ST7735_COLOR565(0x20,0x20,0x20));
     xout= x_start+(width-16*strlen(temp))/2;
     yout= y_start+8;

    if(temp[4]=='%') temp[3]=0;
    ST7735_WriteString(xout    , yout,        temp,  Font_16x26, fontcolor, ST7735_COLOR565(0x20,0x20,0x20));

    if(temp[4]=='%'){    buf_p[80]='%';buf_p[81]=0; ST7735_WriteString(xout+58, yout+6, &buf_p[80],   Font_11x18, ST7735_COLOR565(0x90,0x90,0x90), ST7735_COLOR565(0x20,0x20,0x20));  }
    else                                            ST7735_WriteString(xout+85, yout+6, "`C",   Font_11x18, ST7735_COLOR565(0x90,0x90,0x90), ST7735_COLOR565(0x20,0x20,0x20));

    ST7735_WriteString(x_start+j,     y_start+height-13, buf_p,  Font_7x10, ST7735_GREEN,  ST7735_COLOR565(0x20,0x20,0x20));
    return ( (xout<<16)&0xFFFF0000 | yout&0x0000FFFF );
}

uint32_t DrawWindowTempPt(int x_start, int y_start, int width, int height, char *temp, int fontcolor, char *info)
{
	uint32_t xout,yout;
	char buf_p[82];  int i,j,len;  len=strlen(info);  if(len>(width/7)) len=width/7;
	for(i=0;i<len;i++) buf_p[i]=info[i];  buf_p[i]=0;
	if(7*strlen(info)>width){ buf_p[width/7-1]=0; j=3; }
	else   j= (width-7*len)/2;
	ST7735_DrawRectangle(x_start,   y_start,   width,   height,   ST7735_COLOR565(0x60,0x60,0x60));
    ST7735_FillRectangle(x_start+1, y_start+1, width-2, height-2, ST7735_COLOR565(0x20,0x20,0x20));
     xout= x_start+(width-16*strlen(temp))/2;
     yout= y_start+8;

    ST7735_WriteString(xout    , yout,        temp,  Font_16x26, fontcolor, ST7735_COLOR565(0x20,0x20,0x20));
    ST7735_WriteString(xout+70, yout+6, "`C",   Font_11x18, ST7735_COLOR565(0x90,0x90,0x90), ST7735_COLOR565(0x20,0x20,0x20));

    ST7735_WriteString(x_start+j,     y_start+height-13, buf_p,  Font_7x10, ST7735_GREEN,  ST7735_COLOR565(0x20,0x20,0x20));
    return ( (xout<<16)&0xFFFF0000 | yout&0x0000FFFF );
}

void DrawWindowPK(int x_start, int y_start, int width, int height, char *txt, int fontcolor, char *info)
{
	uint32_t xout,yout;
	char buf_p[80];  int i,j,len;  len=strlen(info); if(len>(width/7)) len=width/7;
	for(i=0;i<len;i++) buf_p[i]=info[i];  buf_p[i]=0;
	if(7*strlen(info)>width){ buf_p[width/7-1]=0; j=3; }
	else   j= (width-7*len)/2;
	    char buf_p1[80];  int j1,len1;  len1=strlen(txt); if(len1>(width-2*5)/11) len1=(width-2*5)/11;
		for(i=0;i<len1;i++) buf_p1[i]=txt[i];  buf_p1[i]=0;
		if(11*strlen(txt)>width-2*5){ buf_p1[(width-2*5)/11-1]=0; j1=2+3; }
		else   j1= (width-2*5-11*len1)/2;
	ST7735_DrawRectangle(x_start,   y_start,   width,   height,   ST7735_COLOR565(0x60,0x60,0x60));
    ST7735_FillRectangle(x_start+1, y_start+1, width-2, height-2, ST7735_COLOR565(0x20,0x20,0x20));
    ST7735_FillRectangle(x_start+5, y_start+8, width-2*5, height/2-3, ST7735_BLUE);
    xout= x_start+j1;
    yout= y_start+10;
    ST7735_WriteString(xout ,   yout,   buf_p1,   Font_11x18, fontcolor, ST7735_BLUE);
    ST7735_WriteString(x_start+j,   y_start+height-14, buf_p, Font_7x10, ST7735_GREEN,  ST7735_COLOR565(0x20,0x20,0x20));

}

void DrawWindowWE(int x_start, int y_start, int width, int height, char *txt, int fontcolor1, char *info)
{
	char buf_p[80];  int i,j,len;  len=strlen(info); if(len>(width/7)) len=width/7;
	for(i=0;i<len;i++) buf_p[i]=info[i];  buf_p[i]=0;
	if(7*strlen(info)>width){ buf_p[width/7-1]=0; j=3; }
	else   j= (width-7*len)/2;
	    char buf_p1[80];  int j1,len1;  len1=strlen(txt); if(len1>(width-2*5)/11) len1=(width-2*5)/11;
		for(i=0;i<len1;i++) buf_p1[i]=txt[i];  buf_p1[i]=0;
		if(11*strlen(txt)>width-2*5){ buf_p1[(width-2*5)/11-1]=0; j1=2+3; }
		else   j1= (width-2*5-11*len1)/2;
    ST7735_DrawRectangle(x_start,   y_start,   width,   height,   ST7735_COLOR565(0x60,0x60,0x60));
    ST7735_FillRectangle(x_start+1, y_start+1, width-2, height-2, ST7735_COLOR565(0x20,0x20,0x20));
    ST7735_WriteString(x_start+j1 ,   y_start+9,  buf_p1,   Font_11x18, fontcolor1, ST7735_COLOR565(0x20,0x20,0x20));
    ST7735_WriteString(x_start+j,    y_start+height-15, buf_p, Font_7x10, ST7735_GREEN,  ST7735_COLOR565(0x20,0x20,0x20));
}




void DrawImageStart()
{
	ST7735_DrawRectangle(0,   0,   ST7735_WIDTH,   ST7735_HEIGHT,   ST7735_COLOR565(0x60,0x60,0x60));
    ST7735_FillRectangle(0+1, 0+1, ST7735_WIDTH-2, ST7735_HEIGHT-2, ST7735_COLOR565(0x20,0x20,0x20));

    ST7735_WriteString(72, 10, "STM-Project",   Font_16x26, ST7735_MAGENTA, ST7735_COLOR565(0x20,0x20,0x20));
    ST7735_WriteString(94, 50, "Sandwitch v1",   Font_11x18, ST7735_WHITE, ST7735_COLOR565(0x20,0x20,0x20));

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

void lcd_tft(char *txt, int color)
{
	if(YlcdWpis==41)
	{
		EraseImageStart();

		if((ETHADDRESS[0]==enc28j60Read(MAADR5))&&\
		   (ETHADDRESS[1]==enc28j60Read(MAADR4))&&\
		   (ETHADDRESS[2]==enc28j60Read(MAADR3))&&\
		   (ETHADDRESS[3]==enc28j60Read(MAADR2))&&\
		   (ETHADDRESS[4]==enc28j60Read(MAADR1))&&\
		   (ETHADDRESS[5]==enc28j60Read(MAADR0))  )
		{
			 sprintf(buf_p,"LAN: %s",Const.s_Lan[1].ip);
			 ST7735_WriteString(20, YlcdWpis, buf_p,   Font_11x18, ST7735_COLOR565(0xAA,0xAA,0xAA), ST7735_COLOR565(0x20,0x20,0x20));
			 YlcdWpis+=20;
			   sprintf(buf_p,"LAN: port %s",Const.s_Lan[1].port);
			   ST7735_WriteString(20, YlcdWpis, buf_p,   Font_11x18, ST7735_COLOR565(0xAA,0xAA,0xAA), ST7735_COLOR565(0x20,0x20,0x20));
			   YlcdWpis+=20;
		}
		else
		{
			ST7735_WriteString(20, YlcdWpis, "LAN: ERROR",   Font_11x18, ST7735_RED, ST7735_COLOR565(0x20,0x20,0x20));
		    YlcdWpis+=20;
		}
	}
	ST7735_WriteString(20, YlcdWpis, txt,   Font_11x18, color, ST7735_COLOR565(0x20,0x20,0x20));
	YlcdWpis+=20;
}

void EraseImageStart()
{
    ST7735_WriteString(94, 50, "            ",   Font_11x18, ST7735_WHITE, ST7735_COLOR565(0x20,0x20,0x20));
    ST7735_FillRectangle(96, 99, 128, 128, ST7735_COLOR565(0x20,0x20,0x20));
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


