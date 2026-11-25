# Spare-board Modbus RTU reads (build step 3)

UART2 Modbus slave on the spare: **FC 03 / 04 reads** of room/coil temps and status. Display still shows room °F (proven mux).

## Link

| Signal | MCU | Notes |
|--------|-----|-------|
| TX | PD5 | UART2 |
| RX | PD6 | via 1 k |
| DE | PD4 | high = transmit |
| A/B | RS-485 jack | USB-RS485 adapter |

9600 8N1, slave address **15**, CRC-16. TX echo ignored. Writes → exception 01 (reads-only step).

**v1.04 fix:** UART RX is interrupt-driven (STM8 has a 1-byte UART buffer; the old poll-during-1 ms-wait path dropped bytes → bad CRC → **silent no-reply**, DE never rose). Clock prefers the **11.0592 MHz HSE** for exact 9600 (HSI fallback if crystal fails). FW version register 46901 = **104**; 46903 = 1 if HSE is running.

## Probe (after Nate OKs flash)

```
# Room temp tenths °F (input 46801)
mbpoll -a 15 -b 9600 -t 3 -r 46801 -c 2 /dev/ttyUSB0

# Coil + room faults (46802, then 46809–46810)
mbpoll -a 15 -b 9600 -t 3 -r 46809 -c 2 /dev/ttyUSB0

# Holding: unit address 28321, on/off 28301
mbpoll -a 15 -b 9600 -t 4 -r 28301 -c 1 /dev/ttyUSB0
mbpoll -a 15 -b 9600 -t 4 -r 28321 -c 1 /dev/ttyUSB0

# Debug: version 46901, ADC raw 46905/46906
mbpoll -a 15 -b 9600 -t 3 -r 46901 -c 1 /dev/ttyUSB0
mbpoll -a 15 -b 9600 -t 3 -r 46905 -c 2 /dev/ttyUSB0
```

`-t 3` = input registers (FC04), `-t 4` = holding (FC03). QModMaster: same regs, FC 03/04.

Faulty sensor = **32767**. Temps are **tenths °F** (720 = 72.0 °F).

## Display

Digit 2 left = tens, Digit 1 right = ones of **room** °F. LED1+2+3 on. P4 if room open.

## Build / flash

```
make
make flash   # only with Nate OK: write, verify, -R
```

Artifact: `build/main.ihx`

Baud uses HSE 11.0592 MHz when the crystal starts (BRR 0x0480 = exact 9600); otherwise HSI BRR 0x0683.
