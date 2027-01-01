# FCU Controller Test Plan

Nov 27, 2026 · @Nate  
Updated Nov 28, 2026 — added Option C RPM / generator-Hz tables from the firmware math, firmware 408 caveats, and pin-level bench setup.  
Updated Nov 29, 2026 — FW 416 matrix expect sync (useful-coil pots for B06–B09, B10 8 s Up/Down, fixed Heat follows SP, Result in column B with Pass/Fail row colors).  
Updated Dec 1, 2026 — campaign status through **FW469**: **B01–B19 Passed**; **B20** DHT deferred; **B21** / **46903** notes; caveats retargeted off FW408-only framing.

## Campaign status (spare board)

| Rows | Status |
| --- | --- |
| **B01–B19** | **Passed** on the matrix (through FW468/FW469; P5 coil display confirmed on FW469) |
| **B20** | **Deferred** — room source = DHT22 with fallback not campaign-closed yet |
| **B21** | Not Pass-marked. Expect text that **46903** is reset cause is **wrong for the spare image**: **46903** currently reports the **HSE/clock flag** (1 = HSE), not power-up/programmer codes. Re-score only after the register is retargeted or the Expected column is rewritten |
| **B22+** / seasons / unit | Still open; see open caveats below |

The campaign rows above were scored through FW469. The current spare tip is FW487. Confirm **46901** on the board you are testing. Modbus temperatures default to tenths of a degree Fahrenheit unless **28420 = 0**.

## How to use the matrix

The [FCU Controller Test Matrix](FCU%20Controller%20Test%20Matrix.xlsx) has 75 tests: 63 on the bench, then 12 in the unit. Each row gives the mode, fan setting, setpoints, room and coil temperatures, what to do, the expected result and which registers or indicators to watch. **Result** is column **B** (next to ID); the sheet freezes ID + Result, and rows turn green on Pass / red on Fail. Fill in Actual and Result (Pass, Fail, Blocked, Not run) as you go.

**Order:** run the bench tests in ID order. The core group (B01–B24) proves basic functions before the seasonal groups rely on them. Then run the unit tests in each season as it arrives.

**All tests use the spec defaults:** heating 68 °F, cooling 78 °F, humidity target 50 %, fan 500–1600 rpm. The Defaults Used tab lists them. Modbus temperatures are tenths of °F (720 = 72.0 °F).

### Bench techniques

- **Room and coil temperatures:** set with the pots. The Pot Settings tab gives the resistance for each temperature used, from the manual's thermistor chart. For tenths of a degree (such as 67.4 °F), adjust the pot while watching 46801 or 46802 rather than the meter.
- **Fan:** the signal generator stands in for the tach, as in the earlier bench work. The tach does not follow the PWM on the bench, so watch the target speed (46815) and PWM duty (46912), not real rpm. Real speeds are checked in the unit (U02). When you want the closed-loop PI to settle, set the generator to **Hz = target rpm ÷ 5** (see Option C tables below).
- **Humidity:** easier to move the humidity target (28329) relative to the actual reading (46811) than to change the air. Breathing on the sensor works for a quick rise.
- **Valve:** watch 46805, the relay click, or the ULN output at **PB4 / package pin 17**.
- **Timers:** several tests involve the 5-minute valve times and the 2-minute fan run time. Watch 46910 count down rather than timing by hand.
- **Why something is blocked:** 46911 bit flags say why the fan is held off (coil not useful, minimum run, above dew point, freeze guard, fault, valve closed).

### Unit techniques

- **First power-up through the dim-bulb tester** (U01) before anything else.
- **Log with ModbusScope** for the day-long tests: 46801 room, 46802 coil, 46805 valve, 46811 humidity, 46814 PID output, 46815 fan target.
- **The PID step test** (U06) uses the bench override (28501–28503) to hold the valve open and step the fan. **28503** (forced fan rpm) is still accepted but ignored on the spare image — see open caveats below.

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

## Spec gaps — scoring decisions (current image)

These were the old SPEC GAP / CONFLICT notes. Scoring calls below match the live spare image through FW469.

1. **Cooling fan after the valve closes (S03).**  
   Fixed Cool/Heat/Auto climate fan speeds follow **SP demand**. When the setpoint is achieved, a fixed-speed target is **0**. From FW487, Automatic fan stays on near the setpoint and holds a steady speed.   
   **Expect for S03:** fan off while SP satisfied, even if the coil is still useful.

2. **Valve with wrong-temperature water (SA04).**  
   Valve opens on climate demand; fan stays blocked when the coil is not useful.  
   **Recommend:** do not Fail SA04 for opening the valve.

3. **Auto mode when satisfied (SA03).**  
   Between heat and cool setpoints with no SP demand: valve closed and fan off. Parameter 20 cycling is not implemented.  
   **Expect:** valve closed and fan off.

4. **Fan fault recovery (B09).**  
   E0 clears when tach returns while the fan is still commanded on (no Power press). **B09 Passed.**

5. **Room temperature on two digits (SH05).**  
   Panel shows whole °F, rounded (`(tenths + 5) / 10`). Tenths stay in Modbus **46801**.

---

## Open caveats (still blocked or deferred)

Mark these **Blocked** or leave unset, not Fail, until the feature lands or the Expected text is rewritten:

1. **28503 (forced fan rpm) is ignored.** Modbus accepts the write, but the fan target does not change. Affects **B22** and **U06** as written. Valve force via **28501** / **28502** still works. Freeze guard and sensor faults still win over override.
2. **Gain scheduling (28415)** is in shared control (FW475+): while the valve is open, scale Kp by ref ΔT ÷ (coil − room), clamped **0.5×..2.0×**; **0** = off. Bench row **W14**.
3. **Heating comfort floor (parameter 07 / 28314)** is enforced in shared control: heating fan blocks when coil < floor (0 = off); **46911** bit **64** / Fan Why **14**. Retest **W12** after flash.
4. **B20 (room source = DHT22 with fallback)** is **deferred** — leave unset until Nate runs it with a healthy DHT22 hookup.
5. **B21 / 46903:** do not Pass against “reset cause” Expected values. On the spare image **46903** is the **HSE flag**. Power-up still leaves valve and fan off until control asks for them.
6. **There is no Modbus register that forces a fake room temperature.** Use the room pot on TEMP1 pins 3–4 (or **28328 = 1** for DHT22 as room when that sensor is healthy and B20 is in play).

---

## Option C bench setup (pins and Modbus)

Leave a blank line between items when you take notes.

1. Mains unplugged. Korad **12 V**, about **0.3 A** limit, on **EC6+**. Do not run Korad and ST-LINK **PROG1 +5 V** together.

2. Modbus: slave address **15**, **9600 8N1**. Confirm input register **46901**. The current spare image returns **487**.

3. Tach path: signal generator **3 V** square wave, through **470 Ω–1 kΩ**, into **IC4 pin 1**. Ground to the **CN2 blue-wire / tach-return** side. Start the generator before power-up. Useful range about 5 Hz–1 kHz.

4. Fan PWM out: **PD2 / package pin 39** (active low). Tach in: **PE2 / package pin 34**. Valve drive: **PB4 / package pin 17** → ULN IN3 → **RLY1**.

5. Room pot: **TEMP1 pins 3–4** → **PB2 / pin 19**. Coil pot: **TEMP1 pins 1–2** → **PB3 / pin 18**.

6. Tach math: **12 pulses per revolution**, so **rpm = Hz × 5**, and **Hz = rpm ÷ 5**.

---

## Option C expected fan RPM and generator Hz

These numbers come from `firmware/control/control.c` defaults: **Kp (28401) = 1000** (10.00 % fan per °F), fan min/max **500 / 1600**, map `rpm = 500 + 1100 × pid_percent / 100`.

For predictable printed values, write **0** to **28402** (integral off). If you leave Ti at the default **5** seconds, the integral raises percent quickly while the error stays positive — then trust **46815** and set the generator from that reading.

With Kp = 1000 and Ti off, a **4 °F** error is about **40 % → 940 rpm**. Reaching 1600 with proportional only needs about **10 °F** of error, or leave the integral on so it winds up. Always check **46815** on the wire.

### Heating (setpoint 68 °F), auto fan, coil useful, valve open

| Room °F | Error | PID % | Target rpm | Generator Hz |
| --- | --- | --- | --- | --- |
| 68.0 | 0.0 | 0 | 500 | 100.0 |
| 67.5 | 0.5 | 5 | 555 | 111.0 |
| 67.0 | 1.0 | 10 | 610 | 122.0 |
| 66.0 | 2.0 | 20 | 720 | 144.0 |
| 64.0 | 4.0 | 40 | 940 | 188.0 |
| 63.0 | 5.0 | 50 | 1050 | 210.0 |
| 58.0 | 10.0 | 100 | 1600 | 320.0 |

### Cooling (setpoint 78 °F), auto fan, coil useful, valve open

| Room °F | Error | PID % | Target rpm | Generator Hz |
| --- | --- | --- | --- | --- |
| 78.0 | 0.0 | 0 | 500 | 100.0 |
| 78.5 | 0.5 | 5 | 555 | 111.0 |
| 79.0 | 1.0 | 10 | 610 | 122.0 |
| 80.0 | 2.0 | 20 | 720 | 144.0 |
| 82.0 | 4.0 | 40 | 940 | 188.0 |
| 83.0 | 5.0 | 50 | 1050 | 210.0 |
| 88.0 | 10.0 | 100 | 1600 | 320.0 |

### Cooling with setpoint achieved (valve closed)

A fixed fan speed still targets **0** (FW 416+). Fan why-code **8** = `OFF_SP` (no climate demand). Do not expect Cool min-after-valve-close for a fixed speed. From FW487, Automatic fan stays on near the setpoint and holds a steady speed instead of taking that close-side stop.

### Fixed speeds (matrix B06–B09)

FW 416+: fixed speeds in Cool/Heat only run while SP demand is active. B06–B09 use Cool SP **68** / Heat SP **78** so room ~70 °F has cool demand. That is not enough by itself: with Coil = Room = 70 °F the unit stays **`46921 = 3 OFF_COIL`** and **`46815 = 0`**. Set the coil pot to about **50–60 °F** (ΔT ≥ 10 °F on) and leave OFF_COIL before scoring speeds. Restore Heat **68** / Cool **78** after B09 (or before W01). Fixed Heat (W11) also follows SP: demand → fixed rpm; close side → fan 0.

| Fan (28303) | Target rpm | Generator Hz |
| --- | --- | --- |
| Ultra / min (1) | 500 | 100 |
| Low (2) | 1000 | 200 |
| Medium (3) | 1300 | 260 |
| High (4) | 1600 | 320 |
| Custom (7), e.g. 1150 | value in 28407 | rpm ÷ 5 (1150 → 230 Hz) |

### Main-screen Up/Down setpoint (B10)

FW 415+: on the main screen in **Cool** or **Heat** only (unit ON), edge presses show then adjust the active SP (±1 °F). Idle **~8 s** returns the digits to room temp. Clamps are param **01/02** (default 86 / 46). Cool writes **28310**; Heat writes **28311**. Ignored in Auto / Fan / Dehum / Power off. Modbus writes to those registers update EEPROM but **do not** enter the 8 s SP-show.

### What to watch on each PI step

After the room pot settles (about 10–20 s): **46814** (PID %), **46815** (target rpm), **46804** (measured rpm), **46912** (PWM duty on PD2 / pin 39), **46913** (tach tenths of Hz), **46920** / **46921** (why codes). Pass when the generator is set to target ÷ 5 and **46804 ≈ 46815** with duty settled mid-range.
