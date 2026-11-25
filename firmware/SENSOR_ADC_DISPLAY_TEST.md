# Build step 2 — room + coil thermistor ADC → display

Scaffolding only. No flash until Nate says the spare board is connected.

## Goal

Read the two NTC thermistors and show temperatures on the two-digit display so the ADC path and the measured segment map can be checked together.

## Hardware (from board guide / checklist)

| Sensor | TEMP1 | STM8 | ADC |
|--------|-------|------|-----|
| Room (AT) | pins 3–4 | PB2 (pin 19) | channel 2 |
| Coil (CT) | pins 1–2 | PB3 (pin 18) | channel 3 |

- Both are 5 kΩ @ 25 °C NTCs (manual resistance chart; β ≈ 3470).
- Divider: ~5.1 kΩ pull-up to VDDA, 33 kΩ series into the ADC.
- Display map: use `spare-display-walk/display_map.h` (Light Test measured Q0–Q7).
- Selects: **Digit 1 = PG0 = right**, **Digit 2 = PC7 = left**, LED group = PC6 (active-low).
- Segments via PE1/PE2 → 74HC164 (open-drain data, settle before clock).

## Firmware sketch (next PR, not this note)

1. HSI (or HSE with timeout) clock; same flash/`-R` reset path as spare-display-walk.
2. Init ADC: single conversion, channels 2 and 3; average 16 samples each.
3. Convert averaged counts → tenths °F with the manual resistance / Thermistor Table lookup (fault outside table → show fault code style later).
4. Multiplex display: show room °F on the two digits by default; hold a button (or alternate every few seconds) to show coil.
5. Keep valve/fan outputs safe-off. No Modbus yet.

## Bench plan (when flashing is allowed)

1. Korad 12.0 V on EC6+, ST-LINK SWIM/GND/RST only (PROG1 +5 V disconnected).
2. Build and flash the sensor+display firmware on the **spare** board only; verify then `stm8flash … -R`.
3. With sensors unplugged: expect open-circuit / fault behavior (original used P4/P5).
4. Plug room thermistor (TEMP1 3–4): display should track room; warm the probe by hand and watch it rise.
5. Plug coil thermistor (TEMP1 1–2): switch view to coil; confirm it moves independently.
6. Spot-check a few points against a reference thermometer (checklist still open on calibration).

## Done when

- Room and coil ADC readings are stable (averaged) and change when each sensor is warmed.
- Digits use the measured map (digit-2 Q7 = segment c quirk noted).
- Ready to move on to build step 3 (control / Modbus debug registers) without re-probing the display wiring.
