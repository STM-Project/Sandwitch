static unsigned calPhase;
static FavPage layoutDraft;
static uint32_t layoutRevision;
static int8_t selectedPage,startPage,pickSlot,pickOffset,layoutDirty;

int favShow(int page)
{
    if(editing || calPhase || (unsigned)page>=5) return 0;
    Const.s_Poz[0].ekran=FAV_BASE+page;
    ekran_bit&=~1;
    lcdPagePending=1;
    return 1;
}

static void favEditorDraw(void)
{
    char s[48];
    ST7735_FillScreen(card);
    if(pickSlot>=0){
        for(int k=0;k<6;k++){
            if(favNth(pickOffset+k,s)<0) break;
            s[44]=0;
            editorText(2,k*34,316,32,3,11,s,Font_7x10,ST7735_WHITE,ink);
        }
        box(0,205,100,35,"<",pickOffset>0);
        box(106,205,108,35,"Wroc",0);
        box(220,205,100,35,">",favNth(pickOffset+6,NULL)>=0);
        return;
    }
    for(int k=0;k<5;k++){
        sprintf(s,"%d",k+1);
        box(k*42+1,0,40,32,s,k==selectedPage);
    }
    box(211,0,108,32,selectedPage==0?"2x3 Zegar":layoutDraft.layout==1?"2x4":layoutDraft.layout==2?"2x2":"2x7",0);
    sprintf(s,"Start %d",startPage+1);
    box(1,203,100,37,s,0);
    for(int k=0;k<favCount(layoutDraft.layout);k++){
        if(favOption(layoutDraft.cell[k],s)<0) strcpy(s,"Niedostepny");
        s[21]=0;
        editorText(1+160*(k%2),34+24*(k/2),158,23,-1,6,s,Font_7x10,lime,ink);
    }
    box(103,203,110,37,"Zapisz",1);
    box(215,203,104,37,"Wyjscie",0);
}

static int favEditorHit(int x,int y)
{
    if(pickSlot>=0) return y<204?180+y/34:x<104?186:x<217?187:188;
    if(y<34) return x<210?151+x/42:selectedPage?156:0;
    if(y>=202) return x<102?157:x<214?172:173;
    int k=2*((y-34)/24)+x/160;
    return k<favCount(layoutDraft.layout)?158+k:0;
}

static void favAction(int key)
{
    if(key==TOUCH_FAV){
        selectedPage=Const.s_Poz[0].ekran-FAV_BASE;
        layoutRevision=Const.favorites.revision;
        startPage=Const.favorites.boot;
        editing=FAV_EDIT;
        pickSlot=-1;
        layoutDirty=0;
        favRead(selectedPage,&layoutDraft);
    }else if(editing!=FAV_EDIT) return;
    else if(key<=155){
        if(layoutDirty){box(103,203,110,37,"Zapisz!",1);return;}
        selectedPage=key-151;
        favRead(selectedPage,&layoutDraft);
    }else if(key<=157){
        if(key==156) layoutDraft.layout=layoutDraft.layout%3+1;
        else startPage=(startPage+1)%5;
        layoutDirty=1;
    }else if(key<=171){
        pickSlot=key-158;
        pickOffset=0;
    }else if(key<=173){
        if(key==172){
            FavPage copy=layoutDraft;
            for(int i=favCount(copy.layout);i<FAV_CELLS;i++) copy.cell[i]=0;
            if(!favSave(selectedPage,&copy,startPage,layoutRevision)){
                box(103,203,110,37,"Blad",1);
                return;
            }
        }
        editing=0;
        favShow(selectedPage);
        return;
    }else if(key<=185){
        int id=favNth(pickOffset+key-180,NULL);
        if(id<0) return;
        for(int i=0;i<FAV_CELLS;i++)
            if(id && layoutDraft.cell[i]==id) layoutDraft.cell[i]=layoutDraft.cell[pickSlot];
        layoutDraft.cell[pickSlot]=id;
        layoutDirty=1;
        pickSlot=-1;
    }else if(key==187) pickSlot=-1;
    else if(key==186 && pickOffset) pickOffset-=6;
    else if(key==188 && favNth(pickOffset+6,NULL)>=0) pickOffset+=6;
    else return;
    favEditorDraw();
}
