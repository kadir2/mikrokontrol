
 // Deney 3


 #include <stdint.h>
 #include <stdbool.h>
 #include "fsl_device_registers.h"
 #include "fsl_debug_console.h"
 #include "fsl_gpio.h"
 #include "fsl_pint.h"
 #include "fsl_mrt.h"
 #include "fsl_swm.h"
 #include "fsl_syscon.h"
 #include "fsl_clock.h"
 
 // Linker Hatalarını Önleme ------------------------------------------------------------------------------------------------------------------
 int _read(int file, char *ptr, int len) { return 0; }
 int _write(int file, char *ptr, int len) { return len; }
 int _close(int file) { return -1; }
 int _lseek(int file, int ptr, int dir) { return 0; }
 int _fstat(int file, void *st) { return 0; }
 int _isatty(int file) { return 1; }
 

 #define PORT_LED        0U            // led portu
 #define PIN_LED1_RED    14U           // Kirmizi led
 #define PIN_LED2_BLUE   15U           // Mavi led
 #define PIN_LED3_GREEN  22U           // Yesil ld
 #define PIN_LED_UNLOCK  27U           // Kilit Acma led
 
 #define PORT_BTN        0U            // Buton portu
 #define PIN_BTN1        19U           // Buton 1
 #define PIN_BTN2        20U           // Buton 2
 #define PIN_BTN3        21U           // Buton 3
 
 #define SIFRE_UZUNLUGU  5             // Sifre hanesi sayisi
 #define BEKLEME_SURESI  1000U         // Debounce suresi ms cinsinden
 
 volatile uint32_t g_systickCounter = 0;  // Systick sayaci
 
 uint8_t sifre_gizli[SIFRE_UZUNLUGU] = {0};  // Saklanan sifre
 uint8_t girdi_index = 0;                     // Girdi konumu
 bool mod_ayar = true;                        // Ayar modu bayragi
 
 void SysTick_Handler(void) { //--------------------------------------------------------------------------------------------------
     if (g_systickCounter != 0U) g_systickCounter--;
 }
 
 void gecikme_ms(uint32_t ms) {
     g_systickCounter = ms;            // Gecikme suresini ayarla
     while (g_systickCounter != 0U) {  // Sayici sifirlanana kadar bekle
         __asm("NOP"); //---------------------------------------------------------------------------------------
     }
 }
 
 void led_yak_son(uint32_t pin) {
     GPIO_PinWrite(GPIO, PORT_LED, pin, 1);  // led aç
     gecikme_ms(500);                         // bekle
     GPIO_PinWrite(GPIO, PORT_LED, pin, 0);  // led kapat
 }
 
 void led_duyu_geri(uint8_t buton) { // Butona gore LED bildirimi
     if (buton == 1) led_yak_son(PIN_LED1_RED);      // Buton 1 -> Kirmizi LED
     else if (buton == 2) led_yak_son(PIN_LED2_BLUE);   // Buton 2 -> Mavi LED
     else if (buton == 3) led_yak_son(PIN_LED3_GREEN);  // Buton 3 -> Yesil LED
 }
 
 void animasyon_kilid_ac(void) { // Kilit acma animasyonu
     for(int i= 0; i < 2; i++) {
         GPIO_PinWrite(GPIO, PORT_LED, PIN_LED_UNLOCK, 0);  // led kapat
         gecikme_ms(500);
         GPIO_PinWrite(GPIO, PORT_LED, PIN_LED_UNLOCK, 1);  // led ac
         gecikme_ms(1000);
     }
 }
 
 void animasyon_ayar_tamamlandi(void) { // Ayar tamamlama animasyonu
     for(int ii =0; ii < 5; ii++) {
         GPIO_PinWrite(GPIO, PORT_LED, PIN_LED_UNLOCK, 0);  // led kapat
         gecikme_ms(100);
         GPIO_PinWrite(GPIO, PORT_LED, PIN_LED_UNLOCK, 1);  // led ac
         gecikme_ms(100);
     }
 }
 
 void mantik_guncelle(uint8_t buton) { // Buton isleme alma
     
     if (mod_ayar) {  // mod 1 SIFRE AYARLAMA
         sifre_gizli[girdi_index] = buton;  //  Sifreye ekle
         led_duyu_geri(buton);               // Onay
         girdi_index++;                      // Sonraki konuma git
 
         if (girdi_index >= SIFRE_UZUNLUGU) {  // Sifre tamamlandı mı
             mod_ayar = false;                 // Kilit moduna gecis
             girdi_index = 0;
             animasyon_ayar_tamamlandi();      // Tamamlama animasyonu
         }
     }
     else {  // mod 2 kilit açma
         if (buton == sifre_gizli[girdi_index]) {  // Dogru hane mi
             led_duyu_geri(buton);        // Onay
             girdi_index++;               // Sonraki haneye git
 
             if (girdi_index >= SIFRE_UZUNLUGU) {  // Tum haneler dogru mu
                 gecikme_ms(200);
                 animasyon_kilid_ac();    // Kilit acma animasyonu
                 girdi_index = 0;         // Sifirla
             }
         } 
         else {  // Yanlis hane
             girdi_index = 0;  // Baslangica dön
             
             if (buton == sifre_gizli[0]) {  // ilk hane dogru mu
                 girdi_index = 1;            // ikinci haneye atla
                 led_duyu_geri(buton);
             }
         }
     }
 }
 
 //  PIN INTERRUPT CALLBACK fonksiyonu
 void pint_intr_callback(pint_pin_int_t pintr, uint32_t pmatch_status)
 {
     if (pintr == kPINT_PinInt0) {  // Buton 1 kes
         MRT_StartTimer(MRT0, kMRT_Channel_0, MSEC_TO_COUNT(BEKLEME_SURESI, SystemCoreClock));
     }
     else if (pintr == kPINT_PinInt1) {  // Buton 2 kes
         MRT_StartTimer(MRT0, kMRT_Channel_1, MSEC_TO_COUNT(BEKLEME_SURESI, SystemCoreClock));
     }
     else if (pintr == kPINT_PinInt2) {  // Buton 3 kes
         MRT_StartTimer(MRT0, kMRT_Channel_2, MSEC_TO_COUNT(BEKLEME_SURESI, SystemCoreClock));
     }
 }
 
 // MRT INTERRUPT HANDLER
 void MRT_IRQHandler(void) {
     if (MRT_GetStatusFlags(MRT0, kMRT_Channel_0) & kMRT_TimerInterruptFlag) {  //  0
         MRT_ClearStatusFlags(MRT0, kMRT_Channel_0, kMRT_TimerInterruptFlag);
         if (GPIO_PinRead(GPIO, PORT_BTN, PIN_BTN1) == 0) 
             mantik_guncelle(1);  // Buton 1 
     }
     if (MRT_GetStatusFlags(MRT0, kMRT_Channel_1) & kMRT_TimerInterruptFlag) {  //  1
         MRT_ClearStatusFlags(MRT0, kMRT_Channel_1, kMRT_TimerInterruptFlag);
         if (GPIO_PinRead(GPIO, PORT_BTN, PIN_BTN2) == 0) 
             mantik_guncelle(2);  // Buton 2 
     }
     if (MRT_GetStatusFlags(MRT0, kMRT_Channel_2) & kMRT_TimerInterruptFlag) {  //  2
         MRT_ClearStatusFlags(MRT0, kMRT_Channel_2, kMRT_TimerInterruptFlag);
         if (GPIO_PinRead(GPIO, PORT_BTN, PIN_BTN3) == 0) 
             mantik_guncelle(3);  // Buton 3
     }
 }
 
 void MRT0_IRQHandler(void) {  // MRT0 kesme handler
     MRT_IRQHandler(); 
 }
 
 int main(void) {
     CLOCK_Select(kCLKOUT_From_MainClk);      // Ana saat sec
     SystemCoreClockUpdate();                 // Saat guncelle
     SysTick_Config(SystemCoreClock / 1000U); // SysTick ayarla 1ms
 
     CLOCK_EnableClock(kCLOCK_Gpio0);   // GPIO saati ac
     CLOCK_EnableClock(kCLOCK_Swm);     // SWM saati ac
     CLOCK_EnableClock(kCLOCK_Mrt);     // MRT saati ac
     CLOCK_EnableClock(kCLOCK_Iocon);   // IOCON saati ac
 
     SYSCON->PINTSEL[kPINT_PinInt0] = PIN_BTN1;  // Pin 1 esle
     SYSCON->PINTSEL[kPINT_PinInt1] = PIN_BTN2;  // Pin 2 esle
     SYSCON->PINTSEL[kPINT_PinInt2] = PIN_BTN3;  // Pin 3 esle
     
     CLOCK_DisableClock(kCLOCK_Swm);  // SWM saati kapat
 
     PINT_Init(PINT);  // PINT başla
     PINT_PinInterruptConfig(PINT, kPINT_PinInt0, kPINT_PinIntEnableFallEdge, pint_intr_callback);  // Buton 1
     PINT_PinInterruptConfig(PINT, kPINT_PinInt1, kPINT_PinIntEnableFallEdge, pint_intr_callback);  // Buton 2
     PINT_PinInterruptConfig(PINT, kPINT_PinInt2, kPINT_PinIntEnableFallEdge, pint_intr_callback);  // Buton 3
     PINT_EnableCallback(PINT);  // Callback aktif et
 
     mrt_config_t mrtConfig;
     MRT_GetDefaultConfig(&mrtConfig);  // Varsayilan ayarlar
     MRT_Init(MRT0, &mrtConfig);        // MRT0 basla
     MRT_SetupChannelMode(MRT0, kMRT_Channel_0, kMRT_OneShotMode);  //  0
     MRT_SetupChannelMode(MRT0, kMRT_Channel_1, kMRT_OneShotMode);  //  1
     MRT_SetupChannelMode(MRT0, kMRT_Channel_2, kMRT_OneShotMode);  //  2
     MRT_EnableInterrupts(MRT0, kMRT_Channel_0, kMRT_TimerInterruptEnable);  // Kesme 0
     MRT_EnableInterrupts(MRT0, kMRT_Channel_1, kMRT_TimerInterruptEnable);  // Kesme 1
     MRT_EnableInterrupts(MRT0, kMRT_Channel_2, kMRT_TimerInterruptEnable);  // Kesme 2
 
     GPIO->DIR[0] |= (1UL << PIN_LED1_RED) | (1UL << PIN_LED2_BLUE) | (1UL << PIN_LED3_GREEN) | (1UL << PIN_LED_UNLOCK);  // LED'leri cikis ayarla
     GPIO->DIR[0] &= ~((1UL << PIN_BTN1) | (1UL << PIN_BTN2) | (1UL << PIN_BTN3));  // Butonlari giris ayarla
 
     GPIO_PinWrite(GPIO, PORT_LED, PIN_LED1_RED, 0);    // kımızı kapali
     GPIO_PinWrite(GPIO, PORT_LED, PIN_LED2_BLUE, 0);   // mavi kapali
     GPIO_PinWrite(GPIO, PORT_LED, PIN_LED3_GREEN, 0);  // yeşil kapali
     GPIO_PinWrite(GPIO, PORT_LED, PIN_LED_UNLOCK, 1);  // Kilit led acik
 
     NVIC_SetPriority(SysTick_IRQn, 0);      // Systick en yuksek oncelik
     NVIC_SetPriority(MRT0_IRQn, 2);         // MRT medium oncelik
     NVIC_SetPriority(PIN_INT0_IRQn, 3);     // PIN INT dusuk oncelik
     NVIC_SetPriority(PIN_INT1_IRQn, 3);
     NVIC_SetPriority(PIN_INT2_IRQn, 3);
 
     EnableIRQ(MRT0_IRQn);      // MRT kesme aktif
     EnableIRQ(PIN_INT0_IRQn);  // PIN INT 0 aktif
     EnableIRQ(PIN_INT1_IRQn);  // PIN INT 1 aktif
     EnableIRQ(PIN_INT2_IRQn);  // PIN INT 2 aktif
 
     led_yak_son(PIN_LED1_RED);  // Baslangic animasyonu
 
     while (1) {
         __WFI();  // uyku modu
     }
 }