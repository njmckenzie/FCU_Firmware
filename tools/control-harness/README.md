# PC control harness (build step 6)

Runs the same `firmware/control` valve / fan decision code on a host PC
**before** flashing the spare board. No STM8, no ST-LINK, no Korad needed.

## Build / run

```
cd tools/control-harness
make
./build/harness
```

Exit code 0 = all unit tests passed. CSVs land in `build/scenarios/`.

## What it checks

Unit tests (fast):

- Cooling: valve opens past open threshold (28408), closes past close threshold
- Heating: mirror image
- Min on/off locks (28411 / 28412)
- Freeze guard: coil ≤ 36 °F closes; reopen above 41 °F
- Coil sensor fault in cooling forces valve closed
- **28501 / 28502 override** still respects freeze + faults
- Fan-only mode keeps valve closed

Scenarios (CSV): cold morning, mild day, 3 °F setpoint step, stuck valve,
unplugged coil sensor, coil near freezing.

## Override registers (plain English)

- **28501** — Override enable (0 or 1). When 1, the board uses the forced
  valve command instead of climate auto. It turns itself off after **30 minutes**
  or on restart.
- **28502** — Forced valve state (0 = closed, 1 = open) while 28501 is on.
  Minimum on/off times (28411 / 28412) still apply.
- Freeze guard and sensor faults **still apply** during override (safety wins).

## Follow-ups (not in this harness cut)

- Full wax-valve lag room model polish
- Dehumidify / DHT22 / dew-point fan gate (build step 7)
- Gain scheduling / PID step-test tooling
