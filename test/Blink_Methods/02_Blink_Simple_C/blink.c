// Bu C programı, bir LED'in parlaklığını
// sürekli olarak artırıp azaltır (fading/breathing efekti).
// Gecikme, yazılımsal PWM ve sönümleme hızı
// için yoğun bir bekleme (busy wait) döngüsü kullanır.

// (C) Ahmet Onat 2023
// (Software PWM modu Gem)

#include <stdint.h> // uint32_t vb. tanımlamalar.
#include "lpc824.h" // LPC824 register isimleri.


void delay(uint32_t counts); // Yoğun bekleme gecikme rutini.



int main(void) {
  
  SYSCON_SYSAHBCLKCTRL |= 0x400C0; // IOCON, SWM & GPIO saatlerini etkinleştir.
 
  SYSCON_PRESETCTRL &= ~(0x400);  // GPIO/GPIO int için çevresel birim sıfırlama
  SYSCON_PRESETCTRL |=   0x400;
  
  
  //Pin 16'yı çıkış yap. Alakart'ta 16 numaralı pin mavi LED'dir:
  GPIO_DIR0 |= (1<<27);

  // Değişkenlerimizi tanımlayalım:
  uint32_t brightness = 0;     // 0'dan 'pwm_period'a kadar parlaklık seviyesi
  int direction = 1;           // 1 = parlaklık artıyor, -1 = parlaklık azalıyor
  
  // --- Ayarlanabilir Değerler ---
  // Bu değerleri değiştirerek sönümleme hızını ve çözünürlüğünü ayarlayabilirsiniz.
  
  // Toplam PWM periyodu. Bu değer, bir "açık" ve bir "kapalı"
  // döngüsünün toplam süresidir. Gözün algılayamayacağı kadar hızlı olmalıdır.
  const uint32_t pwm_period = 5000;
  
  // Parlaklık adımı. Her döngüde parlaklığın ne kadar değişeceği.
  // 'pwm_period'u tam bölen bir sayı olması iyi olur.
  const uint32_t ramp_step = 50;
  
  // Adım döngüsü. Her bir parlaklık seviyesinde kaç PWM döngüsü bekleneceği.
  // Bu değeri artırmak, sönümleme (fading) efektini yavaşlatır.
  const uint32_t step_cycles = 5;
  // --- Ayarlar Sonu ---

  uint32_t i; // Döngü sayacı için

  while (1) { // Sonsuz döngü

    // 1. Parlaklığı güncelle:
    // Parlaklık artıyorsa (direction = 1)
    if (direction == 1) {
      brightness += ramp_step; // Parlaklığı artır
      if (brightness >= pwm_period) {
        brightness = pwm_period; // Maksimumda sınırla
        direction = -1; // Yönü ters çevir (azalmaya başla)
      }
    } 
    // Parlaklık azalıyorsa (direction = -1)
    else {
      // 'brightness' işaretsiz (unsigned) olduğu için 0'ın altına inemez.
      // Bu yüzden 'ramp_step' ten küçük veya eşit mi diye kontrol ediyoruz.
      if (brightness <= ramp_step) {
        brightness = 0; // Minimumda sınırla
        direction = 1; // Yönü ters çevir (artmaya başla)
      } else {
        brightness -= ramp_step; // Parlaklığı azalt
      }
    }

    // 2. Güncel parlaklık seviyesinde PWM sinyali üret:
    // 'step_cycles' kadar döngü çalıştırarak, parlaklığın gözle görülür
    // bir süre o seviyede kalmasını sağlarız.
    for (i = 0; i < step_cycles; ++i) {
      
      // LED'i 'brightness' süresi kadar AÇIK tut
      // (Parlaklık 0 değilse)
      if (brightness > 0) {
        GPIO_B27 = 0;  // Pini LOW yap (LED AÇIK)
        delay(brightness);
      }
      
      // LED'i 'pwm_period - brightness' süresi kadar KAPALI tut
      // (Parlaklık maksimum değilse)
      if (brightness < pwm_period) {
        GPIO_B27 = 1;  // Pini HIGH yap (LED KAPALI)
        delay(pwm_period - brightness);
      }
    }
  }

}

// Gecikme, yoğun bir bekleme ile sağlanır:
void delay(uint32_t counts) {

  uint32_t wait;
  for (wait=counts; wait>0; --wait){
    // Bu döngü, işlemciyi 'counts' kadar meşgul eder.
  }

}

