# Build step 2 — room + coil thermistor ADC → display

Firmware: `firmware/spare-sensor-display` (FF-16). Rebuilt on the
corrected segment map (#18) and count-proven TIM4 2 ms mux (#19).
Supersedes closed PRs #15 / #17.

## Goal

Read the two NTC thermistors and show temperatures on the two-digit
display so the ADC path and the measured segment map can be checked
together.

## Hardware

| Sensor | TEMP1 | STM8 | ADC |
|--------|-------|------|-----|
| Room (AT) | pins 3–4 | PB2 (pin 19) | channel 2 |
| Coil (CT) | pins 1–2 | PB3 (pin 18) | channel 3 |

- Both are 5 kΩ @ 25 °C NTCs (manual chart; β ≈ 3470).
- Pull-ups: room 5.1 kΩ, coil 4.7 kΩ to VDDA (see `therm_table.h`).
- **Digit 2 (PC7) = left (tens); Digit 1 (PG0) = right (ones).**
- LED group PC6. Segments via PE1 OD + PD0 clock.

## Behavior

1. HSI 16 MHz; continuous mux digit1 → LED → digit2 (TIM4 2 ms slots).
2. ADC average 16 samples per channel; chart lookup → tenths °F → rounded whole °F.
3. Alternate room ↔ coil ~3 s; Fan button toggles immediately.
4. Room LED marker = LED1+2+3; coil = LED9 heat. Faults P4 / P5.
5. Valve/fan outputs safe-off. No Modbus.

## Bench (when Nate OKs flash)

1. Korad 12.0 V on EC6+, ST-LINK SWIM/GND/RST only (PROG1 +5 disconnected).
2. `cd firmware/spare-sensor-display && make && make flash` (write, verify, `-R`).
3. Sensors unplugged → expect P4/P5 style faults.
4. Plug room (TEMP1 3–4): room view should track; warm by hand.
5. Plug coil (TEMP1 1–2): switch view; confirm independent motion.

## Done when

- Room and coil ADC readings are stable and change when warmed.
- Digits use the post–M segment map with left/right correct.
- Ready for build step 3 without re-probing display wiring.
