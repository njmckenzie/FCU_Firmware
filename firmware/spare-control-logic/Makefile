# Compile only by default. Flash steps below need Nate's OK on
# which board is on the ST-LINK.
# STM8S105 RAM ends at 0x07FF. The reset stack pointer is 0x07FF.
#
# Release builds use SDCC 4.6.0 #16555. The compiler on PATH may be
# an older package. Prefer the pinned install when it is present.
# A different version stops the build before any object is compiled.
SDCC_PINNED := /opt/sdcc-4.6.0/bin/sdcc
ifeq ($(origin SDCC),undefined)
ifneq ($(wildcard $(SDCC_PINNED)),)
SDCC := $(SDCC_PINNED)
else
SDCC := sdcc
endif
endif
SDCC_VERSION_PIN := 4.6.0 \#16555
STM8FLASH ?= stm8flash
PART ?= stm8s105?6
CFLAGS = -mstm8 --out-fmt-ihx --stack-loc 0x07ff -I../control

.PHONY: all clean flash check-compiler holding-test

all: build/main.ihx

check-compiler:
	@ver="$$($(SDCC) --version | head -n 1)"; \
	echo "$$ver"; \
	case "$$ver" in \
	*"$(SDCC_VERSION_PIN)"*) ;; \
	*) echo "SDCC must be $(SDCC_VERSION_PIN). This compiler is: $$ver" >&2; exit 1 ;; \
	esac

build/main.ihx: main.c ../control/control.c ../control/control.h ../control/dht22.c ../control/dht22.h stm8s105.h display_map.h therm_table.h settings.h gap_blob.c gap_blob.h climate_blob.c climate_blob.h Makefile
	$(MAKE) check-compiler
	mkdir -p build
	$(SDCC) $(CFLAGS) -c ../control/control.c -o build/control.rel
	$(SDCC) $(CFLAGS) -c ../control/dht22.c -o build/dht22.rel
	$(SDCC) $(CFLAGS) -c gap_blob.c -o build/gap_blob.rel
	$(SDCC) $(CFLAGS) -c climate_blob.c -o build/climate_blob.rel
	$(SDCC) $(CFLAGS) -c main.c -o build/main.rel
	$(SDCC) $(CFLAGS) -o build/main.ihx build/main.rel build/control.rel build/dht22.rel build/gap_blob.rel build/climate_blob.rel
	@$(SDCC) --version | head -n 1 > build/compiler-version.txt
	@sha256sum build/main.ihx | tee build/main.ihx.sha256
	@echo "compiler: $$(cat build/compiler-version.txt)"
	@echo "image: $$(cat build/main.ihx.sha256)"

# Exact-image holding check. Pass the IHX that would be released.
# The check plants known settings and reads 28308 through 28314
# one register at a time and in blocks.
holding-test: build/main.ihx
	python3 test_holding_read.py build/main.ihx

# Write flash, optional verify, then MUST reset. A verify alone
# leaves the CPU halted under SWIM; -R starts the new image.
flash: build/main.ihx
	$(STM8FLASH) -c stlinkv2 -p '$(PART)' -w build/main.ihx
	$(STM8FLASH) -c stlinkv2 -p '$(PART)' -v build/main.ihx
	$(STM8FLASH) -c stlinkv2 -p '$(PART)' -R

clean:
	rm -rf build
	rm -f *.asm *.lst *.rel *.sym *.map *.lk *.rst *.cdb *.adb *.ihx
