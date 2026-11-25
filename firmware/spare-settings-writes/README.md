# Spare-board settings + Modbus writes (build step 4)

Extends the proven Modbus RTU path (RX IRQ, HSE 9600, DE PD4) with:

- **AT24C32** bit-bang I2C on **PB5 SCL / PB6 SDA** (addr 0x50)
- Settings block (magic/version/checksum) load on boot; save on change
- **FC 06 / 16** holding writes (plus FC 03/04 reads)
- Panel **settings menu**: hold **M** 10 s
- **Mux during Modbus/EEPROM:** replies between frames; busy path uses 1 ms slots + faster PE1; EEPROM save deferred after Modbus TX.
- **Persist fix (v2.03):** board EEPROM is **AT24C02-class** (1-byte word address, **8-byte pages**). Earlier firmware used AT24C32 **2-byte** addressing, so the chip never stored the intended bytes. Settings are a packed **32-byte** blob.

FW **46901 = 205**. Hold-M **10 s** and menu idle **20 s** use free-running TIM4 ms (not a fixed “+6 ms/frame”, which ran ~1.6× slow because of '164 shift overhead). Debug: **46917** writes, **46918** EE error, **46919** load source.

## Modbus

Slave = parameter 14 (default **15**), 9600 8N1.

```
# Read cool setpoint (tenths °F)
mbpoll -a 15 -b 9600 -t 4 -r 28310 -c 1 /dev/ttyUSB0

# Write cool setpoint 72.0 °F (720), FC06
mbpoll -a 15 -b 9600 -t 4:int -r 28310 /dev/ttyUSB0 720

# Change address to 16 (takes effect after reply)
mbpoll -a 15 -b 9600 -t 4:int -r 28321 /dev/ttyUSB0 16

# Version / EEPROM writes
mbpoll -a 15 -b 9600 -t 3 -r 46901 -c 1 /dev/ttyUSB0
mbpoll -a 15 -b 9600 -t 3 -r 46917 -c 1 /dev/ttyUSB0
```

In Modbus Poll: PLC Addresses **off**; PDU address = register number (e.g. 28310).

## Panel menu

1. Hold **M** ~10 s → shows param **01** (**LED4** on)
2. Up/Down = next/prev param (01,02,03,04,07,08,09,10,12,14,21,22)
3. **M** = value page (**LED4+LED5**); Up/Down change; **M** keeps it (RAM) → back to index
4. **Power** on param list = save to EEPROM + exit
5. **Power** on value = reload EEPROM + exit (discard)
6. **20 s idle** on index or value = reload + exit (main screen)

## Build / flash

```
make
make flash   # only with Nate OK
```

Artifact: `build/main.ihx`
