TARGET = stm32_jtag

DEBUG = 1
OPT = -O3

BUILD_DIR = build

C_SOURCES =  \
Core/Src/main.c \
Core/Src/syscalls.c \
Core/Src/clock.c \
Core/Src/gpio.c \
Core/Src/usb_device.c \
Core/Src/usbd_cdc.c \
Core/Src/usbd_cdc_if.c \
Core/Src/usbd_conf.c \
Core/Src/usbd_core.c \
Core/Src/usbd_ctlreq.c \
Core/Src/usbd_desc.c \
Core/Src/usbd_ioreq.c \
Core/Src/uart.c \
Core/Src/descriptors.c \
Core/Src/endpoints.c \
Core/Src/sysmem.c \
Core/Src/jtag.c \
Core/Src/system.c \
Core/Src/jtag_front.c \
Core/Src/stm32f4xx_it.c

C_SOURCES += \
Core/Src/hal/stm32f4xx_hal.c \
Core/Src/hal/stm32f4xx_hal_cortex.c \
Core/Src/hal/stm32f4xx_hal_dma.c \
Core/Src/hal/stm32f4xx_hal_dma_ex.c \
Core/Src/hal/stm32f4xx_hal_exti.c \
Core/Src/hal/stm32f4xx_hal_flash.c \
Core/Src/hal/stm32f4xx_hal_flash_ex.c \
Core/Src/hal/stm32f4xx_hal_flash_ramfunc.c \
Core/Src/hal/stm32f4xx_hal_gpio.c \
Core/Src/hal/stm32f4xx_hal_pcd.c \
Core/Src/hal/stm32f4xx_hal_pcd_ex.c \
Core/Src/hal/stm32f4xx_hal_pwr.c \
Core/Src/hal/stm32f4xx_hal_pwr_ex.c \
Core/Src/hal/stm32f4xx_hal_rcc.c \
Core/Src/hal/stm32f4xx_hal_rcc_ex.c \
Core/Src/hal/stm32f4xx_hal_tim.c \
Core/Src/hal/stm32f4xx_hal_tim_ex.c \
Core/Src/hal/stm32f4xx_ll_usb.c 

ASM_SOURCES =  \
startup_stm32f411xe.s

PREFIX = arm-none-eabi-

ifdef GCC_PATH
CC = $(GCC_PATH)/$(PREFIX)gcc
AS = $(GCC_PATH)/$(PREFIX)gcc -x assembler-with-cpp
CP = $(GCC_PATH)/$(PREFIX)objcopy
SZ = $(GCC_PATH)/$(PREFIX)size
else
GDB = $(PREFIX)gdb
CC = $(PREFIX)gcc
AS = $(PREFIX)gcc -x assembler-with-cpp
CP = $(PREFIX)objcopy
SZ = $(PREFIX)size
endif
HEX = $(CP) -O ihex
BIN = $(CP) -O binary -S
 
CPU = -mcpu=cortex-m4
FPU = -mfpu=fpv4-sp-d16
FLOAT-ABI = -mfloat-abi=hard
MCU = $(CPU) -mthumb $(FPU) $(FLOAT-ABI)

AS_DEFS = 
AS_INCLUDES = 

C_DEFS =  \
-DSTM32F411xE

C_INCLUDES =  \
-ICore/Inc/hal \
-ICore/Inc \
-IDrivers/CMSIS/Device/ST/STM32F4xx/Include \
-IDrivers/CMSIS/Include


ASFLAGS = $(MCU) $(AS_DEFS) $(AS_INCLUDES) $(OPT) -Wall -fdata-sections -ffunction-sections

CFLAGS += $(MCU) $(C_DEFS) $(C_INCLUDES) $(OPT) -Wall -ggdb3 -fdata-sections -ffunction-sections

ifeq ($(DEBUG), 1)
CFLAGS += -g -gdwarf-2
endif

CFLAGS += -MMD -MP -MF"$(@:%.o=%.d)"

LDSCRIPT = STM32F411CEUx_FLASH.ld

LIBS = -lc -lm -lnosys 
LIBDIR = 
LDFLAGS = $(MCU) -specs=nano.specs -T$(LDSCRIPT) $(LIBDIR) $(LIBS) -Wl,-Map=$(BUILD_DIR)/$(TARGET).map,--cref -Wl,--gc-sections

all: clean $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).hex $(BUILD_DIR)/$(TARGET).bin

OBJECTS = $(addprefix $(BUILD_DIR)/,$(notdir $(C_SOURCES:.c=.o)))
vpath %.c $(sort $(dir $(C_SOURCES)))
# list of ASM program objects
OBJECTS += $(addprefix $(BUILD_DIR)/,$(notdir $(ASM_SOURCES:.s=.o)))
vpath %.s $(sort $(dir $(ASM_SOURCES)))

$(BUILD_DIR)/%.o: %.c Makefile | $(BUILD_DIR) 
	$(CC) -c $(CFLAGS) -Wa,-a,-ad,-alms=$(BUILD_DIR)/$(notdir $(<:.c=.lst)) $< -o $@

$(BUILD_DIR)/%.o: %.s Makefile | $(BUILD_DIR)
	$(AS) -c $(CFLAGS) $< -o $@

$(BUILD_DIR)/$(TARGET).elf: $(OBJECTS) Makefile
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@
	$(SZ) $@

$(BUILD_DIR)/%.hex: $(BUILD_DIR)/%.elf | $(BUILD_DIR)
	$(HEX) $< $@
	
$(BUILD_DIR)/%.bin: $(BUILD_DIR)/%.elf | $(BUILD_DIR)
	$(BIN) $< $@	
	
$(BUILD_DIR):
	mkdir $@		

load: all
	$(GDB) -nx -q -ex "file $(BUILD_DIR)/$(TARGET).elf" -ex "target remote localhost:3333" -ex "load" -ex "monitor reset halt"

clean:
	-rm -fR $(BUILD_DIR)

-include $(wildcard $(BUILD_DIR)/*.d)