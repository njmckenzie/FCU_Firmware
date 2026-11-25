# Spare-board display walk

Lights one 74HC164 output at a time so you can write the segment/LED map by watching. No continuity meter on the segment wires.

Use the **spare board** only. Leave the fan-coil board alone.

## Power / ST-LINK (required)

1. Korad **12.0 V** on **EC6 +** (UTC7805 input). Korad negative on **PROG1 GND**. Current limit ~0.3 A.
2. ST-LINK: **SWIM / GND / RST only**. **PROG1 +5 V DISCONNECTED** (do not feed 5 V from the ST-LINK while Korad is on).
3. After any flash: **verify**, then `stm8flash … -R` so SWIM does not leave the MCU halted.

Building this folder does not write the chip. Flash only with Nate’s OK on which board is connected.

## What the program does

1. Dark pause (~2 s). All selects high (off).
2. For **Q0** through **Q7**:
   - PB7 blinks `(Q+1)` times (optional place-keeper on a scope or LED on pin 14).
   - Shift that single bit (PE1 open-drain with settle; blank first).
   - **Digit 1** select low ~1 s (PG0 / CN8 pin 4).
   - **LED group** select low ~1 s (PC6 / CN8 pin 6).
   - **Digit 2** select low ~1 s (PC7 / CN8 pin 5).
3. Repeat from the dark pause.

Selects are never left stuck high while a lamp should be on: blank → shift → one select low → blank again.

## How to log Q0–Q7

Watch the display. Fill this table once through a full cycle (after the long dark):

```
Q0   digit 1:          LED group:          digit 2:
Q1   digit 1:          LED group:          digit 2:
Q2   digit 1:          LED group:          digit 2:
Q3   digit 1:          LED group:          digit 2:
Q4   digit 1:          LED group:          digit 2:
Q5   digit 1:          LED group:          digit 2:
Q6   digit 1:          LED group:          digit 2:
Q7   digit 1:          LED group:          digit 2:
```

On a digit, write the segment letter (`a`–`g`), `dp`, or `nothing`.

On the LED group, write the number printed on the display board: LED1, LED2, LED3, LED4, LED5, LED6, LED7, or LED9 — or `nothing`.

Segment letters on a digit:

```
  a
f   b
  g
e   c
  d   dp
```

Then put the Q numbers into the defines in `display_map.h`. Leave anything unseen as `0xFF`.

LED1–LED3 and LED7 are blue. LED4–LED6 are white speed lamps. LED9 is red heat.

## Flash (spare board, after OK)

From this folder:

```
make
make flash
```

`make flash` runs write, verify, then `-R`.

Manual equivalent:

```
stm8flash -c stlinkv2 -p 'stm8s105?6' -w build/main.ihx
stm8flash -c stlinkv2 -p 'stm8s105?6' -v build/main.ihx
stm8flash -c stlinkv2 -p 'stm8s105?6' -R
```

## Build only

`make` compiles. It does not touch the chip.

`SLOT_DWELL_MS` and `CYCLE_GAP_MS` are in `display_map.h` (default 1000 / 2000).
