# starlight-codi: firmware for the Cosmo Communicator cover display (STM32L4R9AI).
# Build: make           -> build/starlight-codi.bin (load address 0x08080000)

TARGET  := starlight-codi
BUILD   := build
CROSS   ?= arm-none-eabi-
CC      := $(CROSS)gcc
OBJCOPY := $(CROSS)objcopy
SIZE    := $(CROSS)size

HAL     := third_party/stm32l4xx_hal_driver
DEVICE  := third_party/cmsis_device_l4
CORE    := third_party/cmsis_core
LVGL    := third_party/lvgl

CPU     := -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard
DEFS    := -DSTM32L4R9xx -DUSE_HAL_DRIVER -DLV_CONF_INCLUDE_SIMPLE $(EXTRA_DEFS)
INCS    := -Iinc -I$(HAL)/Inc -I$(DEVICE)/Include -I$(CORE)/Include -I$(LVGL)
CFLAGS  := $(CPU) $(DEFS) $(INCS) -O2 -g3 -std=gnu11 -Wall -Wextra \
           -ffunction-sections -fdata-sections -fno-common -MMD -MP
LDFLAGS := $(CPU) -Tld/app.ld -Wl,--gc-sections -Wl,-Map=$(BUILD)/$(TARGET).map \
           -Wl,--print-memory-usage -specs=nano.specs -specs=nosys.specs

HAL_SRCS := stm32l4xx_hal.c stm32l4xx_hal_cortex.c stm32l4xx_hal_rcc.c \
            stm32l4xx_hal_rcc_ex.c stm32l4xx_hal_pwr.c stm32l4xx_hal_pwr_ex.c \
            stm32l4xx_hal_gpio.c stm32l4xx_hal_dma.c stm32l4xx_hal_flash.c \
            stm32l4xx_hal_flash_ex.c stm32l4xx_hal_dsi.c stm32l4xx_hal_ltdc.c \
            stm32l4xx_hal_uart.c stm32l4xx_hal_uart_ex.c \
            stm32l4xx_hal_i2c.c stm32l4xx_hal_i2c_ex.c

SRCS := $(wildcard src/*.c) \
        $(DEVICE)/Source/Templates/system_stm32l4xx.c \
        $(addprefix $(HAL)/Src/,$(HAL_SRCS)) \
        $(shell find $(LVGL)/src -name '*.c')
ASMS := $(DEVICE)/Source/Templates/gcc/startup_stm32l4r9xx.s

OBJS := $(addprefix $(BUILD)/,$(SRCS:.c=.o) $(ASMS:.s=.o))

all: $(BUILD)/$(TARGET).bin

$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: %.s
	@mkdir -p $(dir $@)
	$(CC) $(CPU) -c $< -o $@

$(BUILD)/$(TARGET).elf: $(OBJS) ld/app.ld
	$(CC) $(OBJS) $(LDFLAGS) -o $@
	$(SIZE) $@

$(BUILD)/$(TARGET).bin: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@

clean:
	rm -rf $(BUILD)

.PHONY: all clean
-include $(OBJS:.o=.d)
