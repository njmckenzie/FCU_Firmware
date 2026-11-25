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
   - **Digit 1** (**right**) select low ~1 s (PG0 / CN8 pin 4).
   - **LED group** select low ~1 s (PC6 / CN8 pin 6).
   - **Digit 2** (**left**) select low ~1 s (PC7 / CN8 pin 5).
3. Repeat from the dark pause.

Selects are never left stuck high while a lamp should be on: blank → shift → one select low → blank again.

## Measured map (Light Test.mp4, Nate approved)

Filled into `display_map.h`. Raw walk log:

```
Q0   digit 1: a        LED group: LED1+LED4     digit 2: a
Q1   digit 1: b        LED group: LED2+LED5     digit 2: b
Q2   digit 1: c        LED group: LED3+LED6     digit 2: c
Q3   digit 1: d        LED group: LED7+LED9     digit 2: d
Q4   digit 1: e        LED group: LED7          digit 2: e
Q5   digit 1: f        LED group: LED6          digit 2: f
Q6   digit 1: g        LED group: LED5          digit 2: g
Q7   digit 1: dp       LED group: LED4          digit 2: c (not dp)
```

Segment letters on a digit:

```
  a
f   b
  g
e   c
  d   dp
```

LED1–LED3 and LED7 are blue. LED4–LED6 are white speed lamps. LED9 is red heat.

LED defines use the alone-lit Q (LED4=Q7, LED5=Q6, LED6=Q5, LED7=Q4). Q0–Q3 also co-lit those partners with LED1/2/3/9.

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
