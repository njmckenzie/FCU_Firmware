# Spare-board 0–99 count test

Counts **0 → 99 → 0** on the two 7-segment digits, about **1 second** per value.

Use the **spare board** only.

## What you should see

| Value | LED | Decimal points |
|---|---|---|
| **Even** (0, 2, …) | **LED9 heat** (red) | Digit **1** DP on, digit **2** DP off |
| **Odd** (1, 3, …) | **LED7 cool** (blue) | Digit **2** DP on, digit **1** DP off |

## Map / polarity

Segment and LED Q map from the segment-finder walk (2026-11-25), with Nate’s correction: the Q3 lamp he first called “LED8” is **LED9 heat**. There is no LED8.

| LED | Q | Mask |
|---|---|---|
| LED9 heat | Q3 | `0x08` (`LED9_RED_HEAT`) |
| LED7 cool | Q4 | `0x10` (`LED7_BLUE`) |

Digit masks: `SEG_A=0x04` … `SEG_DP=0x20` (see `display_map.h`).

**Polarity:** glyphs OR “on” bits, then **`SEGMENT_ACTIVE_LOW` inverts** the byte before the '164 shift — same sense as the finder after one M.

Drive: proven blank → PE1 OD settle → one select hold. Mux digit1 → LEDs → digit2. **TIM4 off.**

## Power / ST-LINK

1. Korad **12.0 V** on **EC6 +**, negative on **PROG1 GND**, ~0.3 A limit.
2. ST-LINK: **SWIM / GND / RST only**. **PROG1 +5 V DISCONNECTED**.
3. After flash: verify, then `stm8flash … -R`.

## Build / flash (after Nate OK)

```
make
make flash
```

Artifact: `build/main.ihx`
