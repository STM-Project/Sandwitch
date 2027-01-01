"""Simulate persistent settings, reset input and relay restore with the firmware code."""
from pathlib import Path
import re
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]


def part(file, start, end=None):
    text = (root / file).read_text('latin1')
    pos = text.index(start)
    return text[pos:text.index(end, pos) if end else None]


def config(start, end):
    return part('Inc/modem_uart.h', start, end)


ld = (root / 'STM32F103VETx_FLASH.ld').read_text('latin1')
start, length = re.search(r'FLASH \(rx\)\s*: ORIGIN = (0x\w+), LENGTH = (\d+)K', ld).groups()
assert int(start, 16) == 0x0800A000 and int(start, 16) + int(length)*1024 == 0x08070000
# Redirect only the memory-mapped read. Keep MCU addresses in the HAL writer.
save_translation = part('Src/http.c', 'int HttpSaveTranslation(', '// One short, read-only request')
save_translation = save_translation.replace('(const unsigned char *)_AdrFlashToRAM', '(IMAGE + OFFSET)')
code = r'''
#include <stdint.h>
#include <string.h>
#include <assert.h>
#include <stdio.h>
#define dbg3(...)
#define __IO volatile
#define FLASH_PAGE_SIZE 2048u
#define FLASH_TYPEERASE_PAGES 1
#define FLASH_TYPEPROGRAM_WORD 2
#define HAL_OK 0
typedef struct { uint32_t TypeErase, PageAddress, NbPages; } FLASH_EraseInitTypeDef;
typedef int FLASH_OBProgramInitTypeDef;
#include "flash_in.h"
uint32_t PAGEError, long_p;
''' + part('Inc/define.h', '#define _AdrFlashToIR ', '#define _AdrFlashToRAM ') + part(
    'Inc/define.h', '#define _AdrFlashToRAM ', '\n'
) + '\n' + part('Inc/gpio.h', '#define __Port_Ogoln_1 ', '#define P1_ogoln__0') + config(
    '#define _Size_port ', 'unsigned char b_sms['
) + config('#define _IleLor ', '\n') + '\n' + config('#define _Size_Zmienne_zapisywalne ', '\n') + '\n' + config(
    'struct __attribute__ ((packed))  _IniGate', '//############################# - Dynamiczna'
) + r'''
_Static_assert(__builtin_offsetof(struct Zmienne_zapisywalne, mbFlags) == 12016, "Legacy settings moved");
_Static_assert(__builtin_offsetof(struct Zmienne_zapisywalne,touchFit)==12248, "Legacy settings moved");
_Static_assert(sizeof Const == 12448, "Layout changed");
_Static_assert(ADDR_FLASH_PAGE_20 == 0x0800A000 && _AdrFlashToIR == 0x08070000, "App extent");
_Static_assert(_AdrFlashToIR + 2*_Size_ir*FLASH_PAGE_SIZE == _AdrFlashToRAM, "IR pages");
_Static_assert(_AdrFlashToRAM == 0x08077000 && _AdrFlashToRAM + 7*FLASH_PAGE_SIZE == ADDR_FLASH_PAGE_245, "Settings");
_Static_assert(ADDR_FLASH_PAGE_255 + FLASH_PAGE_SIZE == 0x08080000, "Flash extent");
#define BASE ADDR_FLASH_PAGE_0
#define OFFSET (_AdrFlashToRAM - BASE)
static uint32_t mock_flash[512*1024 / 4];
#define IMAGE ((uint8_t *)mock_flash)
#define CFG ((uint8_t *)&Const)
static unsigned unlocked, locks, erases, words, fault, pause, inputs, reads;
static uint32_t next, end;
static int HAL_FLASH_Unlock(void) {
    assert(!unlocked);
    unlocked = 1;
    return fault == 1;
}
static int HAL_FLASH_Lock(void) {
    assert(unlocked);
    unlocked = 0;
    locks++;
    return HAL_OK;
}
static int HAL_FLASHEx_Erase(FLASH_EraseInitTypeDef *e, uint32_t *err) {
    assert(unlocked && e->TypeErase == FLASH_TYPEERASE_PAGES);
    next = e->PageAddress;
    end = next + e->NbPages*FLASH_PAGE_SIZE;
    assert(next >= _AdrFlashToRAM && next % FLASH_PAGE_SIZE == 0 && end <= ADDR_FLASH_PAGE_245);
    erases++;
    if (fault == 2) return 1;
    memset(IMAGE + (next-BASE), 0xff, end-next);
    return HAL_OK;
}
static int HAL_FLASH_Program(int mode, uint32_t adr, uint32_t value) {
    assert(unlocked && mode == FLASH_TYPEPROGRAM_WORD);
    assert(next == adr && adr < end && mock_flash[(adr-BASE)/4] == 0xffffffffu);
    next += 4;
    words++;
    if (words+2 == fault) return 1;
    mock_flash[(adr-BASE)/4] = value;
    return HAL_OK;
}
static void HAL_Delay(int ms) {assert(!unlocked); pause += ms;}
#define SetPinAsInput(...) ((void)0)
#define TM_GPIO_GetInputPinValue(...) ((inputs >> reads++) & 1u)
typedef int GPIO_TypeDef;
#define GPIO_PIN_SET 1
#define GPIO_PIN_RESET 0
static int restored[34];
static uint8_t buf_p[7];
static int oblicz_dzien(void) { return 1; }
static void NrPortuNaPortZewn(unsigned n, GPIO_TypeDef **gpio, uint16_t *pin) {
    *pin = n;
    *gpio = restored;
}
static void HAL_GPIO_WritePin(GPIO_TypeDef *gpio, uint16_t pin, unsigned state) {
    assert(pin >= 21 && pin <= 33 && gpio[pin] == -1);
    gpio[pin] = state;
}
#define Wifi_AP_ssid "test-ap"
#define Wifi_AP_haslo "test-password"
#define SX1278_434MHZ 1
#define SX1278_POWER_14DBM 2
#define SX1278_LORA_SF_9 3
#define SX1278_LORA_BW_20_8KHZ 4
#define _REJ
static int RotCzasNext, NrRot, RotDoby, rtc_writes;
#define HAL_RTCEx_BKUPWrite(handle, reg, value) do {assert((value) == 0); rtc_writes++;} while(0)
''' + part('Src/ds18b20.c', 'void wartTemp (', 'void wartTemp_odwrotnie (') + part(
    'Src/main.c', 'int8_t ResetGateLogic(', 'int8_t GateLogicOperat('
) + part('Src/flash_in.c', 'static int writeSettings(', 'void Flash_mapa_read') + part(
    'Src/flash_in.c', 'void Flash_xxx_read(', 'void Flash_upload_read'
) + part('Src/flash_in.c', 'int saveSettingsRange(') + part(
    'Src/main.c', 'static int RstGpioKonfig(void)\n', 'uint32_t Mediana_tt('
) + part('Src/gpio.c', 'static int timerState(', 'void ObslugaTimer(void)') + part(
    'Src/gpio.c', 'void GPIO_PK_start(int p)'
) + save_translation + r'''
static void prepare(unsigned error) {
    assert(!unlocked);
    memset(IMAGE, 0xa5, sizeof mock_flash);
    locks = erases = words = pause = 0;
    fault = error;
}
static void unaffected(uint32_t begin, uint32_t limit) {
    assert(!unlocked);
    for (unsigned i=0; i<begin; i++) assert(IMAGE[i] == 0xa5);
    for (unsigned i=limit; i<sizeof mock_flash; i++) assert(IMAGE[i] == 0xa5);
}
static void full(void) {Flash_in_progr_char_na_32(_AdrFlashToRAM, CFG, sizeof Const);}
static void partial(void *ptr, int n) {FlashWsadPrg((int)(uintptr_t)ptr, n);}
static void page(void *ptr, unsigned n, unsigned count) {
    prepare(0);
    uint32_t offset = (uint8_t *)ptr-CFG;
    uint32_t begin = offset / FLASH_PAGE_SIZE * FLASH_PAGE_SIZE;
    uint32_t bytes = count * FLASH_PAGE_SIZE;
    partial(ptr,n);
    assert(erases == count && locks == count && pause == 200*(count-1));
    unaffected(OFFSET+begin, OFFSET+begin+bytes);
    if (begin+bytes > sizeof Const) bytes = sizeof Const-begin;
    assert(words == bytes/4);
    uint8_t tmp[sizeof Const];
    Flash_xxx_read((uintptr_t)(IMAGE + OFFSET + begin), tmp, bytes);
    assert(!memcmp(tmp, CFG+begin, bytes));
}
static void translation(void) {
    char request[768], invalid[768];
    struct Zmienne_zapisywalne expected = Const, stored;
    prepare(0);
    for (unsigned ch=0; ch<2; ++ch) {
        struct s_TabelaT *table = &expected.s_TT[ch];
        memset(table, 0, sizeof *table);
        unsigned pos = sprintf(request,"POST /tt-save HTTP/1.1\r\n%s: %u",ch ? "x-tt" : "X-TT",ch);
        for (unsigned i=0; i<100; ++i) {
            unsigned whole = (i*101u) | (((i+ch)&1u)<<15);
            unsigned fraction = ch ? 99-i : i;
            table->dd[i] = whole;
            table->mm[i] = fraction;
            sprintf(request+pos+6*i,"%04X%02X",whole,fraction);
        }
        strcpy((char *)table->jm,ch ? "mV" : "kPa/s");
        strcpy(request+pos+600,ch ? "6D56\r\n\r\n" : "6B50612F73\r\n\r\n");
        assert(HttpSaveTranslation(request));
        assert(erases == ch+1 && words == (ch+1)*sizeof Const/4 && locks == erases);
        assert(!memcmp(&expected,CFG,sizeof Const));
        Flash_xxx_read((uintptr_t)(IMAGE+OFFSET),(uint8_t *)&stored,sizeof stored);
        assert(!memcmp(&expected,&stored,sizeof stored));
        /* Even a stale RAM copy should be refreshed without another erase. */
        assert(HttpSaveTranslation(request));
        Const.s_TT[ch].mm[50] ^= 1;
        assert(HttpSaveTranslation(request));
        assert(!memcmp(&expected,CFG,sizeof Const));
        const char *bad[] = {"271000","000064","00?000","\r\n\r\n"};
        for (unsigned i=0; i<sizeof bad/sizeof *bad; i++) {
            strcpy(invalid,request);
            memcpy(invalid+pos+99*6,bad[i],strlen(bad[i]));
            assert(!HttpSaveTranslation(invalid));
        }
        strcpy(invalid,request);
        invalid[pos-1]='2';
        assert(!HttpSaveTranslation(invalid));
        const char *suffix[] = {"FF\r\n\r\n","1F\r\n\r\n","414243444546\r\n\r\n","41\r\n"};
        for (unsigned i=0; i<sizeof suffix/sizeof *suffix; i++) {
            strcpy(invalid,request);
            strcpy(invalid+pos+600,suffix[i]);
            assert(!HttpSaveTranslation(invalid));
        }
        assert(!HttpSaveTranslation("POST /tt-save HTTP/1.1\r\n\r\n"));
        assert(!memcmp(&expected,CFG,sizeof Const));
        assert(erases == ch+1 && words == (ch+1)*sizeof Const/4 && locks == erases);
        unaffected(OFFSET, ADDR_FLASH_PAGE_245-BASE);
    }
    /* A failed save must be reported and retryable even if RAM has changed. */
    prepare(2);
    assert(!HttpSaveTranslation(request) && erases == 1 && locks == 1 && !words);
    fault = 0;
    assert(HttpSaveTranslation(request) && erases == 2 && locks == 2 && words == sizeof Const/4);
    puts("HTTP translation tables: 2 x 100 entries, retry, identical and invalid requests OK");
}
int main(void) {
    assert((uintptr_t)&Const <= INT32_MAX && (uintptr_t)mock_flash <= UINT32_MAX);
    for (unsigned i=0; i<sizeof Const; i++) CFG[i] = i*73u + (i>>8);
    uint8_t expected[sizeof Const];
    memcpy(expected, CFG, sizeof Const);
    prepare(0);
    full();
    assert(erases == 1 && locks == 1 && words == sizeof Const/4 && end == ADDR_FLASH_PAGE_245);
    unaffected(OFFSET, ADDR_FLASH_PAGE_245-BASE);
    for (unsigned i=OFFSET+sizeof Const; i<ADDR_FLASH_PAGE_245-BASE; i++) assert(IMAGE[i] == 0xff);
    memset(CFG, 0, sizeof Const);
    Flash_xxx_read((uintptr_t)(IMAGE+OFFSET), CFG, sizeof Const);
    assert(!memcmp(CFG, expected, sizeof Const));
    /* Earlier firmware left the new settings erased on page six. */
    memset(IMAGE+OFFSET+12016,0xff,8);
    memset(CFG,0,sizeof Const);
    Flash_xxx_read((uintptr_t)(IMAGE+OFFSET), CFG, sizeof Const);
    assert(!memcmp(CFG,expected,12016) && Const.mbFlags==UINT32_MAX);
    memcpy(CFG,expected,sizeof Const);
    /* Unlock, erase, then first and final word programming failures. */
    const unsigned errors[] = {1, 2, 3, 2 + sizeof Const/4};
    for (unsigned k=0; k<sizeof errors/sizeof *errors; k++) {
        unsigned i = errors[k];
        prepare(i);
        full();
        assert(!unlocked && locks == 1 && erases == (i>=2) && words == (i>2 ? i-2 : 0));
        unaffected(OFFSET, ADDR_FLASH_PAGE_245-BASE);
    }
    page(&Const.s_WY[0].val, sizeof Const.s_WY, 1);
    page(&Const.s_PWM[0].freq, sizeof Const.s_PWM, 1);
    page(&Const.favorites, sizeof Const.favorites, 1);
    page(CFG, FLASH_PAGE_SIZE, 1);
    page(CFG+FLASH_PAGE_SIZE-1, 2, 2);
    page(CFG+sizeof Const-1, 1, 1);
    prepare(3);
    partial(CFG+FLASH_PAGE_SIZE-1, 2);
    assert(!unlocked && locks == 1 && words == 1 && erases == 1);
    prepare(0);
    partial(CFG, 0);
    partial(CFG+sizeof Const-1, 2);
    partial(CFG+sizeof Const, 1);
    Flash_in_progr_char_na_32(ADDR_FLASH_PAGE_237, CFG, sizeof Const);
    Flash_in_progr_char_na_32(_AdrFlashToRAM, CFG, sizeof Const-1);
    assert(!locks && !erases && !words);
    for (inputs=0; inputs<32; inputs++) {
        Const.s_Lan[1].param = 0x55;
        reads = pause = 0;
        RstGpioKonfig();
        assert(reads <= 5 && pause == 100*reads);
        assert(Const.s_Lan[1].param == (inputs == 31 ? 0 : 0x55));
    }
''' + part('Src/http.c', 't_wy[0]=__Port_PK_1;', 't_pt[0]=__Port_Ogoln_1;') + r'''
    memset(CFG, 0xff, sizeof Const);
    memset(restored, -1, sizeof restored);
    Const.s_Rej[0].param = 0;
    ResetFlash();
    assert(Const.touchFit.ax==4096 && Const.touchFit.ay==4096 && !Const.touchFit.bx && !Const.touchFit.by);
    assert(Const.s_Lan[1].param == 0x55 && !Const.portProfile && !Const.smtp_host[0]);
    assert(!Const.s_Rot[0].sta && rtc_writes == 3 && !Const.s_Rej[0].param);
    for (int p=0; p<_Size_port; p++) assert(Const.s_GPIO[p].val == 6);
    for (int p=0; p<_Size_wy; p++) {
        assert(!restored[t_wy[p]] && !(Const.s_WY[0].val & (1u<<p)));
        assert(!Const.s_Tim[p].akt && !Const.s_Term[p].akt && !Const.s_Rot[0].ma[p]);
    }
    translation();
    for (unsigned val=0; val<=15; val++) for (int bit=0; bit<2; bit++) {
        memset(restored, -1, sizeof restored);
        Const.s_WY[0].val = bit ? 0x1555 : 0xaaa;
        buf_p[4] = bit ? 3 : 1;
        for (int p=0; p<13; p++) {
            Const.s_GPIO[t_wy[p]-1].val = val;
            Const.s_Tim[p].akt = 129;
            Const.s_Tim[p].godzON1 = 60;
            Const.s_Tim[p].godzOF1 = 7200;
            int stored = (Const.s_WY[0].val >> p) & 1;
            GPIO_PK_start(p);
            int expected = val == 10 ? !bit : stored;
            assert(restored[t_wy[p]] == ((val==0 || val==10 || val==11) ? expected : -1));
            assert(((Const.s_WY[0].val >> p) & 1) == expected);
        }
    }
    puts("Power: 12448 B settings round-trip, 7 pages, failures, partial saves, factory reset and 13 output states OK");
}
'''
with tempfile.TemporaryDirectory() as out:
    exe = str(Path(out)/'power')
    subprocess.run(['gcc', '-std=gnu11', '-O1', '-no-pie', '-fsanitize=address,undefined',
                    '-fno-sanitize-recover=all', '-I', str(root/'Inc'), '-x', 'c', '-', '-o', exe],
                   input=code, text=True, check=True)
    subprocess.run([exe], check=True)
