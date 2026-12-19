/*
 * we.h
 *
 *  Created on: 18 maj 2017
 *      Author: VA
 */

#ifndef WE_H_
#define WE_H_

// Upper bit of Var.wsk_we, independent from the two input state bits.
#define EOL_ADC_INVALID 0x80u

#define TM_GPIO_GetInputPinValue(GPIOx, GPIO_Pin)	(((GPIOx)->IDR & (GPIO_Pin)) == 0 ? 0 : 1)

#endif /* WE_H_ */
