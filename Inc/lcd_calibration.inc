// Q12 slopes and signed pixel offsets after the HR2046 landscape conversion.
static struct TouchFit candidate;
static int16_t samples[5][2];
static unsigned calPhase,calTick;
static int fitValid(struct TouchFit f)
{
    return f.tag==0x54434131u && f.ax>=3072 && f.ax<=5462 &&
        f.ay>=3072 && f.ay<=5462 && f.bx>=-65 && f.bx<=65 && f.by>=-50 && f.by<=50;
}
static int corrected(int p,int a,int b,int limit)
{
    int v=(p*a+2048)/4096+b;
    return v<0?0:v>limit?limit:v;
}
void touchMap(int *x,int *y)
{
    struct TouchFit f=Const.touchFit;
    if(calPhase || !fitValid(f)) return;
    *x=corrected(*x,f.ax,f.bx,319);
    *y=corrected(*y,f.ay,f.by,239);
}
int touchCanCalibrate(void)
{
    return !calPhase &&
        (ekran_bit&1) && !lcdPagePending && !ekran_tymczasowy && !wifiLcdRestartUntil;
}
static int calX(int i){return i==4?160:(i&1)?295:24;}
static int calY(int i){return i==4?120:i>=2?215:24;}
static int fitTouch(void)
{
    int left=samples[0][0]+samples[2][0], top=samples[0][1]+samples[1][1];
    int dx=samples[1][0]+samples[3][0]-left;
    int dy=samples[2][1]+samples[3][1]-top;
    if(dx<400 || dy<280) return 0;
    int ax=(542*4096+dx/2)/dx, ay=(382*4096+dy/2)/dy;
    candidate=(struct TouchFit){ax,24-(left*ax+4096)/8192,
                               ay,24-(top*ay+4096)/8192,0x54434131u};
    if(!fitValid(candidate)) return 0;
    for(int i=0;i<5;i++){
        int x=corrected(samples[i][0],ax,candidate.bx,319)-calX(i);
        int y=corrected(samples[i][1],ay,candidate.by,239)-calY(i);
        if(x>10 || x< -10 || y>10 || y< -10) return 0;
    }
    return 1;
}
static void calExit(void)
{
    calPhase=0;
    if(editing && touchCanCalibrate()){
        if(editing==FAV_EDIT){favEditorDraw();return;}
        if(editing<0 && field<0) drawOutput();
        else showEditor();
        return;
    }
    ekran_bit&=~1;
    lcdPagePending=1;
}
static void calDraw(void)
{
    ST7735_FillScreen(card);
    ST7735_DrawRectangle(0,0,320,240,frame);
    editorText(2,47,316,26,-1,4,"Kalibracja dotyku",Font_11x18,blue,card);
    if(calPhase<=5){
        int i=calPhase-1,x=calX(i),y=calY(i);
        char s[30];
        sprintf(s,"Dotknij krzyzyka %d/5",i+1);
        editorText(2,75,316,26,-1,4,s,Font_11x18,ST7735_WHITE,card);
        ST7735_DrawRectangle(x-12,y-12,25,25,blue);
        ST7735_FillRectangle(x-9,y-1,19,3,lime);
        ST7735_FillRectangle(x-1,y-9,3,19,lime);
        box(99,154,122,38,"Anuluj",0);
    }else{
        box(12,101,296,36,calPhase==6?"Pomiar OK":calPhase==7?"Powtorz pomiar":"Blad zapisu",0);
        box(6,174,150,48,calPhase==7?"Powtorz":"Zapisz",1);
        box(164,174,150,48,"Anuluj",0);
    }
}
static void calAction(int event)
{
    if(event==TOUCH_CAL_START && touchCanCalibrate()){
        calPhase=1;
    }else if(!calPhase) return;
    else if(lcdPagePending || ekran_tymczasowy || wifiLcdRestartUntil ||
            !(ekran_bit&1) || HAL_GetTick()-calTick>60000u || event==303){
        calExit();
        return;
    }else if(event==TOUCH_CAL_POINT && calPhase<=5){
        if(++calPhase==6 && !fitTouch()) calPhase=7;
    }else if(event==302 && calPhase>=6){
        if(calPhase==7) calPhase=1;
        else{
            struct TouchFit old=Const.touchFit;
            Const.touchFit=candidate;
            if(saveSettingsRange((int)&Const.touchFit,sizeof candidate)){
                dbg3("[Touch] Kalibracja zapisana\r\n");
                calExit();
                return;
            }
            Const.touchFit=old;
            calPhase=8;
        }
    }else return;
    calTick=HAL_GetTick();
    calDraw();
}
static int calHit(int x,int y)
{
    if(calPhase>5) return y>=164 ? (x<160?302:303):0;
    if(x>=99 && x<221 && y>=154 && y<192) return 303;
    int i=calPhase-1;
    if((unsigned)(x-calX(i)+56)>112 || (unsigned)(y-calY(i)+42)>84) return 0;
    samples[i][0]=x;
    samples[i][1]=y;
    return TOUCH_CAL_POINT;
}
