/*
 * nrf24l01.h
 *
 *  Created on: 25 sty 2017
 *      Author: VA
 */

#ifndef NRF24L01_H_
#define NRF24L01_H_


#define AT25SF_CSN_LOW			TM_GPIO_SetPinLow(GPIOB, GPIO_PIN_13);   //CS   //rejestrator Danych pomiarowych
#define AT25SF_CSN_HIGH			TM_GPIO_SetPinHigh(GPIOB, GPIO_PIN_13);   //CS

#define AT25SF_2_CSN_LOW	        TM_GPIO_SetPinLow(GPIOB, GPIO_PIN_12);   //CS   //rejestrator Zdarzen
#define AT25SF_2_CSN_HIGH			TM_GPIO_SetPinHigh(GPIOB, GPIO_PIN_12);   //CS

#define AT25SF_3_CSN_LOW			TM_GPIO_SetPinLow(GPIOB, GPIO_PIN_15);   //CS   //wolne
#define AT25SF_3_CSN_HIGH			TM_GPIO_SetPinHigh(GPIOB, GPIO_PIN_15);   //CS



typedef enum {
	TM_NRF24L01_Transmit_Status_Lost = 0x00,   /*!< Message is lost, reached maximum number of retransmissions */
	TM_NRF24L01_Transmit_Status_Ok = 0x01,     /*!< Message sent successfully */
	TM_NRF24L01_Transmit_Status_Sending = 0xFF /*!< Message is still sending */
} TM_NRF24L01_Transmit_Status_t;

/**
 * @brief  Data rate enumeration
 */
typedef enum {
	TM_NRF24L01_DataRate_2M,  /*!< Data rate set to 2Mbps */
	TM_NRF24L01_DataRate_1M,  /*!< Data rate set to 1Mbps */
	TM_NRF24L01_DataRate_250k /*!< Data rate set to 250kbps */
} TM_NRF24L01_DataRate_t;

/**
 * @brief  Output power enumeration
 */
typedef enum {
	TM_NRF24L01_OutputPower_M18dBm,	/*!< Output power set to -18dBm */
	TM_NRF24L01_OutputPower_M12dBm, /*!< Output power set to -12dBm */
	TM_NRF24L01_OutputPower_M6dBm,  /*!< Output power set to -6dBm */
	TM_NRF24L01_OutputPower_0dBm    /*!< Output power set to 0dBm */
} TM_NRF24L01_OutputPower_t;

#endif /* NRF24L01_H_ */
