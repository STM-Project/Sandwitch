// USART3 TX owns DMA1 channel 2. HAL continues to handle USART3 RX interrupts.
// Foreground publishes head only after copying. Only the IRQ advances tail.
enum { DEBUG_CAPACITY = 512 };
static uint8_t debugRing[DEBUG_CAPACITY];
static volatile uint32_t debugHead, debugTail;
static uint32_t debugActive;
volatile uint32_t debugDropped, debugDmaErrors;

void debugDmaInit(void)
{
    DMA1_Channel2->CCR = 0;
    DMA1->IFCR = DMA_IFCR_CGIF2;
    DMA1_Channel2->CPAR = (uintptr_t)&USART3->DR;
    USART3->CR3 |= USART_CR3_DMAT;
    HAL_NVIC_ClearPendingIRQ(DMA1_Channel2_IRQn);
    HAL_NVIC_SetPriority(DMA1_Channel2_IRQn, 12, 0);
    HAL_NVIC_EnableIRQ(DMA1_Channel2_IRQn);
}

static uint32_t debugCopy(uint32_t head, const void *data, unsigned length)
{
    unsigned offset = head % DEBUG_CAPACITY;
    unsigned first = DEBUG_CAPACITY - offset;
    if (first > length) first = length;
    memcpy(debugRing + offset, data, first);
    if (length > first) memcpy(debugRing, (const uint8_t *)data + first, length - first);
    return head + length;
}

// Publish the ANSI prefix, message and reset together, even across ring wrap.
// If only the message fits, preserve the text without colour.
static void debugQueue(const void *data, unsigned length, const char *colour)
{
    if (!length || __get_IPSR() || __get_PRIMASK()) return;
    uint32_t head = debugHead;
    unsigned space = DEBUG_CAPACITY - (head - debugTail);
    if (length > space) {
        ++debugDropped;
        return;
    }
    unsigned prefix = colour ? strlen(colour) : 0;
    if (prefix + 4 > space - length) prefix = 0;
    if (prefix) head = debugCopy(head, colour, prefix);
    head = debugCopy(head, data, length);
    if (prefix) head = debugCopy(head, "\033[0m", 4);
    __DMB();
    debugHead = head;
    NVIC_SetPendingIRQ(DMA1_Channel2_IRQn);
}

static void debugWrite(const void *data, unsigned length)
{
    debugQueue(data, length, NULL);
}

// Match diagnostic words, not substrings such as "first" or "resetu".
static int debugFault(const char *s)
{
    static const char *const faults[] = {
        "rst", "reset", "error", "err", "fail", "failed", "failure",
        "timeout", "missing", "overflow", "invalid", "busy", "exception",
        "hardfault", "watchdog", "warning", "blad", "bledny", "bledna",
        "brak", "wyjatek", "zajete", "uszkodzenie", "przekroczono", "przekroczone",
        "nieznane", "bearssl", "certyfikat", "sprawdz", "ponowienie"
    };
    if (!*s || !s[1]) return 0;
    if (strstr(s,"queue full") || strstr(s,"GSM OFF !!!") || strstr(s,"NIE !!!") ||
        strstr(s,"Nie dostalem") || strstr(s,"i_sms !!!") || strstr(s,"mode expected=") ||
        strstr(s,"SMTP format") || strstr(s,"SMTP kolejnosc") || strstr(s,"Za dlugi fragment") ||
        (!strncmp(s,"[Firebase] ",11) && (strstr(s," Firebase\r") || strstr(s,"HTTP Firebase ")))) return 1;

    // Only classify protocol response codes, never client ports or retry counts.
    int status = !strncmp(s,"[HTTP] Odpowiedz ",17) || !strncmp(s,"[HTTP] /ir ",11) ||
                 !strncmp(s,"[HTTP] Wymagana autoryzacja ",28) ||
                 !strncmp(s,"[Firebase] HTTP ",16) ||
                 (!strncmp(s,"[SMTPS] ",8) && strncmp(s,"[SMTPS] TCP LAN ",16));
    while (*s) {
        const char *word=s;
        while ((*s>='a' && *s<='z') || (*s>='A' && *s<='Z')) ++s;
        if (word==s) {
            if (status && (*s=='4' || *s=='5') && s[1]>='0' && s[1]<='9' &&
                s[2]>='0' && s[2]<='9' && (s[3]<'0' || s[3]>'9')) return 1;
            ++s;
            continue;
        }
        if (s-word<3) continue;
        for (unsigned i=0; i<sizeof faults/sizeof faults[0]; ++i) {
            const char *key=faults[i];
            if ((*word|32)!=*key) continue;
            const char *p=word;
            while (p<s && (*p|32)==*key) { ++p; ++key; }
            if (p==s && !*key) return 1;
        }
    }
    return 0;
}

static const char *debugColour(const char *s)
{
    while (*s=='\r' || *s=='\n' || *s==' ' || *s=='\t') ++s;
#define STARTS(label) (!strncmp(s, label, sizeof(label)-1))
    if (debugFault(s)) return "\033[91m";
    if (STARTS("[HTTP]")) return "\033[94m";
    if (STARTS("[Touch]")) return "\033[38;5;130m";
    if (STARTS("GSM:") || STARTS("GSM ") || STARTS("[GSM]") ||
        STARTS("Start GSM")) return "\033[33m";
    if (STARTS("WIFI:") || STARTS("WiFi:") || STARTS("[WiFi]") ||
        STARTS("[WIFI]") || STARTS("Wifi ") ||
        STARTS("SEND AT wifi") ||
        STARTS("AT+CIP") || STARTS("AT+CW") || STARTS("+CIFSR:") ||
        STARTS("ATE0\r") || STARTS("AT\r")) return "\033[32m";
#undef STARTS
    return NULL;
}

static void debugText(const char *text)
{
    debugQueue(text, strlen(text), debugColour(text));
}

void DMA1_Channel2_IRQHandler(void)
{
    if (debugActive) {
        uint32_t status = DMA1->ISR;
        if (!(status & (DMA_ISR_TCIF2 | DMA_ISR_TEIF2))) return;
        DMA1_Channel2->CCR = 0;
        DMA1->IFCR = DMA_IFCR_CGIF2;
        debugTail += debugActive;
        debugActive = 0;
        if (status & DMA_ISR_TEIF2) {
            // Discard any wrapped suffix too. A later write can restart DMA.
            ++debugDmaErrors;
            debugTail = debugHead;
            return;
        }
    }
    uint32_t available = debugHead - debugTail;
    if (!available) return;
    unsigned offset = debugTail % DEBUG_CAPACITY;
    debugActive = DEBUG_CAPACITY - offset;
    if (debugActive > available) debugActive = available;
    DMA1_Channel2->CMAR = (uintptr_t)(debugRing + offset);
    DMA1_Channel2->CNDTR = debugActive;
    __DMB();
    // Normal mode, byte transfers, low DMA priority, no half-transfer IRQ.
    DMA1_Channel2->CCR = DMA_CCR_MINC | DMA_CCR_DIR | DMA_CCR_TCIE | DMA_CCR_TEIE | DMA_CCR_EN;
}
