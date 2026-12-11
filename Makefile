# ATmega128 + IH 시리얼 부트로더용 Makefile
MCU     ?= atmega128
# F_CPU는 보드 크리스탈에 맞게 수정할 것
F_CPU   ?= 14745600UL
PORT    ?= COM5

TARGET  := build/main
SRC     := $(wildcard src/*.c)
OBJ     := $(SRC:src/%.c=build/%.o)

CFLAGS  := -mmcu=$(MCU) -DF_CPU=$(F_CPU) -std=gnu11 -Os -Wall -Wextra \
           -ffunction-sections -fdata-sections
LDFLAGS := -mmcu=$(MCU) -Wl,--gc-sections

all: $(TARGET).hex size

build/%.o: src/%.c | build
	avr-gcc $(CFLAGS) -c $< -o $@

$(TARGET).elf: $(OBJ)
	avr-gcc $(LDFLAGS) $^ -o $@

# .eeprom/.fuse 등은 반드시 제외: 원본 부트로더 툴은 04(선형주소) 레코드와 0x1E000 이상 주소를 처리하지 못함
$(TARGET).hex: $(TARGET).elf
	avr-objcopy -O ihex -j .text -j .data $< $@

size: $(TARGET).elf
	avr-size -A $<

flash: $(TARGET).hex
	python tools/ih_boot.py -p $(PORT) $<

build:
	mkdir -p build

clean:
	rm -rf build

.PHONY: all size flash clean
