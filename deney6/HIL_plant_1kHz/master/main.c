/*
 * PART I: i2c_temp Altyapısı ile HIL Controller
 * UART: 115200 Baud (FRG Yöntemi ile - Kesin Çalışır)
 * Clock: 30 MHz PLL
 */

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "pin_mux.h"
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

// --- SABITLER ---
#define CORE_CLOCK          30000000U // 30 MHz
#define PWM_FREQ            100000U   // 100 kHz
#define PWM_OUT_PIN         kSCTIMER_Out_2 // Yesil LED (P0.27)
#define ADC_CHANNEL         1U        // P0.6
#define BLUE_LED_PIN        16U

// --- GLOBALLER ---
volatile uint32_t SystickCounter;
adc_result_info_t g_adcResultInfoStruct;

// --- PROTOTIPLER (i2c_temp'den) ---
void clock_init(void);
void config_uart0(void);
void uart_putch(uint8_t character);

int main(void) {
    // 1. BASLANGIC AYARLARI (i2c_temp ile ayni)
    InitPins(); // SDK Pin Init (Varsa)
    clock_init(); // 30 MHz PLL
    config_uart0(); // 115200 Baud (FRG)
    
    xdev_out(uart_putch);
    xprintf("\r\n--- EXP 6 PART I (Based on i2c_temp) ---\r\n");

    // 2. MAVI LED
    GPIO->DIR[0] |= (1 << BLUE_LED_PIN);
    
    // 3. ADC AYARLARI
    CLOCK_EnableClock(kCLOCK_Swm);
    SWM_SetFixedPinSelect(SWM0, kSWM_ADC_CHN1, true);
    CLOCK_DisableClock(kCLOCK_Swm);
    
    CLOCK_EnableClock(kCLOCK_Adc);
    POWER_DisablePD(kPDRUNCFG_PD_ADC0);

    // Kalibrasyon
    ADC_DoSelfCalibration(ADC0, CORE_CLOCK); // 30MHz

    adc_config_t adcConfigStruct;
    ADC_GetDefaultConfig(&adcConfigStruct);
    adcConfigStruct.clockDividerNumber = 1;
    ADC_Init(ADC0, &adcConfigStruct);

    adc_conv_seq_config_t adcConvSeqConfigStruct;
    adcConvSeqConfigStruct.channelMask = (1U << ADC_CHANNEL);
    adcConvSeqConfigStruct.triggerMask = 0U; 
    adcConvSeqConfigStruct.triggerPolarity = kADC_TriggerPolarityPositiveEdge;
    ADC_SetConvSeqAConfig(ADC0, &adcConvSeqConfigStruct);
    ADC_EnableConvSeqA(ADC0, true);

    // 4. PWM AYARLARI (SCTimer)
    CLOCK_EnableClock(kCLOCK_Swm);
    SWM_SetMovablePinSelect(SWM0, kSWM_SCT_OUT2, kSWM_PortPin_P0_27);
    CLOCK_DisableClock(kCLOCK_Swm);

    sctimer_config_t sctimerConfig;
    sctimer_pwm_signal_param_t pwmParam;
    uint32_t event;

    SCTIMER_GetDefaultConfig(&sctimerConfig);
    SCTIMER_Init(SCT0, &sctimerConfig);

    pwmParam.output = PWM_OUT_PIN;
    pwmParam.level = kSCTIMER_HighTrue;
    pwmParam.dutyCyclePercent = 0;

    // 30MHz Clock, 100kHz PWM -> Periyot 300 Tick
    SCTIMER_SetupPwm(SCT0, &pwmParam, kSCTIMER_CenterAlignedPwm, PWM_FREQ, CORE_CLOCK, &event);
    SCTIMER_StartTimer(SCT0, kSCTIMER_Counter_L);

    // 5. SysTick (100 Hz = 10ms)
    SysTick_Config(SystemCoreClock / 100U); 

    int counter = 0;

    while (1) {
        if (SystickCounter > 0) {
            SystickCounter = 0; // Bayrağı indir (Burada counter'ı bayrak gibi kullandım)

            // A. ADC OKU
            ADC_DoSoftwareTriggerConvSeqA(ADC0);
            while (!ADC_GetChannelConversionResult(ADC0, ADC_CHANNEL, &g_adcResultInfoStruct));
            uint32_t adcValue = g_adcResultInfoStruct.result;

            // B. HESAPLA: ADC(0-4095) -> PWM(0-300)
            // 30MHz/100kHz = 300 tick periyot.
            uint32_t pwmDuty = (adcValue * 300) / 4095;

            // C. PWM GUNCELLE
            SCTIMER_UpdatePwmDutycycle(SCT0, PWM_OUT_PIN, pwmDuty, event);

            // D. EKRAN (Her 10 döngüde bir)
            counter++;
            if (counter >= 10) {
                // Kalp Atisi
                GPIO->NOT[0] = (1 << BLUE_LED_PIN);
                xprintf("ADC: %4d | PWM: %3d\r\n", adcValue, pwmDuty);
                counter = 0;
            }
        }
    }
}

// --- SYSTEM FONKSIYONLARI (i2c_temp'den KOPYALANDI) ---

void SysTick_Handler(void) {
    // Burada basitçe bayrak gibi kullanıyoruz, 
    // Ana döngüde sıfırlıyoruz.
    SystickCounter = 1; 
}

void uart_putch(uint8_t character) {
    while ((USART0->STAT & 0b0100) == 0);
    USART0->TXDAT = character;
}

// KESIN CALISAN UART CONFIG (FRG METHOD)
void config_uart0(void) {
    SYSCON->SYSAHBCLKCTRL |= 0x4000; // Enable UART0 clock.
    SYSCON->UARTCLKDIV = 25;
    SYSCON->UARTFRGDIV  = 0xFF;
    SYSCON->UARTFRGMULT = 77;
    USART0->BRG=0;
    USART0->CFG=0b00000101;
}

// KESIN CALISAN CLOCK CONFIG (30 MHz)
void clock_init(void) {
    POWER_DisablePD(kPDRUNCFG_PD_IRC_OUT);
    POWER_DisablePD(kPDRUNCFG_PD_IRC);
    CLOCK_Select(kSYSPLL_From_Irc);
    clock_sys_pll_t config;
    config.src = kCLOCK_SysPllSrcIrc;
    config.targetFreq = CORE_CLOCK*2; // 60MHz PLL output
    CLOCK_InitSystemPll(&config);
    CLOCK_SetMainClkSrc(kCLOCK_MainClkSrcSysPll);
    CLOCK_Select(kCLKOUT_From_MainClk);
    CLOCK_SetCoreSysClkDiv(1U);
    SystemCoreClockUpdate();
}