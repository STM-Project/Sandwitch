#include "network_clock.h"

// Older ESP-AT versions have UDP but no CIPSNTPTIME. Hold the UART only
// for local command handshakes. The network reply arrives in the main loop.
static int clockCommand(char *cmd, const char *reply)
{
    int start=it2;
    SendDataToModemWifi(cmd);
    for (unsigned i=0;i<300;++i) {
        HAL_Delay(1);
        if (strstr(buf_rx2+start,"ERROR\r\n")) return 0;
        if (strstr(buf_rx2+start,reply)) return 1;
    }
    return 0;
}

static int wifiClockService(void)
{
    static uint32_t attempt,nonce;
    static uint8_t waiting,ready,alternate;
    uint8_t query[48]={0x23};
    unsigned elapsed=HAL_GetTick()-attempt;
    if (licz_htt!=20 || !(Const.s_Lan[0].param&4)) {
        waiting=ready=0;
        if (clockPhase==CLOCK_WIFI && !(Const.s_Lan[0].param&4)) clockStep(CLOCK_GSM);
        return 0;
    }
    // The ESP can finish association after the first fallback window.
    if (!ready) {
        ready=1;
        if (clockPhase==CLOCK_RETRY || clockPhase==CLOCK_GSM ||
            clockPhase==CLOCK_WIFI) clockStep(CLOCK_WIFI);
    }
    if (email || delay_funkc[31]) return 0;
    char *frame=strstr(buf_rx2,"+IPD,");
    if (waiting) {
        // A response can arrive between two parser calls. Keep binary
        // traffic here and leave HTTP packets on the other links intact.
        if (!frame && elapsed<3000) return 1;
        if (frame && it2 < frame-buf_rx2+10 && elapsed<3000) return 1;
        if (frame && !strncmp(frame,"+IPD,4,48",9) &&
            (frame[9]==':' || frame[9]==',')) {
            // CIPDINFO may add remote IP and port before the colon.
            char *data=strchr(frame+9,':');
            int available=it2-(frame-buf_rx2);
            if (!data || it2 < data-buf_rx2+49) {
                if (elapsed<3000) return 1;
                if (available>0) memset(frame,' ',available);
            } else {
                if (elapsed<3000 && clockPhase==CLOCK_WIFI_WAIT)
                    clockPacket((uint8_t *)data+1,nonce);
                memset(frame,' ',data-frame+49);
            }
        }
        if (clockPhase==CLOCK_WIFI_WAIT) dbg3("\r\nNTP WiFi no valid reply");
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
    alternate^=1;
    char *open=alternate ? "AT+CIPSTART=4,\"UDP\",\"162.159.200.1\",123\r\n"
                         : "AT+CIPSTART=4,\"UDP\",\"216.239.35.0\",123\r\n";
    if (!clockCommand(open,"OK\r\n")) {
        dbg3("\r\nNTP WiFi UDP open failed");
        return 0;
    }
    if (strstr(buf_rx2,"+IPD,") || !clockCommand("AT+CIPSEND=4,48\r\n",">")) {
        clockCommand("AT+CIPCLOSE=4\r\n","OK\r\n");
        return 0;
    }
    nonce=clockNonce();
    memcpy(query+44,&nonce,4);
    if (HAL_UART_Transmit(&huart1,query,sizeof query,30)!=HAL_OK)
        dbg3("\r\nNTP WiFi UART TX error");
    attempt=HAL_GetTick();
    waiting=1;
    // Do not pass a fast binary reply to the HTTP parser in this iteration.
    return 1;
}
