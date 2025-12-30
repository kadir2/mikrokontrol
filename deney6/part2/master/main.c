/*
 * PART II: Fiziksel Büyüklükler ve Açık Çevrim Test
 * Amaç: Plant'e kare dalga gönderip cevabını (y) okumak.
 */

#include <stdint.h>
#include <stdio.h>
#include "LPC824.h"
#include "fsl_device_registers.h"
#include "fsl_sctimer.h"
#include "fsl_adc.h"
#include "fsl_swm.h"
#include "fsl_syscon.h"
#include "fsl_clock.h"
#include "fsl_power.h"
#include "xprintf.h"

// --- Linker Fix ---
int _read(int file, char *ptr, int len) { return 0; }
int _write(int file, char *ptr, int len) { return len; }
int _close(int file) { return -1; }
int _lseek(int file, int ptr, int dir) { return 0; }
int _fstat(int file, void *st) { return 0; }
int _isatty(int file) { return 1; }

// --- AYARLAR ---
#define CORE_CLOCK          30000000U // 30 MHz
#define PWM_FREQ            100000U   // 100 kHz
#define PWM_OUT_PIN         kSCTIMER_Out_2 // Yeşil LED (P0.27)
#define ADC_CHANNEL         1U        // ADC (P0.6)
#define BLUE_LED_PIN        16U

// --- GLOBALLER ---
volatile uint32_t SystickCounter;
adc_result_info_t g_adcResultInfoStruct;

// --- FONKSİYONLAR ---
void clock_init(void);
void config_uart0(void);
void uart_putch(uint8_t character);

int main(void) {
    // 1. BAŞLATMA
    clock_init();    // 30 MHz
    config_uart0();  // 115200 Baud (FRG)
    
    xdev_out(uart_putch);
    xprintf("\r\n--- PART II: HIL ACIK CEVRIM TESTI ---\r\n");

    // 2. PINLER
    GPIO->DIR[0] |= (1 << BLUE_LED_PIN); // Mavi LED Çıkış
    
    // ADC Pini
    CLOCK_EnableClock(kCLOCK_Swm);
    SWM_SetFixedPinSelect(SWM0, kSWM_ADC_CHN1, true);
    
    // PWM Pini (Yeşil LED)
    SWM_SetMovablePinSelect(SWM0, kSWM_SCT_OUT2, kSWM_PortPin_P0_27);
    CLOCK_DisableClock(kCLOCK_Swm);
    
    // 3. ADC KURULUM
    CLOCK_EnableClock(kCLOCK_Adc);
    POWER_DisablePD(kPDRUNCFG_PD_ADC0);
    ADC_DoSelfCalibration(ADC0, CORE_CLOCK);

    adc_config_t adcConfigStruct;
    ADC_GetDefaultConfig(&adcConfigStruct);
    adcConfigStruct.clockDividerNumber = 1;
    ADC_Init(ADC0, &adcConfigStruct);

    adc_conv_seq_config_t adcSeq;
    adcSeq.channelMask = (1U << ADC_CHANNEL);
    adcSeq.triggerMask = 0U; 
    adcSeq.triggerPolarity = kADC_TriggerPolarityPositiveEdge;
    ADC_SetConvSeqAConfig(ADC0, &adcSeq);
    ADC_EnableConvSeqA(ADC0, true);

    // 4. PWM KURULUM
    sctimer_config_t sctimerConfig;
    sctimer_pwm_signal_param_t pwmParam;
    uint32_t event;

    SCTIMER_GetDefaultConfig(&sctimerConfig);
    SCTIMER_Init(SCT0, &sctimerConfig);

    pwmParam.output = PWM_OUT_PIN;
    pwmParam.level = kSCTIMER_HighTrue;
    pwmParam.dutyCyclePercent = 50; // %50 ile başla (0 Volt)

    // 30MHz / 100kHz = 300 Tick Periyot
    SCTIMER_SetupPwm(SCT0, &pwmParam, kSCTIMER_CenterAlignedPwm, PWM_FREQ, CORE_CLOCK, &event);
    SCTIMER_StartTimer(SCT0, kSCTIMER_Counter_L);

    // 5. ZAMANLAYICI (100 Hz = 10ms)
    SysTick_Config(SystemCoreClock / 100U); 

    // DEĞİŞKENLER
    int loop_count = 0;
    float u_t = 0.0; // Kontrol Sinyali (Biz üreteceğiz)
    float y_t = 0.0; // Plant Çıkışı (ADC'den okuyacağız)
    
    // Kare Dalga Durumu
    int state = 0; 

    while (1) {
        if (SystickCounter > 0) {
            SystickCounter = 0;

            // --- A. KARE DALGA ÜRETECİ (Referans Sinyal) ---
            loop_count++;
            if (loop_count > 200) { // 200 * 10ms = 2 Saniye
                loop_count = 0;
                state = !state; // Durumu değiştir
                
                // Mavi LED kalp atışı
                GPIO->NOT[0] = (1 << BLUE_LED_PIN);
            }

            // Duruma göre u(t) belirle
            if (state == 0) u_t = 1.0f;  // +1.0 Birim
            else            u_t = -1.0f; // -1.0 Birim

            // --- B. ÇIKIŞI GÖNDER (u(t) -> PWM) ---
            // Formül: PWM = u(t) * 75 + 150
            // u=0 -> 150, u=1 -> 225, u=-1 -> 75
            float pwm_float = (u_t * 75.0f) + 150.0f;
            
            // Saturation (Güvenlik)
            if(pwm_float > 300.0f) pwm_float = 300.0f;
            if(pwm_float < 0.0f)   pwm_float = 0.0f;
            
            SCTIMER_UpdatePwmDutycycle(SCT0, PWM_OUT_PIN, (uint32_t)pwm_float, event);


            // --- C. GİRİŞİ OKU (Plant -> ADC -> y(t)) ---
            ADC_DoSoftwareTriggerConvSeqA(ADC0);
            while (!ADC_GetChannelConversionResult(ADC0, ADC_CHANNEL, &g_adcResultInfoStruct));
            uint32_t adcVal = g_adcResultInfoStruct.result;

            // Scaling: ADC(0-4095) -> y(t)(-2.0 to +2.0)
            // Orta nokta 2048. Max sapma 2047.
            // y = (ADC - 2048) / 1023.5
            y_t = ((float)adcVal - 2048.0f) / 1023.5f;


            // --- D. EKRANA YAZ ---
            // Her döngüde değil, 100ms'de bir yaz
            if (loop_count % 10 == 0) {
                // Float basamadığımız için x100 yapıp int basıyoruz
                // Örn: 1.23 -> 123
                int u_print = (int)(u_t * 100);
                int y_print = (int)(y_t * 100);
                
                xprintf("u(t): %3d | y(t): %3d | ADC: %4d\r\n", u_print, y_print, adcVal);
            }
        }
    }
}

// --- ALT FONKSIYONLAR (i2c_temp ile aynı) ---
void SysTick_Handler(void) { SystickCounter = 1; }
void uart_putch(uint8_t character) {
    while ((USART0->STAT & 0b0100) == 0);
    USART0->TXDAT = character;
}
void config_uart0(void) {
    SYSCON->SYSAHBCLKCTRL |= 0x4000; 
    SYSCON->UARTCLKDIV = 25;
    SYSCON->UARTFRGDIV  = 0xFF;
    SYSCON->UARTFRGMULT = 77;
    USART0->BRG=0;
    USART0->CFG=0b00000101;
}
void clock_init(void) {
    POWER_DisablePD(kPDRUNCFG_PD_IRC_OUT);
    POWER_DisablePD(kPDRUNCFG_PD_IRC);
    CLOCK_Select(kSYSPLL_From_Irc);
    clock_sys_pll_t config;
    config.src = kCLOCK_SysPllSrcIrc;
    config.targetFreq = CORE_CLOCK*2; 
    CLOCK_InitSystemPll(&config);
    CLOCK_SetMainClkSrc(kCLOCK_MainClkSrcSysPll);
    CLOCK_Select(kCLKOUT_From_MainClk);
    CLOCK_SetCoreSysClkDiv(1U);
    SystemCoreClockUpdate();
}
