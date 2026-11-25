# Spare-board 0–99 count test

Counts **0 → 99 → 0**, **1.0 s** wall time per value (TIM4 2 ms slots × 500).

## Digit positions

| Name | Select | Panel |
|------|--------|-------|
| **Digit 2** | PC7 / CN8 pin 5 | **Left** (tens) |
| **Digit 1** | PG0 / CN8 pin 4 | **Right** (ones) |

## What you should see

Both digits and the mode LED appear **lit together** (fast ~6 ms mux / persistence of vision).

| Value | LED | Decimal points |
|---|---|---|
| **Even** | **LED9 heat** | Digit **1** (right) DP on |
| **Odd** | **LED7 cool** | Digit **2** (left) DP on |

## Drive

- Continuous mux: blank → short OD settle shift → select low → **TIM4 2 ms** hold.
- Order: digit1 → LED → digit2. TIM4 UG only at init (no per-slot UG).
- Count advances every 500 slot holds (= 1000 ms). Mux does not pause.
- `SEGMENT_ACTIVE_LOW`: invert glyph before shift.

## Power / flash (spare, after OK)

1. Korad **12.0 V** on **EC6 +**, neg on **PROG1 GND**.
2. ST-LINK **SWIM/GND/RST** only; **PROG1 +5 disconnected**.

```
make
make flash
```
