/*
 * agh.h
 *
 *  Created on: 20.08.2018
 *      Author: Elektronika RM
 */

#include "stm32f1xx_hal.h"

#include "modem_uart.h"

#ifndef AGH_H_
#define AGH_H_

#define TM_GPIO_SetPinLow(GPIOx, GPIO_Pin)			((GPIOx)->BSRR = (uint32_t)(((uint32_t)GPIO_Pin) << 16))
#define TM_GPIO_SetPinHigh(GPIOx, GPIO_Pin)			((GPIOx)->BSRR = (uint32_t)(GPIO_Pin))
#define TM_GPIO_GetInputPinValue(GPIOx, GPIO_Pin)	(((GPIOx)->IDR & (GPIO_Pin)) == 0 ? 0 : 1)


#define _Ile_Czujek          23


#define _Ile_Retrans   5
#define _Ile_power     5


#define _KOD_STALY      0x15A3
int KOD_STALY;
#define _Staly(i)   ((KOD_STALY>>(8*i))&0x000000FF)

int alg[_Ile_Retrans], power[_Ile_power];
int tim_retr_lora, tim_retr_lora_end, i_pwr[_Ile_Czujek];


int czujki_timer;

char Lora[_Ile_Czujek];   uint32_t lifeLora[_Size_port];   int start_alarm; uint8_t start_odpytyw[_Ile_Czujek];
int SendLife_p;





#endif /* AGH_H_ */
