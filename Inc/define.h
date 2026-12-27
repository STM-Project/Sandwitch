/*
 * define.h
 *
 *  Created on: 09.03.2018
 *      Author: Elektronika RM
 */

#ifndef DEFINE_H_
#define DEFINE_H_
//###########  Calkowity rozmiar dostepnego Flash`a    411 120 B     ( ADDR_FLASH_PAGE_224 - ADDR_FLASH_PAGE_20 ) !!!!!!!!!!!!!!!!!!

//#define _Master      //wykomentuj to 'Slave'

//#define _BootLoader    1
//#define _DebugEnable   1
#define _Nasze         1


//#define _Neoway         1      //pamietaj o predkosci Uarta !  kazda seria neowaya moze miec inna predkosc
#define _Fibocom         1

//*************************************************************
#define _LoRa           1
#define LORA_SYNC_ENABLED 0x40u  // Const.s_Lan[0].param: periodic Synchro TX
#define LORA_RX_ENABLED 0x20u  // Const.s_Lan[0].param: HTTP LoRa RX enabled; clear by default
#define _LoRaSynch      10   //odpytywanie synchroniczne co ile sekund  ( musi byc min 2 x wieksze niz ilosc czujek odpytywanych )
#define _Czas_Zycia_Czujek    20  //3600*2


//**************************************************************
#define _ENC
#define _REJ

#define _LCD_TFT
//#define _LCD     1    //zaznaczony to inny   lcd nokia


#define _Ile_Ekranow         3

unsigned char start_lcd;
unsigned short wybor_bitowy;
/*
 0x0001  - strona lists AP`s
 0x0002  - Czujnik czy zaadresowano
 0x0004  - GSM pytanie cykliczne CSQ
 0x0008  - GSM RESET
 0x0010  - start - wyswietl ekran
 0x0020  - GSM ON/OFF
 0x0040  - start odlicznie licz_cclk
 0x0080  - start Led blinky
 0x0100  - flaga cyklicznego SMS 'ZGR'
 0x0200  - ktory panel: ESP czy ENC
 0x0400  - Start na rozpoczecie pomiarów
 0x0800  - Az SMS`y wyslane i start obsluga email
 0x1000  - Powtorna wysylka email ENC na wypadek bledu
 0x2000  - Powtorna wysylka email ESP na wypadek bledu
 0x4000  - Naprzemian na LCD
 0x8000  -  jesli server=ok  to start zda na email
 */
unsigned short wybor2_bitowy;
/*
  0x0001  - AT25SF_BlockErase dla HttpRejestr
  0x0002  - SMS 'ZGR' wyslac tylko gry Power Down
  0x0004  - test_email
  0x0008  - AT25SF_2_BlockErase dla Zdarzenia
  0x0010  - Init dla Etr  tylko w chwili uruchomienia progr uzytk
  0x0020  - erase block dla sesja Log GSM
  0x0040  - DO WYMAZANIA !!!
  0x0080  - Czy powtorzyc 'arp rquest' do bramy
  0x0100  - Dla Rotacji dobowej
  0x0200  - Po restarcie aktualizuj czas Modemu GSM od RTC stm`a
  0x0400  - Po restarcie odpytywanie wszystkich czujek lora

 */


static const char Wifi_AP_ssid[]="STM-Project";
static const char Wifi_AP_haslo[]="1111111111";

#define _JumpToProgr           ADDR_FLASH_PAGE_20
#define _AdrFlashToIR         ADDR_FLASH_PAGE_224  // Na jeden kod z pilota rezerwuje 1 page (2048 bytes) -  Miejsce na 14 kodów bo mamy 7 wyjsc OC
#define _AdrFlashToRAM        ADDR_FLASH_PAGE_238   //Size RAM  =>  36864 B

#define _Temp_Flash_Size     1024000
#define _Zda_Flash_2_Size    1024000
#define _Zda_Flash_3_Size    1024000


//---- Flash 3 ------

#define _Sesja_SMTP_Size     10*4096
#define _Etr_godz_Size       10*4096
#define _Etr_dob_Size        10*4096
#define _Etr_tyg_Size        10*4096
#define _Etr_mies_Size       10*4096
#define _Log_GSM_Size        10*4096
#define _Obraz_Size          60*4096



#define _Sesja_SMTP_Start    0

#define _Etr_godz_Start     _Sesja_SMTP_Start + _Sesja_SMTP_Size
#define _Etr_dob_Start      _Etr_godz_Start   + _Etr_godz_Size
#define _Etr_tyg_Start      _Etr_dob_Start    + _Etr_dob_Size
#define _Etr_mies_Start     _Etr_tyg_Start    + _Etr_tyg_Size

#define _Etr_iter_godz      _Etr_mies_Start  +  _Etr_mies_Size
#define _Etr_iter_dob       _Etr_iter_godz   +  4096
#define _Etr_iter_tyg       _Etr_iter_dob    +  4096
#define _Etr_iter_mies      _Etr_iter_tyg    +  4096

#define _Log_GSM_Start      _Etr_iter_mies   + 4096

#define _Obraz_Start        _Log_GSM_Start   + _Log_GSM_Size

//-------------------


/*  ---------------- Uwagi Techniczne --------------------
 *
1. Sam klucz jako nMOS  NX7002AK.215
2. Podciaganie 1Kohm dla DS(na kablu) i DHT i Pt dla max 100m     (900ohm dla samego scalaka DS)
3. Jesli w³aczasz kana³y DMA to równie¿ w³¹cz global interrupt !!! bo inaczej nie bedzie dzialac  np przy USART


 */

/*  -------------  Co jeszcze ----------------
1. Komendy SMS
2. Wyraznye info na panelu odczytowym ze nie ma odsw dynam.

 3. Blokowanie TME.txt bo czeka az polaczenie sie zakonczy  'if_all_HTTP_free()'
 4. regularne wysylanie 'arp request' co jaki czas boe jezeli nie mamy MAC`a bramy to nie wysle Mail`a
 6. gdy zmaskowane email i gsm to po co ma wpisywac 'sms_wsk[is++]=t_we[i];'  !!!!
 7. DHT22 czasem przeklamuje albo nie ma odczytu --.-
 8. SMS`y ze zdarzeniami nie zbiorcze nie moga byc ucinane bo masz tylko 160 znk
 9. Rotacja, rozszerzenie slave,
 12. zawieszenie sie ukladu gdy masz na panelu DS a pod³aczony jest DHT
 14. Cykliczne Wysylanie pomiarów przez email - raportowanie
 15. GPRS
 16. Rejestracja SMS owa
 17. rozszerzyc nazwy z 31 na ³atwo zmienilne na inne
 18. rzszerzyc z 30 znakow na 50
 19. wprowadzic powiadamianie dla sredniej ( roznicy) temperatur wyboru
 */


#endif /* DEFINE_H_ */
