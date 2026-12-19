/*
 * irda.h
 *
 *  Created on: 23.08.2018
 *      Author: Elektronika RM
 */

#ifndef IRDA_H_
#define IRDA_H_

#include "stm32f1xx_hal.h"


#define TSOP_GPIO			GPIOB
#define TSOP_GPIO_nr	    GPIO_PIN_2

#define TM_GPIO_SetPinLow(GPIOx, GPIO_Pin)			((GPIOx)->BSRR = (uint32_t)(((uint32_t)GPIO_Pin) << 16))
#define TM_GPIO_SetPinHigh(GPIOx, GPIO_Pin)			((GPIOx)->BSRR = (uint32_t)(GPIO_Pin))
#define TM_GPIO_GetInputPinValue(GPIOx, GPIO_Pin)	(((GPIOx)->IDR & (GPIO_Pin)) == 0 ? 0 : 1)

IWDG_HandleTypeDef hiwdg;
TIM_HandleTypeDef htim6;

#define _Dlug_buf_ir  800
extern unsigned short buf_irda[_Dlug_buf_ir+100];

short RotCzasNext;
unsigned char NrRot, RotDoby;

int wstrz;
int RotacjaOnCzyOFF(void);
void Rotacja(void);
void Redudancja0_po_RST(void);
void rotationReset(void);

RTC_HandleTypeDef hrtc;











#endif /* IRDA_H_ */
