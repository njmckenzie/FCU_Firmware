# FCU Controller Test Plan

Nov 27, 2026 · @Nate

## How to use the matrix

The [FCU Controller Test Matrix](https://claude.ai/artifact/E5zSTzkfMcTshkrfThWY8e) has 75 tests: 63 on the bench, then 12 in the unit. Each row gives the mode, fan setting, setpoints, room and coil temperatures, what to do, the expected result and which registers or indicators to watch. Fill in Actual and Result (Pass, Fail, Blocked, Not run) as you go.

**Order:** run the bench tests in ID order. The core group (B01–B24) proves basic functions before the seasonal groups rely on them. Then run the unit tests in each season as it arrives.

**All tests use the spec defaults:** heating 68 °F, cooling 78 °F, humidity target 50 %, fan 500–1600 rpm. The Defaults Used tab lists them. Modbus temperatures are tenths of °F (720 = 72.0 °F).

### Bench techniques

- **Room and coil temperatures:** set with the pots. The Pot Settings tab gives the resistance for each temperature used, from the manual's thermistor chart. For tenths of a degree (such as 67.4 °F), adjust the pot while watching 46801 or 46802 rather than the meter.
- **Fan:** the signal generator stands in for the tach, as in the earlier bench work. The tach does not follow the PWM on the bench, so watch the target speed (46815) and PWM duty (46912), not real rpm. Real speeds are checked in the unit (U02).
- **Humidity:** easier to move the humidity target (28329) relative to the actual reading (46811) than to change the air. Breathing on the sensor works for a quick rise.
- **Valve:** watch 46805, the relay click, or the ULN output.
- **Timers:** several tests involve the 5-minute valve times and the 2-minute fan run time. Watch 46910 count down rather than timing by hand.
- **Why something is blocked:** 46911 bit flags say why the fan is held off (coil not useful, minimum run, above dew point, freeze guard, fault, valve closed).

### Unit techniques

- **First power-up through the dim-bulb tester** (U01) before anything else.
- **Log with ModbusScope** for the day-long tests: 46801 room, 46802 coil, 46805 valve, 46811 humidity, 46814 PID output, 46815 fan target.
- **The PID step test** (U06) uses the bench override (28501–28503) to hold the valve open and step the fan.

## Seasons and water temperatures

The fan coil's behavior depends on the water the CX34 sends, so the seasons are set by water temperature as much as by room temperature.

**From the CX34 manual:**

- **Setpoints are return temperatures.** The supply is about 10 °F warmer in heating and cooler in cooling (p. 44, 49).
- **Heating:** the standard setting for fan coils is 95 °F return, about 105 °F supply (p. 49).
- **Cooling:** the standard setting is 54 °F return, about 44 °F supply (p. 49).
- **Dynamic outdoor reset:** lowers the heating water on milder days, up to a maximum set by P48 (30–44 °C return) with an offset P49 (p. 47, 57–58). The curve itself comes from Chiltrix's Excel tool.

**How the matrix uses this:**

| Season | Water (coil reading with valve open) | What it tests |
| --- | --- | --- |
| Winter | 100–115 °F | Full heating output, PID, valve timing, gain scheduling |
| Shoulder heating | 85–95 °F (reset lowers it) | Coil-usefulness with cool hot water, thresholds, no short cycling |
| Shoulder auto | Hot or cold, depending on the CX34's mode | Auto mode both ways, wrong-temperature water, fan-only |
| Summer | 44–50 °F | Cooling, freeze guard, valve closing |
| Humid summer | 44–50 °F, high humidity | Dehumidify: humidity target, dew point, temperature floor |

**To refine:** send your P48 and P49 values (or the curve from the Excel tool), and the winter and shoulder coil temperatures in the matrix can be set to your actual curve. The bench tests don't depend on it; the unit tests will simply see whatever the curve delivers.

## Spec gaps to decide before testing

Writing expected results turned up five places where the spec doesn't say what should happen. Each is marked "SPEC GAP" or "SPEC CONFLICT" in the matrix's Notes column.

1. **Cooling fan after the valve closes (S03).** The spec says the fan keeps running at minimum in cooling, but the coil-usefulness rule says it stops once room − coil falls to 5 °F. Which wins? Suggestion: keep it running at minimum for air circulation, since a running fan in cooling does no harm.
2. **Valve with wrong-temperature water (SA04).** In auto mode, if the room needs cooling but the CX34 is still sending hot water, the valve opens on demand and the fan is blocked. Should the valve stay closed instead? The coil only shows the water temperature once the valve has been open a few minutes, so one option is: open, wait, and close again if the coil turns out to be the wrong way.
3. **Auto mode when satisfied (SA03).** With the room between the two setpoints: fan off, fan at minimum, or parameter 20's "1 minute every 15" cycling?
4. **Fan fault recovery (B09).** After E0, does the fan retry by itself once the tach returns (for example, after the grill is closed), or does it need Power or a restart?
5. **Room temperature on two digits (SH05).** What should the display show for 67.4 °F: "67", or something using the decimal point?
