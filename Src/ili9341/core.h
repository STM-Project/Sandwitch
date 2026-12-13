/*
 * core.h
 *
 *  Created on: 23.10.2018
 *      Author: Elektronika RM
 */

#ifndef ILI9341_CORE_H_
#define ILI9341_CORE_H_

#include "commands.h"

#define TRANSPARENT_COLOR CYAN

#define LCD_setAddressWindowToWrite(x1,y1,x2,y2) \
    LCD_setAddressWindow(x1, y1, x2, y2); \
    dmaSendCmd(LCD_GRAM)

#define TM_GPIO_SetPinLow(GPIOx, GPIO_Pin)			((GPIOx)->BSRR = (uint32_t)(((uint32_t)GPIO_Pin) << 16))
#define TM_GPIO_SetPinHigh(GPIOx, GPIO_Pin)			((GPIOx)->BSRR = (uint32_t)(GPIO_Pin))

#define TFT_RESET_PIN   GPIO_PIN_9
#define TFT_DC_PIN      GPIO_PIN_8
#define TFT_CS_PIN      GPIO_PIN_1

#define TFT_DC_SET      TM_GPIO_SetPinHigh(GPIOB, TFT_DC_PIN);
#define TFT_DC_RESET    TM_GPIO_SetPinLow(GPIOB, TFT_DC_PIN);

#define TFT_RST_SET     TM_GPIO_SetPinHigh(GPIOB, TFT_RESET_PIN);
#define TFT_RST_RESET   TM_GPIO_SetPinLow(GPIOB, TFT_RESET_PIN);

#define TFT_CS_SET      TM_GPIO_SetPinHigh(GPIOE, TFT_CS_PIN);
#define TFT_CS_RESET    TM_GPIO_SetPinLow(GPIOE, TFT_CS_PIN);



#define BLACK           0x0000      /*   0,   0,   0 */
#define NAVY            0x000F      /*   0,   0, 128 */
#define DGREEN          0x03E0      /*   0, 128,   0 */
#define DCYAN           0x03EF      /*   0, 128, 128 */
#define MAROON          0x7800      /* 128,   0,   0 */
#define PURPLE          0x780F      /* 128,   0, 128 */
#define OLIVE           0x7BE0      /* 128, 128,   0 */
#define LGRAY           0xC618      /* 192, 192, 192 */
#define DGRAY           0x7BEF      /* 128, 128, 128 */
#define BLUE            0x001F      /*   0,   0, 255 */
#define GREEN           0x07E0      /*   0, 255,   0 */
#define CYAN            0x07FF      /*   0, 255, 255 */
#define RED             0xF800      /* 255,   0,   0 */
#define MAGENTA         0xF81F      /* 255,   0, 255 */
#define YELLOW          0xFFE0      /* 255, 255,   0 */
#define WHITE           0xFFFF      /* 255, 255, 255 */
#define ORANGE          0xFD20      /* 255, 165,   0 */
#define GREENYELLOW     0xAFE5      /* 173, 255,  47 */
#define BROWN                 0XBC40 //
#define BRRED                 0XFC07 //



















#endif /* ILI9341_CORE_H_ */
