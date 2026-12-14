/*
 * modem_uart.h
 *
 *  Created on: 23 lut 2018
 *      Author: ssss
 */

#ifndef MODEM_UART_H_
#define MODEM_UART_H_

#include "define.h"
#include "stm32f1xx_hal.h"

int IsDemoPort(int port);
int16_t MeasurementValue(int port, int sensor);
int IloscCzujnikow(void);
void Wprowaz_Jedno_Temp(char port);
void AT25SF_ReadArray(uint32_t adr, uint8_t *data, uint32_t len);
uint32_t adr_flash, adr_flash_read, adr_flash_end, adr_flash_start;
uint32_t adr_flash_2, adr_flash_2_read, adr_flash_2_end, adr_flash_2_start;
uint32_t adr_flash_3, adr_flash_3_read, adr_flash_3_end, adr_flash_3_start;
uint32_t adr_flash_SesjaSMTP, adr_flash_SesjaSMTP_read;

int RapAddr,RapAddr_p;
unsigned char buf_tmp1[1],buf_tmp2[1],buf_tmp3[1],addr_DS1[8],addr_DS2[8],addr_DS3[8],addr_DS4[8],addr_DS5[8],addr_DS6[8],addr_DS7[8],addr_DS8[8],addr_DS9[8],addr_DS10[8],addr_DS11[8],addr_DS12[8];
signed short ttemp;
unsigned short short_p;
unsigned long long_p;
char buf_IPD[10],buf__[10];
char info_gsm[30],zasieg_gsm[3];

#define _Size_sms_wsk  210+1
#define _Size_buf_TME  1000

#define _IleLor  10

unsigned char delay_funkc[37],wsk_1s,wsk_2s,buf_sms[160], sms_wsk[_Size_sms_wsk];
int test_lora;  int k;   unsigned char Lora_wstrz_synch, Lora_wstrz_synch2;

int itx_BufEmail;  unsigned char email_tytul[40];

#ifdef _BootLoader
  #define _Size_buf_rx2     29780
  #define _Size_WskFragmentPage    2248    //uzywany w 'HttpParser()'    rozmiar  'HttpLoadFile1[]' , 'HttpLoadFile2[]'
#endif

#ifndef _BootLoader
  #define _Size_buf_rx2     10000
  #define _Size_WskFragmentPage    4000    //uzywany w 'HttpParser()'  rozmiar tyle ile jeden wsk strony np: 'HttpCzujki[]'
#endif

#define _Size_BufWifi     _Size_buf_rx2 - _Size_WskFragmentPage

char buf_rx2[_Size_buf_rx2], buf_TME[_Size_buf_TME],buf_PK[50];
int email,email_enc;  char info_email[71];

char start, start1;
unsigned char tel_nr[17];  // telefon odebranego SMS, na podstawie ktorego wysylany jest sms zwrotny
int li_sms,sms_reply_end,prb,i,j;
unsigned char buf_p[255];
char li_WifiCipsend[2];
char czas[9];   uint32_t time;  uint8_t sec,min,godz,mies,dzien,rok;
char gsm_log_licz, wpis_pin_licz;
int time_zone;

typedef struct
{
   uint16_t year;
   uint8_t month;
   uint8_t day;
   uint8_t dayOfWeek;
   uint8_t hours;
   uint8_t minutes;
   uint8_t seconds;
   uint16_t milliseconds;
} DateTime;
DateTime date;


//#################################################

#define _Size_port       33

int odd,ddo, TabPort[_Size_port];    //  ---  KAZDA ZMIANA TU TRZEBA   'RST'  ---  !!!!!!



#define _Size_we         18
#define _Size_wy         13   //pk + oc + pwm
#define _Size_te         18
#define _Size_pt         14   //Pt     //tu_ptt
#define _Size_pwm        3
#define _Size_TT         2   //(0-10)V   //tu_adc
#define _Size_imp        4
#define _Size_ir         7
#define _Size_eol        14


unsigned char t_we[_Size_we];
unsigned char t_wy[_Size_wy];
unsigned char t_te[_Size_te];
unsigned char t_pt[_Size_pt];
unsigned char t_pwm[_Size_pwm];
unsigned char t_TT[_Size_TT];
unsigned char t_imp[_Size_imp];
unsigned char t_ir[_Size_ir];
unsigned char t_eol[_Size_eol];



//#################################################

#ifndef _BootLoader
  #define   _Size__s_Czujki_info   2*_Size_te
  #define   _Size__s_Tel           1
  #define   _Size__s_Lan           2
  #define   _Size__s_Wifi          1
  #define   _Size__s_Email         1
  #define   _Size__s_gpio          _Size_port
  #define   _Size__s_pwm           _Size_pwm
  #define   _Ilosc_Tel             8     //'_Ilosc_Tel' = '_Ilosc_Mail'    i to tak ZAWSZE  ma byc !!!
  #define   _Ilosc_Mail            8
  #define   _Ilosc_Log             1
    #define   _Dlg_buf_Mail            1000


#endif

#define MAX_SIGOUT				 			30

#define MAX_SIGIN_ONE_BLOCK					32
#define MAX_INITIAL_LOGIC_GATES				4
#define MAX_INPUT_INITIAL_LOGIC_GATE		8
#define MAX_ADDITIONAL_LOGIC_GATES			2
#define MAX_FINAL_LOGIC_GATES				1
#define MAX_INPUT_ADD_LOGIC_GATE			4
#define MAX_INPUT_FIN_LOGIC_GATE			2

enum GateType {
	INIT_GATE = 0,
	ADD_GATE,
	FIN_GATE
};
enum operInLogic {
	NONE = 0,
	BUFFER,
	NOT
};
enum operOutLogic {
	_NONE= 0,
	OR,
	AND,
	NOR,
	NAND,
	XOR
};


#define Size_probe_pt  9  //musi byc nieparzysta - dla medianyale tu nie m mediany
#define Size_probe_tt  9  //musi byc nieparzysta - dla mediany
uint32_t tab_pt[_Size_pt][Size_probe_pt];
uint32_t tab_tt[_Size_TT][Size_probe_tt];

#define _Imp_IleVal   5


unsigned char b_sms[160*_Ilosc_Tel];    int i_sms[_Ilosc_Tel];
unsigned char b_mail[_Dlg_buf_Mail*_Ilosc_Mail];  int i_mail[_Ilosc_Mail];

signed long temp_avr[2*_Size__s_Czujki_info];

char ekran_tymczasowy, licz_delay_ekran;

int wysylka_mail, mail_wyb;
uint16_t rej_tim;

#ifdef _BootLoader
  #define   _Size__s_Czujki_info   0
  #define   _Size__s_Tel           0
  #define   _Size__s_Lan           1
  #define   _Size__s_Wifi          1
  #define   _Size__s_Email         0
#endif

#define _Size_Zmienne_zapisywalne  \
	((13+3*16+6+1)*_Size__s_Lan) + \
	((2*41+2*41)*_Size__s_Wifi) + \
	(31+31)*_Ilosc_Log + \
     20 + 20 +\
	((16+31+9)*_Size__s_Czujki_info) + \
	(9*17*_Size__s_Tel) + \
	((17+6+10*41)*_Size__s_Email) + \
	((1+31)*(_Size__s_gpio+1)) + \
	(2)*(1+(_Size_wy-1)/16) + \
	((2+1)*_Size__s_pwm) + \
	(2*_Size_pt) + \
	(2*_Size_TT) + \
	((31+3*21+2+2+1+1+1)*_Size_we) + \
	(9*_Size_wy) + \
	((32+1)*_Size_wy) + \
	(1+2+1+1+1) + \
	(31+21+21)*_Size_wy + \
	(2*(1+(_Size_te-1)/16)+2*(1+(_Size_te-1)/16))*_Ilosc_Tel + \
	(2*100+100+6)*_Size_TT + \
	(2+1) + \
	(4*2)*_Size__s_Czujki_info + \
	(1+1+1+1+1) +\
	(5*4*_Imp_IleVal+2*4+6)*_Size_imp +\
    (4*2)*_Size_imp*_Imp_IleVal +\
	 2*_IleLor+2*_IleLor+2+2 +\
	_Size_wy+1+2*2+2*2+2+2 +\
	_Ilosc_Tel +\
	31+31+31 +\
	_Ilosc_Tel + _Ilosc_Mail + 2 +1+1+1+2+4+4 +\
	1 +\
	MAX_SIGOUT*MAX_INITIAL_LOGIC_GATES*(MAX_INPUT_INITIAL_LOGIC_GATE + MAX_INPUT_INITIAL_LOGIC_GATE + 1) +\
	MAX_SIGOUT*MAX_ADDITIONAL_LOGIC_GATES*(MAX_INPUT_ADD_LOGIC_GATE + MAX_INPUT_ADD_LOGIC_GATE + 1) +\
	MAX_SIGOUT*MAX_FINAL_LOGIC_GATES*(MAX_INPUT_FIN_LOGIC_GATE + MAX_INPUT_FIN_LOGIC_GATE + 1)






//-------------- Zmienne NIEzapisywalne -------------------------

struct __attribute__ ((packed))  _IniGate
{
	uint8_t binaryInputSignal;
	uint8_t binaryOutputSignal;
};
struct __attribute__ ((packed))  _AdGate
{
	uint8_t binaryInputSignal;
	uint8_t binaryOutputSignal;
};
struct __attribute__ ((packed))  _FiGate
{
	uint8_t binaryInputSignal;
	uint8_t binaryOutputSignal;
};
struct __attribute__ ((packed))  _Logic
{
	struct  _IniGate          IGate[MAX_INITIAL_LOGIC_GATES];
	struct  _AdGate           AGate[MAX_ADDITIONAL_LOGIC_GATES];
	struct  _FiGate           FGate[MAX_FINAL_LOGIC_GATES];
};


struct __attribute__ ((packed))  s_wartosci    //wskaznik poczatkowy stuktury Var to:  &Var.value[0]
{
   signed short value[_Size__s_Czujki_info];
   unsigned short delay_czujki[_Size__s_Czujki_info];
   unsigned short delay_czujki2[_Size__s_Czujki_info];
   unsigned char wsk_czujki[_Size__s_Czujki_info];
   unsigned char wsk_czujki_t[_Size__s_Czujki_info];
   unsigned char wsk_termost[_Size_wy];
   unsigned short delay_termost[_Size_wy];
   unsigned char wsk_we[_Size_we];
   unsigned short delay_we[_Size_we];
   unsigned short delay_wepk[_Size_we];
   unsigned char gpio[_Size__s_gpio];
   unsigned short we[((_Size_we-1)/16)+1];
   unsigned short eol[((_Size_eol-1)/16)+1];
   unsigned char wykres_nr;
   int offs;
   unsigned short tim_wsk_on[((_Size_wy-1)/16)+1];
   unsigned short tim_wsk_of[((_Size_wy-1)/16)+1];
   unsigned char wsk_etr[_Size_imp];
   unsigned char month_etr[_Imp_IleVal];
   uint32_t EtrVal[_Size_imp][_Imp_IleVal];
   uint32_t EtrPocz[_Size_imp][_Imp_IleVal];
   char etrwsk[_Size_imp][_Imp_IleVal];
   char etrwsk2[_Size_imp][_Imp_IleVal];
   char DzwMa[_Ilosc_Tel];
   char RapSmsMa[_Ilosc_Tel];
   char RapMailMa[_Ilosc_Mail];
   unsigned char RejZda;
   struct _Logic           Logic[MAX_SIGOUT];
   uint32_t logicWe;
   uint64_t logicTemp;
   uint32_t logicTi;




};  struct  s_wartosci  Var;





//-------------- Zmienne zapisywalne -------------------------

struct __attribute__ ((packed))  s_wyjscia
{
   unsigned short val;
};

struct __attribute__ ((packed))  s_ster_pwm
{
   unsigned short freq;
   unsigned char duty;
};

struct __attribute__ ((packed))  s_nap_pt
{
   unsigned short val;
};
struct __attribute__ ((packed))  s_nap_TT
{
   unsigned short val;
};

struct __attribute__ ((packed))  s_Czujki_info
{
   unsigned char nazwa[31];
   signed short prog_max1;
   signed short prog_max2;
   signed short prog_min1;
   signed short prog_min2;
   signed short hist;
   unsigned short czas_reak;
   signed short korekcja;
   unsigned char ilosc_alarm;
   unsigned char alarm_pk;      // 0x01 - ON/OFF      Rzonica odczytu:  0x10-NIE   0x20-T2-T3    0x40-T3-T2
   unsigned char addr_DS[9];   //  addr_DS[8]--> ktory czujnik na jaki port
};

struct __attribute__ ((packed))  s_telefon
{
   unsigned char tel0[17];  // nr wlasny tel
   unsigned char tel1[17];
   unsigned char tel2[17];
   unsigned char tel3[17];
   unsigned char tel4[17];
   unsigned char tel5[17];
   unsigned char tel6[17];
   unsigned char tel7[17];
   unsigned char tel8[17];
};

struct __attribute__ ((packed))  s_siec_lan
{
	unsigned char eth[13];
	unsigned char ip[16];
	unsigned char mask[16];
	unsigned char br[16];
	unsigned char port[6];
	unsigned char param;     //Tylko dla Const.s_Lan[0].param:  //0x01-DHCP  //0x02-skok do PROG czy do BOOT //0x04-STA tak/nie  //0x08-AP tak/nie     //0x10-Mail ESP/ENC
	                        // jesli Const.s_Lan[1].param!=0x55 to rst_fabr
};

struct __attribute__ ((packed))  s_siec_wifi
{
	unsigned char ssid[41];
	unsigned char haslo[41];
	unsigned char AP_ssid[41];
	unsigned char AP_haslo[41];
};

struct __attribute__ ((packed))  s_skrzynki
{
	unsigned char nad[41];
	unsigned char has[41];
	unsigned char ip[17];
	//unsigned char nad2[41];
	//unsigned char has2[41];
	//unsigned char ip2[17];
	unsigned char port[6];
	unsigned char odb1[41];
	unsigned char odb2[41];
	unsigned char odb3[41];
	unsigned char odb4[41];
	unsigned char odb5[41];
	unsigned char odb6[41];
	unsigned char odb7[41];
	unsigned char odb8[41];
};

struct __attribute__ ((packed))  s_portyIO
{
   unsigned char val;
   unsigned char nazwa[31];
};

struct __attribute__ ((packed))  s_wejscia
{
    unsigned char nazwa[31];
    unsigned char nazwa_zw[21];
    unsigned char nazwa_ro[21];
    unsigned char nazwa_uszk[21];
	unsigned short czas_reak;
	unsigned short czas_przyt;
	unsigned char ilosc_alarm;  //nie uzywany na razie
	unsigned char pk;
	unsigned char  param;   //0x03->reaguje na zw czy ro czy na oba
};

struct __attribute__ ((packed))  s_termostat
{
	signed short prog;
	signed short hist;
	unsigned short nr_temp;
	unsigned short czas_reak;
	unsigned char akt;  // 0x01 - on/off     0xf0 - dla ktorego wyjscia   <- NIE AKTUALNE !!!
};

struct __attribute__ ((packed))  s_timer
{
	uint32_t godzON1;
	uint32_t godzON2;
	uint32_t godzON3;
	uint32_t godzON4;
	uint32_t godzOF1;
	uint32_t godzOF2;
	uint32_t godzOF3;
	uint32_t godzOF4;
	uint8_t akt;  // 0x80 - on/off     0x7f - dni tygodnia
};

struct __attribute__ ((packed))  s_pozostale
{
	unsigned char ekran;
	unsigned short refr;
	unsigned char xx2;
	unsigned char xx3;
	unsigned char xx4;
};

struct __attribute__ ((packed))  s_NazwyWyjsc
{
    unsigned char nazwa[31];
    unsigned char nazwa_on[21];
    unsigned char nazwa_of[21];
};

struct __attribute__ ((packed))  s_Maski
{
    unsigned short sms[1+(_Size_te-1)/16];     //'_Size_te' = '_Size_we'   i to tak  ZAWSZE ma byc !!!!
    unsigned short mail[1+(_Size_te-1)/16];
};

struct __attribute__ ((packed))  s_TabelaT
{
    unsigned short dd[100];   //liczby calkowite + znak
    unsigned char  mm[100];    //liczby po przecinku
    unsigned char  jm[6];
};

struct __attribute__ ((packed))  s_Rejestrator
{
	uint16_t intr;  //  czestosc zapisu
	uint8_t  param;     // 0x01 - Rej on/off      //0x02 - Zapis pomiarów Kontynuowany/Zatrzymany
};

struct __attribute__ ((packed))  s_Wykres
{
	uint16_t  prgmax;  //gorny przedzial osi y
	uint16_t  prgmin;  //dolny przedzial osi y
	uint16_t  zawezen;
	uint16_t  szerwykr;
};
struct __attribute__ ((packed))  s_Haslo_www
{
	uint8_t  login[31];
	uint8_t  haslo[31];

};
struct __attribute__ ((packed))  s_Lora_RA02
{
	uint8_t  freq;
	uint8_t  power;
	uint8_t  spread;
	uint8_t  bandwidth;
	uint8_t  packetlen;

};
struct __attribute__ ((packed))  s_Impuls
{
	uint32_t  value[_Imp_IleVal];
	uint32_t  licz;  //liczba impulsow do przeskalowania
	uint32_t  wart;
    unsigned char  jedn[6];     //wyra¿ana jednostka
	uint32_t  prog1_dzies[_Imp_IleVal];
	uint32_t  prog1_ulam[_Imp_IleVal];
	 uint32_t  prog2_dzies[_Imp_IleVal];
	 uint32_t  prog2_ulam[_Imp_IleVal];
};
struct __attribute__ ((packed))  s_KodAutoryz
{
	uint8_t  val[20];    //autoryz. programator
	uint8_t  val2[20];  //nr ident. ukladu dla upload
};
struct __attribute__ ((packed))  s_WykresEtr
{
	uint16_t  prgmax;  //gorny przedzial osi y
	uint16_t  prgmin;  //dolny przedzial osi y
	uint16_t  zawezen;
	uint16_t  szerwykr;
};
struct __attribute__ ((packed))  s_MapaLor
{
	uint16_t  x[_IleLor];
	uint16_t  y[_IleLor];
	uint16_t  resX;
	uint16_t  resY;
};
struct __attribute__ ((packed))  s_Rotacja
{
    unsigned char ma[_Size_wy];
    unsigned char dob;
	unsigned short intrv;
	unsigned short sta;
    signed short max;
    signed short min;
    signed short hist;
	unsigned short reak;
};
struct __attribute__ ((packed))  s_Dzwonienie
{
    unsigned char ma[_Ilosc_Tel];
};
struct __attribute__ ((packed))  s_GPRSGPRS
{
	unsigned char apn[31];
	unsigned char usr[31];
	unsigned char has[31];
};
struct __attribute__ ((packed))  s_Raport
{
    unsigned char sms[_Ilosc_Tel];
    unsigned char mail[_Ilosc_Mail];
    uint16_t godzON1;   //dla raportu
    uint8_t plik;
    uint8_t siec;
    uint8_t czas;
    uint16_t godzina;  //dla rejestru zdarzen i temperatur
    uint32_t start_zd;   //adres startowy dla zdarzen
    uint32_t start_po;  //adres startowy dla pomiarow
};


struct __attribute__ ((packed))  s_LogicOutputName
{
	uint8_t name;
};
struct __attribute__ ((packed))  s_IniGate
{
	uint8_t NameInputSignal[MAX_INPUT_INITIAL_LOGIC_GATE];
	uint8_t inputBuffer[MAX_INPUT_INITIAL_LOGIC_GATE];
	uint8_t logicalOperation;
};
struct __attribute__ ((packed))  s_AdGate
{
	uint8_t NameInputSignal[MAX_INPUT_ADD_LOGIC_GATE];
	uint8_t inputBuffer[MAX_INPUT_ADD_LOGIC_GATE];
	uint8_t logicalOperation;
};
struct __attribute__ ((packed))  s_FiGate
{
	uint8_t NameInputSignal[MAX_INPUT_FIN_LOGIC_GATE];
	uint8_t inputBuffer[MAX_INPUT_FIN_LOGIC_GATE];
	uint8_t logicalOperation;
};
struct __attribute__ ((packed))  s_Logic
{
	struct  s_IniGate          InitGate[MAX_INITIAL_LOGIC_GATES];
	struct  s_AdGate           AddGate[MAX_ADDITIONAL_LOGIC_GATES];
	struct  s_FiGate           FinGate[MAX_FINAL_LOGIC_GATES];
};





struct  __attribute__ ((packed)) Zmienne_zapisywalne
{
	struct  s_siec_lan         s_Lan[_Size__s_Lan];
	struct  s_siec_wifi        s_Wifi[_Size__s_Wifi];
	struct  s_Haslo_www        s_Log[_Ilosc_Log];
	struct  s_KodAutoryz       s_Kod[1];
	struct  s_Czujki_info      s_Czujki[_Size__s_Czujki_info];
	struct  s_telefon          s_Tel[_Size__s_Tel];
	struct  s_skrzynki         s_Email[_Size__s_Email];
	struct  s_portyIO          s_GPIO[_Size__s_gpio];
	struct  s_wyjscia          s_WY[1+(_Size_wy-1)/16];
	struct  s_ster_pwm         s_PWM[_Size_pwm];
	struct  s_nap_pt           s_ADC_pt[_Size_pt];  //zmienne odczytowe w Const  bezsensu :) ale niech bedzie i tak nie ma zapisu do flash za zmiana wartosci
	struct  s_nap_TT           s_ADC_TT[_Size_TT];  //zmienne odczytowe w Const  bezsensu :) ale niech bedzie i tak nie ma zapisu do flash za zmiana wartosci
	struct  s_wejscia          s_WE[_Size_we];
	struct  s_termostat        s_Term[_Size_wy];
	struct  s_timer            s_Tim[_Size_wy];
	struct  s_pozostale        s_Poz[1];
	struct  s_NazwyWyjsc       s_PK[_Size_wy];
	struct  s_Maski            s_Ma[_Ilosc_Tel];
	struct  s_TabelaT          s_TT[_Size_TT];
	struct  s_Rejestrator      s_Rej[1];
	struct  s_Wykres           s_Wykr[_Size__s_Czujki_info];
	struct  s_Lora_RA02        s_Lora[1];
	struct  s_Impuls           s_Imp[_Size_imp];
	struct  s_WykresEtr        s_WykrEtr[_Size_imp*_Imp_IleVal];
	struct  s_MapaLor          s_Map[1];
	struct  s_Rotacja          s_Rot[1];
	struct  s_Dzwonienie       s_Dzw[1];
	struct  s_GPRSGPRS         s_GPRS[1];
	struct  s_Raport           s_Rap[1];

	struct s_LogicOutputName   OutNameLogic[1];
	struct  s_Logic           Logic[MAX_SIGOUT];









};  struct  Zmienne_zapisywalne  Const;


//############################# - Dynamiczna Alokacja Pamieci - ###########################3
/*
#define _IDX_0      0     //Lan,Wifi,email
#define _IDX_1      100   //tabela stronnicowanie struktur
#define _IDX_2      200   //struktury

#define _LanEth      0
#define _LanIP       6
#define _LanMask    10
#define _LanBR      14
#define _LanPort    16
#define _LanParam   18

#define _WifiSTASsid    41
#define _WifiSTAhaslo   41

#define _WifiAPSsid    41
#define _WifiAPhaslo   41


j=0;
for(i=0;i<6;i++){
  Buff[_LanEth+i] = ((ASCII_to_hex(buf_p[0+j])<<4)&0xf0) | ASCII_to_hex(buf_p[1+j]);
  j+=2;
}
*/
//sprintf(buf_p,"%x%x%x%x%x%x",Buff[_LanEth+0],Buff[_LanEth+1],Buff[_LanEth+2],Buff[_LanEth+3],Buff[_LanEth+4],Buff[_LanEth+5]);


/*
Buf[  0    - _IDX_1]   -->   s_siec_lan , s_skrzynki ,s_siec_wifi
Buf[_IDX_1 - _IDX_2]   -->   stronnicowanie struktur



   Buf[_IDX_1+0],Buf[_IDX_1+1]  -> adres pocz¹tku struktury s_xx         Buff[_IDX_2+adres(s_xx_id)]
   Buf[_IDX_1+2],Buf[_IDX_1+3]  -> ilosc struktur s_xx


Buff[200 - ...]   --> strukury
 */



/*
 adres strony struktury s_xx:
 adres(s_xx_id)  = (0xff00&(((unsigned short)Buff[_IDX_1+4*s_xx_id+0])<<8)) | (0x00ff&((unsigned short)Buff[_IDX_1+4*s_xx_id+1]))   -->  adresu poczatku struktury o indeksie id
 ilosc(s_xx_id)  = (0xff00&(((unsigned short)Buff[_IDX_1+4*s_xx_id+2])<<8)) | (0x00ff&((unsigned short)Buff[_IDX_1+4*s_xx_id+3]))   -->          rozmiar struktury o indeksie id
 */

/*
 adres struktury s_xx:
 Buff[adres_s_xx]     --> poczatek struktury o indeksie id

 */


/*

#define s_Czujki_id       0
int s_Czujki_ilosc;
#define s_Czujki_size    (13+3*16+6+1)
  #define Czujki_nazwa      31
  #define Czujki_prgmax1     2

#define s_Termostat_id     1
int s_Termostat_ilosc;
#define s_Termostat_size  55
  #define Term_pg1       2
  #define Term_pg2       2

*/

//##############################################################################

#endif /* MODEM_UART_H_ */
