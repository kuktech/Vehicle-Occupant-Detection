
# ATmega128 + IH Serial Bootloader
MCU     ?= atmega128
F_CPU   ?= 14745600UL
PORT    ?= COM5

TARGET  := build/main

# firmware/src 및 하위 디렉터리의 C 파일 검색
SRC := $(wildcard firmware/src/*.c) \
       $(wildcard firmware/src/*/*.c) \
       $(wildcard firmware/src/*/*/*.c)

# 원본 디렉터리 구조 유지
OBJ := $(patsubst firmware/src/%.c,build/%.o,$(SRC))

# 컴파일 옵션
CFLAGS := -mmcu=$(MCU) -DF_CPU=$(F_CPU) -std=gnu11 -Os -Wall -Wextra \
          -ffunction-sections -fdata-sections \
          -Ifirmware/include \
          -Ifirmware/src \
          -MMD -MP

LDFLAGS := -mmcu=$(MCU) -Wl,--gc-sections

# 기본 빌드
all: $(TARGET).hex size

# 빌드 디렉터리 생성
build:
	mkdir -p build

# C 소스 파일 컴파일
build/%.o: firmware/src/%.c | build
	mkdir -p $(dir $@)
	avr-gcc $(CFLAGS) -c $< -o $@

DEP := $(OBJ:.o=.d)

# ELF 링크
$(TARGET).elf: $(OBJ) | build
	avr-gcc $(LDFLAGS) $^ -o $@

# HEX 생성
$(TARGET).hex: $(TARGET).elf
	avr-objcopy -O ihex -j .text -j .data $< $@

# 메모리 사용량
size: $(TARGET).elf
	avr-size -A $<

# 부트로더 업로드
flash: $(TARGET).hex
	python tools/ih_boot.py -p $(PORT) $<

# 빌드 결과 삭제
clean:
	rm -rf build

.PHONY: all size flash clean

-include $(DEP)
