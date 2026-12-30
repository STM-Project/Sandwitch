/*
 * lcd.c
 *
 *  Created on: 6 kwi 2017
 *      Author: Elektronika RM
 */


#include "stm32f1xx_hal.h"
#include "lcd.h"
#include "define.h"
#include "st7735/fonts.h"
#include "st7735/st7735.h"



#define LCD_DC			GPIO_PIN_8   //GPIOB
#define LCD_CE			GPIO_PIN_1    //GPIOE
#define LCD_RST			GPIO_PIN_9    //GPIOB

#define TM_GPIO_SetPinLow(GPIOx, GPIO_Pin)			((GPIOx)->BSRR = (uint32_t)(((uint32_t)GPIO_Pin) << 16))
#define TM_GPIO_SetPinHigh(GPIOx, GPIO_Pin)			((GPIOx)->BSRR = (uint32_t)(GPIO_Pin))


char tabwsklcdwy[_Size_wy],tabwsklcdwe[_Size_we];

int TempKolorEkr(int nr)
{
	int a; char b;
	b=KolorTemp(nr);
	if(b==0x31)      a=ST7735_RED;
	else if(b==0x32) a=ST7735_COLOR565(0x40, 0x40, 0xFF);
	else             a=ST7735_WHITE;
  return a;
}

int IloscWE()
{
	int i,j,k;  k=0;

	for(i=0;i<_Size_we;i++)
	{
		if(Const.s_GPIO[t_we[i]-1].val==4) k++;
	}
	return k;
}
int IloscWY()
{
	int i,j,k;  k=0;

	for(i=0;i<_Size_wy;i++)
	{
		if((Const.s_GPIO[t_wy[i]-1].val==0)||(Const.s_GPIO[t_wy[i]-1].val==10)||(Const.s_GPIO[t_wy[i]-1].val==11)||(Const.s_GPIO[t_wy[i]-1].val==8))  k++;
	}
	return k;
}

// Tiles already paint their entire rectangles. Clear only the uncovered
// strips and unused cells, including the last odd row and empty screens.
static void clearGridGaps(int cells, int height)
{
    int gap = height == 90 ? 30 : height == 50 ? 10 : 5;
    int y = height == 30 ? 0 : gap / 2;
    if (y) ST7735_FillRectangle(0, 0, ST7735_WIDTH, y, ST7735_BLACK);
    while (cells > 0 && y < ST7735_HEIGHT) {
        if (height != 90) {
            ST7735_FillRectangle(155, y, cells == 1 ? 165 : 10, height, ST7735_BLACK);
            --cells;
        }
        --cells;
        y += height;
        if (y < ST7735_HEIGHT)
            ST7735_FillRectangle(0, y, ST7735_WIDTH, gap, ST7735_BLACK);
        y += gap;
    }
    if (y < ST7735_HEIGHT)
        ST7735_FillRectangle(0, y, ST7735_WIDTH, ST7735_HEIGHT-y, ST7735_BLACK);
}

// Full DrawWindowPK tile including caption. Zero width encodes 320 px.
static struct { uint8_t x,y,w,h,port; } buttons[_Size_wy];
static int buttonPage;
static struct { uint8_t x,y,w,h,index,port; } sensors[14];
static unsigned sensorCount;
static void sensorBox(int x,int y,int w,int h,int index)
{
    if(sensorCount>=14 || (unsigned)index>=_Size__s_Czujki_info || y+h>240) return;
    unsigned n=sensorCount++;
    sensors[n].x=x;
    sensors[n].y=y;
    sensors[n].w=w==320?0:w;
    sensors[n].h=h;
    sensors[n].index=index;
    sensors[n].port=Const.s_Czujki[index].addr_DS[8];
}
int lcdSensorAt(int x,int y)
{
    if(buttonPage!=Const.s_Poz[0].ekran) return -1;
    for(unsigned n=0;n<sensorCount;n++)
        if((unsigned)(x-sensors[n].x)<(sensors[n].w?sensors[n].w:320u) &&
           (unsigned)(y-sensors[n].y)<sensors[n].h &&
           sensors[n].port==Const.s_Czujki[sensors[n].index].addr_DS[8])
            return sensors[n].index;
    return -1;
}
static void resetButtons(void)
{
    sensorCount=0;
    buttonPage=Const.s_Poz[0].ekran;
    for(int i=0;i<_Size_wy;i++) buttons[i].port=0;
}
static void registerButton(int i,int x,int y,int w,int h)
{
    int port=t_wy[i];
    if(port<1 || port>_Size__s_gpio || y+h>240) return;
    int mode=Const.s_GPIO[port-1].val;
    if(mode!=0 && mode!=8 && mode!=10 && mode!=11) return;
    buttons[i].x=x;
    buttons[i].y=y;
    buttons[i].w=w==320?0:w;
    buttons[i].h=h;
    buttons[i].port=port;
}
int lcdButtonAt(int x,int y)
{
    if(buttonPage!=Const.s_Poz[0].ekran) return -1;
    for(int i=0;i<_Size_wy;i++)
        if(buttons[i].port && buttons[i].port==t_wy[i] &&
           (unsigned)(x-buttons[i].x)<(buttons[i].w?buttons[i].w:320u) &&
           (unsigned)(y-buttons[i].y)<buttons[i].h) return i;
    return -1;
}

static void gridPosition(int index, int height)
{
    Xtft = height == 90 ? 0 : (index%2)*165;
    Ytft = height == 90 ? 15+120*index :
           height == 30 ? 35*(index/2) : 5+60*(index/2);
}

static void drawIO(int first, int h, int limit)
{
    if (first) resetButtons();
    int k = 0;
    for (int i=0; i<_Size_we && k<limit; ++i) {
        if (Const.s_GPIO[t_we[i]-1].val != 4) continue;
        int state = !!(Var.we[i/16] & (1u << (i%16)));
        if (first || tabwsklcdwe[i] != state) {
            gridPosition(k,h);
            (h == 30 ? DrawWindowWESmall : DrawWindowWE)(Xtft,Ytft,155,h,
                state ? Const.s_WE[i].nazwa_ro : Const.s_WE[i].nazwa_zw,
                state ? ST7735_WHITE : ST7735_RED,Const.s_WE[i].nazwa);
            tabwsklcdwe[i] = state;
        }
        ++k;
    }
    for (int i=0; i<_Size_wy && k<limit; ++i) {
        int mode = Const.s_GPIO[t_wy[i]-1].val;
        if (mode != 0 && mode != 8 && mode != 10 && mode != 11) continue;
        int state = !!(Const.s_WY[i/16].val & (1u << (i%16)));
        if (first || tabwsklcdwy[i] != state) {
            gridPosition(k,h);
            if (first) registerButton(i,Xtft,Ytft,155,h);
            DrawWindowPK(Xtft,Ytft,155,h,state ? Const.s_PK[i].nazwa_on : Const.s_PK[i].nazwa_of,
                         state ? ST7735_WHITE : ST7735_BLACK,Const.s_PK[i].nazwa,!first);
            tabwsklcdwy[i] = state;
        }
        ++k;
    }
    if (first) clearGridGaps(k,h);
}

void EkranLcdZegarStart(void) { drawIO(1,50,8); }
void EkranLcdZegar(void) { drawIO(0,50,8); }
void EkranLcdZegarStartSmall(int ile) { drawIO(1,30,ile); }
void EkranLcdZegarSmall(int ile) { drawIO(0,30,ile); }

static void drawTemps(int first, int h, int limit)
{
    if (first) resetButtons();
    int k = 0, w = h == 90 ? 320 : 155;
    // Keep paired temperature/humidity sensors first on both draw and refresh.
    for (int pass=0; pass<2; ++pass) {
        for (int i=0; i<_Size__s_gpio && k<limit; ++i) {
            int mode = Const.s_GPIO[i].val;
            if (pass ? (mode != 2 && mode != 3) : mode != 9) continue;
            int j = WyszukajNrCzujkiDlaPortu(i+1);
            if (j == -1) continue;
            for (int rh=0; rh<=(mode==9) && k<limit; ++rh) {
                if (rh) j = WyszukajNrCzujkiDlaPortu_2(i+1);
                if (j == -1) break;
                char *v = (char *)&buf_p[rh ? 60 : 50];
                if (mode == 3) {
                    wartTemp_odwrotnie_Pt_http(v,Var.value[j]);
                    korekta_Pt_lcd(v);
                } else {
                    wartTemp_odwrotnie(v,Var.value[j]);
                    if (!rh) korekta_lcd(v);
                    else {
                        v[0] = v[3] = ' ';
                        v[4] = '%';
                        v[5] = 0;
                    }
                }
                if (first) {
                    gridPosition(k,h);
                    sensorBox(Xtft,Ytft,w,h,j);
                    XYpom[k] = DrawSensor(Xtft,Ytft,w,h,v,TempKolorEkr(j),Const.s_Czujki[j].nazwa,mode==3);
                } else {
                    DrawSensor(XYpom[k]>>16,XYpom[k]&65535,w,h,v,TempKolorEkr(j),NULL,mode==3);
                }
                ++k;
            }
        }
    }
    if (first) clearGridGaps(k,h);
}

void EkranLcdTempBigStart(void) { drawTemps(1,90,2); }
void EkranLcdTempBig(void) { drawTemps(0,90,2); }
void EkranLcdTempStart(void) { drawTemps(1,50,8); }
void EkranLcdTemp(void) { drawTemps(0,50,8); }
void EkranLcdTempSmallStart(int ile) { drawTemps(1,30,ile); }
void EkranLcdTempSmall(int ile) { drawTemps(0,30,ile); }

void EkranLcdZgrTempWeWyStart()
{
    resetButtons();
    int i,j,k,f,rrr;
	Xtft=0; Ytft=5;

   // Clear only the gaps and empty slots of the three data rows.
   unsigned used[3]={0};
   ST7735_FillRectangle(0,0,320,5,ST7735_BLACK);
   ST7735_FillRectangle(0,35,320,20,ST7735_BLACK);
   ST7735_FillRectangle(0,105,320,10,ST7735_BLACK);
   ST7735_FillRectangle(0,165,320,10,ST7735_BLACK);
   ST7735_FillRectangle(0,225,320,15,ST7735_BLACK);
   k=0;
   PobierzCzas(buf_p);
   sprintf(&buf_p[50],"%02d.%02d.%02d  %02d:%02d:%02d    GSM:%s",buf_p[0],buf_p[1],buf_p[2],buf_p[4],buf_p[5],buf_p[6],zasieg_gsm);
   XYpom[k]=DrawWindowTempSmallZegar(Xtft,Ytft,320,30,&buf_p[50],ST7735_MAGENTA,"Zegar czasu systemowego          Zasieg"); k++;
   Ytft+=50;

    if(IloscCzujnikow()/2>1) rrr=155;   else rrr=320;
     f=0;
	  for(i=0;i<_Size__s_gpio;i++)  //Temp i RHU
	  {
		j= WyszukajNrCzujkiDlaPortu(i+1);
		if(j!=-1)
		{
		    if(Const.s_GPIO[i].val==9)
			{
		    	wartTemp_odwrotnie(&buf_p[50],Var.value[j]);  korekta_lcd(&buf_p[50]);
                used[0] |= (Xtft ? 4u : 1u);
                sensorBox(Xtft,Ytft,155,50,j);
                XYpom[k]=DrawSensor(Xtft,Ytft,155,50,&buf_p[50],TempKolorEkr(j),Const.s_Czujki[j].nazwa,0);  k++;
		    	if((f%2)==0){ Xtft=165; }  else{  Xtft=0; Ytft+=60;  }
		    	f++; if(f>1) goto omin23434dd;

		    	j= WyszukajNrCzujkiDlaPortu_2(i+1);
		    	if(j!=-1)
		    	{
		    		wartTemp_odwrotnie(&buf_p[60],Var.value[j]);  buf_p[60]=' ';buf_p[63]=' ';buf_p[64]='%';buf_p[65]=0;
                used[0] |= (Xtft ? 4u : 1u);
                sensorBox(Xtft,Ytft,155,50,j);
                XYpom[k]=DrawSensor(Xtft,Ytft,155,50,&buf_p[60],TempKolorEkr(j),Const.s_Czujki[j].nazwa,0);  k++;
			    	if((f%2)==0){ Xtft=165; }  else{  Xtft=0; Ytft+=60;  }
			    	f++; if(f>1) goto omin23434dd;
		    	}
			}
		}
	  }
	  f=0;
	  for(i=0;i<_Size__s_gpio;i++)  //Temp
	  {
		j= WyszukajNrCzujkiDlaPortu(i+1);
	    if(j!=-1)
		{
		    if(Const.s_GPIO[i].val==2)
			{
		    	wartTemp_odwrotnie(&buf_p[50],Var.value[j]);  korekta_lcd(&buf_p[50]);     // if(rrr==320) sprintf(&buf_p[100],"%s 'C", &buf_p[50]); else sprintf(&buf_p[100],"%s", &buf_p[50]);
                used[0] |= rrr == 320 ? 7u : (Xtft ? 4u : 1u);
                sensorBox(Xtft,Ytft,rrr,50,j);
                XYpom[k]=DrawSensor(Xtft,Ytft,rrr,50,&buf_p[50],TempKolorEkr(j),Const.s_Czujki[j].nazwa,0);  k++;
		    	if((f%2)==0){ Xtft=165; }  else{  Xtft=0; Ytft+=60;  }
		    	f++; if(f>1) goto omin23434dd;
			}
		    else if(Const.s_GPIO[i].val==3)
			{
		    	wartTemp_odwrotnie_Pt_http(&buf_p[50],Var.value[j]); korekta_Pt_lcd(&buf_p[50]);   //  if(rrr==320) sprintf(&buf_p[100],"%s 'C", &buf_p[50]); else sprintf(&buf_p[100],"%s", &buf_p[50]);
                used[0] |= rrr == 320 ? 7u : (Xtft ? 4u : 1u);
                sensorBox(Xtft,Ytft,rrr,50,j);
                XYpom[k]=DrawSensor(Xtft,Ytft,rrr,50,&buf_p[50],TempKolorEkr(j),Const.s_Czujki[j].nazwa,1);  k++;
		    	if((f%2)==0){ Xtft=165; }  else{  Xtft=0; Ytft+=60;  }
		    	f++; if(f>1) goto omin23434dd;

			}
		}
	  }
	  omin23434dd:

	   if(IloscWE()>1) rrr=155;   else rrr=320;
	     f=0;  Xtft=0; Ytft=5+50+60;
		 for(i=0;i<_Size_we;i++)
		 {  if(Const.s_GPIO[t_we[i]-1].val==4)  //WE
		    {
			   if((Var.we[i/16]&(1<<(i-16*(i/16))))>0){
			      used[1] |= rrr == 320 ? 7u : (Xtft ? 4u : 1u);
                DrawWindowWE(Xtft,Ytft,rrr,50,Const.s_WE[i].nazwa_ro,ST7735_WHITE,Const.s_WE[i].nazwa); tabwsklcdwe[i]=1; }
			   else{
				  used[1] |= rrr == 320 ? 7u : (Xtft ? 4u : 1u);
                DrawWindowWE(Xtft,Ytft,rrr,50,Const.s_WE[i].nazwa_zw,ST7735_RED,Const.s_WE[i].nazwa); tabwsklcdwe[i]=0; }

			   if((f%2)==0){  Xtft=165;    }  else{  Xtft=0; Ytft+=60;  }
			   f++;   if(f>1) goto omin23434ddwe;
		    }
		 }

		 omin23434ddwe:

	   if(IloscWY()>1) rrr=155;   else rrr=320;
		 f=0;   Xtft=0; Ytft=5+50+60+60;
		 for(i=0;i<_Size_wy;i++)  //WY
	 	 {     if((Const.s_GPIO[t_wy[i]-1].val==0)||(Const.s_GPIO[t_wy[i]-1].val==10)||(Const.s_GPIO[t_wy[i]-1].val==11)||(Const.s_GPIO[t_wy[i]-1].val==8))   //WY i IR
	 		   {
               registerButton(i,Xtft,Ytft,rrr,50);
               if((Const.s_WY[i/16].val&(1<<(i-16*(i/16))))>0){
				      used[2] |= rrr == 320 ? 7u : (Xtft ? 4u : 1u);
                DrawWindowPK(Xtft,Ytft,rrr,50,Const.s_PK[i].nazwa_on,ST7735_WHITE,Const.s_PK[i].nazwa, 0); tabwsklcdwy[i]=1; }
	 			   else{
				      used[2] |= rrr == 320 ? 7u : (Xtft ? 4u : 1u);
                DrawWindowPK(Xtft,Ytft,rrr,50,Const.s_PK[i].nazwa_of,ST7735_BLACK,Const.s_PK[i].nazwa, 0); tabwsklcdwy[i]=0; }

				   if((f%2)==0){  Xtft=165;    }  else{  Xtft=0; Ytft+=60;  }
				   f++;   if(f>1) goto omin23434ddwedfdf;
	 		   }
	 	 }

		 omin23434ddwedfdf:
		 for(int row=0; row<3; ++row) {
             int y=55+60*row;
             if(!(used[row]&1)) ST7735_FillRectangle(0,y,155,50,ST7735_BLACK);
             if(!(used[row]&2)) ST7735_FillRectangle(155,y,10,50,ST7735_BLACK);
             if(!(used[row]&4)) ST7735_FillRectangle(165,y,155,50,ST7735_BLACK);
         }

}

void EkranLcdZgrTempWeWy()
{
	int i,j,k,f,color,rrr;   Xtft=0;  Ytft=5;

			k=0;    if(IloscCzujnikow()/2>1) rrr=155;   else rrr=320;

			   f=0;
			   PobierzCzas(buf_p);  RRRRRWIFI();
			   sprintf(&buf_p[50],"%02d.%02d.%02d  %02d:%02d:%02d    GSM:%s",buf_p[0],buf_p[1],buf_p[2],buf_p[4],buf_p[5],buf_p[6],zasieg_gsm);
			   ST7735_WriteString(XYpom[k]>>16 , XYpom[k], &buf_p[50] , Font_11x18, ST7735_MAGENTA, ST7735_COLOR565(0x20,0x20,0x20));   k++;
			   Ytft+=50;

			                   f=0;
			                      for(i=0;i<_Size__s_gpio;i++)  //Temp i RHU
								  {
									j= WyszukajNrCzujkiDlaPortu(i+1);
									if(j!=-1)
									{
									    if(Const.s_GPIO[i].val==9)
										{
									    	wartTemp_odwrotnie(&buf_p[50],Var.value[j]);  korekta_lcd(&buf_p[50]);
									    	ST7735_WriteString(XYpom[k]>>16 , XYpom[k], &buf_p[50] , Font_16x26, TempKolorEkr(j), ST7735_COLOR565(0x20,0x20,0x20));
									    	ST7735_WriteString((XYpom[k]>>16)+85, XYpom[k]+6, "`C",   Font_11x18, ST7735_COLOR565(0x90,0x90,0x90), ST7735_COLOR565(0x20,0x20,0x20));
									    	if((f%2)==0){ Xtft=165; }  else{  Xtft=0; Ytft+=60; }
			                                k++;  f++; if(f>1) goto omin23434dd1;
									    	j= WyszukajNrCzujkiDlaPortu_2(i+1);
									    	if(j!=-1)
									    	{
									    		wartTemp_odwrotnie(&buf_p[60],Var.value[j]);   buf_p[60]=' ';buf_p[63]=0;
										    	ST7735_WriteString(XYpom[k]>>16 , XYpom[k], &buf_p[60] , Font_16x26, TempKolorEkr(j), ST7735_COLOR565(0x20,0x20,0x20));
										    	buf_p[180]='%';buf_p[181]=0; ST7735_WriteString((XYpom[k]>>16)+58, XYpom[k]+6, &buf_p[180],   Font_11x18, ST7735_COLOR565(0x90,0x90,0x90), ST7735_COLOR565(0x20,0x20,0x20));
										    	if((f%2)==0){ Xtft=165; }  else{  Xtft=0; Ytft+=60; }
				                                k++;   f++; if(f>1) goto omin23434dd1;
									    	}
										}
									}
								  }
			                      f=0;
								  for(i=0;i<_Size__s_gpio;i++)  //Temp
								  {
									j= WyszukajNrCzujkiDlaPortu(i+1);
								    if(j!=-1)
									{
									    if(Const.s_GPIO[i].val==2)
										{
									    	wartTemp_odwrotnie(&buf_p[50],Var.value[j]);  korekta_lcd(&buf_p[50]);      //if(rrr==320) sprintf(&buf_p[100],"%s 'C", &buf_p[50]); else sprintf(&buf_p[100],"%s", &buf_p[50]);
									    	ST7735_WriteString(XYpom[k]>>16 , XYpom[k], &buf_p[50] , Font_16x26, TempKolorEkr(j), ST7735_COLOR565(0x20,0x20,0x20));
									    	ST7735_WriteString((XYpom[k]>>16)+85, XYpom[k]+6, "`C",   Font_11x18, ST7735_COLOR565(0x90,0x90,0x90), ST7735_COLOR565(0x20,0x20,0x20));
									    	if((f%2)==0){ Xtft=165; }  else{  Xtft=0; Ytft+=60; }
			                                k++;   f++; if(f>1) goto omin23434dd1;
										}
									    else if(Const.s_GPIO[i].val==3)
										{
									    	wartTemp_odwrotnie_Pt_http(&buf_p[50],Var.value[j]); korekta_Pt_lcd(&buf_p[50]);     // if(rrr==320) sprintf(&buf_p[100],"%s 'C", &buf_p[50]); else sprintf(&buf_p[100],"%s", &buf_p[50]);
									    	ST7735_WriteString(XYpom[k]>>16 , XYpom[k], &buf_p[50] , Font_16x26, TempKolorEkr(j), ST7735_COLOR565(0x20,0x20,0x20));
									    	ST7735_WriteString((XYpom[k]>>16)+70, XYpom[k]+6, "`C",   Font_11x18, ST7735_COLOR565(0x90,0x90,0x90), ST7735_COLOR565(0x20,0x20,0x20));
									    	if((f%2)==0){ Xtft=165; }  else{  Xtft=0; Ytft+=60; }
			                                k++;   f++; if(f>1) goto omin23434dd1;
										}
									}
								  }

								  omin23434dd1:

								  if(IloscWE()>1) rrr=155;   else rrr=320;
								   f=0;   Xtft=0; Ytft=5+50+60;
									 for(i=0;i<_Size_we;i++)
									 {  if(Const.s_GPIO[t_we[i]-1].val==4)  //WE
									 	{
										   if((Var.we[i/16]&(1<<(i-16*(i/16))))>0){
										      if(tabwsklcdwe[i]==0){ DrawWindowWE(Xtft,Ytft,rrr,50,Const.s_WE[i].nazwa_ro,ST7735_WHITE,Const.s_WE[i].nazwa); tabwsklcdwe[i]=1;}
										   }
										   else{
											  if(tabwsklcdwe[i]==1){ DrawWindowWE(Xtft,Ytft,rrr,50,Const.s_WE[i].nazwa_zw,ST7735_RED,Const.s_WE[i].nazwa); tabwsklcdwe[i]=0;}
										   }

										   if((f%2)==0){ Xtft=165; }  else{  Xtft=0; Ytft+=60; }
										   f++;   if(f>1) goto omin23434ddwedfdfffff3;
									   }
									}
									omin23434ddwedfdfffff3:

									if(IloscWY()>1) rrr=155;   else rrr=320;
									f=0;  Xtft=0; Ytft=5+50+60+60;
									for(i=0;i<_Size_wy;i++)  //WY
									{  if((Const.s_GPIO[t_wy[i]-1].val==0)||(Const.s_GPIO[t_wy[i]-1].val==10)||(Const.s_GPIO[t_wy[i]-1].val==11)||(Const.s_GPIO[t_wy[i]-1].val==8))   //WY i IR
									   {
										   if((Const.s_WY[i/16].val&(1<<(i-16*(i/16))))>0){
										      if(tabwsklcdwy[i]==0){ DrawWindowPK(Xtft,Ytft,rrr,50,Const.s_PK[i].nazwa_on,ST7735_WHITE,Const.s_PK[i].nazwa, 1); tabwsklcdwy[i]=1;}
										   }
										   else{
											  if(tabwsklcdwy[i]==1){ DrawWindowPK(Xtft,Ytft,rrr,50,Const.s_PK[i].nazwa_of,ST7735_BLACK,Const.s_PK[i].nazwa, 1); tabwsklcdwy[i]=0;}
										   }

										   if((f%2)==0){ Xtft=165; }  else{  Xtft=0; Ytft+=60; }
										   f++;   if(f>1) goto omin23434ddwedfdfffff;
									   }
									}

									omin23434ddwedfdfffff:
									asm("nop");

}










uint8_t s(uint8_t data)
{
	unsigned char ttt,i,j;
    ttt=0;

	        for(i=0;i<8;i++)
			{
		       if((data&0x80)==0x80)  TM_GPIO_SetPinHigh(GPIOB, GPIO_PIN_4);    //SDI
		       else TM_GPIO_SetPinLow(GPIOB, GPIO_PIN_4);    //SDI

			   data = data << 1;

			   TM_GPIO_SetPinHigh(GPIOB, GPIO_PIN_6);    //SCK

			   ttt = ttt << 1;
               asm("nop");asm("nop");asm("nop");
               asm("nop");asm("nop");asm("nop");
               asm("nop");asm("nop");asm("nop");


			   TM_GPIO_SetPinLow(GPIOB, GPIO_PIN_6);    //SCK
               asm("nop");asm("nop");asm("nop");
               asm("nop");asm("nop");asm("nop");
               asm("nop");asm("nop");asm("nop");

			}

	        return ttt;
}

/*
uint8_t s(uint8_t byte)
{
	// poczekaj az bufor nadawczy bedzie wolny
	while (SPI_I2S_GetFlagStatus(SPI1, SPI_I2S_FLAG_TXE) == RESET);
	SPI_I2S_SendData(SPI1, byte);

	// poczekaj na dane w buforze odbiorczym
	while (SPI_I2S_GetFlagStatus(SPI1, SPI_I2S_FLAG_RXNE) == RESET);
	return SPI_I2S_ReceiveData(SPI1);
}
*/
void lcd_reset()
{
	HAL_GPIO_WritePin(GPIOB, LCD_RST, GPIO_PIN_RESET);
	asm("nop");asm("nop");asm("nop");asm("nop");asm("nop");asm("nop");asm("nop");asm("nop");
	HAL_GPIO_WritePin(GPIOB, LCD_RST, GPIO_PIN_SET);
}

void lcd_init()
{
	lcd_start();
	lcd_cmd(0x21);
   	lcd_cmd(0x14);
   	lcd_cmd(0x80 | 0x3B); //Ustawienie kontrastu
   	lcd_cmd(0x20);
   	lcd_cmd(0x0c);

	lcd_clear();

	HAL_GPIO_WritePin(GPIOB, LCD_DC, GPIO_PIN_SET);
	HAL_GPIO_WritePin(GPIOE, LCD_CE, GPIO_PIN_RESET);
	lcd_stop();
}

void lcd_init_2()
{
	lcd_start();
	lcd_cmd(0x21);
   	lcd_cmd(0x14);
   	lcd_cmd(0x80 | 0x3B); //Ustawienie kontrastu
   	lcd_cmd(0x20);
   	lcd_cmd(0x0c);
#ifdef _LCD
	lcd_clear2();
#endif
	HAL_GPIO_WritePin(GPIOB, LCD_DC, GPIO_PIN_SET);
	HAL_GPIO_WritePin(GPIOE, LCD_CE, GPIO_PIN_RESET);
	lcd_stop();
}

void lcd_cmd(uint8_t cmd)
{
	lcd_start();
	HAL_GPIO_WritePin(GPIOE, LCD_CE, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOB, LCD_DC, GPIO_PIN_RESET);
	s(cmd);
	HAL_GPIO_WritePin(GPIOE, LCD_CE, GPIO_PIN_SET);
	lcd_stop();
}

void lcd_stop()
{
	HAL_GPIO_WritePin(GPIOE, LCD_CE, GPIO_PIN_SET);
}

void lcd_start()
{
	HAL_GPIO_WritePin(GPIOE, LCD_CE, GPIO_PIN_RESET);
}

void lcd_clear2(void)
{
	int i,j;
	lcd_start();
	HAL_GPIO_WritePin(GPIOB, LCD_DC, GPIO_PIN_SET);
	HAL_GPIO_WritePin(GPIOE, LCD_CE, GPIO_PIN_RESET);
	for (j = 0; j < (84*48 + 3*8+2); j++) s(0);
	HAL_GPIO_WritePin(GPIOE, LCD_CE, GPIO_PIN_SET);
	lcd_stop();
}

void lcd_clear(void)
{
	int i,j;
	lcd_start();
	HAL_GPIO_WritePin(GPIOB, LCD_DC, GPIO_PIN_SET);
	HAL_GPIO_WritePin(GPIOE, LCD_CE, GPIO_PIN_RESET);
#ifdef _LCD
	for (j = 0; j < (84*48 - 7*8-2); j++) s(0);
#endif
#ifndef _LCD
	for (j = 0; j < (84*48); j++) s(0);
#endif
	HAL_GPIO_WritePin(GPIOE, LCD_CE, GPIO_PIN_SET);
	lcd_stop();
}

void NewLineFont12Bold(int size)
{
	lcd_start(); for (int j = 0; j < 84-size*9; j++) s(0);  lcd_stop();
}

void NewLineFont8Bold(int size, int przes)
{
	lcd_start(); for (int j = 0; j < 84+przes-size*8; j++) s(0);  lcd_stop();
}

void NewLineFont18(int size)
{
	lcd_start(); for (int j = 0; j < 84-size*14; j++) s(0);  lcd_stop();
}

void NewLineFont5x7(int size, int przes)
{
	lcd_start(); for (int j = 0; j < 84+przes-size*6; j++) s(0);  lcd_stop();
}

void NewLine(int przes)
{
	lcd_start(); for (int j = 0; j < przes; j++) s(0);  lcd_stop();
}

void StringFont12Bold(char* d, int size)
{
	int i,j;
	lcd_start();
	for (i = 0; i < size; i++)
	{
	        if(d[i]=='A'){ s(0xF8);s(0xFC);s(0x46);s(0x43);s(0x46);s(0xFC);s(0xF8);s(0x00);s(0x00);}
	   else if(d[i]=='B'){ s(0x01);s(0xFF);s(0xFF);s(0x11);s(0x11);s(0xFF);s(0xCE);s(0x00);s(0x00);}
	   else if(d[i]=='C'){ s(0xfc);s(0xfe);s(0x03);s(0x01);s(0x01);s(0x03);s(0x86);s(0x00);s(0x00);}
	   else if(d[i]=='D'){ s(0x01);s(0xff);s(0xff);s(0x01);s(0x03);s(0xfe);s(0xfc);s(0x00);s(0x00);}
	   else if(d[i]=='E'){ s(0x01);s(0xff);s(0xff);s(0x11);s(0x39);s(0x03);s(0x03);s(0x00);s(0x00);}
	   else if(d[i]=='F'){ s(0x01);s(0xff);s(0xff);s(0x11);s(0x39);s(0x03);s(0x03);s(0x00);s(0x00);}
	   else if(d[i]=='G'){ s(0xfc);s(0xf3);s(0x03);s(0x01);s(0x21);s(0x23);s(0x26);s(0x00);s(0x00);}
	   else if(d[i]==' '){ s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);}
	   else if(d[i]=='0'){ s(0xfc);s(0xfe);s(0x03);s(0x31);s(0x31);s(0x03);s(0xfe);s(0xfc);s(0x00);}
	   else if(d[i]=='1'){ s(0x00);s(0x04);s(0x06);s(0xff);s(0xff);s(0x00);s(0x00);s(0x00);s(0x00);}
	   else if(d[i]=='2'){ s(0x82);s(0xc3);s(0x61);s(0x31);s(0x19);s(0x0f);s(0x06);s(0x00);s(0x00);}
	   else if(d[i]=='3'){ s(0x02);s(0x03);s(0x01);s(0x11);s(0x11);s(0xff);s(0xee);s(0x00);s(0x00);}
	   else if(d[i]=='4'){ s(0x70);s(0x78);s(0x4c);s(0x46);s(0xff);s(0xff);s(0x40);s(0x00);s(0x00);}
	   else if(d[i]=='5'){ s(0x1f);s(0x1f);s(0x11);s(0x11);s(0x11);s(0xf1);s(0xe1);s(0x00);s(0x00);}
	   else if(d[i]=='6'){ s(0xfc);s(0xfe);s(0x13);s(0x11);s(0x11);s(0xf1);s(0xe0);s(0x00);s(0x00);}
	   else if(d[i]=='7'){ s(0x03);s(0x03);s(0xe1);s(0xf1);s(0x19);s(0x0f);s(0x07);s(0x00);s(0x00);}
	   else if(d[i]=='8'){ s(0xee);s(0xff);s(0x11);s(0x11);s(0x11);s(0xff);s(0xee);s(0x00);s(0x00);}
	   else if(d[i]=='9'){ s(0x0e);s(0x1f);s(0x11);s(0x11);s(0x11);s(0xff);s(0xfe);s(0x00);s(0x00);}
	   else if(d[i]=='.'){ s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);}
	   else if(d[i]=='+'){ s(0x20);s(0x20);s(0x20);s(0xf8);s(0xf8);s(0x20);s(0x20);s(0x20);s(0x00);}
	   else if(d[i]=='-'){ s(0x20);s(0x20);s(0x20);s(0xf1);s(0xf1);s(0x20);s(0x20);s(0x20);s(0x00);}
    }

	NewLineFont12Bold(size);

    for (i = 0; i < size; i++)
    {
            if(d[i]=='A'){ s(0x03);s(0x03);s(0x00);s(0x00);s(0x00);s(0x03);s(0x03);s(0x00);s(0x00);}
	   else if(d[i]=='B'){ s(0x02);s(0x03);s(0x03);s(0x02);s(0x02);s(0x03);s(0x01);s(0x00);s(0x00);}
	   else if(d[i]=='C'){ s(0x00);s(0x01);s(0x03);s(0x02);s(0x02);s(0x03);s(0x01);s(0x00);s(0x00);}
	   else if(d[i]=='D'){ s(0x02);s(0x03);s(0x03);s(0x02);s(0x03);s(0x01);s(0x00);s(0x00);s(0x00);}
	   else if(d[i]=='E'){ s(0x02);s(0x03);s(0x03);s(0x02);s(0x02);s(0x03);s(0x03);s(0x00);s(0x00);}
	   else if(d[i]=='F'){ s(0x02);s(0x03);s(0x03);s(0x02);s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);}
	   else if(d[i]=='G'){ s(0x00);s(0x01);s(0x03);s(0x02);s(0x02);s(0x01);s(0x03);s(0x00);s(0x00);}
	   else if(d[i]==' '){ s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);}
	   else if(d[i]=='0'){ s(0x00);s(0x01);s(0x03);s(0x02);s(0x02);s(0x03);s(0x01);s(0x00);s(0x00);}
	   else if(d[i]=='1'){ s(0x00);s(0x02);s(0x02);s(0x03);s(0x03);s(0x02);s(0x02);s(0x00);s(0x00);}
	   else if(d[i]=='2'){ s(0x03);s(0x03);s(0x02);s(0x02);s(0x02);s(0x03);s(0x03);s(0x00);s(0x00);}
	   else if(d[i]=='3'){ s(0x01);s(0x03);s(0x02);s(0x02);s(0x02);s(0x03);s(0x01);s(0x00);s(0x00);}
	   else if(d[i]=='4'){ s(0x00);s(0x00);s(0x00);s(0x02);s(0x03);s(0x03);s(0x02);s(0x00);s(0x00);}
	   else if(d[i]=='5'){ s(0x01);s(0x03);s(0x02);s(0x02);s(0x02);s(0x03);s(0x01);s(0x00);s(0x00);}
	   else if(d[i]=='6'){ s(0x01);s(0x03);s(0x02);s(0x02);s(0x02);s(0x03);s(0x01);s(0x00);s(0x00);}
	   else if(d[i]=='7'){ s(0x00);s(0x00);s(0x03);s(0x03);s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);}
	   else if(d[i]=='8'){ s(0x01);s(0x03);s(0x02);s(0x02);s(0x02);s(0x03);s(0x01);s(0x00);s(0x00);}
	   else if(d[i]=='9'){ s(0x00);s(0x02);s(0x02);s(0x02);s(0x03);s(0x01);s(0x00);s(0x00);s(0x00);}
	   else if(d[i]=='.'){ s(0x00);s(0x00);s(0x00);s(0x03);s(0x03);s(0x00);s(0x00);s(0x00);s(0x00);}
	   else if(d[i]=='+'){ s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);}
	   else if(d[i]=='-'){ s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);}
    }
    lcd_stop();
}

void StringFont18(char* d, int size)
{
	int i,j;
	lcd_start();
	for (i = 0; i < size; i++)
	{
	        if(d[i]=='A'){ s(0x00);s(0x00);s(0x00);s(0x80);s(0x60);s(0x18);s(0x03);s(0x1f);s(0xfc);s(0xe0);s(0x80);s(0x00);s(0x00);s(0x00);}
	   else if(d[i]==' '){ s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);}
    }

	NewLineFont18(size);

    for (i = 0; i < size; i++)
    {
            if(d[i]=='A'){ s(0x40);s(0x70);s(0x2c);s(0x06);s(0x02);s(0x02);s(0x02);s(0x02);s(0x02);s(0x07);s(0x4f);s(0x7c);s(0x70);s(0x40);}
	   else if(d[i]==' '){ s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);}
    }
    lcd_stop();
}

void StringFont8Bold(char* d, int size)
{
	int i,j,k;
	lcd_start();
	for (i = 0; i < size; i++)
	{
	        if(d[i]=='A'){ s(0x00);s(0x7e);s(0x7f);s(0x11);s(0x11);s(0x7f);s(0x7e);s(0x00);}
	   else if(d[i]=='B'){ s(0x00);s(0x7f);s(0x7f);s(0x45);s(0x45);s(0x7f);s(0x3a);s(0x00);}
	   else if(d[i]=='0'){ s(0x00);s(0x3e);s(0x7f);s(0x41);s(0x7f);s(0x3e);s(0x00);s(0x00);}
	   else if(d[i]==' '){ s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);s(0x00);}
	   else if(d[i]=='1'){ s(0x00);s(0x02);s(0x7f);s(0x7f);s(0x00);s(0x00);s(0x00);s(0x00);}
	   else if(d[i]=='2'){ s(0x00);s(0x71);s(0x79);s(0x49);s(0x4f);s(0x46);s(0x00);s(0x00);}
	   else if(d[i]=='3'){ s(0x00);s(0x41);s(0x49);s(0x49);s(0x7f);s(0x36);s(0x00);s(0x00);}
	   else if(d[i]=='4'){ s(0x00);s(0x18);s(0x14);s(0x12);s(0x7f);s(0x7f);s(0x00);s(0x00);}
	   else if(d[i]=='5'){ s(0x00);s(0x47);s(0x45);s(0x45);s(0x7d);s(0x38);s(0x00);s(0x00);}
	   else if(d[i]=='6'){ s(0x00);s(0x3e);s(0x7f);s(0x45);s(0x7d);s(0x38);s(0x00);s(0x00);}
	   else if(d[i]=='7'){ s(0x00);s(0x01);s(0x71);s(0x7d);s(0x0f);s(0x03);s(0x00);s(0x00);}
	   else if(d[i]=='8'){ s(0x00);s(0x36);s(0x7f);s(0x49);s(0x7f);s(0x36);s(0x00);s(0x00);}
	   else if(d[i]=='9'){ s(0x00);s(0x0e);s(0x5f);s(0x51);s(0x7f);s(0x3e);s(0x00);s(0x00);}
	   else if(d[i]=='.'){ s(0x00);s(0x60);s(0x60);s(0x00);s(0x00);}
	   else if(d[i]=='+'){ s(0x00);s(0x08);s(0x08);s(0x3e);s(0x08);s(0x08);s(0x00);s(0x00);}
	   else if(d[i]=='-'){ s(0x00);s(0x08);s(0x08);s(0x08);s(0x08);s(0x08);s(0x00);s(0x00);}
	   else if(d[i]==':'){ s(0x00);s(0x6c);s(0x6c);s(0x00);s(0x00);s(0x00);}
	   else if(d[i]=='%'){ s(0x00);s(0x00);s(0x42);s(0x30);s(0x0c);s(0x22);s(0x00);s(0x00);}
    }

	lcd_stop();

}

void StringFont5x7(char* d, int size)
{
  int i,j,k;
  lcd_start();
  for (j = 0; j < size; j++)
  {
	  if(d[j]=='.') k=3; else k=5;
	  for (i = 0; i < k; i++) s(Font5x7[ 5*(d[j]-0x20)+i ]);   s(0x00);
  }
  lcd_stop();
}

void lcd_data(const uint8_t* d, int size)
{
    int i,j;

	lcd_clear();

	HAL_GPIO_WritePin(GPIOB, LCD_DC, GPIO_PIN_SET);
	HAL_GPIO_WritePin(GPIOE, LCD_CE, GPIO_PIN_RESET);


	StringFont5x7("192.168.1.47",12);  NewLineFont5x7(12,3*2);
	NewLineFont5x7(0,0);
	StringFont12Bold("  +29.7",7);  NewLineFont12Bold(7);
	//StringFont8Bold("  +26.5",7);  NewLineFont8Bold(7,1*3);

	StringFont5x7("Temperatura",11);  NewLineFont5x7(11,0);
	StringFont8Bold("      -73.2",11);  //NewLineFont8Bold(8,1*3);


//	StringFont18("AA",2);  NewLineFont18(2);
	//StringFont18("A",1);  NewLineFont18(1);
	//StringFont8Bold("AB",2);  NewLineFont8Bold(2);
	// NewLineFont8Bold(0);
	// StringFont12Bold("ABCD",4);  NewLineFont12Bold(4);
	//StringFont12Bold("DDDDDDD",7);  NewLineFont12Bold(7);

	//StringFont5x7("B@#$%!1234+-_",10);  NewLineFont5x7(10);






	HAL_GPIO_WritePin(GPIOE, LCD_CE, GPIO_PIN_SET);
}
/*
int main(void)
{
	GPIO_InitTypeDef gpio;
	SPI_InitTypeDef spi;

	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOB | RCC_APB2Periph_GPIOC | RCC_APB2Periph_GPIOD, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_SPI1, ENABLE);

	GPIO_StructInit(&gpio);
	gpio.GPIO_Pin = GPIO_Pin_5|GPIO_Pin_7; // SCK, MOSI
	gpio.GPIO_Mode = GPIO_Mode_AF_PP;
	gpio.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &gpio);

	gpio.GPIO_Pin = GPIO_Pin_6; // MISO
	gpio.GPIO_Mode = GPIO_Mode_IN_FLOATING;
	GPIO_Init(GPIOA, &gpio);

	gpio.GPIO_Pin = LCD_DC|LCD_CE|LCD_RST;
	gpio.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_Init(GPIOC, &gpio);
	GPIO_SetBits(GPIOC, LCD_CE|LCD_RST);

	SPI_StructInit(&spi);
	spi.SPI_Mode = SPI_Mode_Master;
	spi.SPI_NSS = SPI_NSS_Soft;
	spi.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_16;
	SPI_Init(SPI1, &spi);
	SPI_Cmd(SPI1, ENABLE);

	lcd_reset();

	lcd_cmd(0x21);
	lcd_cmd(0x14);
	lcd_cmd(0x80 | 0x2f); //Ustawienie kontrastu
	lcd_cmd(0x20);
	lcd_cmd(0x0c);

	lcd_data(logo_mini_mono, sizeof(logo_mini_mono));

	while (1) {}
}
 */
