# Host PC harness for firmware/control (no SDCC / no flash).
CC ?= gcc
CFLAGS = -std=c99 -Wall -Wextra -O2 -I../../firmware/control
CTRL = ../../firmware/control/control.c ../../firmware/control/dht22.c
HDRS = ../../firmware/control/control.h ../../firmware/control/dht22.h

.PHONY: all clean run

all: build/harness

build/harness: harness.c $(CTRL) $(HDRS)
	mkdir -p build
	$(CC) $(CFLAGS) -o build/harness harness.c $(CTRL)

run: build/harness
	./build/harness

clean:
	rm -rf build
