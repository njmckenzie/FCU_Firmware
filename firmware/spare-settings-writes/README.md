# Spare-board settings + Modbus writes (build step 4)

Extends the proven Modbus RTU path (RX IRQ, HSE 9600, DE PD4) with:

- **AT24C32** bit-bang I2C on **PB5 SCL / PB6 SDA** (addr 0x50)
- Settings block (magic/version/checksum) load on boot; save on change
- **FC 06 / 16** holding writes (plus FC 03/04 reads)
- Panel **settings menu**: hold **M** 10 s
- **Mux during Modbus/EEPROM:** replies run between display frames; while DE or EEPROM bit-bang is busy, `mux_poll()` uses **1 ms** slots and a faster PE1 settle. EEPROM writes are **deferred until after** the Modbus reply (FC06 no longer blocks DE with a full AT24 page write).
- **Persist fix (v2.02):** checksum uses `offsetof(checksum)` only — the old `sizeof-2` included the checksum field via trailing struct padding, so boot always rejected the block and reloaded defaults.

FW version input **46901 = 202**. EEPROM write count **46917**.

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

1. Hold **M** ~10 s → shows param **01**
2. Up/Down = next/prev param (01,02,03,04,07,08,09,10,12,14,21,22)
3. **M** = show value; Up/Down change; **M** keeps it (RAM)
4. **Power** on param list = save to EEPROM + exit
5. **Power** on value = reload EEPROM + exit (discard)
6. 20 s idle = reload + exit

## Build / flash

```
make
make flash   # only with Nate OK
```

Artifact: `build/main.ihx`
