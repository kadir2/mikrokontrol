#include "pin_mux.h"
#include "fsl_sctimer.h"
#include "fsl_power.h"
#include "fsl_gpio.h"

void clock_init(void);

#define CORE_CLOCK   6000000U // 6 MHz

#define BUTTON_PORT 0U
#define BUTTON_PIN  21U
#define DEBOUNCE_MS 20U
#define LED_ACTIVE_LOW  1  // aktif low ise 1, aktif high ise 0

static volatile uint8_t led_current = 0;   // 0: OFF, 1: ON
static uint32_t g_one_sec_ticks = 0;  // 1 saniyeye denk gelen SCTimer sayaç değeri

static inline void delay_ms(uint32_t ms) {    // gpu yu yaklaşık bir değerde bekletir
    volatile uint32_t n = (CORE_CLOCK/1000U) * ms / 8U;
    while (n--) __NOP();
}





void SCTimerL_init(uint16_t matchValL, bool set_not_clear)
{
    sctimer_config_t cfg;
    uint32_t evtId;

    CLOCK_EnableClock(kCLOCK_Sct);

    SCTIMER_GetDefaultConfig(&cfg);
    cfg.enableCounterUnify  = false;
    cfg.clockMode           = kSCTIMER_System_ClockMode;
    cfg.enableBidirection_l = false;
    cfg.enableBidirection_h = false;
    cfg.prescale_l          = 255; // 256 bölücü      6MHz / 256 = 23.4 kHz
    cfg.prescale_h          = 255;

    SCTIMER_Init(SCT0, &cfg);  // SCTimer 0 başlat

    {
        bool want_off = (led_current == 0);  // başlangıçta LED sönük mü yanık mı
        if (LED_ACTIVE_LOW) {
            // Aktif-LOW 1 ise OFF, 0 ise ON 
            if (want_off)  SCT0->OUTPUT |=  (1u << 2);  // HIGH → OFF
            else           SCT0->OUTPUT &= ~(1u << 2);  // LOW  → ON
        } else {
            // tam tersi
            if (want_off)  SCT0->OUTPUT &= ~(1u << 2);  // LOW  → OFF
            else           SCT0->OUTPUT |=  (1u << 2);  // HIGH → ON
        }
    }

    // 1 sn sonra event oluştur
    SCTIMER_CreateAndScheduleEvent(SCT0,     
                                   kSCTIMER_MatchEventOnly,
                                   matchValL,  //   ---- > denk gelen sayaç değeri
                                   0,
                                   kSCTIMER_Counter_L,
                                   &evtId);

    {
        bool phys_set = set_not_clear ^ (LED_ACTIVE_LOW ? true : false); // gerçek set mi clear mı
        if (phys_set)  SCTIMER_SetupOutputSetAction  (SCT0, kSCTIMER_Out_2, evtId); // LED'i ON yap
        else           SCTIMER_SetupOutputClearAction(SCT0, kSCTIMER_Out_2, evtId); // LED'i OFF yap
    }

    SCTIMER_SetupCounterStopAction (SCT0, kSCTIMER_Counter_L, evtId); // sayacı durdur
    SCTIMER_SetupCounterLimitAction(SCT0, kSCTIMER_Counter_L, evtId); // sayacı sıfırla

    SCTIMER_StartTimer(SCT0, kSCTIMER_Counter_L); // sayacı başlat
}





void clock_init(void) // saat sistemi ayarları
{
    POWER_DisablePD(kPDRUNCFG_PD_IRC_OUT);
    POWER_DisablePD(kPDRUNCFG_PD_IRC);
    CLOCK_Select(kSYSPLL_From_Irc);

    CLOCK_SetMainClkSrc(kCLOCK_MainClkSrcIrc); // 12 MHz
    CLOCK_SetCoreSysClkDiv(2U);                // 12/2 = 6 MHz
    SystemCoreClockUpdate(); // SystemCoreClock güncelle
}






int main(void)
{
    gpio_pin_config_t btn_cfg = {kGPIO_DigitalInput, 0};

    InitPins(); // led pinini SCT çıkışı olarak ayarlar
    clock_init();

    uint32_t sct_clock_freq = CLOCK_GetCoreSysClkFreq(); // 6,000,000 Hz
    g_one_sec_ticks = sct_clock_freq / 256U;             // 23438

    led_current = 0;                         // başlangıç OFF
    SCTimerL_init(g_one_sec_ticks, false);   // 1 sn sonra LED'i OFF yap
    SCTIMER_StopTimer(SCT0, kSCTIMER_Counter_L); // başlangıçta durdur

    GPIO_PortInit(GPIO, BUTTON_PORT); // buton portu başlat
    GPIO_PinInit(GPIO, BUTTON_PORT, BUTTON_PIN, &btn_cfg); // buton pinini başlat

    uint8_t prev = 1; // buton başlangıçta basılmamış (pull-up ile 1)

    for (;;) {
        uint8_t now = GPIO_PinRead(GPIO, BUTTON_PORT, BUTTON_PIN);

        if (prev == 1 && now == 0) { // butona basıldıysa
            delay_ms(DEBOUNCE_MS);  // buton zıplamasını önle
            if (GPIO_PinRead(GPIO, BUTTON_PORT, BUTTON_PIN) == 0) {
                bool next_on = !led_current;

                SCTimerL_init(g_one_sec_ticks, next_on); // 1 sn sonra LED'i hedef duruma getir

                delay_ms(1010U); // buton bırakılana kadar bekle (1 sn den çok az fazla)
                led_current = next_on;
            }
        }
        prev = now;
    }
}