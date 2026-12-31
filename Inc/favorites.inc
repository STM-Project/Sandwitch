#include "port_profile.h"
#define FAV_TAG 0x46415632u
#define fav Const.favorites
int WyszukujPortElement(unsigned char *,int,int);
int WyszukajNrCzujkiDlaPortu(int);
int WyszukajNrCzujkiDlaPortu_2(int);
void PrzeliczLicznik_wstep(int,int,char *);
void ZmianaTTnaTME(int,char *);

void favInit(int reset)
{
    // Expand v137 records backwards so unread slots remain intact.
    if(!reset && fav.tag==0x46415631u){
        struct LegacyPage {uint16_t cell[8]; uint8_t layout,manual;};
        unsigned char *old=(unsigned char*)&fav+8;
        fav.boot=old[5*sizeof(struct LegacyPage)];
        for(int i=4;i>=0;i--){
            struct LegacyPage a;
            memcpy(&a,old+i*sizeof a,sizeof a);
            FavPage *b=&fav.page[i];
            memset(b,0,sizeof *b);
            b->manual=a.manual;
            b->layout=i?(a.layout==2?2:1):0;
            memcpy(b->cell,a.cell,(i?8:6)*sizeof(uint16_t));
        }
        fav.tag=FAV_TAG;
    }
    if(reset || fav.tag!=FAV_TAG || fav.boot>=5){
        memset(&fav,0,sizeof fav);
        fav.tag=FAV_TAG;
        fav.page[1].layout=fav.page[2].layout=1;
        fav.page[3].layout=fav.page[4].layout=2;
    }
    Const.s_Poz[0].ekran=FAV_BASE+fav.boot;
}

// IDs combine the configured GPIO mode and physical port. A changed mode
// cannot silently turn a saved readout into a live actuator.
int favOption(int id,char *label)
{
    int p=id%100,m=id/100,i=-1;
    if(!id){if(label) strcpy(label,"Puste");return 0;}
    if(p<1 || p>_Size_port || !panelVisible(p) ||
       Const.s_GPIO[p-1].val!=(m==FAV_RH?9:m)) return -1;
    const char *name=(char*)Const.s_GPIO[p-1].nazwa,*type;
    switch(m){
    case 0:case 8:case 10:case 11:
        i=WyszukujPortElement(t_wy,_Size_wy,p);
        type=m==10?"Timer":m==11?"Termostat":m==8?"OC/IR":"PK";
        if(i>=0) name=(char*)Const.s_PK[i].nazwa;
        break;
    case 1: type="PWM";i=WyszukujPortElement(t_wy,_Size_wy,p);
        if(WyszukujPortElement(t_pwm,_Size_pwm,p)<0) return -1;
        break;
    case 2:case 3:case 9:case FAV_RH:
        type=m==3?"PT1000":m==FAV_RH?"Wilg.":"Temp.";
        i=m==FAV_RH?WyszukajNrCzujkiDlaPortu_2(p):WyszukajNrCzujkiDlaPortu(p);
        if(i>=0) name=(char*)Const.s_Czujki[i].nazwa;
        break;
    case 4:type="WE";i=WyszukujPortElement(t_we,_Size_we,p);
        if(i>=0) name=(char*)Const.s_WE[i].nazwa;
        break;
    case 5:type="0-10V";i=WyszukujPortElement(t_TT,_Size_TT,p);break;
    case 7:type="Licznik";i=WyszukujPortElement(t_imp,_Size_imp,p);break;
    default:return -1;
    }
    if(i>=0 && label) snprintf(label,48,"P%d %s %.30s",p,type,name);
    return i;
}

int favNth(int n,char *label)
{
    if(!n) return favOption(0,label);
    for(int p=1;p<=_Size_port;p++){
        int m=Const.s_GPIO[p-1].val;
        for(int rh=0;rh<=(m==9);rh++){
            int id=(rh?FAV_RH:m)*100+p;
            if(favOption(id,n==1?label:NULL)>=0 && !--n) return id;
        }
    }
    return -1;
}

void favRead(int page,FavPage *out)
{
    *out=fav.page[page];
    if(!page) out->layout=0;
    else if(!out->layout || out->layout>3) out->layout=1;
    for(int k=0;k<FAV_CELLS;k++)
        if(!out->manual || favOption(out->cell[k],NULL)<0) out->cell[k]=0;
    if(out->manual) return;
    if(!page){
        ClockLayout l={0};
        clockLayout(&l);
        for(int r=0;r<3;r++) for(int c=0;c<l.count[r];c++){
            ClockTile t=l.row[r][c];
            int p=t.kind==CLOCK_SENSOR?Const.s_Czujki[t.index].addr_DS[8]:
                  t.kind==CLOCK_INPUT?t_we[t.index]:t_wy[t.index];
            int id=(t.rh?FAV_RH:t.mode)*100+p;
            if(favOption(id,NULL)>=0){
                int j=0;
                while(j<2*r+c && out->cell[j]!=id) j++;
                if(j==2*r+c) out->cell[j]=id;
            }
        }
        return;
    }
    for(int n=1,k=0;k<favCount(out->layout);n++){
        int id=favNth(n,NULL);
        if(id<0) break;
        int m=id/100;
        if(page==1 && m!=2 && m!=3 && m!=9 && m!=FAV_RH) continue;
        if(page==2 && (m==2 || m==3 || m==9 || m==FAV_RH)) continue;
        if(page==3 && m!=5 && m!=7) continue;
        if(page==4 && m!=0 && m!=1 && m!=8 && m!=10 && m!=11) continue;
        int j=0;
        while(j<FAV_CELLS && out->cell[j]!=id) j++;
        if(j<FAV_CELLS) continue;
        while(k<FAV_CELLS && out->cell[k]) k++;
        if(k<favCount(out->layout)) out->cell[k++]=id;
    }
}

static int favValid(unsigned page,const FavPage *draft)
{
    if(page>=FAV_PAGES || draft->layout>3 || (!page)!=(!draft->layout)) return 0;
    for(int i=0;i<FAV_CELLS;i++){
        int id=draft->cell[i];
        if(!id) continue;
        if(i>=favCount(draft->layout) || favOption(id,NULL)<0) return 0;
        for(int j=0;j<i;j++) if(draft->cell[j]==id) return 0;
    }
    return 1;
}

// Commit all changes in one Flash write, including the startup screen.
static int favPersist(unsigned boot)
{
    unsigned prev=fav.boot;
    fav.boot=boot;
    fav.revision++;
    if(saveSettingsRange((int)(uintptr_t)&fav,sizeof fav)) return 1;
    fav.boot=prev;
    fav.revision--;
    return 0;
}

int favSave(unsigned page,FavPage *draft,unsigned boot,uint32_t revision)
{
    if(boot>=FAV_PAGES || revision!=fav.revision || !favValid(page,draft)) return 0;
    draft->manual=1;
    FavPage old=fav.page[page];
    if(fav.boot==boot && !memcmp(&old,draft,sizeof old)) return 1;
    fav.page[page]=*draft;
    if(favPersist(boot)) return 1;
    fav.page[page]=old;
    return 0;
}

// Swap to retain the old pages for rollback without a second full buffer.
static void favSwap(FavPage *pages,unsigned mask)
{
    for(int i=0;i<FAV_PAGES;i++) if(mask & (1u<<i)){
        FavPage old=fav.page[i];
        fav.page[i]=pages[i];
        pages[i]=old;
    }
}

int favSaveLCD(FavPage *pages,unsigned mask,unsigned boot,uint32_t revision)
{
    if(boot>=FAV_PAGES || revision!=fav.revision) return 0;
    if(!mask && boot==fav.boot) return 1;
    for(int i=0;i<FAV_PAGES;i++) if(mask & (1u<<i)){
        FavPage *a=&pages[i];
        for(int k=favCount(a->layout);k<FAV_CELLS;k++) a->cell[k]=0;
        if(!favValid(i,a)) return 0;
        a->manual=1;
    }
    favSwap(pages,mask);
    if(favPersist(boot)) return 1;
    favSwap(pages,mask);
    return 0;
}
#undef fav

void DrawMeasurement(int x,int y,int h,char *text);

void favDraw(int first)
{
    static FavPage shown;
    FavPage page;
    int n=Const.s_Poz[0].ekran-FAV_BASE;
    favRead(n,&page);
    first |= memcmp(&shown,&page,sizeof page)!=0;
    int h=page.layout==2?90:page.layout==3?30:50;
    int count=favCount(page.layout);
    if(first) shown=page;
    if(!n) drawClockHeader(first);
    else if(first){
        resetButtons();
        // The original 90 px layout used one full-width tile per row.
        clearGridGaps(h==90?2:count,h);
        if(h==90) ST7735_FillRectangle(155,0,10,240,0);
    }else RRRRRWIFI();
    char text[48];
    for(int k=0;k<count;k++){
        int id=page.cell[k],m=id/100,i=favOption(id,NULL);
        int x=165*(k%2),w=155,y;
        if(!n){
            y=55+60*(k/2);
            if(!page.manual && !page.cell[k|1]){
                if(k%2) continue;
                w=320;
            }else if(first && !(k%2)) ST7735_FillRectangle(155,y,10,h,0);
        }else{
            gridPosition(h==90?k/2:k,h);
            y=Ytft;
        }
        if(!id || i<0){
            if(first) ST7735_FillRectangle(x,y,w,h,0);
        }else if(m==2 || m==3 || m==9 || m==FAV_RH){
            sensorTile(first,k+(n==0),x,y,w,h,i,m==FAV_RH?9:m,m==FAV_RH);
        }else if(m==1) pwmTile(first,i,x,y,w,h);
        else if(m==5 || m==7){
            if(m==7) PrzeliczLicznik_wstep(i,0,text);
            else{
                ZmianaTTnaTME(i,text);
                // Remove the fixed-width padding used by the network protocol.
                char *end=text;
                for(char *c=text;*c;c++) if(*c!=' ') *end++=*c;
                snprintf(end,8," %.5s",Const.s_TT[i].jm);
            }
            if(first){
                ST7735_FillRectangle(x+1,y+1,153,h-2,0x2104);
                ST7735_DrawRectangle(x,y,w,h,0x632c);
                char name[22];
                snprintf(name,sizeof name,"%.21s",Const.s_GPIO[id%100-1].nazwa);
                ST7735_WriteString(x+4,y+h-(h==30?11:14),name,Font_7x10,ST7735_GREEN,0x2104);
            }
            DrawMeasurement(x,y,h,text);
        }else if(m==4){
            int state=!!(Var.we[i/16] & (1u<<(i%16)));
            if(first || tabwsklcdwe[i]!=state)
                (h==30?DrawWindowWESmall:DrawWindowWE)(x,y,w,h,state?Const.s_WE[i].nazwa_ro:Const.s_WE[i].nazwa_zw,
                             state?ST7735_WHITE:ST7735_RED,Const.s_WE[i].nazwa);
            tabwsklcdwe[i]=state;
        }else{
            int state=!!(Const.s_WY[i/16].val & (1u<<(i%16)));
            if(first) registerButton(i,x,y,w,h);
            if(first || tabwsklcdwy[i]!=state)
                DrawWindowPK(x,y,w,h,state?Const.s_PK[i].nazwa_on:Const.s_PK[i].nazwa_of,
                             state?ST7735_WHITE:ST7735_BLACK,Const.s_PK[i].nazwa,!first);
            tabwsklcdwy[i]=state;
        }
    }
}

char *favHttp(const char *q,int header)
{
    char *start=&buf_rx2[_Size_BufWifi];
    const char *result="ERR";
    FavPage a={0};
    const char *head="HTTP/1.0 200 OK\r\nCache-Control: no-store\r\nContent-Type: text/plain\r\nConnection: close\r\n\r\n";
    if(header && !strncmp(q,"data ",5)){
        char *p=start+sprintf(start,"%s%lu %u %d\n",head,(unsigned long)Const.favorites.revision,
            Const.favorites.boot,Const.s_Poz[0].ekran-FAV_BASE);
        for(int j=0;j<5;j++){
            favRead(j,&a);
            p+=sprintf(p,"%d",a.layout);
            for(int k=0;k<FAV_CELLS;k++) p+=sprintf(p," %u",a.cell[k]);
            *p++='\n';
        }
        for(int n=0;;n++){
            char s[48];
            int id=favNth(n,s);
            if(id<0) return start;
            if(p-start+56>_Size_WskFragmentPage) break;
            for(char *t=s;*t;t++) if((unsigned char)*t<32) *t=' ';
            p+=sprintf(p,"%d %s\n",id,s);
        }
    }else if(header && !strncmp(q,"show=",5) && q[5]>='0' && q[5]<='4' && q[6]==' '){
        if(favShow(q[5]-'0')) result="OK";
    }else if(header && !strncmp(q,"save=",5)){
        uint32_t v[4+FAV_CELLS]={0};
        q+=5;
        for(int i=0;i<4+FAV_CELLS;i++){
            if(*q<'0'||*q>'9') goto done;
            while(*q>='0' && *q<='9'){
                unsigned d=*q++-'0';
                if(v[i]>(UINT32_MAX-d)/10) goto done;
                v[i]=v[i]*10+d;
            }
            if(*q++!=(i==3+FAV_CELLS?' ':',') || (i && v[i]>65535)) goto done;
        }
        if(v[2]>3) goto done;
        a.layout=v[2];
        for(int i=0;i<FAV_CELLS;i++) a.cell[i]=v[i+4];
        if(favSave(v[1],&a,v[3],v[0])) result="OK";
    }
done:
    sprintf(start,"%s%s",head,result);
    return start;
}
