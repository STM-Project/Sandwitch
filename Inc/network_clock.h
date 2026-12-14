#ifndef NETWORK_CLOCK_H
#define NETWORK_CLOCK_H
#include <stdint.h>
void clockFromUtc(uint32_t utc);
typedef enum {
    CLOCK_LAN, CLOCK_ARP, CLOCK_NTP, CLOCK_WIFI, CLOCK_WIFI_WAIT,
    CLOCK_GSM, CLOCK_GSM_WAIT, CLOCK_RETRY, CLOCK_SYNCED
} ClockPhase;
extern ClockPhase clockPhase;
void clockStep(ClockPhase next);
int clockInTime(unsigned timeout);
void clockLanService(void);
void clockLanReceive(const uint8_t *frame, unsigned length);
void convertUnixTimeToDate(uint32_t t);
uint32_t convertDateToUnixTime(void);
void UstawCzas(uint8_t,uint8_t,uint8_t,uint8_t,uint8_t,uint8_t);
void WpisDatyNaPodtrzymanie(void);
uint32_t clockNonce(void);
void clockPacket(const uint8_t *p, uint32_t nonce);
#endif
