# PC control harness (build steps 6–7)

Runs the same `firmware/control` + `dht22` decision/decode code on a host PC
**before** flashing the spare board. No STM8, no ST-LINK, no Korad needed.

## Build / run

```
cd tools/control-harness
make run
```

Exit code 0 = all unit tests passed. CSVs land in `build/scenarios/`.

## What it checks

Unit tests (fast):

- Cooling / heating valve thresholds, min on/off, freeze guard, coil fault
- Room-source select: healthy DHT22 as room does not raise P4 when the
  room thermistor is missing; DHT22 fault falls back to a good thermistor;
  both bad, or thermistor source with a missing thermistor, still raise P4
- Cool/Heat fan stops when SP achieved (no Cool valve-closed→min); fixed speeds follow SP demand
- Override vs freeze; fan-only; why-codes
- **DHT22 decode** (checksum, sign-magnitude temp, bits→bytes)
- **Dew point** (~1 °F of Magnus reference)
- **Dehumidify** valve open/close, dew-point fan gate, DHT fault → valve closed
- **Heating comfort floor** (param 07): fan blocked below floor, runs above, 0 = off
- **Stored Auto demand wind-down**: a morning recovery fills the store; at
  the setpoint the fan stops and the store falls; a later 0.5 °F dip asks
  for a low speed rather than the leftover maximum, in both Heat and Cool

Scenarios (CSV): cold morning, mild day, setpoint step, stuck valve,
unplugged coil, near freeze, **humid dehumidify**.

## Follow-ups

- Full wax-valve lag room model polish
- Gain scheduling / PID step-test tooling
