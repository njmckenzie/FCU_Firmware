# Compile only by default. Flash needs Nate's OK on which board
# is on the ST-LINK (spare historically approved).
# STM8S105 RAM ends at 0x07FF. Reset SP = 0x07FF.
SDCC ?= sdcc
STM8FLASH ?= stm8flash
PART ?= stm8s105?6
CFLAGS = -mstm8 --out-fmt-ihx --stack-loc 0x07ff

.PHONY: all clean flash table

all: build/main.ihx

build/main.ihx: main.c stm8s105.h display_map.h therm_table.h
	mkdir -p build
	$(SDCC) $(CFLAGS) -o build/main.ihx main.c

table:
	python3 ../../tools/gen_therm_table.py

# Write, verify, then MUST reset. Verify alone leaves CPU halted.
flash: build/main.ihx
	$(STM8FLASH) -c stlinkv2 -p '$(PART)' -w build/main.ihx
	$(STM8FLASH) -c stlinkv2 -p '$(PART)' -v build/main.ihx
	$(STM8FLASH) -c stlinkv2 -p '$(PART)' -R

clean:
	rm -rf build
	rm -f *.asm *.lst *.rel *.sym *.map *.lk *.rst *.cdb *.adb *.ihx
