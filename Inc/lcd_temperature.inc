// Foreground only. Keep the editable copy separate until Save.
static struct s_Czujki_info original, draft;
static int editing, field, pt, humidity, upperCase;
static const unsigned short lime=0xafe0, card=0x2125, blue=0x663f, ink=0x1082;
static void box(int x,int y,int w,int h,const char *s,int active)
{
    int bg=active?blue:ink;
    ST7735_FillRectangle(x,y,w,h,bg);
    ST7735_WriteString(x+(w-11*strlen(s))/2,y+(h-18)/2,s,Font_11x18,active?ink:ST7735_WHITE,bg);
}
static short number(void)
{
    switch(field){
    case 1:return draft.prog_max1;
    case 2:return draft.prog_max2;
    case 3:return draft.prog_min1;
    case 4:return draft.prog_min2;
    case 5:return draft.hist;
    case 6:return draft.korekcja;
    default:return draft.czas_reak;
    }
}
static void formatSetting(char *s,int id)
{
    int old=field;
    field=id;
    short n=number();
    field=old;
    if(id==7) sprintf(s,"%02u:%02u",draft.czas_reak/60,draft.czas_reak%60);
    else if(pt) sprintf(s,"%+04d",n);
    else wartTemp_odwrotnie((unsigned char*)s,n);
}
static void nameBox(void)
{
    char s[31];
    memcpy(s,draft.nazwa,30);
    s[30]=0;
    for(int i=0;s[i];i++) if((unsigned char)s[i]<32 || (unsigned char)s[i]>126) s[i]='?';
    ST7735_FillRectangle(6,26,308,30,ink);
    ST7735_WriteString(12,36,*s?s:"Nazwa czujnika",Font_7x10,ST7735_WHITE,ink);
}
static const char *const titles[]={"Nazwa","Prog max 1","Prog max 2","Prog min 1","Prog min 2","Histereza","Korekta","Zwloka"};
static const char keys[]="1234567890qwertyuiopasdfghjkl-zxcvbnm._/";
static void showEditor(void)
{
    char s[32];
    // Paint only the gaps around opaque controls, without a full-screen wipe.
    ST7735_FillRectangle(0,0,320,26,card);
    if(field<=0){
        ST7735_FillRectangle(0,26,6,30,card);
        ST7735_FillRectangle(314,26,6,30,card);
    }
    if(field<0) sprintf(s,"%s  P%d  T%d",humidity?"Wilgotnosc %":"Temperatura C",draft.addr_DS[8],editing);
    else sprintf(s,"%s (%s)",titles[field],field==7?"mm:ss":field?(humidity?"%":"C"):"30 znakow");
    ST7735_WriteString(9,4,s,Font_11x18,lime,card);
    if(field<=0) nameBox();
    if(field<0){
        ST7735_FillRectangle(0,56,320,2,card);
        for(int i=1;i<=7;i++){
            int y=58+(i<5?(i-1)/2:i-3)*27;
            if(i%2 || i==6){
                ST7735_FillRectangle(0,y,114,25,card);
                ST7735_FillRectangle(210,y,5,25,card);
                ST7735_FillRectangle(311,y,9,25,card);
                if(i>=5) ST7735_FillRectangle(215,y,96,25,card);
                ST7735_FillRectangle(0,y+25,320,2,card);
            }
            if(i%2 || i==6) ST7735_WriteString(8,y+6,i==1?"Prog max":i==3?"Prog min":i==5?"Histereza":i==6?"Korekta":"Zwloka",Font_11x18,lime,card);
            formatSetting(s,i);
            box(114+101*(i<5?(i-1)%2:0),y,96,25,s,0);
        }
        ST7735_FillRectangle(0,193,320,5,card);
        ST7735_FillRectangle(0,198,6,38,card);
        ST7735_FillRectangle(156,198,8,38,card);
        ST7735_FillRectangle(314,198,6,38,card);
        ST7735_WriteString(229,173,"mm:ss",Font_7x10,lime,card);
        box(6,198,150,38,"Zapisz",1);
        box(164,198,150,38,"Wyjdz",0);
    }else if(!field){
        ST7735_FillRectangle(0,56,320,4,card);
        for(int i=0;i<40;i++){
            ST7735_FillRectangle(i%10*32+30,60+i/10*34,2,32,card);
            if(i%10==0) ST7735_FillRectangle(0,92+i/10*34,320,2,card);
            char c=keys[i];
            if(upperCase && c>='a' && c<='z') c-=32;
            s[0]=c;s[1]=0;
            box(i%10*32,60+i/10*34,30,32,s,0);
        }
        ST7735_FillRectangle(0,196,320,2,card);
        for(int i=0;i<4;i++) ST7735_FillRectangle(i*80+78,198,2,38,card);
        const char *a[]={"Aa","Spacja","Usun","OK"};
        for(int i=0;i<4;i++) box(i*80,198,78,38,a[i],i==3);
    }else{
        ST7735_FillRectangle(0,26,320,11,card);
        ST7735_FillRectangle(0,37,60,40,card);
        ST7735_FillRectangle(260,37,60,40,card);
        ST7735_FillRectangle(0,77,320,9,card);
        for(int y=86;y<=140;y+=54){
            ST7735_FillRectangle(0,y,5,48,card);
            for(int i=0;i<3;i++) ST7735_FillRectangle(104+105*i,y,6,48,card);
            ST7735_FillRectangle(0,y+48,320,6,card);
        }
        ST7735_FillRectangle(0,194,320,4,card);
        ST7735_FillRectangle(0,198,6,38,card);
        ST7735_FillRectangle(314,198,6,38,card);
        formatSetting(s,field);
        box(60,37,200,40,s,0);
        const char *a[]={"10","1","0.1"};
        const char *b[]={"100","10","1"};
        const char *c[]={"1 min","10 s","1 s"};
        for(int i=0;i<6;i++){
            sprintf(s,"%c%s",i<3?'+':'-',(field==7?c:pt?b:a)[i%3]);
            box(5+i%3*105,86+i/3*54,99,48,s,0);
        }
        box(6,198,308,38,"OK",1);
    }
    ST7735_FillRectangle(0,236,320,4,card);
}
static int editorHit(int x,int y)
{
    if(y>=198) return 80+(field<0?x/160:field?0:x/80);
    if(field<0){
        if(y>=26 && y<56) return 40;
        if(y<58 || y>=193 || x<114) return 0;
        int row=(y-58)/27;
        return 40+(row<2?1+2*row+(x>=215):row+3);
    }
    if(!field) return y>=60 && y<196?40+(y-60)/34*10+x/32:0;
    return y>=86 && y<194?40+(y-86)/54*3+x/107:0;
}
static void adjust(int key)
{
    const int steps[]={100,10,1,60,10,1};
    int delta=steps[key%3+(field==7?3:0)]*(key<3?1:-1);
    if(field==7){
        int n=draft.czas_reak+delta;
        if(n>=0 && n<=5999) draft.czas_reak=n;
    }else{
        char s[16];
        formatSetting(s,field);
        int n=pt?number():((s[1]-48)*100+(s[2]-48)*10+s[4]-48)*(s[0]=='-'?-1:1);
        n+=delta;
        if(n>999 || n< -999 || (field==5 && n<0)) return;
        short v=n;
        if(!pt){
            int m=n<0?-n:n;
            sprintf(s,"%c%02d.%d",n<0?'-':'+',m/10,m%10);
            wartTemp((unsigned char*)s,&v);
        }
        switch(field){
        case 1:draft.prog_max1=v;break;
        case 2:draft.prog_max2=v;break;
        case 3:draft.prog_min1=v;break;
        case 4:draft.prog_min2=v;break;
        case 5:draft.hist=v;break;
        case 6:draft.korekcja=v;break;
        }
    }
    char s[16];
    formatSetting(s,field);
    box(60,37,200,40,s,0);
}
int saveSettingsRange(int cel,int len);
static void editorAction(int event)
{
    if(!editing){
        int index=event-100;
        if((unsigned)index>=_Size__s_Czujki_info) return;
        draft=original=Const.s_Czujki[index];
        unsigned port=draft.addr_DS[8];
        if(!port || port>_Size__s_gpio) return;
        pt=Const.s_GPIO[port-1].val==3;
        humidity=Const.s_GPIO[port-1].val==9 && WyszukajNrCzujkiDlaPortu_2(port)==index;
        editing=index+1;
        field=-1;
    }else if(field<0){
        if(event==81){
            editing=0;
            ekran_bit&=~1;
            lcdPagePending=1;
            return;
        }
        if(event==80){
            struct s_Czujki_info *p=&Const.s_Czujki[editing-1];
            if(memcmp(p,&original,sizeof original)){
                box(6,198,150,38,"Zmieniono!",0);
                return;
            }
            if(memcmp(p,&draft,sizeof draft)){
                *p=draft;
                if(!saveSettingsRange((int)p,sizeof draft)){
                    *p=original;
                    box(6,198,150,38,"Blad zapisu",0);
                    return;
                }
                original=draft;
            }
            box(6,198,150,38,"Zapisano",1);
            return;
        }
        field=event-40;
        if(!field){
            draft.nazwa[30]=0;
            int n=strlen((char*)draft.nazwa);
            while(n && draft.nazwa[n-1]==' ') draft.nazwa[--n]=0;
        }
    }else if(!field){
        if(event==83) field=-1;
        else if(event==80) upperCase=!upperCase;
        else{
            int n=strlen((char*)draft.nazwa);
            if(event==82){if(n) draft.nazwa[n-1]=0;}
            else if(n<30){
                char c=event==81?' ':keys[event-40];
                if(upperCase && c>='a' && c<='z') c-=32;
                draft.nazwa[n]=c;
                draft.nazwa[n+1]=0;
            }
            nameBox();
            return;
        }
    }else if(event==80) field=-1;
    else {adjust(event-40);return;}
    showEditor();
}
