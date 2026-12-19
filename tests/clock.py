"""Offline RTC priority test using the firmware services with simulated PHY and UART."""
from pathlib import Path
import tempfile
import subprocess

root = Path(__file__).resolve().parents[1]


def part(file, start, end=None):
    text = (root / file).read_text('latin1')
    pos = text.index(start)
    return text[pos:text.index(end, pos) if end else None]


code = r'''
#include <assert.h>
#include <arpa/inet.h>
#include <stdio.h>
#include <string.h>
#include "network_clock.h"
''' + part('Inc/modem_uart.h', 'typedef struct\n{\n   uint16_t year;', '//###') + part(
    'Inc/eth.h', '#define HTTP_task_LEN', 'struct ipConfig IpMyConfig;'
) + r'''
static struct ipConfig IpMyConfig = {.ip=0xc0a88920, .gateway=0xc0a88901};
static uint32_t tick, uid=12345678, lanId, wifiId;
static int linkUp=1, arpRequests, lanRequests, wifiRequests, gsmRequests, sets, saves;
static uint8_t rtc[6];
#define UID_BASE (&uid)
#define PHSTAT2_LSTAT 1
#define enc28j60PhyRead(x) linkUp
#define SEND_arp_request(...) (++arpRequests)
#define arpMatchIp(x) 1
#define dbg3(x)
#define HAL_OK 0
#define HAL_GetTick() tick
#define HAL_Delay(ms) (tick+=(ms))
static int email_enc,huart1,it2,licz_htt=20,email,delay_funkc[37];
static int start=1,wybor_bitowy,li_sms,idx_email_GPRS,gsm_flag,wysylka_sms,dzwon;
static char buf_rx[256],buf_rx2[512];
static struct {struct {int param;} s_Lan[1];} Const;
void UstawCzas(uint8_t y,uint8_t m,uint8_t d,uint8_t h,uint8_t mi,uint8_t s) {
    memcpy(rtc,(uint8_t[]){y,m,d,h,mi,s},6);
    sets++;
}
void WpisDatyNaPodtrzymanie(void) { saves++; }
static void udpSend(uint32_t src,uint32_t dst,int from,int to,int len,uint8_t *p,int flags) {
    assert(src==IpMyConfig.ip && dst==0xa29fc801u && to==123 && len==48 && p[0]==0x23);
    memcpy(&lanId,p+44,4);
    assert(from==49152+(lanId&16383));
    lanRequests++;
}
static void ResumptionReceiveDataFromWifi(void) { it2=0; buf_rx2[0]=0; }
static void SendDataToModemWifi(char *cmd) {
    it2+=sprintf(buf_rx2+it2,"%s",strstr(cmd,"CIPSEND") ? ">" : "OK\r\n");
}
static int HAL_UART_Transmit(int *uart,uint8_t *data,unsigned len,int timeout) {
    assert(len==48 && data[0]==0x23);
    memcpy(&wifiId,data+44,4);
    wifiRequests++;
    return HAL_OK;
}
static void dbg(const char *s) { assert(!strcmp(s,"AT+CCLK?\r")); gsmRequests++; }
static void ResumptionReceiveDataFromGSM(void) { buf_rx[0]=0; }
''' + part('Src/main.c', 'uint8_t computeDayOfWeek(', 'void UstawCzas(') + part(
    'Src/main.c', 'void convertUnixTimeToDate(', 'int8_t ResetGateLogic('
) + part('Src/eth.c', 'uint16_t netChecksum_udp_tcp(', 'void arpIpOut(') + part(
    'Src/eth.c', '#define TIME_HOST '
) + part('Src/modem_uart.c', '#include "wifi_clock.inc"', '// ESP firmware can split') + r'''
static void run(uint32_t elapsed) {
    tick+=elapsed;
    clockLanService();
    wifiClockService();
    gsmClockService();
}
static void packet(uint8_t *p,uint32_t id,uint32_t utc) {
    memset(p,0,48);
    p[0]=0x24; p[1]=2;
    uint32_t stamp=htonl(utc+2208988800u);
    memcpy(p+28,&id,4);
    memcpy(p+40,&stamp,4);
}
static void lanReply(void) {
    uint8_t frame[90]={0};
    struct netEthIpHeader *hdr=(void *)frame;
    struct netUdpHeader *udp=(void *)(frame+34);
    hdr->ip.vhl=0x45; hdr->ip.len=htons(76);
    hdr->ip.srcipaddr=htonl(TIME_HOST);
    hdr->ip.destipaddr=htonl(IpMyConfig.ip);
    udp->srcport=htons(123); udp->destport=htons(49152+(lanId&16383));
    udp->udplen=htons(56);
    packet(frame+42,lanId,1798758000u); // 31 Dec 2026 23:00:00 UTC
    clockLanReceive(frame,89);
    frame[70]^=1; // reply to an unrelated request
    clockLanReceive(frame,90);
    frame[70]^=1;
    frame[43]=0; // invalid stratum
    clockLanReceive(frame,90);
    assert(!sets && clockPhase==CLOCK_NTP);
    frame[43]=2;
    clockLanReceive(frame,90);
    assert(sets==1 && clockPhase==CLOCK_SYNCED);
    assert(!memcmp(rtc,(uint8_t[]){27,1,1,0,0,0},6));
}
static void priority(void) {
    tick=UINT32_MAX-1000; // force tick wrap during NTP wait
    Const.s_Lan[0].param=4;
    run(0); run(5); run(4999);
    assert(arpRequests==1 && lanRequests==1 && !wifiRequests && !gsmRequests);
    lanReply();
    run(3599999);
    assert(lanRequests==1 && !wifiRequests);
    run(1); run(1); run(5000);
    assert(lanRequests==2 && wifiRequests==1 && !gsmRequests && clockPhase==CLOCK_WIFI_WAIT);
    it2+=sprintf(buf_rx2+it2,"+IPD,4,48:");
    packet((uint8_t *)buf_rx2+it2,wifiId,1774746000u);
    it2+=21; // incomplete Wi-Fi payload
    run(2);
    assert(sets==1);
    it2+=27;
    run(5);
    assert(sets==2 && clockPhase==CLOCK_RETRY && !gsmRequests);
    assert(!memcmp(rtc,(uint8_t[]){26,3,29,3,0,0},6));
    linkUp=0;
    run(60000);
    assert(clockPhase==CLOCK_RETRY && wifiRequests==1 && !gsmRequests);
    run(3600000);
    assert(wifiRequests==2);
    run(4500);
    assert(clockPhase==CLOCK_GSM_WAIT && gsmRequests==1);
    strcpy(buf_rx,"+CCLK: \"26/02/29,12:34:56+00\"\r\n"); // invalid date
    run(1);
    assert(sets==2 && clockPhase==CLOCK_RETRY);
    Const.s_Lan[0].param=0;
    run(60000);
    assert(clockPhase==CLOCK_GSM_WAIT && gsmRequests==2);
    strcpy(buf_rx,"+CCLK: \"28/02/28,23:34:56+04\"\r\n");
    run(1);
    assert(sets==3 && !memcmp(rtc,(uint8_t[]){28,2,29,0,34,56},6));
    run(60000); run(5000); // all sources failed, RTC remains untouched
    assert(clockPhase==CLOCK_RETRY && sets==3 && saves==3);
    assert(!memcmp(rtc,(uint8_t[]){28,2,29,0,34,56},6));
    linkUp=1;
    run(1000); run(1);
    assert(lanRequests==3 && clockPhase==CLOCK_NTP);
}
int main(void) {
    priority();
    clockFromUtc(0);
    clockFromUtc(4102444800u);
    assert(sets==3);
    clockFromUtc(1774745999u);
    assert(!memcmp(rtc,(uint8_t[]){26,3,29,1,59,59},6));
    clockFromUtc(1792889999u);
    assert(!memcmp(rtc,(uint8_t[]){26,10,25,2,59,59},6));
    clockFromUtc(1792890000u);
    assert(!memcmp(rtc,(uint8_t[]){26,10,25,2,0,0},6));
    uint8_t p[48];
    packet(p,1,2085978497u); // one second after NTP's 2036 era rollover
    clockPacket(p,1);
    assert(!memcmp(rtc,(uint8_t[]){36,2,7,7,28,17},6));
    assert(sets==7 && saves==7);
    puts("Clock OK: LAN/Wi-Fi/GSM/RTC, stale replies, tick and NTP wrap, DST, leap day");
}
'''
with tempfile.TemporaryDirectory() as directory:
    binary = Path(directory) / 'clock'
    subprocess.run(['cc', '-std=gnu11', '-O1', '-fsanitize=undefined', '-fno-sanitize-recover=all',
                    '-I', root / 'Inc', '-x', 'c', '-', '-o', binary], input=code, text=True, check=True)
    subprocess.run([binary], check=True)
