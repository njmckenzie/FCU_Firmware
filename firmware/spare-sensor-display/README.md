# Spare-board sensor → display (build step 2)

Reads the room and coil NTC thermistors and shows temperature on the
two-digit display. Uses the measured Light Test segment map.

**Spare board only.** Leave the fan-coil unit board alone. No unlock.

## Power / ST-LINK (required)

1. Korad **12.0 V** on **EC6 +** (UTC7805 input). Korad negative on **PROG1 GND**. Current limit ~0.3 A.
2. ST-LINK: **SWIM / GND / RST only**. **PROG1 +5 V DISCONNECTED** (do not feed 5 V from the ST-LINK while Korad is on).
3. After any flash: **verify**, then `stm8flash … -R` so SWIM does not leave the MCU halted.

## What the program does

1. Safe-off: valve, fan PWM, unused relays held off.
2. ADC1 averages **16** samples on **PB2 / AIN2** (room, TEMP1 pins 3–4) and **PB3 / AIN3** (coil, TEMP1 pins 1–2).
3. Converts counts → tenths °F with the manual resistance chart (`therm_table.h`). Pull-ups: room **5.1 kΩ**, coil **4.7 kΩ** (`#define`s — regenerate the table if you change them).
4. Display multiplex (digit 1 → LED group → digit 2) with PE1 open-drain settle, blank-then-select.
5. Shows **rounded whole °F** (0–99). Alternates **room** (LED1 blue) and **coil** (LED9 red) every ~3 s. **Fan** button toggles immediately.
6. Open/short (outside chart): **P4** room, **P5** coil.

**Current flash (`DIAG_SOLID_8=1`):** both digits forced to solid **8** (a–g) **with both DPs on** (Q7 set). Room/coil LED markers still alternate. Set `DIAG_SOLID_8` to `0` in `main.c` to restore normal glyphs after Nate reports any missing segments.

## Easy `#define`s (unmeasured / tweakable)

In `main.c`:

| Define | Meaning |
|--------|---------|
| `ROOM_PULLUP_KOHM_X10` / `COIL_PULLUP_KOHM_X10` | Divider pull-ups (must match `therm_table.h`) |
| `ADC_AVG_SAMPLES` | Samples per reading (default 16) |
| `VIEW_HOLD_MS` | Auto-swap interval |
| `SHIFT_SETTLE_SPINS` | PE1 OD settle before clock edges |
| `ADC_CH_ROOM` / `ADC_CH_COIL` | ADC channels |

Segment Q map: `display_map.h` (Light Test). Digit-2 Q7 is segment **c**, not dp.

## Build and flash

```bash
cd firmware/spare-sensor-display
make clean && make
make flash
```

Regenerate the lookup table after changing pull-ups:

```bash
make table
```

## Bench checks for Nate

1. Sensors unplugged → expect **P4** / **P5** as the view alternates.
2. Plug room thermistor on **TEMP1 pins 3–4** → room view tracks ambient; warm the probe by hand and watch it rise.
3. Plug coil on **TEMP1 pins 1–2** → coil view moves independently.
4. Spot-check against a reference thermometer when convenient.
