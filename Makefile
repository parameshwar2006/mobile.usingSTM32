TARGET = STM32_SMART_PLAY_OS
BUILD_DIR = build

# Toolchain paths (auto-uses STM32CubeIDE bundled tools if not on PATH)
GCC_BIN ?= C:/ST/STM32CubeIDE_1.19.0/STM32CubeIDE/plugins/com.st.stm32cube.ide.mcu.externaltools.gnu-tools-for-stm32.13.3.rel1.win32_1.0.0.202411081344/tools/bin

CC = "$(GCC_BIN)/arm-none-eabi-gcc.exe"
AS = "$(GCC_BIN)/arm-none-eabi-gcc.exe" -x assembler-with-cpp
CP = "$(GCC_BIN)/arm-none-eabi-objcopy.exe"
SZ = "$(GCC_BIN)/arm-none-eabi-size.exe"

CPU = -mcpu=cortex-m4
FPU = -mfpu=fpv4-sp-d16
FLOAT-ABI = -mfloat-abi=hard
MCU = $(CPU) -mthumb $(FPU) $(FLOAT-ABI)

C_DEFS = \
-DUSE_HAL_DRIVER \
-DSTM32F401xE \
-DDEBUG

C_INCLUDES = \
-ICore/Inc \
-IDrivers/STM32F4xx_HAL_Driver/Inc \
-IDrivers/STM32F4xx_HAL_Driver/Inc/Legacy \
-IDrivers/CMSIS/Device/ST/STM32F4xx/Include \
-IDrivers/CMSIS/Include

CFLAGS = $(MCU) $(C_DEFS) $(C_INCLUDES) -O2 -Wall -Wextra -Werror=implicit-function-declaration -fdata-sections -ffunction-sections -g3 -std=gnu11
ASFLAGS = $(MCU) $(C_DEFS) -Wall -fdata-sections -ffunction-sections -g3

LDSCRIPT = STM32F401RETX_FLASH.ld
LIBS = -lc -lm -lnosys
LDFLAGS = $(MCU) -specs=nano.specs -T$(LDSCRIPT) $(LIBS) -Wl,-Map=$(BUILD_DIR)/$(TARGET).map,--cref -Wl,--gc-sections

APP_SRCS = $(wildcard Core/Src/*.c)
HAL_SRCS = $(wildcard Drivers/STM32F4xx_HAL_Driver/Src/*.c)
ASM_SRCS = Startup/startup_stm32f401retx.s

OBJECTS = $(addprefix $(BUILD_DIR)/,$(notdir $(APP_SRCS:.c=.o)))
OBJECTS += $(addprefix $(BUILD_DIR)/,$(notdir $(HAL_SRCS:.c=.o)))
OBJECTS += $(addprefix $(BUILD_DIR)/,$(notdir $(ASM_SRCS:.s=.o)))

vpath %.c Core/Src Drivers/STM32F4xx_HAL_Driver/Src
vpath %.s Startup

all: $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).hex $(BUILD_DIR)/$(TARGET).bin
	$(SZ) $(BUILD_DIR)/$(TARGET).elf

$(BUILD_DIR)/%.o: %.c Makefile | $(BUILD_DIR)
	$(CC) -c $(CFLAGS) -Wa,-a,-ad,-alms=$(BUILD_DIR)/$(notdir $(<:.c=.lst)) $< -o $@

$(BUILD_DIR)/%.o: %.s Makefile | $(BUILD_DIR)
	$(AS) -c $(ASFLAGS) $< -o $@

$(BUILD_DIR)/$(TARGET).elf: $(OBJECTS) Makefile
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@

$(BUILD_DIR)/$(TARGET).hex: $(BUILD_DIR)/$(TARGET).elf | $(BUILD_DIR)
	$(CP) -O ihex $< $@

$(BUILD_DIR)/$(TARGET).bin: $(BUILD_DIR)/$(TARGET).elf | $(BUILD_DIR)
	$(CP) -O binary -S $< $@

$(BUILD_DIR):
	mkdir $(BUILD_DIR)

clean:
	if exist $(BUILD_DIR) rmdir /s /q $(BUILD_DIR)

.PHONY: all clean
