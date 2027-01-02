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
- Freeze, room fault, and cooling or dehumidify coil fault close at once during minimum-on, then start minimum-off. A normal power-off still waits out minimum-on.
- Room-source select: healthy DHT22 as room does not raise P4 when the
  room thermistor is missing; DHT22 fault falls back to a good thermistor;
  both bad, or thermistor source with a missing thermistor, still raise P4
- Fixed Cool/Heat speeds stop when the setpoint is achieved (no Cool valve-closed→min)
- Automatic fan stays on near the setpoint, slows as the room approaches, and settles at the speed that holds the setpoint. Inside 0.5 °F, stored demand keeps adjusting while the room is still away from the setpoint. The satisfied stop waits for the close threshold and 2 minutes of zero demand, stops at once at 1.0 °F past the setpoint, and restarts only on the open threshold
- Override vs freeze; fan-only; why-codes
- **DHT22 decode** (checksum, sign-magnitude temp, bits→bytes)
- **Dew point** (~1 °F of Magnus reference)
- **Dehumidify** valve open/close, dew-point fan gate, DHT fault → valve closed
- **Heating comfort floor** (param 07): fan blocked below floor, runs above, 0 = off
- **Stored Auto demand wind-down**: a morning recovery fills the store; near
  the setpoint the fan stays on and the store falls; a later 0.5 °F dip asks
  for a low speed rather than the leftover maximum, in both Heat and Cool
- **Auto heat climb and hold**: from 70 °F toward 72 °F the fan slows as the
  room nears 72 °F; at 72 °F the fan stays on and stored demand holds. A
  small error inside 0.5 °F keeps adjusting stored demand. Faults still stop
  the fan, and a cooling coil fault still closes the valve
- **Auto valve hold**: in Auto heat and Auto cool, the valve stays open while
  the steady fan speed is above zero, including at the setpoint and a little
  past it. A room fault and a cooling coil fault still close the valve

Scenarios (CSV): cold morning, mild day, setpoint step, stuck valve,
unplugged coil, near freeze, **humid dehumidify**.

## Follow-ups

- Full wax-valve lag room model polish
- Gain scheduling / PID step-test tooling
