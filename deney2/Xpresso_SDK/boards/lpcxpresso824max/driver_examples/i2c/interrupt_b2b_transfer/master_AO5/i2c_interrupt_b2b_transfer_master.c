

#include <stdio.h>
#include <string.h>
#include "pin_mux.h"
#include "board.h"
#include "fsl_debug_console.h"
#include "fsl_i2c.h"
#include "LiquidCrystal_I2C.h"


// Special chars  scan from top to bottom horizontally. Right side is LSB
uint8_t bell[8]  = {0x4,0xe,0xe,0xe,0x1f,0x0,0x4};
uint8_t note[8]  = {0x2,0x3,0x2,0xe,0x1e,0xc,0x0};
uint8_t clock[8] = {0x0,0xe,0x15,0x17,0x11,0xe,0x0};
uint8_t heart[8] = {0x0,0xa,0x1f,0x1f,0xe,0x4,0x0};
uint8_t duck[8]  = {0x0,0xc,0x1d,0xf,0xf,0x6,0x0};
uint8_t check[8] = {0x0,0x1,0x3,0x16,0x1c,0x8,0x0};
uint8_t cross[8] = {0x0,0x1b,0xe,0x4,0xe,0x1b,0x0};
//uint8_t retarrow[8] = {0x1,0x1,0x5,0x9,0x1f,0x8,0x4};
uint8_t dotless_i[8] = {0x0,0x0,0xc,0x4,0x04,0x04,0xe};
uint8_t sh[8] = {0x0,0x0,0xe,0x10,0xe,0x1,0x1e,0x4};
//uint8_t ch[8] = {0x0,0x0,0xe,0x10,0xe,0x1,0xe,0x,0};
//uint8_t uu[8] =


// This is for accumulating all the transfer data into one buffer.
// The buffer will then be sent through DMA:
extern uint8_t totalBuffer[250];
extern uint16_t totalBuffer_cnt;

uint8_t totalBuffer[250];
uint16_t totalBuffer_cnt;

#define I2C_MASTER_CLOCK_FREQUENCY (12000000)
#define I2C0_BASE_ADDR ((I2C_Type *)(I2C0_BASE))

//#define I2C_MASTER_SLAVE_ADDR_7BIT (0x7EU)
#define I2C_BAUDRATE               (100000) // 100K
#define I2C_DATA_LENGTH            (33)     // MAX is 256


void SysTick_DelayTicks(uint32_t n);
static void i2c_master_callback(I2C_Type *base,
				i2c_master_handle_t *handle,
				status_t status, void *userData);
char* itoa(int n, char *s, int b);
char *strrev(char *str);

//uint8_t g_master_txBuff[I2C_DATA_LENGTH];
//uint8_t g_master_rxBuff[I2C_DATA_LENGTH];


volatile bool i2c_TX_complete = false;

volatile uint32_t SystickCounter;


int main(void) {

  i2c_master_handle_t g_m_handle;

  totalBuffer_cnt=0;

  
  CLOCK_EnableClock(kCLOCK_Uart0);              // Enable clock of uart0.
  CLOCK_SetClkDivider(kCLOCK_DivUsartClk, 1U);  // Ser DIV of uart0.
  CLOCK_EnableClock(kCLOCK_I2c0);               // Enable clock of i2c0.

  BOARD_InitBootPins();
  BOARD_InitBootClocks();
  BOARD_InitDebugConsole();

  // Set systick reload value to generate 1ms interrupt
  if (SysTick_Config(SystemCoreClock / 1000U)){
    while (1) { } // This is an error condition.
  }
  
  i2c_master_config_t masterConfig;
  
  // masterConfig.debugEnable = false;
  // masterConfig.ignoreAck = false;
  // masterConfig.pinConfig = kI2C_2PinOpenDrain;
  // masterConfig.baudRate_Bps = 100000U;
  // masterConfig.busIdleTimeout_ns = 0;
  // masterConfig.pinLowTimeout_ns = 0;
  // masterConfig.sdaGlitchFilterWidth_ns = 0;
  // masterConfig.sclGlitchFilterWidth_ns = 0;

  I2C_MasterGetDefaultConfig(&masterConfig);
  
  masterConfig.baudRate_Bps = I2C_BAUDRATE; // Set new transmission speed.
  
  // Initialize the I2C peripheral as master:
  I2C_MasterInit(I2C0_BASE_ADDR, &masterConfig,
		 I2C_MASTER_CLOCK_FREQUENCY);
  
  // Create the I2C handle for non-blocking transfers
  I2C_MasterTransferCreateHandle(I2C0_BASE_ADDR,
				 &g_m_handle,
				 i2c_master_callback, NULL);

  PRINTF ("Initializing the LCD.\r\n");
  LCDI2C_init(0x27,16,2, &g_m_handle);
  PRINTF ("Initialized.\r\n");

  // Special characters must be created just after initialization.
  LCDI2C_createChar(0, sh);
  //LCDI2C_createChar(1, note);
  //LCDI2C_createChar(2, clock);
  //LCDI2C_createChar(3, heart);
  //LCDI2C_createChar(4, duck);
  //LCDI2C_createChar(5, check);
  //LCDI2C_createChar(6, cross);
  //LCDI2C_createChar(7, retarrow);
  LCDI2C_createChar(7, dotless_i);
  
  LCDI2C_clear();
  PRINTF ("Print out a value. \r\n");
  LCDI2C_setCursor(5,0); // Col & Row starts from '0'.
  LCDI2C_write_String("Desird");
  LCDI2C_setCursor(2,1); // Col & Row starts from '0'.
  LCDI2C_write_String("Tasar");
  LCDI2C_write(7);
  LCDI2C_write_String("m ArGe");
  
  SysTick_DelayTicks(5000);
  LCDI2C_noBacklight();

  
  /*
  int x;
  char buf[3];
  //Write an integer:
  LCDI2C_setCursor(12,0);
  LCDI2C_write_String("x=");
  x=0;
  */
  while (1){
    /*
    itoa(x, buf, 16);
    LCDI2C_setCursor(14,0);
    LCDI2C_write_String(buf);
    LCDI2C_write_String("  ");
    x=x+1;
    SysTick_DelayTicks(100U);
    if (x>255)
      x=0;
    */
  }
  
}



static void i2c_master_callback(I2C_Type *base, i2c_master_handle_t *handle,
				status_t status, void *userData) {
  if (status == kStatus_Success){
    i2c_TX_complete = true;
  } 
}


void SysTick_Handler(void){
    if (SystickCounter != 0U) {
      SystickCounter--;
    }
}


void SysTick_DelayTicks(uint32_t n){
    SystickCounter = n;
    while (SystickCounter != 0U) { }
}



char* itoa(int n, char *s, int b) { //b is for number base; 2,8,10,16 etc
        static char digits[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
        int i=0, sign;

        if ((sign = n) < 0)
                n = -n;

        do {
                s[i++] = digits[n % b];
        } while ((n /= b) > 0);

        if (sign < 0)
                s[i++] = '-';
        s[i] = '\0';

        return strrev(s);
}
char *strrev(char *str) {
        char *p1, *p2;

        if (!str || !*str)
                return str;

        for (p1 = str, p2 = str + strlen(str) - 1; p2 > p1; ++p1, --p2) {
                *p1 ^= *p2;
                *p2 ^= *p1;
                *p1 ^= *p2;
        }

        return str;
}
