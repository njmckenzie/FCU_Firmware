# Build step 2 — room + coil thermistor ADC → display

Implemented in `firmware/spare-sensor-display/`. Flash the **spare** board only (historically approved). No unlock.

## Goal

Read the two NTC thermistors and show temperatures on the two-digit display so the ADC path and the measured segment map can be checked together.

## Hardware (from board guide / checklist)

| Sensor | TEMP1 | STM8 | ADC |
|--------|-------|------|-----|
| Room (AT) | pins 3–4 | PB2 (pin 19) | channel 2 |
| Coil (CT) | pins 1–2 | PB3 (pin 18) | channel 3 |

- Both are 5 kΩ @ 25 °C NTCs (manual resistance chart; β ≈ 3470).
- Divider pull-ups (AGENT_CONTEXT): room **5.1 kΩ**, coil **4.7 kΩ** — `#define`s in `main.c`; tables from `tools/gen_therm_table.py`.
- Display map: `spare-sensor-display/display_map.h` (Light Test measured Q0–Q7). Digit-2 Q7 = segment **c**, not dp.
- Selects: digit 1 = PG0, digit 2 = PC7, LED group = PC6 (active-low).
- Segments via PE1 → 74HC164 (open-drain data, settle before clock).

## Firmware behavior

1. HSI 16 MHz; same flash / verify / `-R` path as spare-display-walk.
2. ADC1 single conversion, channels 2 and 3; average **16** samples each.
3. Averaged counts → tenths °F via chart lookup + linear interpolation. Outside table → fault.
4. **Display drive:** proven static-0xFF path — blank → PE1 settle shift → hold one select — continuous refresh of digit1 / LED / digit2. **No TIM4 mux** (that path went dark).
5. Shows rounded whole °F on two digits. Alternates room (LED1) ↔ coil (LED9) every ~3 s; **Fan** button toggles.
6. Fault codes: **P4** room, **P5** coil. Valve/fan outputs safe-off. No Modbus yet.

## Bench plan

1. Korad 12.0 V on **EC6+**, ST-LINK SWIM/GND/RST only (**PROG1 +5 V disconnected**).
2. From `firmware/spare-sensor-display`: `make && make flash` (write, verify, `-R`).
3. Sensors unplugged: expect **P4** / **P5** as the view alternates.
4. Plug room thermistor (**TEMP1 3–4**): room view tracks ambient; warm by hand and watch it rise.
5. Plug coil (**TEMP1 1–2**): coil view moves independently.
6. Spot-check a few points against a reference thermometer when convenient.

## Done when

- Room and coil ADC readings are stable (averaged) and change when each sensor is warmed.
- Digits use the measured map (digit-2 Q7 = segment c quirk noted) and stay lit via the proven drive.
- Ready for build step 3 (Modbus reads / debug registers).
