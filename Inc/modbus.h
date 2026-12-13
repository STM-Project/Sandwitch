/*
 * modbus.h
 *
 *  Created on: 9 wrz 2017
 *      Author: Elektronika RM
 */

#ifndef MODBUS_H_
#define MODBUS_H_



int modbus;


/*
 * <------------------------ MODBUS TCP/IP ADU(1) ------------------------->
 * <--------- MBAP Header -----><------------ MODBUS PDU (1')  ----------->
 *  +-----------+---------------+------------------------------------------+
 *  | TID | PID | Length | UID  |FCode | Data                               |
 *  +-----------+---------------+------------------------------------------+
 *  |     |     |        |      |
 * (2)   (3)   (4)      (5)    (6)
 *
 * (2)  ... MB_TCP_TID          = 0 (Transaction Identifier - 2 Byte)
 * (3)  ... MB_TCP_PID          = 2 (Protocol Identifier - 2 Byte)
 * (4)  ... MB_TCP_LEN          = 4 (Number of bytes - 2 Byte)
 * (5)  ... MB_TCP_UID          = 6 (Unit Identifier - 1 Byte)
 * (6)  ... MB_TCP_FUNC         = 7 (Modbus Function Code)
 *
 * (1)  ... Modbus TCP/IP Application Data Unit
 * (1') ... Modbus Protocol Data Unit
 */



struct __attribute__ ((packed))  Modbus
{
   unsigned char  start;
   unsigned short Transaction_ID;  //ustawiane przez klienta w celu identyfikacji kolejnego zapytania w ramach jednego po³¹czenia TCP
   unsigned short Protocol_ID;    //Obecnie niewykorzystywane i ustawiane na zero
   unsigned short Lenght;        //liczba bajtów danych
   unsigned char  Unit_ID;       //ustawiane przez klienta i powtarzane przez serwer identyfikuje jednoznacznie 'pod³¹czonego' klienta
   unsigned char FCode;
   unsigned char Data[256];
};
struct  Modbus  MDB[1];











#endif /* MODBUS_H_ */
