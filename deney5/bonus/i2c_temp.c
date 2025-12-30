// KON309E Experiment 5 - Bonus Part (Fixed & Verified)
// String Command Mode (Celc/Fahr)

#include <stdio.h>
#include <string.h>
#include "pin_mux.h"
#include "fsl_i2c.h"
#include "fsl_power.h"
#include "fsl_swm.h"             
#include "fsl_swm_connections.h" 
#include "xprintf.h"
#include "lm75.h"

#define PORT_PIO0 0
#define BLUE_LED_PIN 16

#define CORE_CLOCK   30000000U // 30MHz
#define I2C_MASTER_CLOCK_FREQUENCY (12000000)
#define I2C0_BASE_ADDR ((I2C_Type *)(I2C0_BASE))
#define I2C_BAUDRATE  (100000) 

// Fonksiyon Prototipleri
void clock_init(void);
void SysTick_DelayTicks(uint32_t n);
static void i2c_master_callback(I2C_Type *base, i2c_master_handle_t *handle, status_t status, void *userData);
void config_uart0 (void);
void uart_putch (unsigned char character); 
unsigned char uart_getch (void);
int metin_karsilastir(char* str1, char* str2);

volatile bool i2c_TX_complete = false;
volatile uint32_t SystickCounter;

int main(void) {

  i2c_master_handle_t i2c_handle;
  uint8_t i2c_rxbuf[LM75_READ_LEN];
  uint8_t i2c_txbuf[LM75_WRITE_LEN];

  CLOCK_EnableClock(kCLOCK_Uart0);
  CLOCK_EnableClock(kCLOCK_I2c0);
  CLOCK_EnableClock(kCLOCK_Swm); // SWM saati
  
  InitPins();
  clock_init();   
  config_uart0();
 
  xdev_out(uart_putch);
  xdev_in(uart_getch); 

  xprintf ("\r\n\r\nLM75 Bonus: String Command Mode.\r\n");
  
  GPIO->DIR[PORT_PIO0] |= (1<< BLUE_LED_PIN);
   
  if (SysTick_Config(SystemCoreClock / 1000U)){
    while (1) { }
  }
  
  // I2C Başlatma
  i2c_master_config_t masterConfig;
  I2C_MasterGetDefaultConfig(&masterConfig);
  masterConfig.baudRate_Bps = I2C_BAUDRATE; 
  I2C_MasterInit(I2C0_BASE_ADDR, &masterConfig, I2C_MASTER_CLOCK_FREQUENCY);
  I2C_MasterTransferCreateHandle(I2C0_BASE_ADDR, &i2c_handle, i2c_master_callback, NULL);

  SysTick_DelayTicks(50);
  
  // LM75 Ayarları
  i2c_txbuf[0] = LM75_CONF_VAL; 
  i2c_txbuf[1] = 0;
  LM75_Write_Reg(LM75_REG_CONF, i2c_txbuf, 1, &i2c_handle);

  i2c_txbuf[0]=LM75_T_HIGH; 
  i2c_txbuf[1]=0;
  LM75_Write_Reg (LM75_REG_TOS, i2c_txbuf, LM75_READ_LEN, &i2c_handle);

  i2c_txbuf[0]=LM75_T_LOW; i2c_txbuf[1]=0;
  LM75_Write_Reg (LM75_REG_HYST, i2c_txbuf, LM75_READ_LEN, &i2c_handle);

  xprintf("Ready. Type 'Celc' or 'Fahr' and press Enter.\r\n");

  char kelime[20]; 
  int32_t temp_mC; 
  int32_t temp_mF;

  while (1){
    xprintf("\r\nInput Text: "); 
    
    xgets(kelime, sizeof(kelime)); 

    // xprintf("\r\n[DEBUG] Gelen: '%s' (Hex: ", kelime);
    // for(int i=0; kelime[i] != '\0'; i++) {
    //     xprintf("%02X ", kelime[i]);
    // }
    // xprintf(")\r\n");

    // xprintf("[DEBUG] Temizlenmis komut: '%s'\r\n", kelime);

    if (metin_karsilastir(kelime, "Celc")) {
        // xprintf("--> Komut Anlasildi: CELCIUS\r\n"); // Debug mesajı
        
        GPIO->B[PORT_PIO0][BLUE_LED_PIN]=0;
        LM75_Read_Reg (LM75_REG_TEMP, i2c_rxbuf, LM75_READ_LEN,  &i2c_handle);
        GPIO->B[PORT_PIO0][BLUE_LED_PIN]=1;
        
        xprintf("T=");
        print_temp(i2c_rxbuf);
        xprintf(" deg C\r\n");

    }
    else if (metin_karsilastir(kelime, "Fahr")) {
        // xprintf("--> Komut Anlasildi: FAHRENHEIT\r\n"); // Debug mesajı
        
        GPIO->B[PORT_PIO0][BLUE_LED_PIN]=0;
        LM75_Read_Reg (LM75_REG_TEMP, i2c_rxbuf, LM75_READ_LEN,  &i2c_handle);
        GPIO->B[PORT_PIO0][BLUE_LED_PIN]=1;
        
        xprintf("T=");
        int tam = (int8_t)i2c_rxbuf[0];
        int ondalik = (i2c_rxbuf[1] >> 5) * 125;
        temp_mC = (tam * 1000) + ondalik;
        temp_mF = (temp_mC * 18) / 10 + 32000;
        xprintf("%d.%03d deg F\r\n", temp_mF / 1000, temp_mF % 1000);
        
    }
    else {
        // Hata mesajını mutlaka bas
        xprintf("HATA: Bilinmeyen komut: '%s'\r\n", kelime);
        xprintf("Lutfen 'Celc' veya 'Fahr' yazin.\r\n");
    }
    
  }
} 

// --- Helper Functions ---

int metin_karsilastir(char* str1, char* str2) {
    // xprintf("[DEBUG] Karsilastiriliyor: '%s' ile '%s'\r\n", str1, str2);
    while (*str1 && *str2) { 
        if (*str1 != *str2) return 0;
        str1++; str2++;
    }
    return (*str1 == *str2);
}

static void i2c_master_callback(I2C_Type *base, i2c_master_handle_t *handle, status_t status, void *userData) {
  if (status == kStatus_Success) i2c_TX_complete = true;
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

  CLOCK_EnableClock(kCLOCK_Swm);
  SWM_SetMovablePinSelect(SWM0, kSWM_USART0_RXD, kSWM_PortPin_P0_0);
  CLOCK_DisableClock(kCLOCK_Swm);

  // Clock Out (Opsiyonel)
  SYSCON->CLKOUTSEL = (uint32_t)3; 
  SYSCON->CLKOUTUEN = 0UL; SYSCON->CLKOUTUEN = 1UL;
  SYSCON->CLKOUTDIV = 200; 
  CLOCK_EnableClock(kCLOCK_Swm);     
  SWM_SetMovablePinSelect(SWM0, kSWM_CLKOUT, kSWM_PortPin_P0_26);
  CLOCK_DisableClock(kCLOCK_Swm); 
}

unsigned char uart_getch (void){
  while ((USART0->STAT & 0x01) == 0); 
  unsigned char c = USART0->RXDAT;
  if (c == '\r') return '\n';
  return c;
}

void uart_putch (unsigned char character){
  while ((USART0->STAT & 0x04) == 0);
  USART0->TXDAT = character;
}

void config_uart0 (void){
  SYSCON->SYSAHBCLKCTRL |= 0x4000;
  SYSCON->UARTCLKDIV = 25;
  SYSCON->UARTFRGDIV  = 0xFF;
  SYSCON->UARTFRGMULT = 77;
  USART0->BRG=0;
  USART0->CFG=0b00000101;
}

void SysTick_Handler(void){
    if (SystickCounter != 0U) SystickCounter--;
}

void SysTick_DelayTicks(uint32_t n){
    SystickCounter = n;
    while (SystickCounter != 0U) { }
}