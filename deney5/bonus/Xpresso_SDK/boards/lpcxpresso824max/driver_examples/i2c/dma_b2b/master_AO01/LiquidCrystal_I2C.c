
//YWROBOT
//last updated on 21/12/2011
//Tim Starling Fix the reset bug (Thanks Tim)
//wiki doc http://www.dfrobot.com/wiki/index.php?title=I2C/TWI_LCD1602_Module_(SKU:_DFR0063)
//Support Forum: http://www.dfrobot.com/forum/
//Compatible with the Arduino IDE 1.0
//Library version:1.1

// Heavy modification by Ahmet Onat to adapt
// First to STM32 (2018),
//  Then LPC824 (2023)

#include <stdio.h>
#include <string.h>
#include "pin_mux.h"
#include "board.h"
#include "fsl_debug_console.h"
#include "fsl_i2c.h"
#include "LiquidCrystal_I2C.h"

#define I2C0_BASE_ADDR ((I2C_Type *)(I2C0_BASE))

extern volatile bool i2c_TX_complete;//I2C TX complete flag from callback

// This is for accumulating all the transfer data into one buffer.
// The buffer will then be sent through DMA:
extern uint8_t totalBuffer[250];
extern uint16_t totalBuffer_cnt;



void SysTick_DelayTicks(uint32_t n);


void LCDI2C_write(uint8_t value){
	LCDI2C_send(value, Rs);
}



// When the display powers up, it is configured as follows:
//
// 1. Display clear
// 2. Function set:
//    DL = 1; 8-bit interface data
//    N = 0; 1-line display
//    F = 0; 5x8 dot character font
// 3. Display on/off control:
//    D = 0; Display off
//    C = 0; Cursor off
//    B = 0; Blinking off
// 4. Entry mode set:
//    I/D = 1; Increment by 1
//    S = 0; No shift
//

LiquidCrystal_I2C_Def lcdi2c;

void LCDI2C_init(uint8_t lcd_Addr,
		 uint8_t lcd_cols,uint8_t lcd_rows,
		 i2c_master_handle_t* handleval) {
  
  lcdi2c.Addr = lcd_Addr;
  lcdi2c.cols = lcd_cols;
  lcdi2c.rows = lcd_rows;
  lcdi2c.backlightval = LCD_BACKLIGHT;
  lcdi2c.handle=handleval;

  lcdi2c.displayfunction = LCD_4BITMODE | LCD_1LINE | LCD_5x8DOTS;
  LCDI2C_begin(lcd_cols, lcd_rows);
  LCDI2C_backlight();

}

void LCDI2C_begin(uint8_t cols, uint8_t lines) {//, uint8_t dotsize) {
  if (lines > 1) {
    lcdi2c.displayfunction |= LCD_2LINE;
  }
  lcdi2c.numlines = lines;
  
  // Wait at least 40ms after power rises above 2.7V before sending commands. 
  SysTick_DelayTicks(50);
  
  // Pull both RS and R/W low to begin commands
  // reset expander and turn backlight off (Bit 8 =1)
  LCDI2C_expanderWrite(lcdi2c.backlightval);	
  SysTick_DelayTicks(50); //Was 100ms, and 1000ms
  
  //put the LCD into 4 bit mode
  // this is according to the hitachi HD44780 datasheet
  // figure 24, pg 46
  
  // we start in 8bit mode. Set to 4 bit mode
  LCDI2C_write4bits(0x03 << 4);
  SysTick_DelayTicks(5); // wait minimum 4.1ms
  
  LCDI2C_write4bits(0x03 << 4);
  SysTick_DelayTicks(5); // wait minimum 4.1ms
  
  LCDI2C_write4bits(0x03 << 4);
  SysTick_DelayTicks(1); // wait minimum 150us
  
  LCDI2C_write4bits(0x02 << 4);
  
  // set # lines, font size, etc.
  LCDI2C_command(LCD_FUNCTIONSET | lcdi2c.displayfunction);
  
  // Turn the display on with no cursor or blinking default
  lcdi2c.displaycontrol = LCD_DISPLAYON | LCD_CURSOROFF | LCD_BLINKOFF;
  
  LCDI2C_display();
  
  LCDI2C_clear();	// clear the LCD
  
  // Default text direction (for roman languages)
  lcdi2c.displaymode = LCD_ENTRYLEFT | LCD_ENTRYSHIFTDECREMENT;
  
  // Set the entry mode
  LCDI2C_command(LCD_ENTRYMODESET | lcdi2c.displaymode);
  
  //Set cursor to top left.
  LCDI2C_home();
}


// High level commands, for the user:
void LCDI2C_clear(){
  // clear display, set cursor position to zero
  LCDI2C_command(LCD_CLEARDISPLAY);
  SysTick_DelayTicks(3); // Wait minimum 3ms

}

void LCDI2C_home(){
  LCDI2C_command(LCD_RETURNHOME);  // set cursor position to zero
  SysTick_DelayTicks(3); // Wait minimum 3ms
  
}

void LCDI2C_setCursor(uint8_t col, uint8_t row){
  int row_offsets[] = { 0x00, 0x40, 0x14, 0x54 };
  if ( row > lcdi2c.numlines ) {
    row = lcdi2c.numlines-1;    // we count rows starting w/0
  }
  LCDI2C_command(LCD_SETDDRAMADDR | (col + row_offsets[row]));
}

// Turn the display on/off (quickly)
void LCDI2C_noDisplay() {
  lcdi2c.displaycontrol &= ~LCD_DISPLAYON;
  LCDI2C_command(LCD_DISPLAYCONTROL | lcdi2c.displaycontrol);
}

void LCDI2C_display() {
  lcdi2c.displaycontrol |= LCD_DISPLAYON;
  LCDI2C_command(LCD_DISPLAYCONTROL | lcdi2c.displaycontrol);
}

// Turns the underline cursor on/off
void LCDI2C_noCursor() {
  lcdi2c.displaycontrol &= ~LCD_CURSORON;
  LCDI2C_command(LCD_DISPLAYCONTROL | lcdi2c.displaycontrol);
}
void LCDI2C_cursor() {
  lcdi2c.displaycontrol |= LCD_CURSORON;
  LCDI2C_command(LCD_DISPLAYCONTROL | lcdi2c.displaycontrol);
}

// Turn on and off the blinking cursor
void LCDI2C_noBlink() {
  lcdi2c.displaycontrol &= ~LCD_BLINKON;
  LCDI2C_command(LCD_DISPLAYCONTROL | lcdi2c.displaycontrol);
}

void LCDI2C_blink() {
  lcdi2c.displaycontrol |= LCD_BLINKON;
  LCDI2C_command(LCD_DISPLAYCONTROL | lcdi2c.displaycontrol);
}

// These commands scroll the display without changing the RAM
void LCDI2C_scrollDisplayLeft(void) {
  LCDI2C_command(LCD_CURSORSHIFT | LCD_DISPLAYMOVE | LCD_MOVELEFT);
}

void LCDI2C_scrollDisplayRight(void) {
  LCDI2C_command(LCD_CURSORSHIFT | LCD_DISPLAYMOVE | LCD_MOVERIGHT);
}

// This is for text that flows Left to Right
void LCDI2C_leftToRight(void) {
  lcdi2c.displaymode |= LCD_ENTRYLEFT;
  LCDI2C_command(LCD_ENTRYMODESET | lcdi2c.displaymode);
}

// This is for text that flows Right to Left
void LCDI2C_rightToLeft(void) {
  lcdi2c.displaymode &= ~LCD_ENTRYLEFT;
  LCDI2C_command(LCD_ENTRYMODESET | lcdi2c.displaymode);
}

// This will 'right justify' text from the cursor
void LCDI2C_autoscroll(void) {
  lcdi2c.displaymode |= LCD_ENTRYSHIFTINCREMENT;
  LCDI2C_command(LCD_ENTRYMODESET | lcdi2c.displaymode);
}

// This will 'left justify' text from the cursor
void LCDI2C_noAutoscroll(void) {
  lcdi2c.displaymode &= ~LCD_ENTRYSHIFTINCREMENT;
  LCDI2C_command(LCD_ENTRYMODESET | lcdi2c.displaymode);
}

// Allows us to fill the first 8 CGRAM locations
// with custom characters
void LCDI2C_createChar(uint8_t location, uint8_t charmap[]) {
  location &= 0x7; // we only have 8 locations 0-7
  LCDI2C_command(LCD_SETCGRAMADDR | (location << 3));
  int i;
  for (i=0; i<8; i++) {
    LCDI2C_write(charmap[i]);
  }
}

// Turn the (optional) backlight off/on
void LCDI2C_noBacklight(void) {
  lcdi2c.backlightval=LCD_NOBACKLIGHT;
  LCDI2C_expanderWrite(0);
}

void LCDI2C_backlight(void) {
  lcdi2c.backlightval=LCD_BACKLIGHT;
  LCDI2C_expanderWrite(0);
}



/*********** mid level commands, for sending data/cmds */

void LCDI2C_command(uint8_t value) {
  LCDI2C_send(value, 0);
}


/************ low level data pushing commands **********/

// write either command or data
void LCDI2C_send(uint8_t value, uint8_t mode) {
  uint8_t highnib=value&0xf0;
  uint8_t lownib=(value<<4)&0xf0;
  LCDI2C_write4bits((highnib)|mode);
  LCDI2C_write4bits((lownib)|mode);
}

void LCDI2C_write4bits(uint8_t value) {
  LCDI2C_expanderWrite(value);
  LCDI2C_pulseEnable(value);
}


void LCDI2C_expanderWrite(uint8_t data){
  //void TMP101_SET_REG(i2c_master_handle_t * i2c_handle, uint8_t data){
  //TODO: Set i2c_handle as a global variable etc.
  //I2C_StartTransmission (I2C1, I2C_Direction_Transmitter, lcdi2c.Addr); //Wire.beginTransmission(_Addr);
  //I2C_WriteData(I2C1, (int)(_data) | lcdi2c.backlightval);  //printIIC((int)(_data) | _backlightval);
  //I2C_GenerateSTOP(I2C1, ENABLE); //Wire.endTransmission();
  
  i2c_master_transfer_t masterXfer = {0};
  status_t reVal                   = kStatus_Fail;
  uint8_t txBuff[1];  // Must be set to 1 for now.
  
  // subAddress = 0x01, data = g_master_txBuff - write to slave.
  // start + slaveaddress(w) + subAddress + length of data buffer
  // + data buffer + stop
  
  //txBuff[0]=data;
  txBuff[0]=(int)(data) | lcdi2c.backlightval;
  totalBuffer[totalBuffer_cnt]=txBuff[0];
  ++totalBuffer_cnt;
  
  masterXfer.slaveAddress   = lcdi2c.Addr;
  masterXfer.direction      = kI2C_Write;
  masterXfer.subaddress     = 0;  //Dummy...
  masterXfer.subaddressSize = 0;  // There is no register to configure.
  //masterXfer.subaddress     = 1;  //Dummy...
  //masterXfer.subaddressSize = 1;  // There is no register to configure.
  masterXfer.data           = txBuff;
  masterXfer.dataSize       = 1;
  masterXfer.flags          = kI2C_TransferDefaultFlag;
  
  // Send master data to slave, non-blocking
  //PRINTF("I2C_Transfer Non Block\r\n");

  i2c_TX_complete = false; // Clear transfer complete flag.

  reVal = I2C_MasterTransferNonBlocking(I2C0_BASE_ADDR, lcdi2c.handle, &masterXfer);
  //PRINTF("I2C_Transfer Non Block return.\r\n");

  
  if (reVal != kStatus_Success) {
    //    return -1;
  }
  //PRINTF("I2C_Transfer Non Block success.\r\n");
  
  //SysTick_DelayTicks(2);
  
  while (!i2c_TX_complete) { }  //  Wait for transfer complete
  i2c_TX_complete = false;  
}


void LCDI2C_pulseEnable(uint8_t _data){
  LCDI2C_expanderWrite(_data | En);	// En high
  SysTick_DelayTicks(1); // enable pulse must be >450ns
  
  LCDI2C_expanderWrite(_data & ~En);	// En low
  SysTick_DelayTicks(1); // commands need > 37us to settle
}


// Alias functions
void LCDI2C_cursor_on(){
  LCDI2C_cursor();
}

void LCDI2C_cursor_off(){
  LCDI2C_noCursor();
}

void LCDI2C_blink_on(){
  LCDI2C_blink();
}

void LCDI2C_blink_off(){
  LCDI2C_noBlink();
}

void LCDI2C_load_custom_character(uint8_t char_num, uint8_t *rows){
  LCDI2C_createChar(char_num, rows);
}

void LCDI2C_setBacklight(uint8_t new_val){
  if(new_val){
    LCDI2C_backlight();		// turn backlight on
  }else{
    LCDI2C_noBacklight();		// turn backlight off
  }
}

//Write a string of characters one by one.
void LCDI2C_write_String(char* str) {
  uint8_t i=0;
  while(str[i]) {
    LCDI2C_write(str[i]);
    i++;
  }
}


