/*
 * zdarzenia.h
 *
 *  Created on: 03.06.2018
 *      Author: Elektronika RM
 */

#ifndef ZDARZENIA_H_
#define ZDARZENIA_H_


uint32_t adr_flash_SesjaLogGSM, adr_flash_SesjaLogGSM_read;
uint32_t adr_flash_Obraz, adr_flash_Obraz_read;
int OdczytSesjiSMTP(int first);
int recorderHasRow(uint32_t end, uint32_t size);



#define _ZdaTempWilg      'T'
  #define _TempPowPmax1    1
  #define _TempPowPmax2    2
  #define _TempNorm1       3
  #define _TempNorm2       4
  #define _TempPonPmin1    5
  #define _TempPonPmin2    6

#define _ZdaWeZwRo       'W'
  #define _WeZwa           7
  #define _WeRoz           8

#define _ZdaTermost      'E'
  #define _TermON         9
  #define _TermOFF       10

#define _ZdaTimer        'I'
  #define _TimON         11
  #define _TimOFF        12

#define _ZdaWEPK         'A'
  #define _WEPKON         13
  #define _WEPKOFF        14

#define _ZdaRST         'R'
  #define _PogrUrzytk    15

#define _ZdaPKwww       'B'
  #define _PKon         16
  #define _PKoff        17

#define _ZdaLoRa       'L'
  #define _LoZasBrak    18
  #define _LoAlarm1     19
  #define _LoAlarm2     20
  #define _LoNapad      21
  #define _LoAlarm1o     22
  #define _LoAlarm2o     23
  #define _LoNapado      24
  #define _LoObiektOdw   25

#define _ZdaRot         'X'
 #define _AllPkOn        26
 #define _AllPkOf        27
 #define _RotKon         28

#define _ZdaTest       'Q'
 #define _Esp1          30
 #define _Esp2          31

#define _ZdaPKsms       'S'
  #define _PKsmson         32
  #define _PKsmsoff        33

#define _WeUsz           34







#endif /* ZDARZENIA_H_ */
