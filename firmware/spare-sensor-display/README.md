# Spare-board sensor → display (build step 2)

Reads the room and coil NTC thermistors and shows temperature on the
two-digit display. Uses the measured Light Test segment map and the
**proven static-0xFF display drive** (Nate confirmed full 8.8. both digits).

**Spare board only.** Leave the fan-coil unit board alone. No unlock.

## Power / ST-LINK (required)

1. Korad **12.0 V** on **EC6 +** (UTC7805 input). Korad negative on **PROG1 GND**. Current limit ~0.3 A.
2. ST-LINK: **SWIM / GND / RST only**. **PROG1 +5 V DISCONNECTED** (do not feed 5 V from the ST-LINK while Korad is on).
3. After any flash: **verify**, then `stm8flash … -R` so SWIM does not leave the MCU halted.

## Display drive (do not swap back to TIM4 mux)

Continuous refresh of glyphs the same way that keeps 0xFF solid:

1. `selects_off` (PG0 / PC6 / PC7 HIGH)
2. `shift_msb_first` with PE1 true open-drain settle (`SHIFT_PHASE_MS` = 5)
3. Assert **one** select LOW and HOLD (`SLOT_HOLD_MS`)
4. Cycle digit 1 → LED group → digit 2

TIM4 stays off. Fast mux that went all-dark is not used.

## What the program does

1. Safe-off: valve, fan PWM, unused relays held off. PB7 blinks at startup / during refresh.
2. ADC1 averages **16** samples on **PB2 / AIN2** (room, TEMP1 pins 3–4) and **PB3 / AIN3** (coil, TEMP1 pins 1–2).
3. Converts counts → tenths °F with the manual resistance chart (`therm_table.h`). Pull-ups: room **5.1 kΩ**, coil **4.7 kΩ**.
4. Shows **rounded whole °F** (0–99). Alternates **room** (LED1 blue) and **coil** (LED9 red) every ~3 s. **Fan** button toggles immediately.
5. Open/short (outside chart): **P4** room, **P5** coil.
6. Segment map: Q0=a … Q7=dp on digit 1; digit-2 Q7 is segment **c**, not dp.

## Easy `#define`s (unmeasured / tweakable)

In `main.c`:

| Define | Meaning |
|--------|---------|
| `ROOM_PULLUP_KOHM_X10` / `COIL_PULLUP_KOHM_X10` | Divider pull-ups (must match `therm_table.h`) |
| `ADC_AVG_SAMPLES` | Samples per reading (default 16) |
| `VIEW_HOLD_MS` | Auto-swap interval |
| `SHIFT_PHASE_MS` | PE1 OD settle per clock phase (proven 5 ms) |
| `SLOT_HOLD_MS` | Select hold after each shift |
| `ADC_CH_ROOM` / `ADC_CH_COIL` | ADC channels |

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

1. Sensors unplugged → expect **P4** / **P5** as the view alternates (LED1 room, LED9 coil).
2. Plug room thermistor on **TEMP1 pins 3–4** → room view tracks ambient; warm the probe by hand and watch it rise.
3. Plug coil on **TEMP1 pins 1–2** → coil view moves independently.
4. Fan button forces an immediate view swap.
5. Spot-check against a reference thermometer when convenient.
