// gcc -std=c11 -IInc tests/debug_dma.c -o /tmp/debug_dma && /tmp/debug_dma
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
static struct { uintptr_t CMAR, CPAR; unsigned CCR, CNDTR; } channel;
static struct { unsigned ISR, IFCR; } controller;
static struct { unsigned DR, CR3; } uart;
#define DMA1_Channel2 (&channel)
#define DMA1 (&controller)
#define USART3 (&uart)
enum { DMA_IFCR_CGIF2=16, USART_CR3_DMAT=128, DMA_ISR_TCIF2=32, DMA_ISR_TEIF2=128,
       DMA_CCR_EN=1, DMA_CCR_TCIE=2, DMA_CCR_TEIE=8, DMA_CCR_DIR=16, DMA_CCR_MINC=128 };
static int pending, masked, isr;
#define __get_IPSR() isr
#define __get_PRIMASK() masked
#define __DMB() ((void)0)
#define HAL_NVIC_ClearPendingIRQ(i) (pending=0)
#define HAL_NVIC_SetPriority(i,p,s) assert(p==12)
#define HAL_NVIC_EnableIRQ(i) ((void)0)
#define NVIC_SetPendingIRQ(i) (pending=1)
#include "debug_dma.inc"
static void irq(unsigned flags){
    assert(flags || pending);
    pending=0;
    controller.ISR=flags;
    DMA1_Channel2_IRQHandler();
}
static void check(const char *data,unsigned n){
    assert(channel.CCR && channel.CNDTR==n);
    assert(!memcmp((void *)channel.CMAR,data,n));
}
int main(void){
    const char *faults[] = {
        "\r\nRST wifi ", "RST UART wifi", "RST GSM", "GSM: SIM ERROR", "WIFI: FAIL",
        "[Touch] Blad wyjscia", "[LoRa] TX error", "[LoRa] RX timeout",
        "[HTTP] ESP missing prompt", "[HTTP] Odpowiedz 503", "[HTTP] /ir 401",
        "[HTTP] Wymagana autoryzacja 401", "[HTTP] TCP RST", "[Modbus] Wyjatek 2",
        "[SMTPS] RCPT TO 550", "[SMTPS] Blad autoryzacji 535", "[SMTPS] BearSSL 12",
        "[Firebase] HTTP 403", "[Firebase] DNS Firebase\r\n", "Mail queue full",
        "ERROR WRITE TO FLASH !!!!!", "NTP WiFi UDP open failed", "PRZEKROCZONO PK !!!"
    };
    for(unsigned i=0;i<sizeof faults/sizeof faults[0];++i){
        const char *c=debugColour(faults[i]);
        assert(c && !strcmp(c,"\033[91m"));
    }
    assert(!debugColour("[SMTPS] TCP LAN 465"));
    assert(!debugColour("[Firebase] TCP LAN 443"));
    assert(!debugColour("[SMTPS] Przyjeto 250"));
    assert(!debugColour("[LoRa] TX done"));
    assert(!strcmp(debugColour("[HTTP] ESP AT OK - bez resetu"),"\033[94m"));
    assert(!strcmp(debugColour("[HTTP] TCP SYN, port klienta 500"),"\033[94m"));
    assert(!strcmp(debugColour("[HTTP] Odpowiedz 200"),"\033[94m"));
    uart.CR3=1;
    debugDmaInit();
    assert(uart.CR3==129 && channel.CPAR==(uintptr_t)&uart.DR);
    debugHead=debugTail=UINT32_MAX-3;
    char data[512];
    memset(data,'a',sizeof data);
    debugWrite(data,8);
    memset(data,'b',sizeof data);
    irq(0);
    check("aaaa",4);
    debugWrite(data,504);
    irq(0);
    check("aaaa",4);
    debugWrite("overflow",8);
    assert(debugDropped==1);
    irq(DMA_ISR_TCIF2);
    assert(!memcmp((void *)channel.CMAR,"aaaa",4));
    assert(channel.CNDTR==508 && !memcmp((void *)(channel.CMAR+4),data,504));
    irq(DMA_ISR_TCIF2);
    assert(!channel.CCR && debugHead==debugTail);
    debugWrite(data,512);
    irq(0);
    irq(DMA_ISR_TEIF2);
    assert(!channel.CCR && debugDmaErrors==1 && debugTail==debugHead);
    masked=1; debugWrite("x",1); masked=0;
    isr=1; debugWrite("y",1); isr=0;
    assert(!pending);
    debugWrite("OK",2);
    irq(0);
    check("OK",2);
    irq(DMA_ISR_TCIF2);
    assert(!channel.CCR && debugTail==debugHead);
    debugHead=debugTail=510;
    debugText("[HTTP] OK");
    debugText("GSM: OK");
    debugText("WIFI: OK");
    debugText("[Touch] OK");
    debugText("[LoRa] OK");
    irq(0);
    check("\033[",2);
    irq(DMA_ISR_TCIF2);
    const char expected[]="94m[HTTP] OK\033[0m\033[33mGSM: OK\033[0m\033[32mWIFI: OK\033[0m"
                          "\033[38;5;130m[Touch] OK\033[0m[LoRa] OK";
    check(expected,sizeof expected-1);
    irq(DMA_ISR_TCIF2);
    debugHead=debugTail=0;
    debugWrite(data,505);
    debugText("GSM: OK");
    assert(debugHead==512 && !memcmp(debugRing+505,"GSM: OK",7));
    debugText("WIFI: OK");
    assert(debugDropped==2 && debugHead==512);
    puts("DMA queue and ANSI colours OK");
}
