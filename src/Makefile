# STM32F030C8T6 (Cortex-M0) 裸机工程 - 强制 -O0
TOOLCHAIN ?= arm-none-eabi-
CC      = $(TOOLCHAIN)gcc
OBJCOPY = $(TOOLCHAIN)objcopy
SIZE    = $(TOOLCHAIN)size

TARGET  = lipo_audio_player_f0
BUILD   = build

CPUFLAGS = -mcpu=cortex-m0 -mthumb
CFLAGS   = $(CPUFLAGS) -O0 -g3 -Wall -Wextra -std=c11 \
           -ffunction-sections -fdata-sections -DSTM32F030C8T6
LDFLAGS  = $(CPUFLAGS) -O0 -Wl,--gc-sections -Wl,-Map=$(BUILD)/$(TARGET).map \
           -T STM32F030C8Tx_FLASH.ld

SRC_C = main.c
SRC_S = startup_stm32f030c8tx.s
OBJ   = $(BUILD)/main.o $(BUILD)/startup_stm32f030c8tx.o

.PHONY: all clean size

all: $(BUILD)/$(TARGET).elf $(BUILD)/$(TARGET).bin $(BUILD)/$(TARGET).hex $(BUILD)/$(TARGET)_flymcu.hex size

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/main.o: $(SRC_C) stm32f0_regs.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/startup_stm32f030c8tx.o: $(SRC_S) | $(BUILD)
	$(CC) $(CPUFLAGS) -c $< -o $@

$(BUILD)/$(TARGET).elf: $(OBJ) STM32F030C8Tx_FLASH.ld
	$(CC) $(LDFLAGS) $(OBJ) -o $@

$(BUILD)/$(TARGET).bin: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@

$(BUILD)/$(TARGET).hex: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O ihex $< $@

$(BUILD)/$(TARGET)_flymcu.hex: $(BUILD)/$(TARGET).hex
	@python -c "f=open('$<','r'); ls=[x.strip() for x in f if x.strip()]; f.close(); ls=[x for x in ls if x[7:9]!='05']; open('$@','wb').write(b'\r\n'.join(x.encode('ascii') for x in ls)+b'\r\n')"

size:
	$(SIZE) $(BUILD)/$(TARGET).elf

clean:
	rm -rf $(BUILD)
