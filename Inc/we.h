/*
 * we.h
 *
 *  Created on: 18 maj 2017
 *      Author: VA
 */

#ifndef WE_H_
#define WE_H_

#define TM_GPIO_GetInputPinValue(GPIOx, GPIO_Pin)	(((GPIOx)->IDR & (GPIO_Pin)) == 0 ? 0 : 1)

#endif /* WE_H_ */
