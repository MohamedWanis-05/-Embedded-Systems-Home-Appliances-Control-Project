# Build the firmware with arm-none-eabi-gcc, and run the logic unit tests on the PC.
#
#   make          -> build/firmware.elf, .bin, .hex
#   make flash    -> flash with lm4flash (from the lm4tools package)
#   make test     -> compile and run tests/test_logic.c with the host gcc
#   make clean

TARGET  := firmware
BUILD   := build

CC      := arm-none-eabi-gcc
OBJCOPY := arm-none-eabi-objcopy
SIZE    := arm-none-eabi-size
HOSTCC  ?= gcc

SRCS := src/main.c src/clock.c src/systick.c src/uart1.c src/adc_temp.c \
        src/gpio_io.c src/logic.c startup/startup_gcc.c
OBJS := $(patsubst %.c,$(BUILD)/%.o,$(SRCS))

CPUFLAGS := -mcpu=cortex-m4 -mthumb -mfloat-abi=soft
CFLAGS   := $(CPUFLAGS) -std=c99 -Os -g -Wall -Wextra -Wno-override-init \
            -ffunction-sections -fdata-sections -Iinc
LDFLAGS  := $(CPUFLAGS) -T startup/tm4c123gh6pm.ld -nostartfiles \
            -Wl,--gc-sections -Wl,-Map=$(BUILD)/$(TARGET).map --specs=nano.specs

all: $(BUILD)/$(TARGET).bin $(BUILD)/$(TARGET).hex
	$(SIZE) $(BUILD)/$(TARGET).elf

$(BUILD)/%.o: %.c inc/*.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/$(TARGET).elf: $(OBJS)
	$(CC) $(LDFLAGS) $(OBJS) -o $@

$(BUILD)/$(TARGET).bin: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@

$(BUILD)/$(TARGET).hex: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O ihex $< $@

flash: $(BUILD)/$(TARGET).bin
	lm4flash $<

test:
	@mkdir -p $(BUILD)
	$(HOSTCC) -std=c99 -Wall -Wextra -Iinc tests/test_logic.c src/logic.c -o $(BUILD)/test_logic
	./$(BUILD)/test_logic

clean:
	rm -rf $(BUILD)

.PHONY: all flash test clean
