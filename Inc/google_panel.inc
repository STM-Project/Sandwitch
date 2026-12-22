// The Apps Script receives port rows in physical port order.
// Values use the same units and missing-data markers as the Modbus input registers.
extern char KolorTemp(int);

static unsigned googlePanelHex(char *out, const unsigned char *name, unsigned maxBytes)
{
    static const char digits[] = "0123456789abcdef";
    unsigned length = 0;
    while(name && length < 2 * maxBytes && *name && *name != 0xff){
        out[length++] = digits[*name >> 4];
        out[length++] = digits[*name++ & 15];
    }
    out[length] = 0;
    return length;
}

static char *googlePanelRow(char *out, unsigned port)
{
    if(!panelVisible(port)) return out + sprintf(out, "%u,-1.", port);
    unsigned mode = Const.s_GPIO[port-1].val;
    int output = mbOutput(port);
    const unsigned char *name = Const.s_GPIO[port-1].nazwa;
    const unsigned char *second = NULL;
    int sensor = -1, humidity = -1;
    if(output >= 0 && (mode == 0 || mode == 8 || mode == 10 || mode == 11))
        name = Const.s_PK[output].nazwa;
    if(mode == 4 || mode == 13){
        for(unsigned i=0; i<_Size_we; i++)
            if(t_we[i] == port) name = Const.s_WE[i].nazwa;
    }
    if(mode == 2 || mode == 3 || mode == 9){
        sensor = WyszukajNrCzujkiDlaPortu(port);
        if(sensor >= 0) name = Const.s_Czujki[sensor].nazwa;
        if(mode == 9){
            humidity = WyszukajNrCzujkiDlaPortu_2(port);
            if(humidity >= 0) second = Const.s_Czujki[humidity].nazwa;
        }
    }

    out += sprintf(out, "%u,%u,%u,", port, mode, (unsigned)mbWritable(port));
    out += googlePanelHex(out, name, 30);
    *out++ = ',';
    out += googlePanelHex(out, second, 30);
    switch(mode){
    case 2: case 3: case 9:
        out += sprintf(out, ",%d", (int16_t)mbMeasurement(32+port));
        if(mode == 9) out += sprintf(out, ",%u", mbMeasurement(65+port));
        out += sprintf(out, ",%c", sensor >= 0 ? KolorTemp(sensor) : '0');
        if(mode == 9) out += sprintf(out, ",%c", humidity >= 0 ? KolorTemp(humidity) : '0');
        break;
    case 4: case 13: case 0: case 8: case 10: case 11:
        out += sprintf(out, ",%u", mbMeasurement(98+port));
        break;
    case 1:
        out += sprintf(out, ",%u", mbMeasurement(131+port));
        break;
    case 5:
        if(port == 15 || port == 16){
            unsigned address = 167 + 2*(port-15);
            uint32_t translated = (uint32_t)mbMeasurement(address) << 16 | mbMeasurement(address+1);
            out += sprintf(out, ",%u,%ld", mbMeasurement(165+port-15), (long)(int32_t)translated);
            *out++ = ',';
            out += googlePanelHex(out, Const.s_TT[port-15].jm, sizeof Const.s_TT[0].jm);
        }
        break;
    case 7:
        if(port >= 17 && port <= 20){
            unsigned address = 171 + 14*(port-17);
            for(unsigned i=0; i<14; i+=2){
                uint32_t part = (uint32_t)mbMeasurement(address+i) << 16 | mbMeasurement(address+i+1);
                out += sprintf(out, ",%lu", (unsigned long)part);
            }
            *out++ = ',';
            out += googlePanelHex(out, Const.s_Imp[port-17].jedn, sizeof Const.s_Imp[0].jedn);
        }
        break;
    }

    if(output >= 0 && mode == 11){
        const struct s_termostat *t = &Const.s_Term[output];
        out += sprintf(out, ",%u,%d,%d,%u", t->nr_temp, t->prog, t->hist, t->czas_reak);
    }
    if(output >= 0 && mode == 10){
        const struct s_timer *t = &Const.s_Tim[output];
        const uint32_t times[] = {t->godzON1,t->godzON2,t->godzON3,t->godzON4,
                                  t->godzOF1,t->godzOF2,t->godzOF3,t->godzOF4};
        out += sprintf(out, ",%u", t->akt & 127u);
        for(unsigned i=0; i<8; i++) out += sprintf(out, ",%lu", (unsigned long)times[i]);
    }
    *out++ = '.';
    return out;
}

// Settings are written only on an actual change. Verify the affected bytes
// before acknowledging the command, and restore the active copy on failure.
static int googlePanelSave(void *dst, const void *value, void *previous, unsigned size)
{
    if(!memcmp(dst, value, size)) return 1;
    memcpy(previous, dst, size);
    memcpy(dst, value, size);
    FlashWsadPrg((int)(uintptr_t)dst, size);
    uintptr_t offset = (uintptr_t)dst - (uintptr_t)&Const;
    const volatile uint8_t *flash = (void *)_AdrFlashToRAM;
    for(unsigned i=0; i<size; i++){
        if(flash[(offset+i)^3u] != ((const uint8_t *)value)[i]){
            memcpy(dst, previous, size);
            return 0;
        }
    }
    return 1;
}

// Command codes: 1 relay, 2 PWM, 3 thermostat, 4 timer.
// Results: 1 applied, 2 invalid, 3 blocked, 4 write failed.
static unsigned googlePanelCommand(unsigned code, unsigned port, const int32_t *v, int validate)
{
    if(port < 21 || port > 33 || !panelVisible(port) || !(GC.flags & 2)) return 3;
    int i = mbOutput(port);
    if(i < 0) return 3;
    unsigned mode = Const.s_GPIO[port-1].val;
    switch(code){
    case 1:
        if(mode != 0 || !mbWritable(port)) return 3;
        if(v[0] < 0 || v[0] > 1) return 2;
        if(validate) return 1;
        unsigned old = Const.s_WY[0].val;
        unsigned bit = 1u << i;
        unsigned next = v[0] ? old | bit : old & ~bit;
        if(next != old){
            Const.s_WY[0].val = next;
            if(!GPIO_PK(i)){
                Const.s_WY[0].val = old;
                return 4;
            }
        }
        return 1;
    case 2:
        if(mode != 1 || port > 23 || !mbWritable(port)) return 3;
        if(v[0] < 0 || v[0] > 100) return 2;
        if(validate) return 1;
        if(Const.s_PWM[port-21].duty != v[0]){
            Const.s_PWM[port-21].duty = v[0];
            GPIO_PWM(port-21);
        }
        return 1;
    case 3: {
        if(mode != 11) return 3;
        struct s_termostat next = Const.s_Term[i], previous;
        if(v[0] < -32768 || v[0] > 32766 || v[1] < 0 || v[1] > 32766 ||
           v[2] < 0 || v[2] > 5999) return 2;
        if(validate) return 1;
        next.prog = v[0];
        next.hist = v[1];
        next.czas_reak = v[2];
        if(!memcmp(&Const.s_Term[i], &next, sizeof next)) return 1;
        if(!googlePanelSave(&Const.s_Term[i], &next, &previous, sizeof next)) return 4;
        Var.wsk_termost[i] = 0;
        Var.delay_termost[i] = 0;
        return 1;
    }
    case 4: {
        if(mode != 10) return 3;
        if(v[0] < 0 || v[0] > 127) return 2;
        for(unsigned j=1; j<=8; j++) if(v[j] < 0 || v[j] > 86400) return 2;
        if(validate) return 1;
        struct s_timer next = {v[1],v[2],v[3],v[4],v[5],v[6],v[7],v[8],
                               (Const.s_Tim[i].akt & 128u) | (unsigned)v[0]};
        struct s_timer previous;
        return googlePanelSave(&Const.s_Tim[i], &next, &previous, sizeof next) ? 1 : 4;
    }
    default:
        return 2;
    }
}
