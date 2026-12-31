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
		if((Const.s_GPIO[t_wy[i]-1].val==1)||(Const.s_GPIO[t_wy[i]-1].val==0)||(Const.s_GPIO[t_wy[i]-1].val==10)||(Const.s_GPIO[t_wy[i]-1].val==11)||(Const.s_GPIO[t_wy[i]-1].val==8))  k++;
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
static struct { uint8_t x,y,w,h,port,mode; } buttons[_Size_wy];
static int buttonPage;
static struct { uint8_t x,y,w,h,index,port; } sensors[14];
static unsigned sensorCount;
// Max 14 tiles, or the clock plus six tiles. Only the LCD uses this cache.
static uint32_t XYpom[FAV_CELLS];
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
    if(mode!=1 && mode!=0 && mode!=8 && mode!=10 && mode!=11) return;
    buttons[i].x=x;
    buttons[i].y=y;
    buttons[i].w=w==320?0:w;
    buttons[i].h=h;
    buttons[i].port=port;
    buttons[i].mode=mode;
}
int lcdButtonAt(int x,int y)
{
    if(buttonPage!=Const.s_Poz[0].ekran) return -1;
    for(int i=0;i<_Size_wy;i++)
        if(buttons[i].port && buttons[i].port==t_wy[i] && buttons[i].mode==Const.s_GPIO[t_wy[i]-1].val &&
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

void dbg3(char *text);
void ST7735_DrawRectangle(uint16_t,uint16_t,uint16_t,uint16_t,uint16_t);
#include "lcd_pwm.inc"

static void drawIO(int first, int h, int limit)
{
    if (first) resetButtons();
    int k = 0;
    for(int i=0;i<_Size_wy && k<limit;i++){
        if(Const.s_GPIO[t_wy[i]-1].val!=1) continue;
        gridPosition(k++,h);
        pwmTile(first,i,Xtft,Ytft,155,h);
    }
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

static void sensorTile(int first,int k,int x,int y,int w,int h,int j,int mode,int rh)
{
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
        sensorBox(x,y,w,h,j);
        XYpom[k] = DrawSensor(x,y,w,h,v,TempKolorEkr(j),Const.s_Czujki[j].nazwa,mode==3);
    } else {
        DrawSensor(XYpom[k]>>16,XYpom[k]&65535,w,h,v,TempKolorEkr(j),NULL,mode==3);
    }
}

static void drawTemps(int first, int h, int limit)
{
    if (first) resetButtons();
    int k = 0, w = h == 90 ? 320 : 155;
    if(limit>FAV_CELLS) limit=FAV_CELLS;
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
                if(first) gridPosition(k,h);
                sensorTile(first,k,Xtft,Ytft,w,h,j,mode,rh);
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

enum { CLOCK_SENSOR, CLOCK_INPUT, CLOCK_OUTPUT };
typedef struct { uint8_t kind,index,mode,rh; } ClockTile;
typedef struct { ClockTile row[3][2],extra[4]; uint8_t count[3],spare; } ClockLayout;

static void clockAdd(ClockLayout *l,ClockTile tile)
{
    int r=tile.kind;
    if(l->count[r]<2) l->row[r][l->count[r]++]=tile;
    else if(l->spare<4) l->extra[l->spare++]=tile;
}

static void clockLayout(ClockLayout *l)
{
    for(int i=0;i<_Size_wy;i++)
        if(Const.s_GPIO[t_wy[i]-1].val==1)
            clockAdd(l,(ClockTile){CLOCK_OUTPUT,i,1,0});
    // Reserve each category's own row before distributing surplus tiles.
    for(int i=0;i<_Size_wy;i++){
        int m=Const.s_GPIO[t_wy[i]-1].val;
        if(m==0 || m==8 || m==10 || m==11)
            clockAdd(l,(ClockTile){CLOCK_OUTPUT,i,m,0});
    }
    for(int pass=0;pass<2;pass++){
        for(int i=0;i<_Size__s_gpio;i++){
            int m=Const.s_GPIO[i].val;
            if(pass ? (m!=2 && m!=3) : m!=9) continue;
            int j=WyszukajNrCzujkiDlaPortu(i+1);
            if(j<0) continue;
            clockAdd(l,(ClockTile){CLOCK_SENSOR,j,m,0});
            if(m==9){
                j=WyszukajNrCzujkiDlaPortu_2(i+1);
                if(j>=0) clockAdd(l,(ClockTile){CLOCK_SENSOR,j,m,1});
            }
        }
    }
    for(int i=0;i<_Size_we;i++)
        if(Const.s_GPIO[t_we[i]-1].val==4)
            clockAdd(l,(ClockTile){CLOCK_INPUT,i,4,0});
    int next=0;
    for(int r=0;r<3;r++){
        if(l->count[r]) continue;
        while(l->count[r]<2 && next<l->spare)
            l->row[r][l->count[r]++]=l->extra[next++];
    }
}

static void drawClockHeader(int first)
{
    if(first){
        resetButtons();
        ST7735_FillRectangle(0,0,320,5,ST7735_BLACK);
        ST7735_FillRectangle(0,35,320,20,ST7735_BLACK);
        ST7735_FillRectangle(0,105,320,10,ST7735_BLACK);
        ST7735_FillRectangle(0,165,320,10,ST7735_BLACK);
        ST7735_FillRectangle(0,225,320,15,ST7735_BLACK);
    }
    PobierzCzas(buf_p);
    if(!first) RRRRRWIFI();
    sprintf(&buf_p[50],"%02d.%02d.%02d  %02d:%02d:%02d    GSM:%s",buf_p[0],buf_p[1],buf_p[2],buf_p[4],buf_p[5],buf_p[6],zasieg_gsm);
    if(first) XYpom[0]=DrawWindowTempSmallZegar(0,5,320,30,&buf_p[50],ST7735_MAGENTA,"Zegar czasu systemowego          Zasieg");
    else ST7735_WriteString(XYpom[0]>>16,XYpom[0]&65535,&buf_p[50],Font_11x18,ST7735_MAGENTA,ST7735_COLOR565(0x20,0x20,0x20));

}

static void drawClock(int first)
{
    drawClockHeader(first);
    ClockLayout l={0};
    clockLayout(&l);
    for(int r=0;r<3;r++){
        int y=55+60*r,w=l.count[r]==1?320:155;
        if(first && !l.count[r]) ST7735_FillRectangle(0,y,320,50,ST7735_BLACK);
        if(first && l.count[r]==2) ST7735_FillRectangle(155,y,10,50,ST7735_BLACK);
        for(int c=0;c<l.count[r];c++){
            ClockTile t=l.row[r][c];
            int i=t.index,x=165*c;
            if(t.kind==CLOCK_SENSOR){
                sensorTile(first,1+2*r+c,x,y,w,50,i,t.mode,t.rh);
            }else if(t.kind==CLOCK_INPUT){
                int state=!!(Var.we[i/16] & (1u<<(i%16)));
                if(first || tabwsklcdwe[i]!=state){
                    DrawWindowWE(x,y,w,50,state?Const.s_WE[i].nazwa_ro:Const.s_WE[i].nazwa_zw,
                                 state?ST7735_WHITE:ST7735_RED,Const.s_WE[i].nazwa);
                    tabwsklcdwe[i]=state;
                }
            }else if(t.mode==1){
                pwmTile(first,i,x,y,w,50);
            }else{
                int state=!!(Const.s_WY[i/16].val & (1u<<(i%16)));
                if(first) registerButton(i,x,y,w,50);
                if(first || tabwsklcdwy[i]!=state){
                    DrawWindowPK(x,y,w,50,state?Const.s_PK[i].nazwa_on:Const.s_PK[i].nazwa_of,
                                 state?ST7735_WHITE:ST7735_BLACK,Const.s_PK[i].nazwa,!first);
                    tabwsklcdwy[i]=state;
                }
            }
        }
    }
}

#include "favorites.inc"
void EkranLcdZgrTempWeWyStart(void) { drawClock(1); }
void EkranLcdZgrTempWeWy(void) { drawClock(0); }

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
