# Host check of the climate EEPROM image. No SDCC and no flash.
CC ?= gcc
CFLAGS = -std=c99 -Wall -Wextra -O2 -I../../firmware/spare-control-logic
SRC = test.c ../../firmware/spare-control-logic/climate_blob.c
HDRS = ../../firmware/spare-control-logic/climate_blob.h ../../firmware/spare-control-logic/gap_blob.h

.PHONY: all clean run

all: build/test

build/test: $(SRC) $(HDRS)
	mkdir -p build
	$(CC) $(CFLAGS) -o build/test $(SRC)

run: build/test
	./build/test

clean:
	rm -rf build
