# Spare blank idle

Minimal firmware that keeps the spare-board display dark and the
valve/fan outputs safe-off. Use while preparing video so the segment
walk is not running.

## What it does

1. Puts valve / fan / relay drive pins in the safe-off state.
2. Drives all three display selects HIGH (off).
3. Shifts `0x00` into the 74HC164 so no segment/LED line is high.
4. Spins forever. No mux, no blink, no walk.

## Bench

1. Spare board only (not the unit in the fan coil). Mains unplugged.
2. Korad 12 V on **EC6 +** is OK.
3. ST-LINK on **PROG1**: SWIM / GND / RST only. **+5 V disconnected.**
4. No unlock.

## Build and flash

```bash
cd firmware/spare-blank-idle
make clean && make
make flash
```

`make flash` runs write, verify, then `stm8flash … -R` so SWIM does
not leave the MCU halted.
