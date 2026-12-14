#include "network_clock.h"

// Older ESP-AT versions have UDP but no CIPSNTPTIME. Hold the UART only
// for local command handshakes. The network reply arrives in the main loop.
static int clockCommand(char *cmd, const char *reply)
{
    int start=it2;
    SendDataToModemWifi(cmd);
    for (unsigned i=0;i<100;++i) {
        HAL_Delay(1);
        if (strstr(buf_rx2+start,"ERROR\r\n")) return 0;
        if (strstr(buf_rx2+start,reply)) return 1;
    }
    return 0;
}

static int wifiClockService(void)
{
    static uint32_t attempt,nonce;
    static uint8_t waiting;
    uint8_t query[48]={0x23};
    unsigned elapsed=HAL_GetTick()-attempt;
    if (licz_htt!=20 || !(Const.s_Lan[0].param&4)) {
        waiting=0;
        if (clockPhase==CLOCK_WIFI && !(Const.s_Lan[0].param&4)) clockStep(CLOCK_GSM);
        return 0;
    }
    if (email || delay_funkc[31]) return 0;
    char *frame=strstr(buf_rx2,"+IPD,");
    if (waiting) {
        // Do not hand a partial binary packet to the HTTP parser.
        if (frame && it2 < frame-buf_rx2+10 && elapsed<3000) return 1;
        if (frame && !strncmp(frame,"+IPD,4,48:",10)) {
            // Binary NTP data contains zeros. Use the UART byte count.
            if (it2 < frame-buf_rx2+58) {
                if (elapsed<3000) return 1;
                memset(frame,' ',it2-(frame-buf_rx2));
            } else {
                if (elapsed<3000 && clockPhase==CLOCK_WIFI_WAIT) clockPacket((uint8_t *)frame+10,nonce);
                memset(frame,' ',58);
            }
        } else if (!frame && elapsed<3000) return 0;
        waiting=0;
        if (!strstr(buf_rx2,"4,CLOSED") && !strstr(buf_rx2,"4,CONNECT FAIL"))
            clockCommand("AT+CIPCLOSE=4\r\n","OK\r\n");
        return 0;
    }
    if (clockPhase!=CLOCK_WIFI || frame ||
        (it2 && buf_rx2[it2-1]!='\n')) return 0;
    clockStep(CLOCK_WIFI_WAIT);
    attempt=HAL_GetTick();
    ResumptionReceiveDataFromWifi();
    // Never close link 4 if another client already owns it.
    if (!clockCommand("AT+CIPSTART=4,\"UDP\",\"162.159.200.1\",123\r\n","OK\r\n")) return 0;
    if (strstr(buf_rx2,"+IPD,") || !clockCommand("AT+CIPSEND=4,48\r\n",">")) {
        clockCommand("AT+CIPCLOSE=4\r\n","OK\r\n");
        return 0;
    }
    nonce=clockNonce();
    memcpy(query+44,&nonce,4);
    HAL_UART_Transmit(&huart1,query,sizeof query,30);
    waiting=1;
    return 0;
}
