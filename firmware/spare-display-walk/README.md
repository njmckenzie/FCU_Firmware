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
| 0–7 | **Digit 1 right** (PG0 / CN8 pin 4) | Q0 → Q7 |
| 8–15 | LED group (PC6 / CN8 pin 6) | Q0 → Q7 |
| 16–23 | **Digit 2 left** (PC7 / CN8 pin 5) | Q0 → Q7 |

**Digit positions:** Digit 2 (PC7) = **left**; Digit 1 (PG0) = **right**.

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

**Default polarity:** active-low (`SEGMENT_ACTIVE_LOW`), matching Nate’s working map after one M on the first flash. M still toggles.

## Beeps (PE6)

Buzzer polarity is not confirmed on the board; firmware drives **PE6 high = on**. If the beeps are silent, try the opposite later.

| Sound | Meaning |
|---|---|
| **Long beep** | Mux slot just changed (digit1 ↔ LEDs ↔ digit2), including power-up on Digit 1 |
| **N short beeps** | Output index + 1 — Q0 → 1 beep … Q7 → 8 beeps |

Polarity toggle re-announces with the short Q-count beeps only (no long beep).

## Measured map (segment finder, 2026-11-25)

Nate pressed **M once** (active-low), then walked all 24 steps. Filled into `display_map.h`. Details: `SEGMENT_MAP.md`.

**Digits (both the same):**

```
Q0=g  Q1=f  Q2=a  Q3=b  Q4=d  Q5=dp  Q6=e  Q7=c
```

Bit masks: `SEG_A=0x04` `SEG_B=0x08` `SEG_C=0x80` `SEG_D=0x10` `SEG_E=0x40` `SEG_F=0x02` `SEG_G=0x01` `SEG_DP=0x20`

**LED group:**

```
Q0=LED4  Q1=LED5  Q2=LED6  Q3=LED9(heat)  Q4=LED7
Q5=LED1+LED2+LED3  Q6=(none)  Q7=(none)
```

Q3 is **LED9 heat** (Nate corrected; there is no LED8). LED7 on Q4 is cool.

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
