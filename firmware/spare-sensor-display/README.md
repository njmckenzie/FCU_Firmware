# Spare-board room + coil sensor display (FF-16)

Shows room and coil temperatures (°F) on the two digits using the
**corrected segment map** and the **count-proven fast mux**.

## Digit positions

| Name | Select | Panel | Role here |
|------|--------|-------|-----------|
| **Digit 2** | PC7 | **Left** | Tens of °F |
| **Digit 1** | PG0 | **Right** | Ones of °F |

## What you should see

- Rounded whole °F, 0–99 (blank leading tens).
- Alternates **room** ↔ **coil** about every **3 s**.
- **Fan** button forces an immediate view switch.
- Room marker: **LED1+2+3** (Q5). Coil marker: **LED9 heat** (Q3).
- Faults: **P4** room, **P5** coil (open/short outside table).

## Drive / map

- Mux from `spare-count-test`: TIM4 **2 ms** holds, short OD settle, continuous POV. **No per-slot TIM4 UG.**
- `SEGMENT_ACTIVE_LOW` invert of glyph “on” bits.
- Map: same as `docs/segment-finder-map.md` / `display_map.h` (Q3 = LED9 heat).

## Sensors

| Sensor | TEMP1 | Pin | ADC |
|--------|-------|-----|-----|
| Room | 3–4 | PB2 | AIN2 |
| Coil | 1–2 | PB3 | AIN3 |

## Power / flash (after Nate OK)

1. Korad **12.0 V** on **EC6 +**, neg on **PROG1 GND**.
2. ST-LINK **SWIM/GND/RST** only; **PROG1 +5 disconnected**.

```
make
make flash
```

Artifact: `build/main.ihx`
