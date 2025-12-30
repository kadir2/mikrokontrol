/*
 * BONUS PART: FIXED INTEGER PID
 * Hata Duzeltme: PWM Sinyalinin kesin cikmasi saglandi.
 * Boyut: < 5KB (Hatasiz yuklenir)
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
#define CORE_CLOCK          30000000U 
#define PWM_FREQ            100000U   
#define PWM_OUT_PIN         kSCTIMER_Out_2 // Yesil LED (P0.27)
#define ADC_CHANNEL         1U             // ADC Giris (P0.6)
#define BLUE_LED_PIN        16U

#define KP  1
#define KI  1
#define KD  0 

// SINUS TABLOSU (x100 Olcekli)
const int8_t sin_table[100] = {
      0,   6,  13,  19,  25,  31,  37,  43,  48,  54,
     59,  64,  68,  73,  77,  81,  85,  88,  91,  94,
     96,  98,  99, 100, 100,  99,  98,  96,  94,  91,
     88,  85,  81,  77,  73,  68,  64,  59,  54,  48,
     43,  37,  31,  25,  19,  13,   6,   0,  -6, -13,
    -19, -25, -31, -37, -43, -48, -54, -59, -64, -68,
    -73, -77, -81, -85, -88, -91, -94, -96, -98, -99,
   -100, -100, -99, -98, -96, -94, -91, -88, -85, -81,
    -77, -73, -68, -64, -59, -54, -48, -43, -37, -31,
    -25, -19, -13,  -6
};

volatile uint32_t SystickCounter;
adc_result_info_t g_adcResultInfoStruct;

void clock_init(void);
void config_uart0(void);
void uart_putch(uint8_t character);

int main(void) {
    clock_init();
    config_uart0();
    xdev_out(uart_putch);
    xprintf("\r\n--- PID RESTART ---\r\n");

    // PIN AYARLARI (Dikkatli Yapilandirma)
    GPIO->DIR[0] |= (1 << BLUE_LED_PIN);
    
    CLOCK_EnableClock(kCLOCK_Swm);
    // ADC Pini (P0.6)
    SWM_SetFixedPinSelect(SWM0, kSWM_ADC_CHN1, true);
    // PWM Pini (P0.27 - YESIL LED)
    SWM_SetMovablePinSelect(SWM0, kSWM_SCT_OUT2, kSWM_PortPin_P0_27);
    CLOCK_DisableClock(kCLOCK_Swm);
    
    // ADC BASLAT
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

    // PWM BASLAT (SCTimer)
    sctimer_config_t sctimerConfig;
    sctimer_pwm_signal_param_t pwmParam;
    uint32_t event;
    SCTIMER_GetDefaultConfig(&sctimerConfig);
    SCTIMER_Init(SCT0, &sctimerConfig);
    pwmParam.output = PWM_OUT_PIN;
    pwmParam.level = kSCTIMER_HighTrue;
    pwmParam.dutyCyclePercent = 50; 
    SCTIMER_SetupPwm(SCT0, &pwmParam, kSCTIMER_CenterAlignedPwm, PWM_FREQ, CORE_CLOCK, &event);
    SCTIMER_StartTimer(SCT0, kSCTIMER_Counter_L);

    SysTick_Config(SystemCoreClock / 100U); 

    // DEGISKENLER
    int table_index = 0;
    int tick_divider = 0;
    int32_t r_t = 0, y_t = 0, u_t = 0;
    int32_t error = 0, prev_error = 0, integral = 0, derivative = 0;

    while (1) {
        if (SystickCounter > 0) {
            SystickCounter = 0;

            // 1. SINUS REF
            tick_divider++;
            if (tick_divider >= 2) { 
                tick_divider = 0;
                table_index++;
                if (table_index >= 100) table_index = 0;
                if (table_index % 50 == 0) GPIO->NOT[0] = (1 << BLUE_LED_PIN);
            }
            r_t = sin_table[table_index];

            // 2. SISTEM OKU
            ADC_DoSoftwareTriggerConvSeqA(ADC0);
            while (!ADC_GetChannelConversionResult(ADC0, ADC_CHANNEL, &g_adcResultInfoStruct));
            uint32_t adcVal = g_adcResultInfoStruct.result;
            // 0V=2048 -> 0. (x100 scaling)
            y_t = ((int32_t)adcVal - 2048) * 100 / 1024;

            // 3. PID
            error = r_t - y_t;
            integral = integral + (error / 2); // Kazanci dusur, sismeyi onle
            
            if (integral > 200) integral = 200;
            if (integral < -200) integral = -200;
            
            derivative = error - prev_error;
            u_t = (KP * error) + (integral) + (KD * derivative);
            prev_error = error;

            // 4. PWM SUR
            int32_t u_final = u_t;
            if (u_final > 200) u_final = 200;
            if (u_final < -200) u_final = -200;
            
            // Scaling: 150 + (u * 0.75)
            int32_t pwm_val = 150 + (u_final * 3 / 4);
            
            if (pwm_val > 300) pwm_val = 300;
            if (pwm_val < 0) pwm_val = 0;
            
            SCTIMER_UpdatePwmDutycycle(SCT0, PWM_OUT_PIN, (uint32_t)pwm_val, event);

            // 5. EKRAN
            static int print_div = 0;
            print_div++;
            if (print_div >= 10) {
                 xprintf("Ref:%d | y(t):%d | u(t):%d\r\n", r_t, y_t, u_final);
                 print_div = 0;
            }
        }
    }
}

// System Init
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
