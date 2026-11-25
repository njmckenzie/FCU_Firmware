# Spare-board segment finder

Button-stepped walk of one 74HC164 output in one mux slot at a time.
Use it to confirm or re-check the segment/LED map by eye.

Use the **spare board** only. Leave the fan-coil board alone.

## Power / ST-LINK (required)

1. Korad **12.0 V** on **EC6 +** (UTC7805 input). Korad negative on **PROG1 GND**. Current limit ~0.3 A.
2. ST-LINK: **SWIM / GND / RST only**. **PROG1 +5 V DISCONNECTED** (do not feed 5 V from the ST-LINK while Korad is on).
3. After any flash: **verify**, then `stm8flash … -R` so SWIM does not leave the MCU halted.

Building this folder does not write the chip. Flash only with Nate’s OK on which board is connected.

## Mode — what it does

Lights **exactly one** '164 output in **one** select slot. 24 steps, wrapping at both ends:

| Steps | Mux slot | Outputs |
|---|---|---|
| 0–7 | Digit 1 (PG0 / CN8 pin 4) | Q0 → Q7 |
| 8–15 | LED group (PC6 / CN8 pin 6) | Q0 → Q7 |
| 16–23 | Digit 2 (PC7 / CN8 pin 5) | Q0 → Q7 |

Drive path (proven solid-0xFF / sensor-display path — **no TIM4**):

1. All selects high (blank).
2. Shift the pattern with PE1 true open-drain + settle.
3. Assert the step’s select low and **hold** it.
4. Re-assert that select every **2 ms** (`SLOT_HOLD_MS`) so the lamp stays solid at OEM slot cadence (not a 1 s auto-walk blink).

## Buttons

| Button | Pin | Action |
|---|---|---|
| **Up** | PC2 / SW1 | Next step (wraps 23 → 0) |
| **Down** | PC3 / SW2 | Previous step (wraps 0 → 23) |
| **M** | PC5 / SW3 | Toggle polarity: active-high (`1<<Q`) ↔ active-low (`~(1<<Q)`) |

Debounce is ~20 ms on press edges. Power and Fan are unused.

## Beeps (PE6)

Buzzer polarity is not confirmed on the board; firmware drives **PE6 high = on**. If the beeps are silent, try the opposite later.

| Sound | Meaning |
|---|---|
| **Long beep** | Mux slot just changed (digit1 ↔ LEDs ↔ digit2), including power-up on Digit 1 |
| **N short beeps** | Output index + 1 — Q0 → 1 beep … Q7 → 8 beeps |

Polarity toggle re-announces with the short Q-count beeps only (no long beep).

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
