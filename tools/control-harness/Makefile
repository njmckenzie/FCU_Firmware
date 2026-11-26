# Host PC harness for firmware/control (no SDCC / no flash).
CC ?= gcc
CFLAGS = -std=c99 -Wall -Wextra -O2 -I../../firmware/control
CTRL = ../../firmware/control/control.c

.PHONY: all clean run

all: build/harness

build/harness: harness.c $(CTRL) ../../firmware/control/control.h
	mkdir -p build
	$(CC) $(CFLAGS) -o build/harness harness.c $(CTRL)

run: build/harness
	./build/harness

clean:
	rm -rf build
