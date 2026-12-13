/*
 * gpio.h
 *
 *  Created on: 5 maj 2017
 *      Author: VA
 */

#ifndef GPIO_H_
#define GPIO_H_

#define RST_GPIO			GPIOA
#define RST_GPIO_nr	    GPIO_PIN_12


#define __Port_Ogoln_1        1
#define __Port_Ogoln_2        2
#define __Port_Ogoln_3        3
#define __Port_Ogoln_4        4
#define __Port_Ogoln_5        5
#define __Port_Ogoln_6        6
#define __Port_Ogoln_7        7
#define __Port_Ogoln_8        8
#define __Port_Ogoln_9        9
#define __Port_Ogoln_10       10
#define __Port_Ogoln_11       11
#define __Port_Ogoln_12       12
#define __Port_Ogoln_13       13
#define __Port_Ogoln_14       14

#define __Port_Ogoln_Nap_1    15
#define __Port_Ogoln_Nap_2    16

#define __Port_Ogoln_Etr_1     17
#define __Port_Ogoln_Etr_2     18
#define __Port_Ogoln_Etr_3     19
#define __Port_Ogoln_Etr_4     20

#define __Port_PWM_1     21
#define __Port_PWM_2     22
#define __Port_PWM_3     23

#define __Port_OC_1     24
#define __Port_OC_2     25
#define __Port_OC_3     26
#define __Port_OC_4     27

#define __Port_PK_1     28
#define __Port_PK_2     29
#define __Port_PK_3     30
#define __Port_PK_4     31
#define __Port_PK_5     32
#define __Port_PK_6     33




#define P1_ogoln__0   Set_output_0(GPIOA,GPIO_PIN_4)
#define P1_ogoln__1   Set_output_1(GPIOA,GPIO_PIN_4)
#define P1_ogoln__I   Set_input(GPIOA,GPIO_PIN_4)
#define P1_OC__0      PWM_1(1000,0) //HAL_GPIO_WritePin(GPIOB, GPIO_PIN_9, GPIO_PIN_RESET)
#define P1_OC__1      PWM_1(1000,100) //HAL_GPIO_WritePin(GPIOB, GPIO_PIN_9, GPIO_PIN_SET)
#define P1_ster__1    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_2, GPIO_PIN_SET)
#define P1_ster__0    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_2, GPIO_PIN_RESET)

#define P2_ogoln__0   Set_output_0(GPIOA,GPIO_PIN_5)
#define P2_ogoln__1   Set_output_1(GPIOA,GPIO_PIN_5)
#define P2_ogoln__I   Set_input(GPIOA,GPIO_PIN_5)
#define P2_OC__0      PWM_2(1000,0) //HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, GPIO_PIN_RESET)
#define P2_OC__1      PWM_2(1000,100) //HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, GPIO_PIN_SET)
#define P2_ster__1    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_15, GPIO_PIN_SET)
#define P2_ster__0    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_15, GPIO_PIN_RESET)

#define P3_ogoln__0   Set_output_0(GPIOA,GPIO_PIN_6)
#define P3_ogoln__1   Set_output_1(GPIOA,GPIO_PIN_6)
#define P3_ogoln__I   Set_input(GPIOA,GPIO_PIN_6)
#define P3_OC__0      PWM_3(1000,0) //HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7, GPIO_PIN_RESET)
#define P3_OC__1      PWM_3(1000,100) //HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7, GPIO_PIN_SET)
#define P3_ster__1    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_7, GPIO_PIN_SET)
#define P3_ster__0    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_7, GPIO_PIN_RESET)

#define P4_ogoln__0   Set_output_0(GPIOC,GPIO_PIN_4)
#define P4_ogoln__1   Set_output_1(GPIOC,GPIO_PIN_4)
#define P4_ogoln__I   Set_input(GPIOC,GPIO_PIN_4)
#define P4_OC__0      PWM_4(1000,0) //HAL_GPIO_WritePin(GPIOB, GPIO_PIN_14, GPIO_PIN_RESET)
#define P4_OC__1      PWM_4(1000,100) //HAL_GPIO_WritePin(GPIOB, GPIO_PIN_14, GPIO_PIN_SET)
#define P4_ster__1    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8, GPIO_PIN_SET)
#define P4_ster__0    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8, GPIO_PIN_RESET)

#define P5_ogoln__0   Set_output_0(GPIOC,GPIO_PIN_5)
#define P5_ogoln__1   Set_output_1(GPIOC,GPIO_PIN_5)
#define P5_ogoln__I   Set_input(GPIOC,GPIO_PIN_5)
#define P5_OC__0      PWM_5(1000,0) //HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_RESET)
#define P5_OC__1      PWM_5(1000,100) //HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_SET)
#define P5_ster__1    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9, GPIO_PIN_SET)
#define P5_ster__0    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9, GPIO_PIN_RESET)

#define P6_ogoln__0   Set_output_0(GPIOA,GPIO_PIN_12)
#define P6_ogoln__1   Set_output_1(GPIOA,GPIO_PIN_12)
#define P6_ogoln__I   Set_input(GPIOA,GPIO_PIN_12)
#define P6_OC__0      HAL_GPIO_WritePin(GPIOC, GPIO_PIN_10, GPIO_PIN_RESET)
#define P6_OC__1      HAL_GPIO_WritePin(GPIOC, GPIO_PIN_10, GPIO_PIN_SET)
#define P6_ster__1    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_11, GPIO_PIN_SET)
#define P6_ster__0    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_11, GPIO_PIN_RESET)

#define P7_ogoln__0   Set_output_0(GPIOD,GPIO_PIN_2)
#define P7_ogoln__1   Set_output_1(GPIOD,GPIO_PIN_2)
#define P7_ogoln__I   Set_input(GPIOD,GPIO_PIN_2)
#define P7_OC__0      PWM_7(1000,0) //HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_RESET)
#define P7_OC__1      PWM_7(1000,100) //HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_SET)
#define P7_ster__1    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_15, GPIO_PIN_SET)
#define P7_ster__0    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_15, GPIO_PIN_RESET)

#endif /* GPIO_H_ */
