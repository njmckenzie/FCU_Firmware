# Segment finder map (copy)

Canonical Project-store note: use the FCU Project `docs/segment-finder-map.md` when that store is available. This file keeps the same map next to the firmware.

**Source:** Nate, 2026-11-25 — M once, then 24-step walk. Working polarity = **active-low**.

## Digit positions

| Name | Select | Panel |
|------|--------|-------|
| **Digit 2** | PC7 / CN8 pin 5 | **Left** (tens) |
| **Digit 1** | PG0 / CN8 pin 4 | **Right** (ones) |

## Digits (both identical Q map)

| Q | Seg | Mask |
|---|-----|------|
| Q0 | g | 0x01 |
| Q1 | f | 0x02 |
| Q2 | a | 0x04 |
| Q3 | b | 0x08 |
| Q4 | d | 0x10 |
| Q5 | dp | 0x20 |
| Q6 | e | 0x40 |
| Q7 | c | 0x80 |

`SEG_A_Q=2` `SEG_B_Q=3` `SEG_C_Q=7` `SEG_D_Q=4` `SEG_E_Q=6` `SEG_F_Q=1` `SEG_G_Q=0` `SEG_DP_Q=5`

## LEDs

| Q | Lit |
|---|-----|
| Q0 | LED4 |
| Q1 | LED5 |
| Q2 | LED6 |
| Q3 | LED9 heat (corrected; was mislabeled LED8) |
| Q4 | LED7 cool |
| Q5 | LED1+LED2+LED3 |
| Q6 | none |
| Q7 | none |
