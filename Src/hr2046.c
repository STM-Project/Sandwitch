#include "stm32f1xx_hal.h"
#include "hr2046.h"
#include "session_log.h"

#define PEN GPIO_PIN_12
#define CS GPIO_PIN_13
#define CLK GPIO_PIN_6
#define DIN GPIO_PIN_4
#define DOUT GPIO_PIN_5
#define RAW_X_CMD 0xD0u /* X, 12 bits, differential, PENIRQ enabled after conversion */
#define RAW_Y_CMD 0x90u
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
        pressed = 2;
    }
}

static void halfClock(void)
{
    for (volatile unsigned i=0; i<6; ++i) __NOP();
}

static int readAxis(unsigned cmd)
{
    unsigned raw = 0;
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
static int axis(unsigned cmd, int *value)
{
    readAxis(cmd); /* discard first conversion after switching axis */
    int a = readAxis(cmd), b = readAxis(cmd), c = readAxis(cmd);
    *value = (a+b+c)/3;
    return a >= 40 && a <= 4055 && b-a <= 120 && a-b <= 120 &&
           c-a <= 120 && a-c <= 120;
}

/* Two-point landscape calibration. Clamp before rounding to the nearest pixel. */
static int pixel(int raw, int first, int last, int maxPixel)
{
    if (raw <= first) return 0;
    if (raw >= last) return maxPixel;
    int span = last - first;
    return ((raw - first) * maxPixel + span / 2) / span;
}

enum { PK_HOLD_MS = 2000u, CAL_HOLD_MS = 5000u };
static uint32_t downAt;
static int startX, startY, target;
static int calHold, outside;

static int sliding;
static int sampleGesture(int first, int x, int y)
{
    if (first) {
        outside=0;
        calHold=touchCanCalibrate();
        startX=x;
        startY=y;
        target=lcdTouchTarget(x,y);
        sliding=0;
        if(target>=TOUCH_PWM && target<TOUCH_CAL_START)
            lcdPwmSlide(target-TOUCH_PWM,x,0);
        return 0;
    }
    int dx=x-startX, dy=y-startY;
    if(dx>16 || dx< -16 || dy>16 || dy< -16) calHold=0;
    if(target>=TOUCH_PWM && target<TOUCH_CAL_START){
        if(sliding || dx>9 || dx< -9){
            calHold=0;
            sliding=1;
            if(lcdTouchTarget(startX,startY)==target)
                lcdPwmSlide(target-TOUCH_PWM,x,1);
        }
        return 0;
    }
    if (target>=TOUCH_PK && target<TOUCH_PK_HOLD) {
        // Keep the original tile through jitter. Never retarget another output.
        if (dx>40 || dx< -40 || dy>24 || dy< -24) target=0;
        else if (target==lcdTouchTarget(x,y)) outside=0;
        else if (++outside>=3) target=0;
    } else if (dx>12 || dx< -12 || dy>12 || dy< -12 ||
               (target && target!=lcdTouchTarget(x,y))) target=0;
    if (dx>=160) return 1;
    if (dx<=-160) return -1;
    return 0;
}

int HR2046_Step(void)
{
    static uint32_t last, upAt;
    static uint8_t held, released, retry, started, reported;
    if (started && !pressed && !held && !retry) return 0;
    uint32_t now = HAL_GetTick();
    if (now-last < 10) return 0;
    last = now;
    if (!started) {
        started = 1;
        dbg3("\r\n[Touch] HR2046 SPI GPIO CS=PE13 IRQ=PE12 EXTI12\r\n");
        dbg3((GPIOE->IDR & PEN) ? "[Touch] IRQ HIGH, oczekiwanie na dotyk\r\n" :
                                   "[Touch] IRQ LOW przy starcie\r\n");
    }
    uint32_t mask = __get_PRIMASK();
    __disable_irq();
    uint8_t event = pressed;
    pressed = 0;
    __set_PRIMASK(mask);
    if (event == 2 && !held && !retry)
        dbg3("\r\n[Touch] IRQ EXTI12 zbocze opadajace\r\n");
    if (GPIOE->IDR & PEN) {
        if(!released) upAt=now;
        if (held && ++released >= 4) {
            // Resolve overlapping PK and calibration holds before dispatching a tap.
            if(held==1 && calHold && upAt-downAt>=CAL_HOLD_MS){
                held=0;
                return touchCanCalibrate()?TOUCH_CAL_START:0;
            }
            int tap = held==1 && !outside && target && target==lcdTouchTarget(startX,startY);
            held = 0;
            if(target>=TOUCH_PWM && target<TOUCH_CAL_START){
                if(tap && !sliding && upAt-downAt<700u)
                    lcdPwmSlide(target-TOUCH_PWM,startX,1);
                if(tap || sliding) lcdPwmSlide(target-TOUCH_PWM,startX,2);
                return 0;
            }
            if (tap) {
                if(target==TOUCH_FAV) return upAt-downAt>=PK_HOLD_MS ? TOUCH_FAV : 0;
                if(target>=TOUCH_PK && target<TOUCH_TIMER && upAt-downAt>=PK_HOLD_MS) {
                    if(upAt-downAt>=CAL_HOLD_MS) return 0;
                    dbg3("[Touch] Ustawienia PK\r\n");
                    return TOUCH_PK_HOLD+(target-TOUCH_PK);
                }
                // A slow or interrupted hold must not toggle a physical output.
                if(target>=TOUCH_PK && target<TOUCH_TIMER && upAt-downAt>=700u) return 0;
                dbg3("[Touch] Klik przycisku\r\n");
                return target;
            }
            dbg3("\r\n[Touch] Zwolniono\r\n");
        }
        if (!held && (event || retry))
            dbg3("[Touch] IRQ HIGH przed pomiarem\r\n");
        retry = reported = 0;
        return 0;
    }
    released = 0;
    if (held==2) return 0;
    // Include time spent waiting for a stable sample or the shared SPI bus.
    if (!held && !retry) downAt=now;
    retry = 1;
    if (!(GPIOE->ODR & GPIO_PIN_1) || !(GPIOD->ODR & GPIO_PIN_3)) {
        if (reported != 1) dbg3("[Touch] SPI zajete LCD/LoRa\r\n");
        reported = 1;
        return 0;
    }
    GPIOB->BRR = CLK;
    GPIOE->BRR = CS;
    halfClock();
    int x, y;
    int stableX = axis(RAW_X_CMD, &x);
    int stableY = axis(RAW_Y_CMD, &y);
    halfClock();
    GPIOE->BSRR = CS;
    halfClock();
    int ok = stableX && stableY && !(GPIOE->IDR & PEN);
    int lcdX = pixel(y, 206, 3687, 319);
    int lcdY = pixel(x, 354, 3689, 239);
    if(ok) touchMap(&lcdX,&lcdY);
    if (!held && (ok || reported != 2)) {
        char line[80];
        if (ok)
            snprintf(line,sizeof line,"[Touch] SPI OK raw X=%d Y=%d LCD X=%d Y=%d px\r\n",
                     x,y,lcdX,lcdY);
        else
            snprintf(line,sizeof line,"[Touch] SPI raw X=%d Y=%d brak stabilnego pomiaru\r\n",x,y);
        dbg3(line);
    }
    if (!ok) {
        reported = 2;
        return 0;
    }
    retry = reported = 0;
    int step=sampleGesture(!held,lcdX,lcdY);
    // Consume this contact until release, including any time over the new editor.
    if(!step && !outside && now-downAt>=PK_HOLD_MS &&
       (target==TOUCH_FAV || (target>=TOUCH_PK && target<TOUCH_TIMER)) &&
       lcdTouchTarget(startX,startY)==target && lcdTouchTarget(lcdX,lcdY)==target){
        held=2;
        dbg3(target==TOUCH_FAV ? "[Touch] Ustawienia LCD\r\n" : "[Touch] Ustawienia PK\r\n");
        return target==TOUCH_FAV ? TOUCH_FAV : TOUCH_PK_HOLD+(target-TOUCH_PK);
    }
    if(calHold && touchCanCalibrate() && HAL_GetTick()-downAt>=CAL_HOLD_MS){
        held=2;
        return TOUCH_CAL_START;
    }
    held=step ? 2 : 1;
    if (step) dbg3(step>0 ? "[Touch] PRAWO, nastepny ekran\r\n" :
                           "[Touch] LEWO, poprzedni ekran\r\n");
    return step;
}
