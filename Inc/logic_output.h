#pragma once

// Logic slots are in physical port order (21..33). GPIO and rotation
// use the relay/OC/PWM table order instead. Never use a slot as a GPIO index.
static int logicIndex(unsigned slot)
{
    unsigned port=21+slot;
    if(slot>=_Size_wy || !panelVisible(port)) return -1;
    unsigned mode=Const.s_GPIO[port-1].val;
    if(mode!=0 && !(mode==8 && port<=27)) return -1;
    for(int p=0;p<_Size_wy;p++)
        if(t_wy[p]==port) return Const.s_Rot[0].ma[p] ? -1 : p;
    return -1;
}

// A legacy installation may contain test gates. Only explicitly committed
// rules may drive hardware, and only in the mode in which they were saved.
#define LOGIC_TAG 0xAC000000u
#define LOGIC_MASK 0xFC000000u
static unsigned logicMode(unsigned slot)
{
    if(slot>=_Size_wy || (Const.logicEnabled & LOGIC_MASK)!=LOGIC_TAG) return 0;
    return (Const.logicEnabled >> (2*slot)) & 3u;
}

static int logicInput(unsigned id)
{
    unsigned port=id>60?id-60:id;
    if(!port || port>_Size_port || !panelVisible(port)) return 0;
    unsigned mode=Const.s_GPIO[port-1].val;
    if(id>60) return mode==9 && port<=32;
    return mode==2 || mode==3 || mode==9 || (mode==4 && port<=32) ||
           (mode==10 && port>20);
}

// A disabled gate is a zero input in the existing evaluator. Reject empty
// enabled gates (especially AND/NOR), invalid links and stale input modes.
static int logicConnected(const struct s_Logic *rule)
{
    unsigned valid=0;
    for(unsigned level=0;level<3;level++){
        unsigned next=0;
        for(unsigned g=0;g<(4u>>level);g++){
            const uint8_t *names, *buffers;
            unsigned op;
#define READ_GATE(group) do { names=rule->group[g].NameInputSignal; \
    buffers=rule->group[g].inputBuffer; op=rule->group[g].logicalOperation; } while(0)
            if(!level) READ_GATE(InitGate);
            else if(level==1) READ_GATE(AddGate);
            else READ_GATE(FinGate);
#undef READ_GATE
            if(!op) continue;
            if(op>XOR) return 0;
            unsigned linked=0;
            for(unsigned j=0;j<(8u>>level);j++){
                unsigned id=names[j];
                if(buffers[j]>NOT) return 0;
                if(!id || !buffers[j]) continue;
                if(!level){
                    if(!logicInput(id)) return 0;
                    linked=1;
                } else {
                    if(id>(8u>>level)) return 0;
                    linked |= valid & (1u<<(id-1));
                }
            }
            if(!linked) return 0;
            next |= 1u<<g;
        }
        valid=next;
    }
    return valid!=0;
}

// One fixed-length decimal field, ordered as the packed gate records.
// Decode into a temporary copy so truncated requests cannot alter live gates.
static int logicCommit(const char *value)
{
    struct s_Logic rule;
    unsigned len=3+2*sizeof rule;
    if(strlen(value)!=len) return 0;
    for(unsigned i=0;i<len;i++) if(value[i]<'0'||value[i]>'9') return 0;
    unsigned slot=10*(value[0]-'0')+value[1]-'0';
    if(logicIndex(slot)<0 || Const.s_GPIO[20+slot].val!=value[2]-'0') return 0;
    for(unsigned i=0;i<sizeof rule;i++)
        ((uint8_t *)&rule)[i]=10*(value[3+2*i]-'0')+value[4+2*i]-'0';
    unsigned mode=rule.FinGate[0].logicalOperation ? (value[2]=='8'?2:1) : 0;
    if(mode && !logicConnected(&rule)) return 0;
    if((Const.logicEnabled & LOGIC_MASK)!=LOGIC_TAG) Const.logicEnabled=LOGIC_TAG;
    Const.logicEnabled=(Const.logicEnabled & ~(3u<<(2*slot))) | (mode<<(2*slot));
    Const.Logic[slot]=rule;
    Const.OutNameLogic[0].name=slot;
    return 1;
}

int GPIO_PK(int p);
void logicOutputs(void)
{
    for(unsigned slot=0;slot<_Size_wy;slot++){
        unsigned mode=logicMode(slot);
        if(!mode || mode!=(Const.s_GPIO[20+slot].val==8?2u:1u)) continue;
        int p=logicIndex(slot);
        if(p<0) continue;
        unsigned bit=1u<<(p%16);
        unsigned on=Var.Logic[slot].FGate[0].binaryOutputSignal & 1u;
        if(!!(Const.s_WY[p/16].val & bit)==on || !logicConnected(&Const.Logic[slot])) continue;
        if(mode==2 && ir_saved(slot)!=3) continue;
        Const.s_WY[p/16].val ^= bit;
        if(!GPIO_PK(p)) Const.s_WY[p/16].val ^= bit;
    }
}

// Two digits only select a view. Changing the dropdown never programs a rule.
static int logicRequest(const char *v)
{
    if(strlen(v)!=2) return logicCommit(v) ? 2 : 0;
    if(strspn(v,"0123456789")!=2) return 0;
    unsigned slot=10*(v[0]-'0')+v[1]-'0';
    if(logicIndex(slot)<0) return 0;
    Const.OutNameLogic[0].name=slot;
    return 1;
}
