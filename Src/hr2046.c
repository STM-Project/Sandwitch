#include "stm32f1xx_hal.h"
#include "hr2046.h"

#define PEN GPIO_PIN_12
#define CS GPIO_PIN_13
#define CLK GPIO_PIN_6
#define DIN GPIO_PIN_4
#define DOUT GPIO_PIN_5
#define HORIZONTAL 0xD0u /* X, 12 bits, differential, PENIRQ enabled after conversion */
static volatile uint8_t pressed;

void HR2046_Init(void)
{
    __HAL_RCC_AFIO_CLK_ENABLE();
    GPIOE->BSRR = CS;
    GPIO_InitTypeDef pin = {CS, GPIO_MODE_OUTPUT_PP, GPIO_NOPULL, GPIO_SPEED_FREQ_LOW};
    HAL_GPIO_Init(GPIOE, &pin);
    pin.Pin = DOUT;
    pin.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOB, &pin);
    pin.Pin = PEN;
    pin.Mode = GPIO_MODE_IT_FALLING;
    pin.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOE, &pin);
    EXTI->PR = PEN;
    HAL_NVIC_SetPriority(EXTI15_10_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);
    if (!(GPIOE->IDR & PEN)) pressed = 1;
}

void EXTI15_10_IRQHandler(void)
{
    if (EXTI->PR & PEN) {
        EXTI->PR = PEN;
        pressed = 1;
    }
}

static void halfClock(void)
{
    for (volatile unsigned i=0; i<6; ++i) __NOP();
}

static int readX(void)
{
    unsigned cmd = HORIZONTAL, raw = 0;
    for (unsigned i=0; i<24; ++i) {
        GPIOB->BSRR = (cmd & 128) ? DIN : ((uint32_t)DIN << 16);
        cmd <<= 1;
        halfClock();
        GPIOB->BSRR = CLK;
        halfClock();
        raw = (raw << 1) | !!(GPIOB->IDR & DOUT);
        GPIOB->BRR = CLK;
    }
    return (raw >> 3) & 4095;
}

/* Called only between LCD and radio transactions in the foreground. */
static int position(void)
{
    if (!(GPIOE->ODR & GPIO_PIN_1) || !(GPIOD->ODR & GPIO_PIN_3)) return -1;
    GPIOB->BRR = CLK;
    GPIOE->BRR = CS;
    halfClock();
    readX(); /* discard settling sample */
    int a = readX(), b = readX(), c = readX();
    halfClock();
    GPIOE->BSRR = CS;
    halfClock();
    if (a < 40 || a > 4055 || b-a > 120 || a-b > 120 ||
        c-a > 120 || a-c > 120 || (GPIOE->IDR & PEN)) return -1;
    return (a+b+c)/3;
}

int HR2046_Step(void)
{
    static uint32_t last;
    static uint8_t held, released;
    if (!pressed && !held) return 0;
    uint32_t now = HAL_GetTick();
    if (now-last < 10) return 0;
    last = now;
    pressed = 0;
    if (GPIOE->IDR & PEN) {
        if (held && ++released >= 4) held = 0;
        return 0;
    }
    released = 0;
    if (held) return 0;
    int x = position();
    if (x < 0) {
        pressed = 1;
        return 0;
    }
    held = 1;
    return x < 2048 ? -1 : 1;
}
