/*
 * wejscia_licznikowe.h
 *
 *  Created on: 30.06.2018
 *      Author: Elektronika RM
 */

#ifndef WEJSCIA_LICZNIKOWE_H_
#define WEJSCIA_LICZNIKOWE_H_

#include "stm32f1xx_hal.h"
#include "modem_uart.h"

RTC_HandleTypeDef hrtc;

uint32_t adr_flash_Etr[_Imp_IleVal], adr_flash_Etr_read[_Imp_IleVal];

uint32_t Impl_do_Rej[_Size_imp][_Imp_IleVal];

char znak_zapisu[_Size_imp][_Imp_IleVal], znkZap;


int PrzeliczEtrValue(int channel, int period, uint32_t *whole, uint32_t *fraction);
void PrzeliczLicznikRej(int channel, uint32_t count, char *buf);
uint32_t FormatHttpImpUlam(int channel, uint32_t value, char *buf);

#endif /* WEJSCIA_LICZNIKOWE_H_ */
