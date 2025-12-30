

#include <stdio.h>
#include <string.h>
#include "pin_mux.h"
#include "board.h"
#include "fsl_debug_console.h"
#include "fsl_i2c.h"
#include "fsl_dma.h"
#include "LiquidCrystal_I2C.h"


// TODO: Check how this is used:#define EXAMPLE_I2C_MASTER    I2C0
#define I2C0_BASE_ADDR ((I2C_Type *)(I2C0_BASE))

#define LCD_ADDRESS 0x27

#define EXAMPLE_DMA                        DMA0
#define EXAMPLE_I2C_MASTER_CHANNEL         11
//#define EXAMPLE_I2C_MASTER_CLOCK_FREQUENCY (12000000UL)
#define I2C_MASTER_CLOCK_FREQUENCY (12000000UL)

//#define EXAMPLE_I2C_MASTER_SLAVE_ADDR_7BIT (0x7EU)
//#define EXAMPLE_I2C_BAUDRATE               (100000U) /* 100K */
#define I2C_BAUDRATE               (100000U) /* 100K */

//TODO: Change this to totalBuffer_cnt:
#define EXAMPLE_I2C_DATA_LENGTH            (32)      /* MAX is 256 */

uint8_t g_master_txBuff[EXAMPLE_I2C_DATA_LENGTH];
uint8_t g_master_rxBuff[EXAMPLE_I2C_DATA_LENGTH];

dma_handle_t g_dmaHandle;
volatile bool g_MasterCompletionFlag = false;


/////////////////////////////////////////////////////
///////////   To be erased. /////////////////////////
/////////////////////////////////////////////////////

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

/////////////////////////////////////////////////////


// This is for accumulating all the transfer data into one buffer.
// The buffer will then be sent through DMA:
extern uint8_t totalBuffer[250];
extern uint16_t totalBuffer_cnt;

uint8_t totalBuffer[250];
uint16_t totalBuffer_cnt;




static void I2C_DmaCallback(dma_handle_t *handle, void *param, bool transferDone, uint32_t tcds) {
  // Signal transfer success when received success status.
  if (transferDone) {
    g_MasterCompletionFlag = true;
  }
}

static void EXAMPLE_MasterStartDMATransfer(dma_handle_t *dmaHandle, i2c_master_transfer_t *xfer){
  assert(dmaHandle);
  assert(xfer);
  
  i2c_master_transfer_t *transfer;
  dma_transfer_config_t xferConfig;
  
  transfer = xfer;
  
  // set start flag for later use 
  I2C0->MSTDAT = (uint32_t)(transfer->slaveAddress << 1) | (transfer->direction);
  I2C0->MSTCTL = I2C_MSTCTL_MSTSTART_MASK | I2C_MSTCTL_MSTDMA_MASK;
  
  switch (transfer->direction) {
  case kI2C_Write:
    DMA_PrepareTransfer(&xferConfig, g_master_txBuff, (void *)&I2C0->MSTDAT, sizeof(uint8_t),
			EXAMPLE_I2C_DATA_LENGTH, kDMA_MemoryToPeripheral, NULL);
    break;
    
  case kI2C_Read:
    DMA_PrepareTransfer(&xferConfig, (void *)&I2C0->MSTDAT, g_master_rxBuff, sizeof(uint8_t),
			EXAMPLE_I2C_DATA_LENGTH - 1, kDMA_PeripheralToMemory, NULL);
    break;
    
  default:
    // This should never happen
    assert(0);
    break;
  }
  
  DMA_SubmitTransfer(dmaHandle, &xferConfig);
  DMA_StartTransfer(dmaHandle);
}

void I2C_MasterReadLastByte(I2C_Type *base, void *rxBuff){
  uint8_t *buf = (uint8_t *)(rxBuff);
  
  assert(rxBuff);
  
  while (!(I2C_STAT_MSTCODE_RXREADY ==
	   (base->STAT & I2C_STAT_MSTSTATE_MASK) >> I2C_STAT_MSTSTATE_SHIFT)){ }
  
  // ready to receive next byte 
  *(buf) = base->MSTDAT;
}

/*!
 * @brief Main function
 */
int main(void){
  
  i2c_master_config_t masterConfig;
  //  i2c_master_transfer_t masterXfer;
  

  CLOCK_EnableClock(kCLOCK_Uart0);  // Enable clock of uart0.

  CLOCK_SetClkDivider(kCLOCK_DivUsartClk, 1U);  // Ser DIV of uart0.

  CLOCK_EnableClock(kCLOCK_I2c0);  // Enable clock of i2c0.
  
  BOARD_InitBootPins();
  BOARD_InitBootClocks();
  BOARD_InitDebugConsole();
  
  DMA_Init(EXAMPLE_DMA);
  DMA_EnableChannel(EXAMPLE_DMA, EXAMPLE_I2C_MASTER_CHANNEL);
  DMA_CreateHandle(&g_dmaHandle, EXAMPLE_DMA, EXAMPLE_I2C_MASTER_CHANNEL);
  DMA_SetCallback(&g_dmaHandle, I2C_DmaCallback, NULL);
  
  //PRINTF("\r\nI2C board2board DMA example -- Master transfer.\r\n");


/////////////////////////////////////////////////////
///////////   To be erased. /////////////////////////
/////////////////////////////////////////////////////

  i2c_master_handle_t g_m_handle;
  
  
  // Set systick reload value to generate 1ms interrupt
  if (SysTick_Config(SystemCoreClock / 1000U)){
    while (1) { } // This is an error condition.
  }
    
  I2C_MasterGetDefaultConfig(&masterConfig);
  
  masterConfig.baudRate_Bps = I2C_BAUDRATE; // Set new transmission speed.
  
  // Initialize the I2C peripheral as master:
  I2C_MasterInit(I2C0_BASE_ADDR, &masterConfig,
		 I2C_MASTER_CLOCK_FREQUENCY);
  
  // Create the I2C handle for non-blocking transfers
  I2C_MasterTransferCreateHandle(I2C0_BASE_ADDR,
				 &g_m_handle,
				 i2c_master_callback, NULL);

  //PRINTF ("Initializing the LCD.\r\n");
  //LCDI2C_init(0x27,16,2, &g_m_handle);
  LCDI2C_init(LCD_ADDRESS,16,2, &g_m_handle);
  //PRINTF ("Initialized.\r\n");
  LCDI2C_clear();
  LCDI2C_write_String("Test");


  char buf[4];
  itoa (totalBuffer_cnt, buf, 2);
  LCDI2C_setCursor(0,1); //Start of line 2
  LCDI2C_write_String(buf);
  LCDI2C_write_String("  ");

  SysTick_DelayTicks(1000);
  LCDI2C_noBacklight();
  
  /* 
  // Set up i2c master to send data to slave
  // First data in txBuff is data length of the transmiting data. 
  for (uint32_t i = 0U; i < EXAMPLE_I2C_DATA_LENGTH; i++) {
    g_master_txBuff[i] = i;
  }
  
  //PRINTF("Master will send data :");
//  for (uint32_t i = 0U; i < EXAMPLE_I2C_DATA_LENGTH; i++) {
//    if (i % 8 == 0) {
//      PRINTF("\r\n");
//    }
//    PRINTF("0x%2x  ", g_master_txBuff[i]);
//  }
//  PRINTF("\r\n\r\n");
  
  //
  // masterConfig.baudRate_Bps = 100000U;
  // masterConfig.enableStopHold = false;
  // masterConfig.glitchFilterWidth = 0U;
  // masterConfig.enableMaster = true;
  //
  I2C_MasterGetDefaultConfig(&masterConfig);
  
  // Change the default baudrate configuration
  masterConfig.baudRate_Bps = EXAMPLE_I2C_BAUDRATE;

    // Initialize the I2C master peripheral
    I2C_MasterInit(I2C0, &masterConfig, EXAMPLE_I2C_MASTER_CLOCK_FREQUENCY);
  */   // Yukarida aynisi yapildi.

  /*
    memset(&masterXfer, 0, sizeof(masterXfer));

    // data = g_master_txBuff - write to slave.
    //  start + slaveaddress(w) + length of data buffer + data buffer + stop
    
    //masterXfer.slaveAddress = EXAMPLE_I2C_MASTER_SLAVE_ADDR_7BIT;
    masterXfer.slaveAddress = LCD_ADDRESS;
    masterXfer.direction    = kI2C_Write;
    masterXfer.data         = g_master_txBuff;
    masterXfer.dataSize     = EXAMPLE_I2C_DATA_LENGTH;
    masterXfer.flags        = kI2C_TransferDefaultFlag;

    EXAMPLE_MasterStartDMATransfer(&g_dmaHandle, &masterXfer);

    //  wait for transfer completed.
    while (!g_MasterCompletionFlag) { }

    I2C0->MSTCTL = 0;
    I2C_MasterStop(I2C0);

    g_MasterCompletionFlag = false;
  */
  
  
  while (1){ }
    
  
}







/////////////////////////////////////////////////////
///////////   To be erased. /////////////////////////
/////////////////////////////////////////////////////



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

/////////////////////////////////////////////////////


