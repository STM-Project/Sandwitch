// editing < 0 identifies a physical output via its t_wy index.
#include "lcd_edit_storage.h"
static int outputMode, outputPort, namesPage, subItem;
static unsigned timeEdit;

static unsigned char *outputName(int n)
{
    return n==0?lcdEdit.output.pending.names.nazwa:n==1?lcdEdit.output.pending.names.nazwa_on:lcdEdit.output.pending.names.nazwa_of;
}
static void *outputData(int index,int *length)
{
    if(namesPage){
        *length=sizeof lcdEdit.output.pending.names;
        return &Const.s_PK[index];
    }
    if(outputMode==10){
        *length=sizeof lcdEdit.output.pending.timer;
        return &Const.s_Tim[index];
    }
    *length=sizeof lcdEdit.output.pending.term;
    return &Const.s_Term[index];
}
static void loadOutput(void)
{
    int len;
    void *p=outputData(-editing-1,&len);
    memcpy(&lcdEdit.output.saved,p,len);
    lcdEdit.output.pending=lcdEdit.output.saved;
    subItem=-1;
    field=-1;
}
static void clockText(char *s,unsigned t)
{
    if(!t || t>86400) strcpy(s,"--:--:--");
    else sprintf(s,"%02u:%02u:%02u",t/3600%24,t/60%60,t%60);
}
static unsigned timerSlot(int i)
{
    uint32_t t;
    memcpy(&t,(unsigned char*)&lcdEdit.output.pending.timer+i*sizeof t,sizeof t);
    return t;
}
static void outputLabel(int x,int y,const char *label)
{
    ST7735_WriteString(x,y,label,Font_11x18,lime,card);
}
static void drawTime(void)
{
    char s[16];
    clockText(s,timeEdit);
    valueBox(60,35,200,40,s);
}
static unsigned char saveFeedback;
static void drawTimerToggle(int bit)
{
    static const char days[7][3]={"Pn","Wt","Sr","Cz","Pt","So","Nd"};
    int active=lcdEdit.output.pending.timer.akt & (1u<<bit);
    if(bit==7){
        box(110,27,100,22,active?"Akt.TAK":"Akt.NIE",active);
    }else{
        int x=4+bit*45;
        box(x+1,161,40,30,days[bit],active);
        ST7735_DrawRectangle(x,160,42,32,frame);
    }
}
static void sensorArrow(int x,int up)
{
    ST7735_DrawRectangle(x,31,40,34,frame);
    for(int i=0;i<9;i++)
        ST7735_FillRectangle(x+19-i,up?41+i:54-i,2*i+2,1,ST7735_WHITE);
    ST7735_FillRectangle(x+18,up?50:40,4,6,ST7735_WHITE);
}
static void drawSensorChoice(void)
{
    char s[16];
    unsigned code=lcdEdit.output.pending.term.nr_temp;
    if(code) sprintf(s,"%s P%u",code&128?"Wilg.":"Temp.",code&127);
    else strcpy(s,"Brak");
    // Opaque text between the arrows, leaving both borders intact.
    box(154,39,120,18,s,0);
}
static void drawTermValue(int i)
{
    char s[32];
    formatSetting(s,i==0?1:i==1?5:7);
    valueBox(114,73+i*41,130,34,s);
}
static void drawTermUnit(int i)
{
    outputLabel(252,82+i*41,i==2?"mm:ss":humidity?"% ":" C");
    if(i<2 && !humidity) degreeMark(255,84+i*41,lime);
}
static void drawOutput(void)
{
    char s[32];
    saveFeedback=0;
    ST7735_FillScreen(card);
    sprintf(s,"%s  P%d",namesPage?(outputMode==8?"OC/IR":"Przekaznik"):outputMode==10?"Timer":"Termostat",outputPort);
    ST7735_WriteString(9,5,s,Font_11x18,blue,card);
    if(namesPage){
        for(int i=0;i<3;i++){
            outputLabel(9,29+i*55,i==0?"Nazwa":i==1?"ON":"OFF");
            unsigned char *name=outputName(i);
            int k=0;
            while(k<(i?20:30) && name[k]){
                s[k]=name[k]>=32 && name[k]<=126?name[k]:'?';
                ++k;
            }
            s[k]=0;
            int y=50+i*55;
            editorText(7,y+1,306,28,5,9,s,Font_7x10,ST7735_WHITE,ink);
            ST7735_DrawRectangle(6,y,308,30,frame);
        }
    }else if(outputMode==10 && subItem>=0){
        sprintf(s,"%s %d",subItem<4?"ON":"OFF",subItem%4+1);
        outputLabel(233,5,s);
        drawTime();
        const char *units[]={"1 h","1 min","1 s"};
        for(int i=0;i<6;i++){
            sprintf(s,"%c%s",i<3?'+':'-',units[i%3]);
            editorKey(5+i%3*105,83+i/3*54,99,48,s);
        }
        box(6,198,150,38,"Wyczysc",0);
        box(164,198,150,38,"OK",1);
    }else if(outputMode==10){
        drawTimerToggle(7);
        outputLabel(65,29,"ON");
        outputLabel(218,29,"OFF");
        for(int i=0;i<8;i++){
            clockText(s,timerSlot(i));
            valueBox(6+i/4*158,49+i%4*27,150,25,s);
        }
        for(int i=0;i<7;i++) drawTimerToggle(i);
    }else{
        outputLabel(8,39,"Czujnik");
        valueBox(114,31,200,34,"");
        sensorArrow(114,1);
        sensorArrow(274,0);
        drawSensorChoice();
        for(int i=0;i<3;i++){
            outputLabel(8,82+i*41,i==0?"Prog":i==1?"Histereza":"Zwloka");
            drawTermValue(i);
            drawTermUnit(i);
        }
    }
    if(namesPage || outputMode!=10 || subItem<0){
        if(outputMode==10 || outputMode==11) box(211,2,103,25,namesPage?"Powrot":"Nazwy",0);
        box(6,198,150,38,"Zapisz",1);
        box(164,198,150,38,"Wyjdz",0);
    }
    ST7735_DrawRectangle(0,0,320,240,frame);
}
static int outputHit(int x,int y)
{
    if(y>=198) return x<160?80:81;
    if(outputMode==10 && !namesPage && subItem>=0)
        return y>=83 && y<191?40+(y-83)/54*3+x/107:0;
    if(outputMode==10 && !namesPage && y>=27 && y<49 && x>=110 && x<210) return 55;
    if(y<28) return (outputMode==10 || outputMode==11) && x>=211?82:0;
    if(namesPage) return y>=29 && y<194?40+(y-29)/55:0;
    if(outputMode==10){
        if(y>=160 && y<192 && x>=4 && x<319) return 48+(x-4)/45;
        return y>=49 && y<157?40+(y-49)/27+4*(x>=160):0;
    }
    if(y>=31 && y<65 && x>=114 && x<154) return 44;
    return y>=31 && y<195?40+(y-31)/41:0;
}
static void termDraft(void)
{
    unsigned code=lcdEdit.output.pending.term.nr_temp;
    pt=code && code<=_Size_port && Const.s_GPIO[code-1].val==3;
    humidity=!!(code&128);
    draft.prog_max1=lcdEdit.output.pending.term.prog;
    draft.hist=lcdEdit.output.pending.term.hist;
    draft.czas_reak=lcdEdit.output.pending.term.czas_reak;
}
static void stepSensor(int direction)
{
    unsigned code=lcdEdit.output.pending.term.nr_temp;
    int wasPt=pt;
    for(unsigned i=0;i<256;i++){
        code=(code+direction)&255u;
        unsigned p=code&127;
        if(!code) break;
        if(!p || p>_Size_port) continue;
        int mode=Const.s_GPIO[p-1].val;
        if(code&128){
            if(mode==9 && WyszukajNrCzujkiDlaPortu_2(p)>=0) break;
        }else if((mode==2 || mode==3 || mode==9) && WyszukajNrCzujkiDlaPortu(p)>=0) break;
    }
    lcdEdit.output.pending.term.nr_temp=code;
    termDraft();
    if(pt!=wasPt){
        int a=lcdEdit.output.pending.term.prog,b=lcdEdit.output.pending.term.hist;
        if(pt){a/=16;b/=16;}
        else{
            if(a>99) a=99;
            if(a< -99) a=-99;
            if(b>99) b=99;
            a=a*16-(a<0);
            b*=16;
        }
        lcdEdit.output.pending.term.prog=a;
        lcdEdit.output.pending.term.hist=b;
        termDraft();
    }
}
static void outputAction(int event)
{
    if(!editing){
        int base=event>=TOUCH_PK_HOLD?TOUCH_PK_HOLD:event>=TOUCH_THERM?TOUCH_THERM:TOUCH_TIMER;
        int i=event-base;
        if((unsigned)i>=_Size_wy) return;
        outputPort=t_wy[i];
        outputMode=base==TOUCH_TIMER?10:base==TOUCH_THERM?11:0;
        if(!outputPort || outputPort>_Size_port) return;
        int actual=Const.s_GPIO[outputPort-1].val;
        if(base==TOUCH_PK_HOLD && actual==8) outputMode=8;
        if(actual!=outputMode) return;
        editing=-1-i;
        namesPage=base==TOUCH_PK_HOLD;
        loadOutput();
        if(outputMode==11) termDraft();
    }else if(field>=0){
        if(event!=(field?80:83)){
            editorAction(event);
            return;
        }
        if(namesPage) memcpy(outputName(subItem),draft.nazwa,nameLimit+1);
        else{
            lcdEdit.output.pending.term.prog=draft.prog_max1;
            lcdEdit.output.pending.term.hist=draft.hist;
            lcdEdit.output.pending.term.czas_reak=draft.czas_reak;
        }
        field=subItem=-1;
    }else if(!namesPage && outputMode==10 && subItem>=0){
        if(event==81){
            memcpy((unsigned char*)&lcdEdit.output.pending.timer+4*subItem,&timeEdit,4);
            subItem=-1;
        }else{
            if(event==80) timeEdit=0;
            else{
                unsigned seconds=timeEdit%86400;
                unsigned unit=event==40 || event==43?3600:event==41 || event==44?60:1;
                unsigned limit=unit==3600?24:60;
                unsigned old=seconds/unit%limit;
                unsigned next=(old+(event<43?1:limit-1))%limit;
                timeEdit=seconds-old*unit+next*unit;
                if(!timeEdit) timeEdit=86400;
            }
            drawTime();
            return;
        }
    }else if(event==81){
        editing=0;
        ekran_bit&=~1;
        lcdPagePending=1;
        return;
    }else if(event==80 || event==82){
        saveFeedback=1;
        int len,i=-editing-1;
        void *p=outputData(i,&len);
        if(t_wy[i]!=outputPort || Const.s_GPIO[outputPort-1].val!=outputMode || memcmp(p,&lcdEdit.output.saved,len)){
            box(6,198,150,38,"Zmieniono!",0);
            return;
        }
        if(event==82){
            if(memcmp(&lcdEdit.output.pending,&lcdEdit.output.saved,len)){
                box(6,198,150,38,"Zapisz zmiany",1);
                return;
            }
            namesPage=!namesPage;
            loadOutput();
            if(!namesPage && outputMode==11) termDraft();
        }else{
            if(memcmp(p,&lcdEdit.output.pending,len)){
                memcpy(p,&lcdEdit.output.pending,len);
                if(!saveSettingsRange((int)p,len)){
                    memcpy(p,&lcdEdit.output.saved,len);
                    box(6,198,150,38,"Blad zapisu",0);
                    return;
                }
                lcdEdit.output.saved=lcdEdit.output.pending;
                if(!namesPage && outputMode==11){
                    Var.delay_termost[i]=0;
                    Var.wsk_termost[i]&=~3;
                }
            }
            box(6,198,150,38,"Zapisano",1);
            return;
        }
    }else if(namesPage){
        subItem=event-40;
        nameLimit=subItem?20:30;
        memset(draft.nazwa,0,sizeof draft.nazwa);
        memcpy(draft.nazwa,outputName(subItem),nameLimit);
        int n=strlen((char*)draft.nazwa);
        while(n && draft.nazwa[n-1]==' ') draft.nazwa[--n]=0;
        field=0;
        showEditor();
        return;
    }else if(outputMode==10){
        if(event>=48 && event<=55){
            lcdEdit.output.pending.timer.akt^=1u<<(event-48);
            drawTimerToggle(event-48);
            if(saveFeedback){
                box(6,198,150,38,"Zapisz",1);
                saveFeedback=0;
            }
            return;
        }else{
            subItem=event-40;
            timeEdit=timerSlot(subItem);
        }
    }else if(event==40 || event==44){
        int oldPt=pt, oldHumidity=humidity, oldCode=lcdEdit.output.pending.term.nr_temp;
        stepSensor(event==44?-1:1);
        if(oldCode==lcdEdit.output.pending.term.nr_temp) return;
        drawSensorChoice();
        for(int i=0;i<2;i++){
            if(oldPt!=pt) drawTermValue(i);
            if(oldHumidity!=humidity) drawTermUnit(i);
        }
        if(saveFeedback){
            box(6,198,150,38,"Zapisz",1);
            saveFeedback=0;
        }
        return;
    }else{
        field=event==41?1:event==42?5:7;
        showEditor();
        return;
    }
    drawOutput();
}
