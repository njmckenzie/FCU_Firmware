# Compile only. This Makefile does not program the chip.
# STM8S105 RAM ends at 0x07FF. The reset stack pointer is 0x03FF.
SDCC ?= sdcc
CFLAGS = -mstm8 --out-fmt-ihx --stack-loc 0x07ff

.PHONY: all clean

all: build/main.ihx

build/main.ihx: main.c stm8s105.h display_map.h
	mkdir -p build
	$(SDCC) $(CFLAGS) -o build/main.ihx main.c

clean:
	rm -rf build
	rm -f *.asm *.lst *.rel *.sym *.map *.lk *.rst *.cdb *.adb *.ihx
