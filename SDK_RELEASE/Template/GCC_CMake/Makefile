###############################################################################
# Makefile for MH242x_Template (GNU ARM Embedded Toolchain)
###############################################################################

TARGET    := MH242x_Template
BUILD_DIR := build

SDK_ROOT      := ../..
TEMPLATE_ROOT := ..

# Toolchain
PREFIX  := arm-none-eabi-
CC      := $(PREFIX)gcc
AS      := $(PREFIX)gcc -x assembler-with-cpp
OBJCOPY := $(PREFIX)objcopy
SIZE    := $(PREFIX)size

# MCU flags
MCU := -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard

# Macros
DEFS := \
	-DMH242X_USE_STDPERIPH \
	-DARM_MATH_CM4

# Include paths
INCS := \
	-I$(TEMPLATE_ROOT)/inc \
	-I$(SDK_ROOT)/BSP \
	-I$(SDK_ROOT)/Libraries/CMSIS/Include \
	-I$(SDK_ROOT)/Libraries/Device/MH242x/Include \
	-I$(SDK_ROOT)/Libraries/MH242xLib/inc

# Sources (exclude mh242x_eth.c by default as it requires user mh24xx_eth_conf.h)
FWLIB_SOURCES := $(filter-out %mh242x_eth.c,$(wildcard $(SDK_ROOT)/Libraries/MH242xLib/src/*.c))

C_SOURCES := \
	$(TEMPLATE_ROOT)/src/main.c \
	$(TEMPLATE_ROOT)/src/mh242x_it.c \
	$(SDK_ROOT)/BSP/bsp_delay.c \
	$(SDK_ROOT)/Libraries/Device/MH242x/Source/system_mh242x.c \
	$(FWLIB_SOURCES)

ASM_SOURCES := \
	$(SDK_ROOT)/Libraries/Device/MH242x/Source/startup/gcc/startup_mh242x.s

# Compiler & Linker flags
OPT     ?= -Og -g3
CFLAGS  := $(MCU) $(DEFS) $(INCS) $(OPT) -std=gnu11 -Wall -Wextra -fdata-sections -ffunction-sections -MMD -MP
ASFLAGS := $(MCU) $(OPT) -fdata-sections -ffunction-sections

LDSCRIPT := $(SDK_ROOT)/Libraries/Device/MH242x/Source/startup/gcc/mh242x_flash.ld
LDFLAGS  := $(MCU) -T$(LDSCRIPT) --specs=nano.specs --specs=nosys.specs -u _printf_float \
            -Wl,-Map=$(BUILD_DIR)/$(TARGET).map,--cref -Wl,--gc-sections -Wl,--print-memory-usage
LIBS     := -lc -lm -lnosys

# Object files
OBJECTS := $(addprefix $(BUILD_DIR)/,$(notdir $(C_SOURCES:.c=.o)))
vpath %.c $(sort $(dir $(C_SOURCES)))

OBJECTS += $(addprefix $(BUILD_DIR)/,$(notdir $(ASM_SOURCES:.s=.o)))
vpath %.s $(sort $(dir $(ASM_SOURCES)))

# Rules
.PHONY: all clean

all: $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).hex $(BUILD_DIR)/$(TARGET).bin

ifeq ($(OS),Windows_NT)
  SHELL   := cmd.exe
  MKDIR_P = if not exist "$(BUILD_DIR)" mkdir "$(BUILD_DIR)"
  RM_RF   = if exist "$(BUILD_DIR)" rmdir /S /Q "$(BUILD_DIR)"
else
  MKDIR_P = mkdir -p $(BUILD_DIR)
  RM_RF   = rm -rf $(BUILD_DIR)
endif

$(BUILD_DIR):
	@$(MKDIR_P)

$(BUILD_DIR)/%.o: %.c Makefile | $(BUILD_DIR)
	$(CC) -c $(CFLAGS) $< -o $@

$(BUILD_DIR)/%.o: %.s Makefile | $(BUILD_DIR)
	$(AS) -c $(ASFLAGS) $< -o $@

$(BUILD_DIR)/$(TARGET).elf: $(OBJECTS) Makefile
	$(CC) $(OBJECTS) $(LDFLAGS) $(LIBS) -o $@
	$(SIZE) $@

$(BUILD_DIR)/%.hex: $(BUILD_DIR)/%.elf | $(BUILD_DIR)
	$(OBJCOPY) -O ihex $< $@

$(BUILD_DIR)/%.bin: $(BUILD_DIR)/%.elf | $(BUILD_DIR)
	$(OBJCOPY) -O binary -S $< $@

clean:
	@$(RM_RF)

-include $(wildcard $(BUILD_DIR)/*.d)
