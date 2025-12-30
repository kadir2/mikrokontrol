# Makefile for PART I (Based on Working i2c_temp)
TARGET = main
HEX_FILE=$(TARGET).hex
ELF_FILE=$(TARGET).elf
BIN_FILE=$(TARGET).bin
LST_FILE=$(TARGET).lst
MAP_FILE=$(TARGET).map

BUILD_DIR = build

# SDK YOLU (Senin yolun)
LIBPATH=/home/kadir/microcontrol/deney5/PART2/Xpresso_SDK/
LPC824DIR=$(LIBPATH)/devices/LPC824/

# --- KAYNAK DOSYALAR ---
C_SOURCES = main.c
C_SOURCES += pin_mux.c
C_SOURCES += xprintf.c
C_SOURCES += system_LPC824.c

# drivers/
C_SOURCES += fsl_common.c
C_SOURCES += fsl_common_arm.c
C_SOURCES += fsl_gpio.c
C_SOURCES += fsl_power.c
C_SOURCES += fsl_clock.c
C_SOURCES += fsl_reset.c
C_SOURCES += fsl_swm.c
C_SOURCES += fsl_syscon.c
C_SOURCES += fsl_adc.c      # Deney 6 için eklendi
C_SOURCES += fsl_sctimer.c  # Deney 6 için eklendi
C_SOURCES += fsl_usart.c

# ASM sources
ASM_SOURCES = startup_LPC824.S

# Tools:
CC = arm-none-eabi-gcc
AS = arm-none-eabi-gcc -x assembler-with-cpp
CP = arm-none-eabi-objcopy
LD = arm-none-eabi-ld
SZ = arm-none-eabi-size

HEX = $(CP) -O ihex
BIN = $(CP) -O binary -S

ASM_DEFINES = -DNDEBUG -D__STARTUP_CLEAR_BSS 
ASM_FLAGS  = $(ASM_DEFINES)
ASM_FLAGS += -mcpu=cortex-m0plus -mthumb -mfloat-abi=soft   
ASM_FLAGS += -Wall
ASM_INCLUDES += -I$(LPC824DIR)/drivers/
ASM_INCLUDES += -I$(LPC824DIR)/
ASM_INCLUDES += -I$(LIBPATH)/CMSIS/Core/Include/

C_DEFINES  = -DNDEBUG
C_DEFINES += -DCPU_LPC824 -DCPU_LPC824M201JHI33
C_DEFINES += -DMCUXPRESSO_SDK

C_INCLUDES  = -I.
C_INCLUDES += -I$(LPC824DIR)/
C_INCLUDES += -I$(LPC824DIR)/drivers/
C_INCLUDES += -I$(LIBPATH)/components/uart/ # i2c_temp'den geldi
C_INCLUDES += -I$(LIBPATH)/CMSIS/Core/Include/

C_FLAGS  = -O3 -Os
C_FLAGS += -mcpu=cortex-m0plus
C_FLAGS += -Wall -mthumb -MMD -MP
C_FLAGS += -fno-common -ffunction-sections -fdata-sections
C_FLAGS += -mapcs
C_FLAGS += -std=gnu99
C_FLAGS += -mfloat-abi=soft
C_FLAGS += -Wall
C_FLAGS += $(C_DEFINES)
C_FLAGS += $(C_INCLUDES) 
C_FLAGS += -Wa,-a,-ad,-alms=$(BUILD_DIR)/$(LST_FILE) 

LDSCRIPT = LPC824_flash.ld
LDFLAGS  = $(C_FLAGS)
LDFLAGS += --specs=nano.specs --specs=nosys.specs
LDFLAGS += -T$(LDSCRIPT)
LDFLAGS += -Wl,-Map=$(BUILD_DIR)/$(MAP_FILE) 

LIBS = -lc -lm -lnosys 

all: $(BUILD_DIR)/$(ELF_FILE) $(BUILD_DIR)/$(HEX_FILE) $(BUILD_DIR)/$(BIN_FILE)

# Objects
OBJECTS = $(addprefix $(BUILD_DIR)/,$(notdir $(C_SOURCES:.c=.o)))
OBJECTS += $(addprefix $(BUILD_DIR)/,$(notdir $(ASM_SOURCES:.S=.o)))

# VPATH
vpath %.c $(LPC824DIR)
vpath %.c $(LPC824DIR)/drivers/
vpath %.c $(LIBPATH)/components/uart/

$(BUILD_DIR)/%.o: %.c Makefile | $(BUILD_DIR) 
	$(CC) -c $(C_FLAGS) $< -o $@

$(BUILD_DIR)/%.o: %.S Makefile | $(BUILD_DIR)
	$(AS) -c $(C_FLAGS) $< -o $@

$(BUILD_DIR)/$(ELF_FILE): $(OBJECTS) Makefile
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@
	$(SZ) $@

$(BUILD_DIR)/%.hex: $(BUILD_DIR)/%.elf | $(BUILD_DIR)
	$(HEX) $< $@

$(BUILD_DIR)/%.bin: $(BUILD_DIR)/%.elf | $(BUILD_DIR)
	$(BIN) $< $@	

$(BUILD_DIR):
	mkdir $@

# YUKLEME KOMUTLARI (i2c_temp ile ayni)
sflash: $(BUILD_DIR)/$(BIN_FILE)
	@echo Make sure the device is in Boot 0 mode
	lpcprog -d /dev/ttyUSB0 -c flash $(BUILD_DIR)/$(BIN_FILE)

21flash: $(BUILD_DIR)/$(HEX_FILE)
	lpc21isp -control -term $(BUILD_DIR)/$(HEX_FILE) /dev/ttyUSB0 115200 12000

clean:
	@rm -f $(OBJECTS) $(OBJECTS:.o=.d) $(OBJECTS:.o=.lst) $(BUILD_DIR)/$(ELF_FILE) $(BUILD_DIR)/$(HEX_FILE) $(BUILD_DIR)/$(LST_FILE) $(BUILD_DIR)/$(MAP_FILE)

-include $(wildcard $(BUILD_DIR)/*.d)