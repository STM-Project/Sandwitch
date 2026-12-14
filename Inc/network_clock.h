#ifndef NETWORK_CLOCK_H
#define NETWORK_CLOCK_H
#include <stdint.h>
void clockFromUtc(uint32_t utc);
int clockHasNetworkTime(void);
int clockIsFresh(void);
void clockLanService(void);
void clockLanReceive(const uint8_t *frame, unsigned length);
void convertUnixTimeToDate(uint32_t t);
uint32_t convertDateToUnixTime(void);
void UstawCzas(uint8_t,uint8_t,uint8_t,uint8_t,uint8_t,uint8_t);
void WpisDatyNaPodtrzymanie(void);
uint32_t clockNonce(void);
void clockPacket(const uint8_t *p, uint32_t nonce);
#endif
