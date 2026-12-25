// One immutable measurement per alarm. Only the outstanding recipient bits
// change after insertion. The main loop is the sole producer and consumer.
typedef struct {
    int16_t value, low, high;
    uint16_t label;
    uint8_t time[6], port, index, mode, kind, pending;
} MailEvent;
_Static_assert(_Ilosc_Mail==8 && sizeof(MailEvent)<=20,"Check event RAM budget");
static MailEvent mailEvents[128];
static unsigned mailCount, mailThrough, mailOwner;
static uint32_t failedAt[_Ilosc_Mail];
static uint8_t failedMask;
static unsigned char *mailAddress(unsigned i)
{
    struct s_skrzynki *box=&Const.s_Email[0];
    switch(i){
    case 0: return box->odb1;
    case 1: return box->odb2;
    case 2: return box->odb3;
    case 3: return box->odb4;
    case 4: return box->odb5;
    case 5: return box->odb6;
    case 6: return box->odb7;
    default: return box->odb8;
    }
}

static int mailConfigured(void)
{
    const struct s_skrzynki *box=&Const.s_Email[0];
    return box->ip[0] && box->nad[0] && smtp_port()==465 &&
        (!(Const.s_Lan[0].param&0x10) || (Const.s_Lan[0].param&4));
}

static const unsigned char *inputDescription(const MailEvent *event)
{
    const struct s_wejscia *we=&Const.s_WE[event->index];
    if(event->kind==_WeRoz) return we->nazwa_ro;
    if(event->kind==_WeZwa) return we->nazwa_zw;
    return we->nazwa_uszk;
}

static int inputEvent(const MailEvent *event)
{
    return event->mode==4 || event->mode==13;
}

static const unsigned char *eventName(const MailEvent *event)
{
    return inputEvent(event) ? Const.s_WE[event->index].nazwa :
                               Const.s_Czujki[event->index].nazwa;
}

// A changed label must not silently rename a historical alarm.
static uint16_t eventLabel(const MailEvent *event)
{
    unsigned h=1;
    const unsigned char *name=eventName(event);
    for(unsigned i=0;i<30 && name[i];i++) h=h*31+name[i];
    if(inputEvent(event)){
        const unsigned char *state=inputDescription(event);
        for(unsigned i=0;i<20 && state[i];i++) h=h*31+state[i];
    }
    return h;
}

void queueMailEvent(char group,int kind,int index,const uint8_t *rtc)
{
    if(!mailConfigured() || index<0) return;
    MailEvent event={0};
    if(group==_ZdaTempWilg && index<_Size__s_Czujki_info){
        const struct s_Czujki_info *sensor=&Const.s_Czujki[index];
        event.port=sensor->addr_DS[8];
        if(!event.port || event.port>_Size_port) return;
        event.mode=Const.s_GPIO[event.port-1].val;
        if(event.mode!=2 && event.mode!=3 && event.mode!=9) return;
        int second=kind==_TempPowPmax2 || kind==_TempNorm2 || kind==_TempPonPmin2;
        event.low=second ? sensor->prog_min2 : sensor->prog_min1;
        event.high=second ? sensor->prog_max2 : sensor->prog_max1;
        event.value=Var.value[index];
    }else if(group==_ZdaWeZwRo && index<_Size_we){
        event.port=t_we[index];
        if(!event.port || event.port>_Size_port) return;
        event.mode=Const.s_GPIO[event.port-1].val;
        if(!inputEvent(&event)) return;
    }else return;
    int slot=WyszukujPortElement(t_te,_Size_te,event.port);
    if(slot<0) return;
    for(unsigned i=0;i<_Ilosc_Mail;i++){
        if(*mailAddress(i) && (Const.s_Ma[i].mail[slot/16] & (1u<<(slot%16))))
            event.pending|=1u<<i;
    }
    if(!event.pending) return;
    if(mailCount>=sizeof mailEvents/sizeof mailEvents[0]){
        dbg3("Mail queue full");
        return;
    }
    memcpy(event.time,rtc,3);
    memcpy(event.time+3,rtc+4,3);
    event.index=index;
    event.kind=kind;
    event.label=eventLabel(&event);
    mailEvents[mailCount++]=event;
}

static void mailReading(char *out,int value,unsigned mode)
{
    if(value==0x7fff) strcpy(out,"---");
    else if(mode==3) sprintf(out,"%d",value);
    else {
        unsigned tenths=((value<0 ? -value : value)*10+8)/16;
        sprintf(out,"%s%u.%u",value<0?"-":"",tenths/10,tenths%10);
    }
}

static unsigned mailLine(const MailEvent *event,char *out)
{
    const uint8_t *t=event->time;
    int original=eventLabel(event)==event->label;
    const char *name=original ? (const char*)eventName(event) : "";
    int n=sprintf(out,"\r\n%02u.%02u.%02u %02u:%02u:%02u P%u %.30s ",
        t[2],t[1],t[0],t[3],t[4],t[5],event->port,name);
    if(inputEvent(event)){
        const char *state=event->kind==_WeRoz?"Rozwarcie":event->kind==_WeZwa?"Zwarcie":"EOL";
        if(original) state=(const char*)inputDescription(event);
        return n+sprintf(out+n,"%.20s",state);
    }
    char low[12],high[12],value[12];
    mailReading(low,event->low,event->mode);
    mailReading(high,event->high,event->mode);
    mailReading(value,event->value,event->mode);
    if(event->kind==_TempPowPmax1 || event->kind==_TempPowPmax2)
        return n+sprintf(out+n,"Powyzej %s (%s)",high,value);
    if(event->kind==_TempPonPmin1 || event->kind==_TempPonPmin2)
        return n+sprintf(out+n,"ponizej %s (%s)",low,value);
    return n+sprintf(out+n,"w normie %s %s (%s)",high,low,value);
}

// Only a positive reply to DATA releases the recipient bits for this batch.
// Appends during SMTP are beyond mailThrough and belong to the next batch.
void mailEventAccepted(void)
{
    if(!mailOwner || mailOwner!=wysylka_mail) return;
    unsigned bit=1u<<(mailOwner-1),keep=0;
    for(unsigned i=0;i<mailCount;i++){
        if(i<mailThrough) mailEvents[i].pending&=~bit;
        if(mailEvents[i].pending) mailEvents[keep++]=mailEvents[i];
    }
    mailCount=keep;
    failedMask&=~bit;
    mailOwner=0;
}

// Missing QUIT reply after successful DATA must not resend the batch.
int mailBatchAccepted(void)
{
    return wysylka_mail && !mailOwner;
}

void mailEventFailed(void)
{
    if(!mailOwner) return;
    failedAt[mailOwner-1]=HAL_GetTick();
    failedMask|=1u<<(mailOwner-1);
    mailOwner=0;
}

static int recipientReady(unsigned i)
{
    if(!*mailAddress(i)) return 0;
    if((failedMask&(1u<<i)) && HAL_GetTick()-failedAt[i]<60000u) return 0;
    for(unsigned j=0;j<mailCount;j++)
        if(mailEvents[j].pending&(1u<<i)) return 1;
    return 0;
}

static int mailWaiting(void)
{
    if(!mailCount || !mailConfigured()) return 0;
    for(unsigned i=0;i<_Ilosc_Mail;i++) if(recipientReady(i)) return 1;
    return 0;
}
