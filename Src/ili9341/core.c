/*
 * core.c
 *
 *  Created on: 23.10.2018
 *      Author: Elektronika RM
 */

#include "stm32f1xx_hal.h"
#include "core.h"
#include "commands.h"

uint16_t screen_width  = LCD_PIXEL_WIDTH,
    screen_height = LCD_PIXEL_HEIGHT;

uint16_t textColor   = RED,
    textBgColor = TRANSPARENT_COLOR;

uint8_t textSize = 1;

uint16_t cursorX = 0,
    cursorY = 0;

void dmaSend8(uint8_t *data, uint32_t size)
{
	int i,j;
    char ttt; ttt=0;

    for(j=0;j<size;j++)
    {
    	    for(i=0;i<8;i++)
			{
		       if((data[j]&0x80)==0x80)  TM_GPIO_SetPinHigh(GPIOB, GPIO_PIN_4);    //SDI
		       else TM_GPIO_SetPinLow(GPIOB, GPIO_PIN_4);    //SDI

			   data[j] = data[j] << 1;

			   TM_GPIO_SetPinHigh(GPIOB, GPIO_PIN_6);    //SCK

			   ttt = ttt << 1;

			   TM_GPIO_SetPinLow(GPIOB, GPIO_PIN_6);    //SCK

			}
    }

}
void dmaSend16(uint16_t *data, uint32_t size)
{
	int i,j;
	uint16_t ttt; ttt=0;

    for(j=0;j<size;j++)
    {
    	    for(i=0;i<16;i++)
			{
		       if((data[j]&0x8000)==0x8000)  TM_GPIO_SetPinHigh(GPIOB, GPIO_PIN_4);    //SDI
		       else TM_GPIO_SetPinLow(GPIOB, GPIO_PIN_4);    //SDI

			   data[j] = data[j] << 1;

			   TM_GPIO_SetPinHigh(GPIOB, GPIO_PIN_6);    //SCK

			   ttt = ttt << 1;

			   TM_GPIO_SetPinLow(GPIOB, GPIO_PIN_6);    //SCK

			}
    }

}
void dmaSendCircular16(uint16_t *data, uint32_t size)
{
	int i,j;
	uint16_t ttt; ttt=0;   uint16_t dana;

    for(j=0;j<size;j++)
    {
    	dana=*data;
    	    for(i=0;i<16;i++)
			{
		       if((dana&0x8000)==0x8000)  TM_GPIO_SetPinHigh(GPIOB, GPIO_PIN_4);    //SDI
		       else TM_GPIO_SetPinLow(GPIOB, GPIO_PIN_4);    //SDI

		       dana = dana << 1;

			   TM_GPIO_SetPinHigh(GPIOB, GPIO_PIN_6);    //SCK

			   ttt = ttt << 1;

			   TM_GPIO_SetPinLow(GPIOB, GPIO_PIN_6);    //SCK

			}
    }

}

void dmaSendCmd(uint8_t cmd) {
    TFT_CS_RESET;
    TFT_DC_RESET;
    dmaSend8(&cmd, 1);
    TFT_CS_SET;
}
void dmaSendCmdCont(uint8_t cmd) {
    TFT_DC_RESET;
    dmaSend8(&cmd, 1);
}
void dmaSendDataCont8(uint8_t *data, uint32_t n) {
    TFT_DC_SET;
    dmaSend8(data, n);
}
void dmaSendData16(uint16_t *data, uint32_t n) {
    TFT_CS_RESET;
    TFT_DC_SET;
    dmaSend16(data, n);
    TFT_CS_SET;
}
void dmaSendDataCont16(uint16_t *data, uint32_t n) {
    TFT_DC_SET;
    dmaSend16(data, n);
}
void dmaSendDataCircular16(uint16_t *data, uint32_t n) {
    TFT_DC_SET;
    dmaSendCircular16(data, n);
}
void dmaFill16(uint16_t color, uint32_t n) {
    TFT_CS_RESET;
    dmaSendCmdCont(LCD_GRAM);
    while (n != 0) {
    	//uint16_t ts = (uint16_t) (n > UINT16_MAX ? UINT16_MAX : n);
    	uint32_t ts = n;
        dmaSendDataCircular16(&color, ts);
        n -= ts;
    }
    TFT_CS_SET;
}

void LCD_exitStandby() {
    dmaSendCmd(LCD_SLEEP_OUT);
    HAL_Delay(150);
}

// Keep GRAM hidden only on cold start, until the splash is complete.
void LCD_show(void) {
    dmaSendCmd(LCD_DISPLAY_ON);
}
void LCD_setOrientation(uint8_t o) {
    if (o == ORIENTATION_LANDSCAPE || o == ORIENTATION_LANDSCAPE_MIRROR) {
        screen_height = LCD_PIXEL_WIDTH;
        screen_width  = LCD_PIXEL_HEIGHT;
    } else {
        screen_height = LCD_PIXEL_HEIGHT;
        screen_width  = LCD_PIXEL_WIDTH;
    }
    TFT_CS_RESET;
    dmaSendCmdCont(LCD_MAC);
    dmaSendDataCont8(&o, 1);
    TFT_CS_SET;
}


static void LCD_configure() {


	uint8_t init_commands[] = {
	        // Power control A
	        6, LCD_POWERA, 0x39, 0x2C, 0x00, 0x34, 0x02,
	        // Power control B
	        4, LCD_POWERB, 0x00, 0xC1, 0x30,
	        // Driver timing control A
	        4, LCD_DTCA, 0x85, 0x00, 0x78,
	        // Driver timing control B
	        3, LCD_DTCB, 0x00, 0x00,
	        // Power on sequence control
	        5, LCD_POWER_SEQ, 0x64, 0x03, 0x12, 0x81,
	        // Pump ratio control
	        2, LCD_PRC, 0x20,
	        // Power control 1
	        2, LCD_POWER1, 0x23,
	        // Power control 2
	        2, LCD_POWER2, 0x10,
	        // VCOM control 1
	        3, LCD_VCOM1, 0x3E, 0x28,
	        // VCOM cotnrol 2
	        2, LCD_VCOM2, 0x86,
	        // Memory access control
	        2, LCD_MAC, 0x48,
	        // Pixel format set
	        2, LCD_PIXEL_FORMAT, 0x55,
	        // Frame rate control
	        3, LCD_FRMCTR1, 0x00, 0x18,
	        // Display function control
	        4, LCD_DFC, 0x08, 0x82, 0x27,
	        // 3Gamma function disable
	        2, LCD_3GAMMA_EN, 0x00,
	        // Gamma curve selected
	        2, LCD_GAMMA, 0x01,
	        // Set positive gamma
	        16, LCD_PGAMMA, 0x0F, 0x31, 0x2B, 0x0C, 0x0E, 0x08, 0x4E, 0xF1, 0x37, 0x07, 0x10, 0x03, 0x0E, 0x09, 0x00,
	        16, LCD_NGAMMA, 0x00, 0x0E, 0x14, 0x03, 0x11, 0x07, 0x31, 0xC1, 0x48, 0x08, 0x0F, 0x0C, 0x31, 0x36, 0x0F,
	        0
	};


	uint8_t count;
	uint8_t *address = (uint8_t *) init_commands;

    TFT_CS_RESET;
    while (1) {
        count = *(address++);
        if (count-- == 0) break;
        dmaSendCmdCont(*(address++));
        dmaSendDataCont8(address, count);
        address += count;
    }
    TFT_CS_SET;

    LCD_setOrientation(0);
}


void LCD_reset() {
    TFT_CS_SET;
    TFT_RST_RESET;
    HAL_Delay(20);
    TFT_RST_SET;
    HAL_Delay(150);
}

void LCD_init() {

    LCD_reset();
    LCD_configure();
    LCD_exitStandby();
    HAL_Delay(20);

}

void LCD_setAddressWindow(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2) {
	uint16_t pointData[2];

    TFT_CS_RESET;
    dmaSendCmdCont(LCD_COLUMN_ADDR);
    pointData[0] = x1;
    pointData[1] = x2;
   // LCD_setSpi16();
    dmaSendDataCont16(pointData, 2);
    //LCD_setSpi8();

    dmaSendCmdCont(LCD_PAGE_ADDR);
    pointData[0] = y1;
    pointData[1] = y2;
   // LCD_setSpi16();
    dmaSendDataCont16(pointData, 2);
   // LCD_setSpi8();
    TFT_CS_SET;
}
uint16_t LCD_getWidth() {
    return screen_width;
}

uint16_t LCD_getHeight() {
    return screen_height;
}

void LCD_fillRect(uint16_t x1, uint16_t y1, uint16_t w, uint16_t h, uint16_t color) {
	uint32_t count = w * h;
    LCD_setAddressWindowToWrite(x1, y1, (uint16_t) (x1 + w - 1), (uint16_t) (y1 + h - 1));
   // LCD_setSpi16();
    dmaFill16(color, count);
   // LCD_setSpi8();
}
void LCD_fillScreen(uint16_t color) {
    LCD_fillRect(0, 0, LCD_getWidth(), LCD_getHeight(), color);
}

void LCD_setTextBgColor(uint16_t color) {
    textBgColor = color;
}
void LCD_setTextSize(uint8_t size) {
    textSize = size;
}
void LCD_setCursor(uint16_t x, uint16_t y) {
    cursorX = x;
    cursorY = y;
}
