/*
 * zdarzenia.c
 *
 *  Created on: 03.06.2018
 *      Author: Elektronika RM
 */

#include "stm32f1xx_hal.h"
#include "zdarzenia.h"
#include "define.h"
#include "modem_uart.h"
#include "port_profile.h"
#include <stdio.h>
#include <string.h>

void AT25SF_2_ReadArray(uint32_t, uint8_t *, uint32_t);
void AT25SF_3_ReadArray(uint32_t, uint8_t *, uint32_t);
void AT25SF_2_PageProgram(uint32_t, uint8_t *, uint32_t);
void AT25SF_3_PageProgram(uint32_t, uint8_t *, uint32_t);
void debugPrintHexTable_(unsigned short, unsigned char *);
void ZapiszFlash_2_Zewn(uint32_t *, uint8_t *, uint16_t);
void ZapiszFlash_3_Zewn(uint32_t *, uint8_t *, uint16_t);

enum LogFormat { EVENTS, GSM_LOG, SMTP, GSM_SMTP };

/* Finish the current line if possible. An erased or unterminated tail
 * must never advance the cursor past the log or leave the output open. */
static int readLog(int *addr, enum LogFormat format)
{
    uint8_t *out = (uint8_t *)&buf_rx2[_Size_BufWifi];
    int gsmLog = format == GSM_LOG;
    int mail = format == SMTP || format == GSM_SMTP;
    uint32_t end = gsmLog ? adr_flash_SesjaLogGSM : adr_flash_2;
    uint32_t capacity = gsmLog ? (_Log_GSM_Size) : _Zda_Flash_2_Size - 4096;
    uint32_t base = gsmLog ? (_Log_GSM_Start) : 4096;
    uint32_t count = mail ? 800 : 3000;
    void (*readArray)(uint32_t, uint8_t *, uint32_t) =
        gsmLog ? AT25SF_3_ReadArray : AT25SF_2_ReadArray;

    if (count + 201 > _Size_WskFragmentPage) count = _Size_WskFragmentPage - 201;
    if (end > capacity || *addr < 0 || (uint32_t)*addr >= end) {
        out[0] = 0;
        if (!mail) return 0;
        /* SMTP state machines require a final fragment even after a log reset. */
        count = 0;
    } else {
        uint32_t remaining = end - *addr;
        if (count > remaining) count = remaining;
        readArray(base + *addr, out, count);
        if (count < remaining) {
            uint32_t extra = remaining - count;
            if (extra > 200) extra = 200;
            readArray(base + *addr + count, out + count, extra);
            while (extra--) {
                uint8_t c = out[count++];
                if (c == '\n' || c == 0) break;
            }
        }
        *addr += count;
    }

    int last = !count || (uint32_t)*addr == end;
    if (mail) {
        /* AT+CIPSEND counts bytes, so a corrupt NUL cannot truncate the string. */
        for (uint32_t i = 0; i < count; ++i)
            if (!out[i]) out[i] = '\n';
        if (last) {
            out[count++] = '\r';
            out[count++] = '\n';
            if (format == SMTP && (uint32_t)*addr <= capacity) *addr += 2;
        }
        if (format == GSM_SMTP) out[count++] = 0x1A;
    }
    out[count] = 0;
    return mail && last ? 2 : 1;
}

int OdczytZdarzen(int *addr)        { return readLog(addr, EVENTS); }
int OdczytZdarzenSmtp(int *addr)    { return readLog(addr, SMTP); }
int OdczytZdarzenSmtpGSM(int *addr) { return readLog(addr, GSM_SMTP); }
int OdczytSesjiLogGSM(int *addr)    { return readLog(addr, GSM_LOG); }

/* SMTP records on flash 3 have a two-byte length. Keep separate cursors
 * for the next byte and the end of the record when a dump spans pages. */
int OdczytSesjiSMTP(int first)
{
    uint32_t end = adr_flash_SesjaSMTP;
    uint8_t *out = (uint8_t *)&buf_rx2[_Size_BufWifi];
    uint32_t used = 0;
    int hex = !(Const.s_Lan[0].param & 0x10);

    if (first) adr_flash_3 = adr_flash_3_end = 0;
    out[0] = 0;
    if (end > (_Sesja_SMTP_Size) - 2 || adr_flash_3 > adr_flash_3_end ||
        adr_flash_3_end > end) return 0;
    while (adr_flash_3 < end) {
        if (adr_flash_3 == adr_flash_3_end) {
            if (end - adr_flash_3 < 2) break;
            AT25SF_3_ReadArray(_Sesja_SMTP_Start + 2 + adr_flash_3, buf_p, 2);
            uint32_t length = ((uint32_t)buf_p[0] << 8) | buf_p[1];
            if (!length || length > end - adr_flash_3 - 2) break;
            adr_flash_3 += 2;
            adr_flash_3_end = adr_flash_3 + length;
        }
        uint32_t n = adr_flash_3_end - adr_flash_3;
        /* Header + 25 rows of 16 bytes (72 chars each) fit in 2000.
         * Place input after that area so formatting cannot overwrite it. */
        uint32_t limit = hex ? 400 : 1000 - used;
        if (hex && limit > _Size_WskFragmentPage - 2000)
            limit = _Size_WskFragmentPage - 2000;
        if (n > limit) n = limit;
        uint8_t *dest = out + (hex ? 2000 : used);
        AT25SF_3_ReadArray(_Sesja_SMTP_Start + 2 + adr_flash_3, dest, n);
        adr_flash_3 += n;
        if (hex) {
            debugPrintHexTable_(n, dest);
            return 1;
        }
        used += n;
        if (used == 1000) break;
    }
    out[used] = 0;
    return used != 0;
}

/* A reset or a change to the sensor count can leave an incomplete row. */
int recorderHasRow(uint32_t end, uint32_t size)
{
    return end <= _Temp_Flash_Size - 4096 && adr_flash_read < end &&
           size <= end - adr_flash_read;
}

int OdczytRejTempSmtp(int GsmLan)
{
   int k,i,j,x;  uint32_t KONIEC_p;   int sizeB;    sizeB=800;    IteracjaFlashZewnOdczyt(&KONIEC_p);

   j=0;


   if(RapAddr<10){              //01.01 00:08   +00.0   +00.0   +20.7
	   for(i=0;i<_Size__s_gpio;i++)
	   {
		       x= WyszukajNrCzujkiDlaPortu(i+1);
			   if(x!=-1)
			   {
		    	  if(Const.s_GPIO[i].val==9)
		    	  {
		    		sprintf(&buf_rx2[_Size_BufWifi+j],"\r\nTemp port %d - %s",i+1,Const.s_Czujki[x].nazwa); j+=strlen(&buf_rx2[_Size_BufWifi+j]);  //temp z DHT

		    	     x= WyszukajNrCzujkiDlaPortu_2(i+1);
		    	     if(x!=-1)
		    	     {
		    	    	sprintf(&buf_rx2[_Size_BufWifi+j],"\r\nWilg port %d - %s",i+1,Const.s_Czujki[x].nazwa); j+=strlen(&buf_rx2[_Size_BufWifi+j]);     //Wilg z DHT
		    	     }
		    	  }
			      else if((Const.s_GPIO[i].val==2)||(Const.s_GPIO[i].val==3))  //DS || Pt
			      {
			    	sprintf(&buf_rx2[_Size_BufWifi+j],"\r\nTemp port %d - %s",i+1,Const.s_Czujki[x].nazwa); j+=strlen(&buf_rx2[_Size_BufWifi+j]);     //temp z DS
			      }
			   }
  	}
  	sprintf(&buf_rx2[_Size_BufWifi+j],"\r\n\r\n"); j+=strlen(&buf_rx2[_Size_BufWifi+j]);
    sprintf(&buf_rx2[_Size_BufWifi+j],"\r\n  Data      Czas      "); j+=strlen(&buf_rx2[_Size_BufWifi+j]);
    sprintf(&buf_p[0],"      ");
    sprintf(&buf_p[10],"     ");

    for(i=0;i<_Size__s_gpio;i++)
    {
           x= WyszukajNrCzujkiDlaPortu(i+1);
           if(x!=-1)
           {
           		 if(Const.s_GPIO[i].val==9)
           		 {
           		     if(i+1>9) k=10; else k=0;
           			 sprintf(&buf_rx2[_Size_BufWifi+j],"T%d%s",i+1,&buf_p[k]); j+=strlen(&buf_rx2[_Size_BufWifi+j]);  //temp z DHT

           		     x= WyszukajNrCzujkiDlaPortu_2(i+1);
           		     if(x!=-1)
           		     {
           		    	 if(i+1>9) k=10; else k=0;
           		    	 sprintf(&buf_rx2[_Size_BufWifi+j],"W%d%s",i+1,&buf_p[k]); j+=strlen(&buf_rx2[_Size_BufWifi+j]);     //Wilg z DHT
           		     }
           		 }
           		 else if((Const.s_GPIO[i].val==2)||(Const.s_GPIO[i].val==3))  //DS || Pt
           		 {
           			 if(i+1>9) k=10; else k=0;
           			 sprintf(&buf_rx2[_Size_BufWifi+j],"T%d%s",i+1,&buf_p[k]); j+=strlen(&buf_rx2[_Size_BufWifi+j]);     //temp z DS
           		 }
          }
    }

    sprintf(&buf_rx2[_Size_BufWifi+j],"\r\n                    "); j+=strlen(&buf_rx2[_Size_BufWifi+j]);

    for(i=0;i<_Size__s_gpio;i++)
    {
           x= WyszukajNrCzujkiDlaPortu(i+1);
           if(x!=-1)
           {
           		 if(Const.s_GPIO[i].val==9)
           		 {
           			 sprintf(&buf_rx2[_Size_BufWifi+j],"  [°C]  "); j+=strlen(&buf_rx2[_Size_BufWifi+j]);  //temp z DHT

           		     x= WyszukajNrCzujkiDlaPortu_2(i+1);
           		     if(x!=-1)
           		     {
           		    	if(GsmLan==0) sprintf(&buf_rx2[_Size_BufWifi+j],"  [%%%%]   "); else sprintf(&buf_rx2[_Size_BufWifi+j],"  [  ]   ");
           		    	 j+=strlen(&buf_rx2[_Size_BufWifi+j]);     //Wilg z DHT
           		     }
           		 }
           		 else if((Const.s_GPIO[i].val==2)||(Const.s_GPIO[i].val==3))  //DS || Pt
           		 {
           			 sprintf(&buf_rx2[_Size_BufWifi+j],"  [°C]  "); j+=strlen(&buf_rx2[_Size_BufWifi+j]);     //temp z DS
           		 }
          }
    }
    sprintf(&buf_rx2[_Size_BufWifi+j],"\r\n"); j+=strlen(&buf_rx2[_Size_BufWifi+j]);


    if(j<sizeB) RapAddr=100;
    else
    {
    	     if(RapAddr==0){ dbg3("1"); if(GsmLan==0) buf_rx2[_Size_BufWifi+sizeB]=0; else{ buf_rx2[_Size_BufWifi+sizeB+0]='\x1A'; buf_rx2[_Size_BufWifi+sizeB+1]=0; }   }
    	else if(RapAddr==1){ dbg3("2"); if(j<2*sizeB){ RapAddr=100; x=j-1*sizeB;} else{ x=sizeB;}   for(i=0;i<x;i++) buf_rx2[_Size_BufWifi+i]=buf_rx2[_Size_BufWifi+i+1*sizeB];  if(GsmLan==0) buf_rx2[_Size_BufWifi+i]=0; else{ buf_rx2[_Size_BufWifi+i+0]='\x1A';buf_rx2[_Size_BufWifi+i+1]=0; }       }
    	else if(RapAddr==2){ dbg3("3"); if(j<3*sizeB){ RapAddr=100; x=j-2*sizeB;} else{ x=sizeB;}   for(i=0;i<x;i++) buf_rx2[_Size_BufWifi+i]=buf_rx2[_Size_BufWifi+i+2*sizeB];  if(GsmLan==0) buf_rx2[_Size_BufWifi+i]=0; else{ buf_rx2[_Size_BufWifi+i+0]='\x1A';buf_rx2[_Size_BufWifi+i+1]=0; }       }
    	else if(RapAddr==3){ dbg3("4"); if(j<4*sizeB){ RapAddr=100; x=j-3*sizeB;} else{ x=sizeB;}   for(i=0;i<x;i++) buf_rx2[_Size_BufWifi+i]=buf_rx2[_Size_BufWifi+i+3*sizeB];  if(GsmLan==0) buf_rx2[_Size_BufWifi+i]=0; else{ buf_rx2[_Size_BufWifi+i+0]='\x1A';buf_rx2[_Size_BufWifi+i+1]=0; }       }
    	else if(RapAddr==4){ dbg3("5"); if(j<5*sizeB){ RapAddr=100; x=j-4*sizeB;} else{ x=sizeB;}   for(i=0;i<x;i++) buf_rx2[_Size_BufWifi+i]=buf_rx2[_Size_BufWifi+i+4*sizeB];  if(GsmLan==0) buf_rx2[_Size_BufWifi+i]=0; else{ buf_rx2[_Size_BufWifi+i+0]='\x1A';buf_rx2[_Size_BufWifi+i+1]=0; }      }
    	     RapAddr++;
    }
    return 1;
  }




	k=IloscCzujnikow();  k+=4;   //4 bo czas zapisywany jest w 4-rech bajtach
       if (!recorderHasRow(KONIEC_p, k)) {
           strcpy(&buf_rx2[_Size_BufWifi], GsmLan ? "\r\n\x1A" : "\r\n");
           return 2;
       }
    poesdfdfggqqqa:
       sprintf(&buf_rx2[_Size_BufWifi+j],"\r\n");  j+=strlen(&buf_rx2[_Size_BufWifi+j]);
		OdczytPomiarowFlashZewn_p(k,&j);

       if(!recorderHasRow(KONIEC_p, k)){ dbg3("\r\nXXXXXXXXXXXXXXXXXXXXXXX"); goto poesdfdfggqqq_konieca;  }
		if(j < ( sizeB-(22+8*(k/2)) )) goto poesdfdfggqqqa;
		sprintf(buf_p,"\r\nSSS: %d   %d   %d  ",adr_flash_read,  KONIEC_p, j);  dbg3(buf_p);
		if(GsmLan==1){ sprintf(&buf_rx2[_Size_BufWifi+j],"\x1A");  j+=strlen(&buf_rx2[_Size_BufWifi+j]); }
		return 1;

		poesdfdfggqqq_konieca:
		sprintf(buf_p,"\r\nKKK: %d   %d   %d  ",adr_flash_read,  KONIEC_p, j);  dbg3(buf_p);
		if(GsmLan==1){ sprintf(&buf_rx2[_Size_BufWifi+j],"\x1A");  j+=strlen(&buf_rx2[_Size_BufWifi+j]); }
		 buf_rx2[_Size_BufWifi+j]=0;
		 return 2;


}

int OdczytRejTempSmtpWifi(int *pp)
{
   int k,i,j,x;   uint32_t KONIEC_p;   int sizeB;    sizeB=800;    IteracjaFlashZewnOdczyt(&KONIEC_p);

   j=0;

	k=IloscCzujnikow();  k+=4;   //4 bo czas zapisywany jest w 4-rech bajtach
       if (!recorderHasRow(KONIEC_p, k)) {
           *pp = 2; strcpy(&buf_rx2[_Size_BufWifi], "\r\n");
           return 2;
       }
    poesdfdfggqqqa:
		OdczytPomiarowFlashZewn_p(k,&j);
		sprintf(&buf_rx2[_Size_BufWifi+j],"\r\n");  j+=strlen(&buf_rx2[_Size_BufWifi+j]);

       if(!recorderHasRow(KONIEC_p, k)){   goto poesdfdfggqqq_konieca;  }
		if(j < ( sizeB-(22+8*(k/2)) )) goto poesdfdfggqqqa;
		sprintf(buf_p,"\r\nSSS: %d   %d   %d  ",adr_flash_read,  KONIEC_p, j);  dbg3(buf_p);
		*pp=j;
		return 1;

		poesdfdfggqqq_konieca:
		 buf_rx2[_Size_BufWifi+j]=0;
		 *pp=j;   sprintf(buf_p,"\r\nKKKK: %d   %d   %d  ",adr_flash_read,  KONIEC_p, j);  dbg3(buf_p);
		 return 2;


}






void ZapisZdarzenia(char TypZda, int RodzZda, int NrZda)
{
   /* Keep HTTP payloads intact during automation. Longest record is rotation. */
   static uint8_t eventLine[64 + 10 * _Size_wy];
   uint8_t stamp[7];
   int i;
   int p,itx,ss;   itx=0;

    PobierzCzas(stamp);
    if(TypZda==_ZdaTempWilg || TypZda==_ZdaWeZwRo)
        queueMailEvent(TypZda,RodzZda,NrZda,stamp);
	sprintf(&eventLine[itx],"\r\n%c%02d.%02d.%02d %02d:%02d:%02d - ",TypZda,stamp[0],stamp[1],stamp[2],stamp[4],stamp[5],stamp[6]);
	itx+=strlen(&eventLine[itx]);

	    p=NrZda;
/*#ifdef _LoRa
	    if(TypZda==_ZdaLoRa)
	    {
	    	if((p==5)||(p==22)||(p==23))
	    	{
	    		     if(p==5)  sprintf(&buf_p[150]," portiernia");
	    		else if(p==22) sprintf(&buf_p[150]," pokoj");
	    		else if(p==23) sprintf(&buf_p[150]," sekretariat");
	    		p=5;
	    	}
	    	else if(p==21) sprintf(&buf_p[150]," sekretariat");
	    	else           sprintf(&buf_p[150]," portiernia");

	    	     if(p==1) sprintf(&buf_p[100]," 'Olimp'");
	    	else if(p==2) sprintf(&buf_p[100]," 'Babilon'");
	    	else if(p==3) sprintf(&buf_p[100]," 'Akropol'");
	    	else if(p==4) sprintf(&buf_p[100]," 'Filutek'");
	    	else if(p==5) sprintf(&buf_p[100]," 'Strumyk'");
	    	else if(p==6) sprintf(&buf_p[100]," 'Bratek'");
	    	else if(p==7) sprintf(&buf_p[100]," 'Zascianek'");
	    	else if(p==8) sprintf(&buf_p[100]," 'Stokrotka'");
	    	else if(p==9) sprintf(&buf_p[100]," 'Omega'");
	    	else if(p==10) sprintf(&buf_p[100]," 'Hajduczek'");
	    	else if(p==11) sprintf(&buf_p[100]," 'Bonus'");
	    	else if(p==12) sprintf(&buf_p[100]," 'Promyk'");
	    	else if(p==13) sprintf(&buf_p[100]," 'Straszny Dwor'");
	    	else if(p==14) sprintf(&buf_p[100]," 'Kapitol'");
	    	else if(p==15) sprintf(&buf_p[100]," 'Maraton'");
	    	else if(p==16) sprintf(&buf_p[100]," 'Itaka'");
	    	else if(p==17) sprintf(&buf_p[100]," 'Arkadia'");
	    	else if(p==18) sprintf(&buf_p[100]," ");
	    	else if(p==19) sprintf(&buf_p[100]," ");
	    	else if(p==20) sprintf(&buf_p[100]," 'Alfa'");
	    	else if(p==21) sprintf(&buf_p[100]," 'Budynek Administracyjny'");
	    }
#endif*/

//######## -- Restart Ukladu  -- #######################################

	    if(RodzZda==_PogrUrzytk) sprintf(&eventLine[itx],"Uruchamiam Program Uzytkownika");


//######## -- Temperatura Wilgotnosc  -- #######################################

	    else if(RodzZda==_TempPowPmax1)
	    {
	    	if(Const.s_GPIO[  Const.s_Czujki[p].addr_DS[8]-1  ].val==3) wartTemp_odwrotnie_Pt(&buf_p[20],Const.s_Czujki[p].prog_max1 );
	    	else                                                        wartTemp_odwrotnie(   &buf_p[20],Const.s_Czujki[p].prog_max1 );
            sprintf(&eventLine[itx],"%s POWYZEJ %s",Const.s_Czujki[p].nazwa, &buf_p[20]);
	    }
		else if(RodzZda==_TempPowPmax2)
	    {
	    	if(Const.s_GPIO[  Const.s_Czujki[p].addr_DS[8]-1  ].val==3) wartTemp_odwrotnie_Pt(&buf_p[20],Const.s_Czujki[p].prog_max2 );
	    	else                                                        wartTemp_odwrotnie(   &buf_p[20],Const.s_Czujki[p].prog_max2 );
            sprintf(&eventLine[itx],"%s POWYZEJ %s",Const.s_Czujki[p].nazwa, &buf_p[20]);
	    }

		else if(RodzZda==_TempNorm1)
	    {
	    	if(Const.s_GPIO[  Const.s_Czujki[p].addr_DS[8]-1  ].val==3){ wartTemp_odwrotnie_Pt(&buf_p[20],Const.s_Czujki[p].prog_max1 ); wartTemp_odwrotnie_Pt(&buf_p[40],Const.s_Czujki[p].prog_min1 ); }
	    	else                                                       { wartTemp_odwrotnie(   &buf_p[20],Const.s_Czujki[p].prog_max1 ); wartTemp_odwrotnie(   &buf_p[40],Const.s_Czujki[p].prog_min1 ); }
            sprintf(&eventLine[itx],"%s pomiedzy %s i %s",Const.s_Czujki[p].nazwa, &buf_p[20],&buf_p[40]);
	    }
		else if(RodzZda==_TempNorm2)
	    {
	    	if(Const.s_GPIO[  Const.s_Czujki[p].addr_DS[8]-1  ].val==3){ wartTemp_odwrotnie_Pt(&buf_p[20],Const.s_Czujki[p].prog_max2 ); wartTemp_odwrotnie_Pt(&buf_p[40],Const.s_Czujki[p].prog_min2 ); }
	    	else                                                       { wartTemp_odwrotnie(   &buf_p[20],Const.s_Czujki[p].prog_max2 ); wartTemp_odwrotnie(   &buf_p[40],Const.s_Czujki[p].prog_min2 ); }
            sprintf(&eventLine[itx],"%s pomiedzy %s i %s",Const.s_Czujki[p].nazwa, &buf_p[20],&buf_p[40]);
	    }

	    else if(RodzZda==_TempPonPmin1)
	    {
	    	if(Const.s_GPIO[  Const.s_Czujki[p].addr_DS[8]-1  ].val==3) wartTemp_odwrotnie_Pt(&buf_p[20],Const.s_Czujki[p].prog_min1 );
	    	else                                                        wartTemp_odwrotnie(   &buf_p[20],Const.s_Czujki[p].prog_min1 );
            sprintf(&eventLine[itx],"%s PONIZEJ %s",Const.s_Czujki[p].nazwa, &buf_p[20]);
	    }
		else if(RodzZda==_TempPonPmin2)
	    {
	    	if(Const.s_GPIO[  Const.s_Czujki[p].addr_DS[8]-1  ].val==3) wartTemp_odwrotnie_Pt(&buf_p[20],Const.s_Czujki[p].prog_min2 );
	    	else                                                        wartTemp_odwrotnie(   &buf_p[20],Const.s_Czujki[p].prog_min2 );
            sprintf(&eventLine[itx],"%s PONIZEJ %s",Const.s_Czujki[p].nazwa, &buf_p[20]);
	    }

//######## -- Wejscia WE  -- #######################################

	    else if(RodzZda==_WeZwa) sprintf(&eventLine[itx],"%s %s",Const.s_WE[p].nazwa, Const.s_WE[p].nazwa_zw);
		else if(RodzZda==_WeRoz) sprintf(&eventLine[itx],"%s %s",Const.s_WE[p].nazwa, Const.s_WE[p].nazwa_ro);
		else if(RodzZda==_WeUsz) sprintf(&eventLine[itx],"%s %s",Const.s_WE[p].nazwa, Const.s_WE[p].nazwa_uszk);

//######## -- Termostat  -- #######################################

	   else if(RodzZda==_TermON)  sprintf(&eventLine[itx],"Termostat: %s %s",Const.s_PK[p].nazwa, Const.s_PK[p].nazwa_on);
	   else if(RodzZda==_TermOFF) sprintf(&eventLine[itx],"Termostat: %s %s",Const.s_PK[p].nazwa, Const.s_PK[p].nazwa_of);


//######## -- WEPK  -- #######################################

       else if(RodzZda==_WEPKON)  sprintf(&eventLine[itx],"WE-PK: %s %s",Const.s_PK[p].nazwa, Const.s_PK[p].nazwa_on);
	   else if(RodzZda==_WEPKOFF) sprintf(&eventLine[itx],"WE-PK: %s %s",Const.s_PK[p].nazwa, Const.s_PK[p].nazwa_of);


//######## -- Timer  -- #######################################

	   else if(RodzZda==_TimON)  sprintf(&eventLine[itx],"Timer: %s %s",Const.s_PK[p].nazwa, Const.s_PK[p].nazwa_on);
	   else if(RodzZda==_TimOFF) sprintf(&eventLine[itx],"Timer: %s %s",Const.s_PK[p].nazwa, Const.s_PK[p].nazwa_of);

 //######## -- PK WWW  -- #######################################

	   else if(RodzZda==_PKon)  sprintf(&eventLine[itx],"WY str WWW: %s %s",Const.s_PK[p].nazwa, Const.s_PK[p].nazwa_on);
	   else if(RodzZda==_PKoff) sprintf(&eventLine[itx],"WY str WWW: %s %s",Const.s_PK[p].nazwa, Const.s_PK[p].nazwa_of);

	    //######## -- PK SMS  -- #######################################

           else if(RodzZda==_PKsmson)  sprintf(&eventLine[itx],"WY sms: %s %s",Const.s_PK[p].nazwa, Const.s_PK[p].nazwa_on);
           else if(RodzZda==_PKsmsoff) sprintf(&eventLine[itx],"WY sms: %s %s",Const.s_PK[p].nazwa, Const.s_PK[p].nazwa_of);


  //######## -- Rotacja  -- #######################################

       else if((RodzZda==_RotKon)||(RodzZda==_AllPkOn)||(RodzZda==_AllPkOf))
	   {
               if(RodzZda==_RotKon) sprintf(&eventLine[itx],"Rot: ");
               if(RodzZda==_AllPkOn) sprintf(&eventLine[itx],"Rot Alarm: ");
               if(RodzZda==_AllPkOf) sprintf(&eventLine[itx],"Rot OFF: ");

               itx+=strlen(&eventLine[itx]);

	   	        for(i=0;i<_Size_wy;i++)
	      		    {
                        if(!panelVisible(t_wy[i]) || !Const.s_Rot[0].ma[i]) continue;
                        /*   if(t_wy[i]==31) ss=6;   //to dla routi
	   	            else if(t_wy[i]==32) ss=7;
	   	            else if(t_wy[i]==33) ss=8;
	   	            else if(t_wy[i]==21) ss=3;
	   	            else if(t_wy[i]==22) ss=4;
	   	            else if(t_wy[i]==23) ss=5;*/

	   	        	if(Const.s_GPIO[t_wy[i]-1].val==0)    //PK
	      			    {
                            if((Const.s_WY[i/16].val&(1<<(i-16*(i/16))))>0)  sprintf(&eventLine[itx],"PK%d:on   ",t_wy[i]);
                            else                                             sprintf(&eventLine[itx],"PK%d:off  ",t_wy[i]);
	      			    }
	      			    else  if(Const.s_GPIO[t_wy[i]-1].val==8)  //IR
	      			    {
                            if((Const.s_WY[i/16].val&(1<<(i-16*(i/16))))>0)  sprintf(&eventLine[itx],"IR%d:on   ",t_wy[i]);
                            else                                             sprintf(&eventLine[itx],"IR%d:off  ",t_wy[i]);
	      			    }
                        itx+=strlen(&eventLine[itx]);
	      		    }
	    }


    //######## -- Test -- #######################################

	   else if(RodzZda==_Esp1)  sprintf(&eventLine[itx],"ESP NIE ODPOWIADA 111 !!!");
	   else if(RodzZda==_Esp2)  sprintf(&eventLine[itx],"ESP NIE ODPOWIADA 222 !!!");



  //######## --    LoRa  -- #######################################
	//DS-5 "Strumyk"    =>   DS5-portiernia    DS22-pokój(rzekomo 2 lory ale bedzie jedna)    DS23-sekretariat
/*#ifdef _LoRa
       else if(RodzZda==_LoZasBrak)  sprintf(&eventLine[itx],"DS-%d%s%s:  BRAK ZASIEGU",p,&buf_p[100],&buf_p[150]);
       else if(RodzZda==_LoAlarm1){  if(NrZda==21) sprintf(&eventLine[itx],"DS-%d%s%s:  ALARM WLAMANIOWY",p,&buf_p[100],&buf_p[150]);  else sprintf(&eventLine[itx],"DS-%d%s%s:  ALARM I st.",p,&buf_p[100],&buf_p[150]);   }
       else if(RodzZda==_LoAlarm2)   sprintf(&eventLine[itx],"DS-%d%s%s:  ALARM II st.",p,&buf_p[100],&buf_p[150]);
       else if(RodzZda==_LoNapad){    if(NrZda==23) sprintf(&eventLine[itx],"DS-%d%s%s:  NAPAD",p,&buf_p[100],&buf_p[150]);  else sprintf(&eventLine[itx],"DS-%d%s%s:  NAPAD",p,&buf_p[100],&buf_p[150]);   }
       else if(RodzZda==_LoAlarm1o){   if(NrZda==21) sprintf(&eventLine[itx],"DS-%d%s%s:  alarm wlamaniowy odwolany",p,&buf_p[100],&buf_p[150]);  else sprintf(&eventLine[itx],"DS-%d%s%s:  alarm I st. odwolany",p,&buf_p[100],&buf_p[150]);   }
       else if(RodzZda==_LoAlarm2o)   sprintf(&eventLine[itx],"DS-%d%s%s:  alarm II st. odwolany",p,&buf_p[100],&buf_p[150]);
       else if(RodzZda==_LoNapado){   if(NrZda==23) sprintf(&eventLine[itx],"DS-%d%s%s:  napad odwolany",p,&buf_p[100],&buf_p[150]);  else sprintf(&eventLine[itx],"DS-%d%s%s:  napad odwolany",p,&buf_p[100],&buf_p[150]);   }
       else if(RodzZda==_LoObiektOdw)  sprintf(&eventLine[itx],"DS-%d%s%s:  Manualne odwolanie alarmu",p,&buf_p[100],&buf_p[150]);
#endif

*/








	    itx+=strlen(&eventLine[itx]);
	    ZapiszFlash_2_Zewn(&adr_flash_2,eventLine, itx);     IteracjaFlash_2_ZewnZapis(adr_flash_2);

      // dbg3("\r\n");    dbg3(&buf_rx2[_Size_BufWifi]);  dbg3("   ");

}

void ZapiszFlash_2_Zewn(uint32_t* adres, uint8_t* data, uint16_t len)
{
	uint32_t  adr_p,adrr,adr,k1,k2;  uint8_t  buf[256];

	if (*adres > _Zda_Flash_2_Size-4096 || len > _Zda_Flash_2_Size-4096-*adres)
	{    dbg3("\r\nPRZEWIJAM Flash_2 !!!"); *adres=0;
	     AT25SF_2_BlockErase(0); HAL_Delay(200); AT25SF_2_BlockErase(4096); dbg3("  ERASE_2 block 4K for iter. ");
	     adr_flash_2=0; //adr_flash_end=0;  adr_flash_start=0;
	     Const.s_Rap[0].start_zd= 0;         delay_funkc[6]=1;
	     return;
	}

	adr=*adres;    adr_p= 256*(adr/256);    adrr= adr_p+256-adr;

	NRF_Start();

	k1= (adr+  0)/4096;
	k2= (adr+len)/4096;

	if(k1<k2 && adr+len < _Zda_Flash_2_Size-4096){ AT25SF_2_BlockErase(4096+4096*k2); HAL_Delay(500); dbg3("\r\nERASE_2 block 4K "); }

	AT25SF_2_ReadArray(4096+adr_p, buf, 256 );

	if(len<=adrr)
	{	AT25SF_2_PageProgram(4096+adr, data, len );
	}
	else
	{   AT25SF_2_PageProgram(4096+adr, data, adrr );
        AT25SF_2_PageProgram(4096+adr_p+256, &data[adrr], len-adrr );
	}
	*adres+=len;

	NRF_Stop();
}

void ZapisSesjiSMTP(char *data, int len, uint32_t *it)
{
    /* Reserve the complete record before committing its length. */
    if (len <= 0 || *it > (_Sesja_SMTP_Size) - 4 ||
        (uint32_t)len > (_Sesja_SMTP_Size) - 4 - *it) return;
    uint8_t header[2] = { len >> 8, len };
    uint32_t addr = _Sesja_SMTP_Start + 2 + *it;
    ZapiszFlash_3_Zewn(&addr, header, 2);
    ZapiszFlash_3_Zewn(&addr, (uint8_t *)data, len);
    *it += 2 + len;
}

void ZapisSesjiLogGSM(char *data, int len, uint32_t *it)
{
    if (len <= 0 || *it > (_Log_GSM_Size) ||
        (uint32_t)len > (_Log_GSM_Size) - *it) return;
    uint32_t addr = _Log_GSM_Start + *it;
    ZapiszFlash_3_Zewn(&addr, (uint8_t *)data, len);
    *it += len;
}

void ZapiszFlash_3_Zewn(uint32_t* adres, uint8_t* data, uint16_t len)
{
    uint8_t buf[256];
    uint32_t adr = *adres;
    if (adr > _Zda_Flash_3_Size - 4096 ||
        len > _Zda_Flash_3_Size - 4096 - adr) {
        dbg3("\r\nKONIEC Flash_3 !!!");
        return;
    }

    NRF_Start();
    uint32_t end = adr + len;
    for (uint32_t block = (adr / 4096 + 1) * 4096; block <= end; block += 4096) {
        /* Filling the final log sector must not erase the next partition. */
        if (block == end && (block == (_Etr_godz_Start) || block == (_Obraz_Start))) break;
        AT25SF_3_BlockErase(block);
        HAL_Delay(100);
        dbg3("\r\nERASE_3 block 4K ");
    }
    AT25SF_3_ReadArray(adr & ~255u, buf, 256);
    /* AT25SF page program wraps within the selected 256-byte page. */
    while (adr < end) {
        uint32_t n = 256 - (adr & 255);
        if (n > end - adr) n = end - adr;
        AT25SF_3_PageProgram(adr, data, n);
        data += n;
        adr += n;
    }
    *adres = end;
    NRF_Stop();
}
