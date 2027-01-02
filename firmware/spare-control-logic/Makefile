# Compile only by default. Flash steps below need Nate's OK on
# which board is on the ST-LINK.
# STM8S105 RAM ends at 0x07FF. The reset stack pointer is 0x07FF.
SDCC ?= sdcc
STM8FLASH ?= stm8flash
PART ?= stm8s105?6
CFLAGS = -mstm8 --out-fmt-ihx --stack-loc 0x07ff -I../control

.PHONY: all clean flash

all: build/main.ihx

build/main.ihx: main.c ../control/control.c ../control/control.h ../control/dht22.c ../control/dht22.h stm8s105.h display_map.h therm_table.h settings.h gap_blob.c gap_blob.h climate_blob.c climate_blob.h
	mkdir -p build
	$(SDCC) $(CFLAGS) -c ../control/control.c -o build/control.rel
	$(SDCC) $(CFLAGS) -c ../control/dht22.c -o build/dht22.rel
	$(SDCC) $(CFLAGS) -c gap_blob.c -o build/gap_blob.rel
	$(SDCC) $(CFLAGS) -c climate_blob.c -o build/climate_blob.rel
	$(SDCC) $(CFLAGS) -c main.c -o build/main.rel
	$(SDCC) $(CFLAGS) -o build/main.ihx build/main.rel build/control.rel build/dht22.rel build/gap_blob.rel build/climate_blob.rel

# Write flash, optional verify, then MUST reset. A verify alone
# leaves the CPU halted under SWIM; -R starts the new image.
flash: build/main.ihx
	$(STM8FLASH) -c stlinkv2 -p '$(PART)' -w build/main.ihx
	$(STM8FLASH) -c stlinkv2 -p '$(PART)' -v build/main.ihx
	$(STM8FLASH) -c stlinkv2 -p '$(PART)' -R

clean:
	rm -rf build
	rm -f *.asm *.lst *.rel *.sym *.map *.lk *.rst *.cdb *.adb *.ihx
