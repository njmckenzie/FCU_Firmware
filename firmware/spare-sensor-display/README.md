# Spare-board solid 8+DP (static select hold)

Diagnostic: both digits solid **8** with **DP**, using the proven
static-0xFF display drive (not the fast mux that went all-dark).

**Spare board only.** No unlock.

## Power / ST-LINK (required)

1. Korad **12.0 V** on **EC6 +**. Korad negative on **PROG1 GND**. Limit ~0.3 A.
2. ST-LINK: **SWIM / GND / RST only**. **PROG1 +5 V DISCONNECTED**.
3. After flash: **verify**, then `stm8flash … -R`.

## What the program does

1. Safe-off outputs; HSI 16 MHz.
2. `selects_off` (PG0 / PC6 / PC7 HIGH).
3. Shift **0xFF** MSB-first with PE1 open-drain settle (5 ms/phase).
4. Assert **both digit selects LOW**:
   - **PG0** / CN8 pin 4 = digit 1
   - **PC7** / CN8 pin 5 = digit 2
   - **PC6** / CN8 pin 6 = LED group stays HIGH (off)
5. Hold ~2 s, re-assert selects, repeat. **PB7** blinks at startup and toggles during hold (MCU alive).

Pattern `0xFF` = a–g + dp on the Light Test map (Q0=a … Q7=dp).

## Build and flash

```bash
cd firmware/spare-sensor-display
make clean && make
make flash
```

## Nate should see

1. Both digits lit as full **8** with decimal points.
2. If still all-dark: meter **CN8 pin 4** and **pin 5** — must sit **LOW** during hold; pin 6 HIGH. Korad current should rise above idle.
