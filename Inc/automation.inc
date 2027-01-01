/* Foreground only. Sample current state once, never replay missed ticks. */
void ObslugaTimer(void);
void ObslugaTermostatu(void);
void Rotacja(void);

static uint8_t automationReady, automationBusy;
static uint32_t timerTick, climateTick;

void AutomationService(void)
{
    if (!automationReady || automationBusy) return;
    automationBusy = 1;
    uint32_t now = HAL_GetTick();
    if (now - timerTick >= 100u) {
        timerTick = now;
        ObslugaTimer();
    }
    now = HAL_GetTick();
    if (now - climateTick >= 250u) {
        climateTick = now;
        ObslugaTermostatu();
        Rotacja();
    }
    automationBusy = 0;
}

static void AutomationStart(void)
{
    uint32_t now = HAL_GetTick();
    timerTick = now - 100u;
    climateTick = now - 250u;
    automationReady = 1;
    AutomationService();
}

void AutomationDelay(uint32_t ms)
{
    /* Preserve HAL's extra tick for a minimum delay, including tick wrap. */
    uint32_t start = HAL_GetTick();
    while (HAL_GetTick() - start <= ms) {
        AutomationService();
        HAL_Delay(1);
    }
}
