// Retained SRAM, outside .bss. No Flash writes or LCD access in exception handlers.
#ifdef _LCD_TFT
void LCD_init(void);
void LCD_show(void);
void LCD_setOrientation(uint8_t orientation);
void DrawImageStart(void);
static volatile uint32_t bootRecord __attribute__((section(".fault_record")));
static unsigned activeStage;
static const char *const stageName[]={
    "", "Watchdog", "DMA / USART3", "RTC init", "TIM6", "ADC",
    "UART4 / USART1", "TIM3 / TIM8 / TIM4", "GPIO / SPI",
    "Odczyt Flash", "Ustawienia", "RTC / LoRa", "Modem",
    "Porty i wyjscia", "Ethernet ENC28J60", "Rejestr zdarzen"
};
#define LCD_BOOT_TAG 0x364c4300u
static void bootStage(unsigned id)
{
    activeStage=id;
    bootRecord=id ? LCD_BOOT_TAG | id : 0;
    __DSB();
}

static void bootMessage(unsigned id,const char *reason)
{
    if(!id || id>=sizeof stageName/sizeof stageName[0]) return;
    ST7735_WriteString(12,100,reason,Font_11x18,ST7735_YELLOW,ST7735_BLACK);
    ST7735_WriteString(12,126,stageName[id],Font_11x18,ST7735_WHITE,ST7735_BLACK);
}

static unsigned interruptedStage(void)
{
    uint32_t id=bootRecord ^ LCD_BOOT_TAG;
    if((bootFlags & RCC_CSR_PORRSTF) || id>=sizeof stageName/sizeof stageName[0]) return 0;
    return id;
}
#else
#define bootStage(id) ((void)0)
#endif
