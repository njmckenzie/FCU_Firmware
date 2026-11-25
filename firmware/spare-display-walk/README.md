# Spare-board static 0xFF all-on (known-good restore)

Restored from commit `9d0b152` / PR #10 — last known-good **all selects low**
with pattern **0xFF** (both digits + LED group).

**Spare board only.** No unlock.

## Power / ST-LINK

1. Korad **12.0 V** on **EC6 +**. Negative on **PROG1 GND**. Limit ~0.3 A.
2. ST-LINK: **SWIM / GND / RST only**. **PROG1 +5 V DISCONNECTED**.
3. After flash: verify, then `stm8flash … -R`.

## What it does

1. PB7 blinks at startup (MCU alive).
2. Blank selects → slow-shift pattern → **all three selects LOW** for seconds
   (digit1 PG0, LED PC6, digit2 PC7).
3. Patterns cycle: `0xFF` MSB, `0xFF` LSB, `0x00` MSB, `0xA5` MSB, `0xA5` LSB.
4. During `0xFF` hold: both digits solid (all segments) + all LEDs on.

## Flash

```bash
cd firmware/spare-display-walk
make clean && make
make flash
```

## Nate should see

- Korad current jumps during HOLD.
- Both digits and LED group lit on `0xFF` holds (~4 s).
- Dark on `0x00` hold. `0xA5` partial / changes with bit order.
