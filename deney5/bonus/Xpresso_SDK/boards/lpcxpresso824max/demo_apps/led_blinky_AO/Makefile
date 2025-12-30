
TARGET = blink_nxp824

# debug build?
DEBUG = 1
# optimization
OPT = -Og

# Build path
BUILD_DIR = build

LIBROOT=/home/onat/work/Ders/KON309E_Microcontroller/NXP284/Xpresso_SDK/
LPC24_DIR=$(LIBROOT)/devices/LPC824/

# C sources
C_SOURCES = led_blinky.c
C_SOURCES += board.c
C_SOURCES += clock_config.c
C_SOURCES += pin_mux.c
C_SOURCES += system_LPC824.c
C_SOURCES += fsl_gpio.c
C_SOURCES += fsl_clock.c
C_SOURCES += fsl_reset.c
#C_SOURCES +=

# ASM sources
ASM_SOURCES = startup_LPC824.S


#Tools:
CC = arm-none-eabi-gcc
AS = arm-none-eabi-gcc -x assembler-with-cpp
CP = arm-none-eabi-objcopy
LD = arm-none-eabi-ld
SZ = arm-none-eabi-size

HEX = $(CP) -O ihex
BIN = $(CP) -O binary -S



# AS includes
AS_INCLUDES = 

# C includes
C_INCLUDES = -I.
C_INCLUDES += -I$(LPC24_DIR)
C_INCLUDES += -I$(LPC24_DIR)/drivers/
C_INCLUDES += -I$(LPC24_DIR)utilities/debug_console_lite/
C_INCLUDES += -I$(LIBROOT)CMSIS/Core/Include


# compile gcc flags
#ASFLAGS = $(MCU) $(AS_DEFS) $(AS_INCLUDES) $(OPT) -Wall -fdata-sections -ffunction-sections
ASFLAGS= -DNDEBUG -D__STARTUP_CLEAR_BSS -mcpu=cortex-m0plus -mthumb -mfloat-abi=soft -Wall


# Add assembly listing of each compiled file to the build dir:
##CFLAGS += -Wa,-a,-ad,-alms=$(BUILD_DIR)/$(notdir $(<:.c=.lst))
# -Wa: pass options to assembler.
# -alms specifies:
# -a: turn on listings
# -d: omit debugging directives; n: omit forms processing
# -h: include high-level source
# -l: include assembly




CFLAGS  = $(C_INCLUDES) -DNDEBUG -DCPU_LPC824 -DCPU_LPC824M201JHI33 -DMCUXPRESSO_SDK
CFLAGS += -Os -mcpu=cortex-m0plus -Wall -mthumb 
# Dependency info:
CFLAGS += -MMD -MP  -MF"$(@:%.o=%.d)" -fno-common 
CFLAGS += -ffunction-sections -fdata-sections -ffreestanding -fno-builtin
CFLAGS += -mapcs -std=gnu99 -mfloat-abi=soft
CFLAGS += -Wall
# CFLAGS += -DSDK_DEBUGCONSOLE=1

# LD flags, linker script:
LDSCRIPT = armgcc/LPC824_flash.ld

SPECS= --specs=nano.specs --specs=nosys.specs
LIBSPEC=-L /home/onat/elektronik/ARM/Compiler/gcc-arm-none-eabi-4_9-2015q2//lib/gcc/arm-none-eabi/4.9.3/


# libraries
LIBS = -lc -lm -lnosys 
LIBDIR = 
#LDFLAGS = $(MCU) -specs=nano.specs -T$(LDSCRIPT) $(LIBDIR) $(LIBS) -Wl,-Map=$(BUILD_DIR)/$(TARGET).map,--cref -Wl,--gc-sections
# AO!: LDFLAGS += -u _printf_float  # sprintf did not print floats without this.

#LDFLAGS  = -g -mcpu=cortex-m0plus  -Wall -fno-common -ffunction-sections -fdata-sections -ffreestanding -fno-builtin
#LDFLAGS += -mthumb -mapcs -Xlinker --gc-sections -Xlinker -static -Xlinker -z -Xlinker muldefs -Xlinker -Map=output.map
#LDFLAGS += -mfloat-abi=soft ${SPECS} -T$(LDSCRIPT) -static
##LDFLAGS += -Wl
LDFLAGS = $(LIBSPEC) -lgcc -T$(LDSCRIPT) --cref -Map output.map -nostartfiles

# default action: build all
all: $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).hex $(BUILD_DIR)/$(TARGET).bin

# LPC *requires* a checksum inserted into the binary. This does it:
CHECKSUM=/home/onat/elektronik/ARM/LPC/lpcpatchelf/lpcpatchelf
CHECKSUM_FLAG=-f

#######################################
# list of objects
OBJECTS = $(addprefix $(BUILD_DIR)/,$(notdir $(C_SOURCES:.c=.o)))
#vpath %.c $(sort $(dir $(C_SOURCES)))
vpath %.c ./Core/Src/
#vpath %.c ./Src/
vpath %.c $(LPC24_DIR)
vpath %.c $(LPC24_DIR)/drivers/


# list of ASM program objects
# CAUTION: Take care with 'S' and 's' extension.
OBJECTS += $(addprefix $(BUILD_DIR)/,$(notdir $(ASM_SOURCES:.S=.o)))
#vpath %.s $(sort $(dir $(ASM_SOURCES)))

# Objects from c sources:
$(BUILD_DIR)/%.o: %.c Makefile | $(BUILD_DIR) 
	$(CC) -c $(CFLAGS) $< -o $@
#$(CC) -c $(CFLAGS) -Wa,-a,-ad,-alms=$(BUILD_DIR)/$(notdir $(<:.c=.lst)) $< -o $@

# Objects from assembly sources: CAUTION: Make sure 'S' and 's' extension.
$(BUILD_DIR)/%.o: %.S Makefile #| $(BUILD_DIR)
	$(AS) -c $(CFLAGS) $< -o $@

$(BUILD_DIR)/$(TARGET).elf: $(OBJECTS) Makefile
#$(CC) $(OBJECTS) $(LDFLAGS) -o $@
	$(LD) $(OBJECTS) $(LDFLAGS) -o $@
	$(CHECKSUM) $(CHECKSUM_FLAG)  $@
	$(SZ) $@

$(BUILD_DIR)/%.hex: $(BUILD_DIR)/%.elf | $(BUILD_DIR)
	$(HEX) $< $@

$(BUILD_DIR)/%.bin: $(BUILD_DIR)/%.elf | $(BUILD_DIR)
	$(BIN) $< $@	

$(BUILD_DIR):
	mkdir $@		
sflash:
	@echo Make sure the device is in Boot 0 mode \(Press SW2/ISP switch while coming out of reset.\)
	lpcprog -d /dev/ttyUSB0 -c flash $(BIN_FILE)
clean:
	@rm -f $(BUILD_DIR)/$(OBJECTS) $(BUILD_DIR)/$(OBJECTS:.o=.d) $(OBJECTS:.o=.lst) $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).hex $(BUILD_DIR)/$(TARGET).map

# Dependencies
-include $(wildcard $(BUILD_DIR)/*.d)

# *** EOF ***
