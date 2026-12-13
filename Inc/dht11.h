/*
 * dht11.h
 *
 *  Created on: 12 sie 2017
 *      Author: Elektronika RM
 */

#ifndef DHT11_H_
#define DHT11_H_

#define TM_GPIO_SetPinLow(GPIOx, GPIO_Pin)			((GPIOx)->BSRR = (uint32_t)(((uint32_t)GPIO_Pin) << 16))
#define TM_GPIO_SetPinHigh(GPIOx, GPIO_Pin)			((GPIOx)->BSRR = (uint32_t)(GPIO_Pin))
#define TM_GPIO_GetInputPinValue(GPIOx, GPIO_Pin)	(((GPIOx)->IDR & (GPIO_Pin)) == 0 ? 0 : 1)
TIM_HandleTypeDef htim6;

uint8_t data[6];

int DHT11_read(uint8_t *temparature, uint8_t *humidity, GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin);

#endif /* DHT11_H_ */
