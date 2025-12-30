/*
 * PART III: PID KONTROLCÜ (Closed Loop)
 * Donanım: 30MHz Clock, FRG UART (i2c_temp tabanlı)
 * Hedef: Kararsız sistemi stabilize edip referansı takip etmek.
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
#define ADC_CHANNEL         1U        // P0.6
#define BLUE_LED_PIN        16U

// --- PID KATSAYILARI (Föyden) ---
// --- YENİ PID KATSAYILARI (Daha Sakin) ---
// --- FINAL PID AYARLARI ---
// Gücü geri artırıyoruz (Eski haline yakın)
#define KP  1.0f   
#define KI  1.0f   

// Ama gürültü yapan Türev'i tamamen kapatıyoruz
#define KD  0.0f

// --- GLOBALLER ---
volatile uint32_t SystickCounter;
adc_result_info_t g_adcResultInfoStruct;

// --- FONKSIYONLAR ---
void clock_init(void);
void config_uart0(void);
void uart_putch(uint8_t character);

int main(void) {
    // 1. BAŞLATMA
    clock_init();    // 30 MHz
    config_uart0();  // 115200 Baud (FRG - Kesin Çalışan)
    xdev_out(uart_putch);
    
    xprintf("\r\n--- PART III: PID KONTROL BASLADI ---\r\n");
    xprintf("Katsayilar -> Kp: %.2f | Ki: %.2f | Kd: %.2f\r\n", KP, KI, KD);

    // 2. PIN AYARLARI
    GPIO->DIR[0] |= (1 << BLUE_LED_PIN); // Mavi LED Çıkış
    
    // ADC Pin
    CLOCK_EnableClock(kCLOCK_Swm);
    SWM_SetFixedPinSelect(SWM0, kSWM_ADC_CHN1, true);
    
    // PWM Pin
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
    pwmParam.dutyCyclePercent = 50; 

    // 30MHz / 100kHz = 300 Tick Periyot
    SCTIMER_SetupPwm(SCT0, &pwmParam, kSCTIMER_CenterAlignedPwm, PWM_FREQ, CORE_CLOCK, &event);
    SCTIMER_StartTimer(SCT0, kSCTIMER_Counter_L);

    // 5. ZAMANLAYICI (100 Hz = 10ms)
    SysTick_Config(SystemCoreClock / 100U); 

    // --- DEĞİŞKENLER ---
    int tick_count = 0;
    int state = 0; // Kare dalga durumu
    
    float r_t = 0.0f; // Referans (Hedef)
    float y_t = 0.0f; // Çıkış (Okunan)
    float u_t = 0.0f; // Kontrol Sinyali (Hesaplanan)
    
    float error = 0.0f;
    float prev_error = 0.0f;
    float integral = 0.0f;
    float derivative = 0.0f;

    // Döngü Süresi (Ts)
    float Ts = 0.01f; // 100Hz = 0.01s

    while (1) {
        if (SystickCounter > 0) {
            SystickCounter = 0;

            // --- A. REFERANS SİNYALİ (Kare Dalga) ---
            // 4 saniye periyot -> 2sn High, 2sn Low
            // 100Hz'de 2sn = 200 tick
            tick_count++;
            if (tick_count > 200) {
                tick_count = 0;
                state = !state;
                // Kalp atışı (Mavi LED)
                GPIO->NOT[0] = (1 << BLUE_LED_PIN);
            }

            if (state == 0) r_t = 1.0f;  // Hedef +1.0
            else            r_t = -1.0f; // Hedef -1.0


            // --- B. SİSTEMİ OKU (y(t)) ---
            ADC_DoSoftwareTriggerConvSeqA(ADC0);
            while (!ADC_GetChannelConversionResult(ADC0, ADC_CHANNEL, &g_adcResultInfoStruct));
            uint32_t adcVal = g_adcResultInfoStruct.result;

            // Scaling: ADC -> Float (-2.0 to +2.0)
            // Orta nokta 2048 = 0V.
            y_t = ((float)adcVal - 2048.0f) / 1023.5f;


            // --- C. PID HESABI ---
            error = r_t - y_t;

            // 1. Integral (Toplam Hata)
            // integral += error * Ts
            integral = integral + (error * Ts); 
            
            // Anti-Windup (Integral Doyumu):
            // PID çıkışını çok şişirmemek için integrali sınırla.
            if (integral > 2.0f) integral = 2.0f;
            if (integral < -2.0f) integral = -2.0f;

            // 2. Derivative (Türev - Değişim Hızı)
            // derivative = (error - prev_error) / Ts
            derivative = (error - prev_error) / Ts;

            // 3. PID Toplamı
            u_t = (KP * error) + (KI * integral) + (KD * derivative);

            // Bir sonraki döngü için hatayı sakla
            prev_error = error;


            // --- D. PWM SÜRME (u(t)) ---
            // Plant limiti: -2.0 ile +2.0 arası
            // Eğer PID çok yüksek değer isterse kırpıyoruz (Saturation)
            float u_final = u_t;
            if (u_final > 2.0f) u_final = 2.0f;
            if (u_final < -2.0f) u_final = -2.0f;

            // Float (-2..+2) -> PWM (0..300)
            // Formül: (u * 75) + 150
            float pwm_float = (u_final * 75.0f) + 150.0f;
            
            // Donanım güvenliği
            if (pwm_float > 300.0f) pwm_float = 300.0f;
            if (pwm_float < 0.0f) pwm_float = 0.0f;

            SCTIMER_UpdatePwmDutycycle(SCT0, PWM_OUT_PIN, (uint32_t)pwm_float, event);


            // --- E. EKRANA YAZ ---
            // Her 10 döngüde bir (100ms) yaz
            if (tick_count % 10 == 0) {
                // Float basmak yerine x100 yapıp int basıyoruz
                // Örn: 1.00 -> 100 olarak görünür
                xprintf("Ref:%3d | y(t):%3d | u(t):%3d\r\n", 
                        (int)(r_t*100), (int)(y_t*100), (int)(u_t*100));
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