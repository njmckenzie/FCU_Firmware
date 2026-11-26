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
- **valve_why / fan_why** codes set for climate open, freeze, override

Scenarios (CSV): cold morning, mild day, 3 °F setpoint step, stuck valve,
unplugged coil sensor, coil near freezing.

## Override + status (plain English)

- **28501** — Override enable (0 or 1). Auto-clears after **30 minutes** or restart.
- **28502** — Forced valve (0/1) while override on. Min on/off still apply.
- **28504** — Verbosity: 0 = compact why-codes (**46920–46923**); 1 = extras (**46924–46929**).
- Freeze guard and sensor faults **still apply** during override (safety wins).
- Full code→label tables: `firmware/spare-control-logic/README.md`.

## Follow-ups (not in this harness cut)

- Full wax-valve lag room model polish
- Dehumidify / DHT22 / dew-point fan gate (build step 7)
- Gain scheduling / PID step-test tooling
