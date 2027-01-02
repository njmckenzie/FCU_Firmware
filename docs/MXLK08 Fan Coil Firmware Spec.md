# MXLK08 Fan Coil Firmware Spec

Nov 23, 2026 · @Nate  
Updated Dec 1, 2026 — align control / IR / Modbus / faults with spare image through **FW469** (see `firmware/spare-control-logic`).  
Updated Dec 17, 2026 — spare image **FW479**. Each digit and the lamp group stay on for about 1 ms, and one scan takes about 4 ms. A settings save keeps that scan running (since FW478). Fan-only mode lights the Cool and Heat lamps at about one quarter brightness, and ultra-low fan speed lights all three speed lamps at about one quarter brightness (since FW477).
Updated Dec 19, 2026 — spare image **FW482**. The inner fan loop averages tach periods, and holdings **28421–28432** tune that loop and its duty seeds. Those values save to EEPROM.
Updated Dec 30, 2026 — spare image **FW483**. While **28328 = 1** and the DHT22 is healthy, a missing room thermistor does not raise **P4**. If the DHT22 fails, control still falls back to a good thermistor. If both room readings are bad, or **28328 = 0** and the thermistor is missing, **P4** still closes the valve and stops the fan.
Updated Dec 31, 2026 — spare image **FW484**. While the room is at or past the active Cool or Heat setpoint, stored Automatic-fan demand winds down over time. The fan still stops at the setpoint.
Updated Dec 31, 2026 — spare image **FW485**. Holdings **28408** and **28409** save to EEPROM. A write stays after a power cycle. The defaults stay 5 and 3 tenths of a degree. Fan start and stop still use those two values the same way.
Updated Dec 31, 2026 — spare image **FW486**. Holdings **28401–28404**, **28410–28419**, and **28508** save to EEPROM. A write stays after a power cycle. The defaults stay the same. After a restart, **28411** and **28412** come back as 300 seconds when they were never changed. Control still uses those holdings the same way.
Updated Jan 1, 2027 — spare image **FW487**. Automatic fan stays on near the active setpoint and settles at the speed that holds that setpoint. The room may swing a little around that setpoint. As the room approaches, the fan slows. While the room is still away from the setpoint, including inside 0.5 °F, stored demand keeps adjusting. A start begins at minimum speed. Fixed speeds still stop on the close side of the setpoint. Faults still stop the fan. A cooling coil fault still closes the valve.
Updated Jan 1, 2027 — spare image **FW488**. Automatic-fan stored demand changes by Kp times the error times the update interval, divided by Ti. The defaults are Kp 2000 and Ti 900 seconds. Td is saved and has no effect. A previous climate image is accepted and migrated. Rolling back to older firmware rejects the new climate image and loads that firmware's climate defaults.

What the replacement firmware for the MXLK08-P10 board must reproduce from the original Chiltrix CXI controller, with planned simplifications. Source: Chiltrix CXI Hydronic Fan Coil manual (2021), checked against bench tests.

## Front panel

Five buttons drive everything: Power, M (mode), Fan, Up and Down. Mode and fan speed can only be changed from the main screen.

| Button | Main screen action |
| --- | --- |
| Power (SW5) | Start or stop the unit; also saves and exits any setting |
| M (SW3) | Step through modes; hold 10 s to enter the settings menu |
| Fan (SW4) | Step through fan speeds |
| Up (SW1) / Down (SW2) | First press shows the setpoint; further presses change it |

| Mode | Indicators | Notes |
| --- | --- | --- |
| Cooling | The Cool lamp stays on at full brightness. | You can change the setpoint. |
| Heating | The Heat lamp stays on at full brightness. | You can change the setpoint. |
| Automatic | The Cool lamp and the Heat lamp take turns. | You cannot change the setpoint from the panel. The spare image uses the Cool and Heat setpoints. |
| Ventilating (fan only) | The Cool lamp and the Heat lamp both glow at about one quarter of full brightness. | The water valve stays closed. You cannot change the setpoint from the panel. |
| Dehumidifying | The Cool lamp is on for about 2 seconds and off for about 1 second. | The fan follows the dehumidify rules later in this spec. You cannot change the setpoint from the panel. |

| Fan speed | Indicator |
| --- | --- |
| High | The High lamp stays on at full brightness. |
| Medium | The Medium lamp stays on at full brightness. |
| Low | The Low lamp stays on at full brightness. |
| Ultra-low | The High, Medium, and Low lamps all glow at about one quarter of full brightness. |
| Automatic | The High, Medium, and Low lamps take turns. |

**Setpoint editing:** settings are saved, and the display returns to the main screen, when M, Fan or Power is pressed or after a timeout with no button presses (the manual's figure says 5 s, its text says 5 minutes).

**Remote-only features** (IR receiver REC1): F.Cool and F.Heat (cool or heat at High fan), timed start-up and shut-down (1–11 h), sleep mode (Low fan after 1 h; setpoint drifts 1 °C/2 °F per hour, up in cooling after 2 h, down in heating after 3 h; off after 7 h), °C/°F toggle, and display on/off.

**Bench-confirmed behavior to keep:** valve on at setpoint − 1 and off at setpoint in heating; off at setpoint and on at setpoint + 1 in cooling; about 30 s delay on each change. Fan speeds: ultra-low 500 rpm (about 100 Hz tach), Low 1000 rpm (199 Hz), Medium 1300 rpm (258 Hz), High 1600 rpm (318 Hz). The motor gives 12 tach pulses per revolution, so rpm = tach Hz × 5.

**Digit positions (spare, confirmed):** Digit 2 (PC7 / CN8 pin 5) = **left**; Digit 1 (PG0 / CN8 pin 4) = **right**.

**Display multiplexing (scope, original firmware):** a 6 ms cycle (about 167 Hz) of three 2 ms slots in the order digit 1 right (CN8 pin 4) → LED group (pin 6) → digit 2 left (pin 5). Each select line is low for its own slot and high for the other two, so low = on (consistent with PNP drivers). All three lines swing about 0–5 V (an earlier 2.84 V reading was a scope channel setting). The '164 is loaded with an 8-pulse clock burst (about 12.5 µs, roughly 1.6 µs per pulse) at each slot change. The '164 has no output latch, so the new firmware should turn all selects off, shift the 8 bits, then turn on the next select, as the original does.

## Settings menu

The menu has two screens — a parameter number and that parameter's value — and M toggles between them.

1. **Enter:** hold M for 10 seconds. The display shows parameter number 01.
   - On units whose serial number begins with "242", it shows "0" instead: press Up until it reads 66 (a password), then press M to reach 01.
2. **Choose a parameter:** Up / Down steps through numbers 01–20.
3. **View the value:** press M.
4. **Change it:** Up / Down.
5. **Save it:** press M. The value is stored and the display returns to the parameter number.
6. **Exit and save:** press Power while a parameter number is shown (the manual says to do this at parameter 20).
7. **Exit without saving:** press Power while a value is shown.
8. **Timeout:** after 20 seconds with no button press, the current setting is kept and the display returns to the main screen.

**Firmware note:** the 2-digit display shows parameter numbers and values directly; temperatures are in °F or °C per parameter 12. Values above 99 cannot be shown, which is why the °F ranges stop at 99 °F.

## Parameter list

Twenty parameters, numbered 01–20, all edited the same way. Values are stored in the board's EEPROM so they survive power loss.

| No. | Parameter | Range | Default | What it does |
| --- | --- | --- | --- | --- |
| 01 | Setpoint upper limit | 60–99 °F | 86 °F | Highest setpoint a user can choose |
| 02 | Setpoint lower limit | 60–99 °F | 46 °F | Lowest setpoint a user can choose (default is outside the stated range) |
| 03 | Cooling target | — | 78 °F | Cooling on at target + 1, off at target |
| 04 | Heating target | — | 68 °F | Heating on at target − 1, off at target |
| 05 | Auto-mode cooling target | — | 78 °F | Original: auto mode cools when room ≥ target + 1. New firmware: removed — auto mode uses 03 |
| 06 | Auto-mode heating target | — | 68 °F | Original: auto mode heats when room ≤ target − 1. New firmware: removed — auto mode uses 04 |
| 07 | Heating fan-start coil temperature | 41–104 °F | 77 °F | In heating, fan stays off until the coil is at least this warm |
| 08 | Cooling hot-coil fan stop | 0 / 1 | 1 | In cooling, fan stops if the coil is warmer than 68 °F |
| 09 | Ultra-low fan speed | 0 / 1 | 1 | Allows an extra-slow fan step in auto fan, based on distance from setpoint |
| 10 | Water valve fitted | 0 / 1 | 0 | Tells the controller whether to drive the valve relay |
| 11 | Floor (radiant) heating | 0 / 1 | 0 | Fan does not run in heating mode |
| 12 | Display units | 0 = °C, 1 = °F | 1 | Display and setting units |
| 13 | Main controller | 0 / 1 | 1 | Whether this unit is the master in a linked group |
| 14 | Address | 0–99 | 15 | Network address — likely the Modbus slave address |
| 15 | Keypad lock | 0 / 1 | 0 | Locks the front buttons |
| 16 | Remote works when locked | 0 / 1 | 1 | Whether the IR remote still works with the keypad locked |
| 17 | Password for lock | 0 / 1 | 0 | Require a password before locking |
| 18 | Password 1 | — | 50 | First password value |
| 19 | Password 2 | — | 50 | Second password value |
| 20 | Auto-mode fan cycling | 0 / 1 | 0 | When satisfied in auto mode, run the fan 1 min every 15 min |
| 21 | Room temperature source (new) | 0 / 1 | 0 | 0 = built-in room thermistor, 1 = external DHT22 on CN6 |

## Manual inconsistencies

The manual mixes two controller versions; the bench tests settle most conflicts, and the rest need a quick check on the unit.

| Issue | Manual says | Bench result / decision |
| --- | --- | --- |
| Two numbering schemes | The 01–20 table differs from the "Description" list below it (there, 01 = cooling target, 03 = valve, 05 = units, 07 = hot-air prevention, 09 = fan-start temperature) | Use the 01–20 table; check a few numbers on the unit (e.g. 12 = units, which you already changed) |
| What switches at the setpoint | Parameters 03/04 say the **fan** turns on and off | On this board the **valve relay** switches at those points (heating: on at setpoint − 1, off at setpoint; cooling: the reverse), about 30 s delay |
| Valve fitted (10) | Default 0 (no valve) | The valve relay switched on the bench, so this unit is likely set to 1; read the value in the menu |
| Heating fan-start (07) | Default 77 °F (25 °C) | Matches the bench: red LED9 blinked (fan held off) with the coil just under 25 °C |
| Cooling hot-coil stop (08) | Table: 68 °F; description: 73 °F | Not tested; pick a value in the new firmware |
| Freeze protection | Not mentioned | None on the bench (coil at −8 °C had no effect); add it in the new firmware |
| Lower limit (02) | Range 60–99 °F, default 46 °F | Contradictory; set a sensible range in the new firmware |
| Setpoint-screen timeout | Figure: 5 s; text: 5 minutes | Pick one (5–10 s is typical) |
| Display resolution | Whole degrees only | New firmware: measure to 0.1 °C; show tenths using the decimal point where useful |
| Panel indicator colours | Cool green, Heat red; High blue, Medium yellow, Low orange | This display board: LED9 red (heat), LED7 blue, LED4–LED6 white; speed LEDs are labelled in the opposite order from first assumed |

## Design decisions

The new firmware keeps the original's panel and menu but measures finer and drops redundant settings.

- **Setpoints:** whole °F, stored as °F. When the display is set to °C (rarely), setpoints are shown rounded to the nearest °C.
- **Temperature measurement:** 0.1-degree resolution internally, so the controller can hold a much tighter band than the original's whole-degree, roughly 2 °F swing.
- **Auto mode:** parameters 05 and 06 are removed. Auto mode uses the cooling and heating setpoints (03 and 04), i.e. whatever was last set in Cool and Heat modes.
- **Dehumidify mode:** kept, as cooling with the fan at ultra-low speed (the original fixed it at Low). Available from the panel, the remote and Modbus (mode 2).
- **Dehumidify valve control:** driven by humidity, from an external temperature and humidity sensor that plugs into the board.
- **Climate fan setpoint gate:** in Cool, Heat, and Auto (effective heat/cool), a **fixed** fan speed runs only while there is setpoint demand (same open/close hysteresis as the valve). When the room has achieved the setpoint, a fixed-speed target is **0**. From **FW487**, Automatic fan stays on near the active setpoint and holds a steady speed, with a small swing around the setpoint. Automatic fan may stop after the room is a full degree past the setpoint. The old Cool “valve closed → keep running at minimum” path is removed for fixed speeds. Fan-only is unchanged. Dehumidify still stops the fan when the valve is closed or humidity/dew gates fail.
- **Control logic:** PID-style continuous fan with an on/off valve (Option C), as implemented in `firmware/control`.
- **Freeze protection (decided):** in cooling and dehumidify, close the valve if the coil drops below 36 °F and reopen it above about 41 °F.
- **External temperature and humidity sensor:** DHT22 (AM2302) on CN6. Data on CN6 pin 2 (through a 2.4k series resistor to STM8 pin 21, PB0; a 10k pull-up to +5 V sits on the connector side, via the IC3 pin 1 node; no filter capacitor), ground on CN6 pin 1, +5 V from the PROG1 header. Readings: humidity and temperature in tenths, at most one reading every 2 s. The firmware times the sensor's pulses with a port-B pin-change interrupt and a free-running timer, so Modbus traffic isn't disturbed.
- **Room temperature source (new parameter 21):** 0 = built-in room thermistor, 1 = external DHT22. If the DHT22 is selected but stops giving valid readings, control falls back to the thermistor and flags the DHT22 fault. While the DHT22 is selected and healthy, a missing room thermistor does not raise **P4**. The room thermistor may be absent only while the DHT22 is healthy. If both room readings fail, raise **P4**, close the valve, and stop the fan.
- **Dehumidify lockout:** dehumidify is only available while the DHT22 is giving valid readings. Otherwise the M button skips it, the remote's request is ignored, and a Modbus write of mode 2 returns exception 03. If the sensor drops out during dehumidify, the unit switches to cooling and flags the fault.

**Still to decide:**

- [x] Internal unit: decided — tenths of °F. Conversions happen only where data enters or leaves (DHT22, Modbus, °C display).
- [x] Control logic: PID-style control of the on/off valve, and how humidity drives dehumidify.
- [x] Parameter numbering after removals: keep the original numbers with 05/06 left unused (matches the manual and any Modbus map), or renumber.
- [x] External sensor: DHT22 on CN6 chosen. +5 V from the PROG1 header (CN6 has only ground and signal). CN6 checked: no capacitor; the 10k pull-up and 2.4k series resistor work for the DHT22.

## Control logic

**Chosen approach:** the PID drives the fan speed smoothly; the valve only switches on and off. The valve is a slow wax actuator (several minutes to open or close), so it is switched rarely and the fan does the fine control.

### Valve

- **Opens** when the room is past the setpoint by the open threshold (starting point 0.5 °F): below it in heating, above it in cooling.
- **Closes** when the fan has sat at minimum speed for the close delay (starting point 5 min) and the room is still past the setpoint the other way by the close threshold (starting point 0.3 °F).
- **Minimum on and off times** (starting point 5 min each), to match the wax actuator and stop short cycling.
- **Freeze guard**: in cooling and dehumidify, close below 36 °F coil and allow reopening above 41 °F.

### Fan

- **Continuous speed**, any rpm between a minimum and a maximum (starting points 500 and 1600 rpm), held by the existing tach loop. Not limited to the four original steps.
- **Auto fan = PID mode:** the PID runs about every 10 s on the 0.1-degree room reading; its 0–100 % output maps linearly to fan rpm between the minimum and maximum. The integral term has anti-windup and is held while the valve is closed and the room still needs heating or cooling. As the room approaches the setpoint, leftover stored demand winds down so the fan slows. Near the setpoint the fan stays on and settles at the speed that holds the setpoint. While the room is still away from the setpoint, including inside 0.5 °F, stored demand keeps adjusting. At the setpoint, stored demand holds. A start begins at minimum speed.
- **Fixed speeds:** the Fan button still steps through ultra-low, low, medium, high and auto. Over Modbus, any custom rpm can be set. A fixed speed uses the simple on/off valve rule.
- **Fan start (coil usefulness):** replaced by a coil-usefulness rule for heating and cooling. The fan may run only when the coil is useful: in heating, coil − room ≥ the on difference (starting point 10 °F); in cooling, room − coil ≥ the on difference. It stops when the difference falls to the off difference (starting point 5 °F), with a minimum run time (starting point 2 min) so it doesn't flicker on and off as the slow valve opens or as the running fan cools the coil. It starts at minimum speed. The PID's integral is held while the fan is blocked.
- **Setpoint gate (climate modes):** when Cool/Heat/Auto SP demand is satisfied, a **fixed** fan target is **0** (not “Cool keeps min rpm with valve closed”). Automatic fan holds near the setpoint instead of stopping at that close edge. Dehumidify: fan stops unless valve open, RH above target, and dew gate OK. Heating also still respects coil usefulness (fan stops once the coil is no longer useful). Faults still stop the fan.
- **Maximum speed:** the original lists a "top" speed (46803 = 5) above high. Whether the motor can safely go above 1600 rpm is still to be tested.
- **Weather-compensated supply water:** the heat pump lowers the water temperature in mild weather, so each % of fan delivers less heat. Optional gain scheduling: while the valve is open, scale Kp by (reference ΔT) ÷ (coil temperature − room temperature), clamped to 0.5×–2×. The coil sensor stands in for supply water temperature, so no outdoor sensor is needed.
- **Parameter 07 vs. low water temperature:** with the coil-usefulness rule, parameter 07 becomes an optional absolute comfort floor for heating (0 = off). If used, it must sit below the lowest supply temperature on the heat pump's curve, or the fan never starts in mild weather.

### Dehumidify

- Valve opens when humidity is above the humidity target (new parameter 22, starting point 50 %) plus a band (starting point 3 %), and closes below target minus the band.
- Fan at minimum speed only while the valve is open, humidity is above target, and the coil is below the room's dew point by the dew-point margin (starting point 2 °F, with 1 °F of hysteresis); off otherwise, so a coil too warm to condense never re-evaporates water into the room. Dew point is calculated from the DHT22's temperature and humidity.
- Valve also closes if the room falls below the dehumidify temperature floor, so it can't overcool.
- Only available while the DHT22 gives valid readings.

### Where settings live

- **Front panel (2 digits):** only the simple ones — the original parameters plus 21 (room temperature source) and 22 (humidity target).
- **Modbus only:** PID tuning and the timing values in the table below. They can be changed live from home automation without reflashing, and are saved to EEPROM.

### New Modbus registers (proposed)

| Address | Content | Units | Starting point |
| --- | --- | --- | --- |
| 28329 | Humidity target (parameter 22) | % RH | 50 |
| 28401 | PID proportional gain (Kp) | × 0.01 | **2000** (20.00 %/°F) |
| 28402 | PID integral time | seconds | **900** |
| 28403 | PID derivative time | seconds | 0. Saved and readable. It has no effect. |
| 28404 | PID update interval | seconds | 10 |
| 28405 | Fan minimum speed | rpm | 500 |
| 28406 | Fan maximum speed | rpm | 1600 |
| 28407 | Custom fixed fan speed | rpm | — |
| 28408 | Valve open threshold | tenths of °F | 5 |
| 28409 | Valve close threshold | tenths of °F | 3 |
| 28410 | Valve close delay at minimum fan | seconds | 300 |
| 28411 | Valve minimum on time | seconds | 300; write max 3600; oversized saved values clamp to 3600 |
| 28412 | Valve minimum off time | seconds | 300; write max 3600; oversized saved values clamp to 3600 |
| 28413 | Humidity band | % RH | 3 |
| 28414 | Dehumidify temperature floor | whole °F | 68 |
| 46814 | PID output | % | read only |
| 46815 | Fan target speed | rpm | read only |
| 28415 | Gain scheduling reference ΔT (0 = off) | whole °F | **0**; while valve open, scale Kp by ref ÷ (coil − room), clamp 0.5×–2.0× |
| 28416 | Coil-useful on difference (heating and cooling) | whole °F | 10 |
| 28417 | Coil-useful off difference | whole °F | 5 |
| 28418 | Dew-point margin (dehumidify) | tenths of °F | 20 |
| 28419 | Fan minimum run time | seconds | 120 |
| 46816 | Room dew point | TEMP1 | read only |
| 28420 | Modbus temperature units (0 = tenths of °C as original, 1 = tenths of °F) | — | 1 |
| 28421 | Inner fan Kp × 100 | tenth-% duty per rpm | 100 (1.00) |
| 28422 | Inner fan Ki divisor (0 = integral off) | — | 64 |
| 28423 | Inner fan deadband | rpm | 25 |
| 28424 | Inner fan loop period | ms | 100 |
| 28425 | Inner fan duty floor | tenths of % | 100 |
| 28426 | Tach periods averaged | count | 8 |
| 28427 | Inner fan duty slew (0 = unlimited) | tenths of % per loop | 0 |
| 28428 | Restore inner-fan defaults | write 1 | read returns 0 |
| 28429 | Duty seed at 500 rpm | tenths of % | 256 |
| 28430 | Duty seed at 1000 rpm | tenths of % | 378 |
| 28431 | Duty seed at 1300 rpm | tenths of % | 448 |
| 28432 | Duty seed at 1600 rpm | tenths of % | 543 |

Writing 7 to register 28303 (fan speed) selects the custom fixed speed in 28407. Settings 28401–28432 are Modbus-only. Auto targets between the four seed points use a straight line between the neighboring seeds.

## Firmware structure

One program on the STM8S105S6 (32 KB flash, 2 KB RAM), written in C and built with SDCC. All math is whole numbers (temperatures in tenths of °F), with no floating point.

### Timing

- **Clock:** the board's 11.0592 MHz crystal. It divides exactly into 9600 baud, which is why it was chosen.
- **1 ms tick** from timer TIM4. A simple main loop runs each piece on its own schedule:

| Every | Job |
| --- | --- |
| 1 ms | Button sampling, buzzer timing |
| 2 ms | Display: next slot (digit 1 → LED group → digit 2) |
| 100 ms | Read the thermistors (averaged), fan speed loop |
| 1 s | Valve timers, fan-usefulness check, faults, Modbus value refresh |
| 2 s | DHT22 reading |
| 10 s | PID (interval set by register 28404) |
| On demand | Modbus reply when a complete message has arrived |

- **Watchdog:** the independent watchdog resets the chip if the program ever hangs. After a reset, outputs start off (valve closed, fan off).

### Modules

| Module | Pins (STM8 pin) | How it works |
| --- | --- | --- |
| Display | PE1 data (35), PD0 clock (37), PG0 digit 1 **right** (32), PC7 digit 2 **left** (31), PC6 LED group (30) | Every 2 ms: all selects high (off), shift 8 bits into the '164, pull the next select low (on) |
| Buttons | PE5 Power (23), PC1 Fan (24), PC2 Up (25), PC3 Down (26), PC5 M (27) | Active low. Debounced (same reading 3 times, 10 ms apart); detects short press and 10 s hold |
| Buzzer | PE6 (22) | Short beeps on key presses and faults |
| Thermistors | PB2 room (19), PB3 coil (18) | 10-bit ADC, 16 readings averaged, converted to tenths of °F through a lookup table built from the manual's resistance chart. Faults outside the table range |
| DHT22 | PB0 via CN6 (21) | Start pulse, then each bit timed with a port-B pin interrupt and a free-running timer. Checksum checked; 3 bad readings in a row = sensor fault |
| Fan | PD2 PWM out (39), PE2 tach in (34) | PWM from TIM3 (active low). Tach period timed with a pin interrupt; rpm = Hz × 5. A small PI loop adjusts PWM to hold the target rpm; no tach for 3 s = E0 fault, fan off |
| Valve relay | PB4 (17) | On/off with minimum on and off times |
| Spare relays and outputs | PA4 (9), PA6 (11), CN7 outputs | Held off |
| Modbus | PD5 TX (42), PD6 RX (43), PD4 driver enable (41) | UART2, 9600 8N1, interrupt-driven. A message ends after 3.5 characters of silence (about 4 ms). Bytes heard while transmitting (own echo) are ignored. CRC checked; functions 03, 04, 06, 16 |
| Settings | PB6 SDA (15), PB5 SCL (16) | EEPROM at address 0x50 over bit-banged I2C. All settings in one block with a version number and checksum; written only when something changed; factory defaults if the checksum fails |
| IR remote | PE0 (36) | Gree-like state decode (FW467+): absolute °F from **b4** (`(b4 & 0x3F) + 60`, bit7 set), sticky panel units from **b4 bit6** (1 = °C), reject unless **b1** °C nibble matches `trunc((°F−32)×5/9)`. NEC learn map still available for Power/Mode/Fan/Up/Down |
| Control | — | Modes, setpoints, PID, valve rule, coil-usefulness, climate SP gate, dehumidify, freeze guard, as in Control logic |
| Fault display | — | **P4** room sensor, **P5** coil sensor (FW469 shows P5 on the digits), **E0** fan tach. Room fault closes valve and stops fan; coil fault closes valve in cool/dehum and stops fan. From FW483, a healthy DHT22 used as the room source does not raise **P4** when the room thermistor is missing |

### Measurement resolution

Near room temperature, one ADC step on the room thermistor is about 0.17 °F. Averaging 16 readings (with the board's natural noise) brings the usable resolution to about 0.05 °F, enough for the 0.1-degree goal. The DHT22 reports 0.1 °C (0.18 °F) steps directly.

### Build order

Each step is tested on the bench (second board, 12 V supply) before the next:

1. **Blink:** display all segments and LEDs on, beep on any button. Proves clock, pins and display timing.
2. **Sensors:** show room and coil temperature on the display.
3. **Modbus reads:** temperatures and status over RS-485.
4. **Settings:** EEPROM save and load; settings menu; Modbus writes.
5. **Fan:** speed loop, using the signal generator as the tach as before.
6. **Valve and control logic:** setpoints, PID, coil usefulness, freeze guard.
7. **DHT22 and dehumidify.**
8. **IR remote.**
9. **First run in the unit:** dim-bulb tester, then normal operation, then the PID step test.

### Tools

- **Compiler:** SDCC (`sudo apt install sdcc`).
- **Flashing:** stm8flash with the ST-LINK V2, already working. The first flash needs the read protection removed (`stm8flash -c stlinkv2 -p stm8s105s6 -u`), which erases the original firmware — do this on the second board only.
- **Registers:** a plain STM8S105 register header rather than ST's full library, to keep the code small and readable.
- **Libraries:** none beyond the compiler and a register header. Modbus (slave only, functions 03/04/06/16, CRC-16), I2C, DHT22, PID and the display are written directly; each is a few hundred lines at most. General Modbus libraries (e.g. FreeMODBUS, nanoMODBUS) are built for larger chips and would need porting to SDCC and the 2 KB of RAM.
- **PC-side test tools:** mbpoll or QModMaster with a USB-RS485 adapter to exercise the Modbus map.

### Debugging

Four tools, each for a different stage:

- **ST-LINK (pause and step):** OpenOCD plus an STM8 gdb over the same SWIM connection used for flashing; SDCC builds with debug information. Pausing freezes the display, Modbus and the fan loop, so **bench only (12 V supply), never in the unit on mains.** Used when a module won't start at all.
- **Spare pin PB7 (STM8 pin 14):** the firmware sets it high while a chosen job runs, so the scope shows how long and how often. Used for timing problems (flicker, missed Modbus bytes, DHT22 reads).
- **Modbus debug registers:** read while everything runs; can be logged for hours by home automation. The main tool from build step 3 onward.
- **Computer test harness:** the control code compiled with gcc on Kubuntu and run against simulated rooms. Used before build step 6.

### Debug registers (proposed)

| Address | Content | Units |
| --- | --- | --- |
| 46901 | Firmware version | The register returns the version times 100. The current spare image returns 488, which means 4.88. |
| 46902 | Time since start | minutes (wraps at 65535) |
| 46903 | Clock / HSE flag on spare image (not reset cause) | **1** = HSE running (current spare FW). Spec originally planned reset-cause codes; do not score B21 against those until the register is retargeted |
| 46904 | Longest main-loop pass since start | microseconds |
| 46905 | Room thermistor raw reading (averaged) | ADC counts × 16 |
| 46906 | Coil thermistor raw reading (averaged) | ADC counts × 16 |
| 46907 | PID error (setpoint − room, sign per mode) | tenths of °F |
| 46908 | PID proportional part | tenths of % |
| 46909 | PID integral part | tenths of % |
| 46910 | Valve timer remaining (minimum on or off time) | seconds |
| 46911 | Fan blocked reason (bits: 1 coil not useful, 2 minimum-run hold, 4 above dew point, 8 freeze guard, 16 fault, 32 valve closed, 64 heating comfort floor) | bit flags |
| 46912 | Fan PWM duty | tenths of % |
| 46913 | Measured tach frequency | tenths of Hz |
| 46914 | DHT22 failed readings | count |
| 46915 | Modbus messages received for this unit | count |
| 46916 | Modbus CRC errors | count |
| 46917 | EEPROM writes since start | count |

Counters wrap at 65535 and reset on restart.

**Bench override (holding registers):**

| Address | Content | Notes |
| --- | --- | --- |
| 28501 | Override enable | 0 off, 1 on. Turns itself off after 30 min or on restart |
| 28502 | Forced valve state | 0 closed, 1 open (minimum on/off times still apply) |
| 28503 | Forced fan speed | rpm (0 = off) |

The override also runs the PID step test: hold the valve open, set one fan speed, then jump to another. The freeze guard and sensor faults still apply while it is on.

### Computer test harness

The control code is kept separate from the hardware code, so the same C files also compile with gcc on Kubuntu.

- **Simulated room:** room temperature changes with heat from the coil (fan speed × (coil − room)) minus losses to outdoors, plus a delay. The coil follows the supply water when the valve is open, with the wax valve's several-minute lag. Humidity drops when the coil is below the dew point.
- **Scenarios:** cold morning start-up; mild day with cool supply water; setpoint change of 3 °F; sun warming the room; valve stuck; sensor unplugged; dehumidify on a humid day; coil approaching freezing.
- **Output:** a CSV file per scenario (time, room, coil, humidity, fan rpm, valve, PID parts) to plot and check.
- **Unit tests:** Modbus messages and CRC against known examples; °C/°F conversions and rounding; thermistor table against the manual's chart; DHT22 decoding from recorded bit timings; dew point against a reference calculator.
- **Use:** run the scenarios after every control-logic change, and use them to pick starting PID values before the real step test.

### Bench items still needed

- **Fan PWM frequency and duty:** scope on PD2 (STM8 pin 39) at Low, Medium and High, so the new PWM matches the original (still useful for motor matching).
- **Below-freezing Modbus reading** of the coil temperature (sign encoding).
- **IR:** Gree absolute °F / bit6 units path is landed (FW467+). Optional remote-only features (F.Cool, timers, sleep) remain undecided.

## Modbus register map

Source: Chiltrix "CXI-35005-310586 Modbus protocol", version 1.0. The new firmware keeps every original address, so anything that already polls the unit keeps working. Registers for removed features stay readable but return a fixed value, and writes to them are accepted and ignored.

**Link settings:** Modbus RTU, 9600 baud, 8 data bits, no parity, 1 stop bit (8N1). The slave address is parameter 14 (default 15).

**Function codes:** 03 reads holding registers, 04 reads input registers, 16 (0x10) writes several holding registers. The new firmware also accepts 06 (write one register), because many Modbus clients use it for single changes.

**Data types:**

- **TEMP1:** in the original, tenths of a °C (25.0 °C is sent as 250). New firmware: tenths of a °F by default (72.4 °F is sent as 724), or the original tenths of a °C if the Modbus temperature units setting (28420) is 0. 32767 means the sensor is faulty.
- **DIGI1:** a plain whole number (123 is sent as 123).

**Key finding:** holding registers 28308–28321 are parameters 01–14 in order (28308 = 01, 28321 = 14). That settles the numbering question: keep the original parameter numbers. Parameters 15–20 (keypad lock, passwords, fan cycling) are front-panel only.

### Holding registers (read 03, write 06/16)

| Address | Param | Content | Original | New firmware |
| --- | --- | --- | --- | --- |
| 28301 | — | On/off | 0 off, 1 on | Keep. This is now the only remote on/off (replaces the CN5 contact) |
| 28302 | — | Mode | 0 auto, 1 cool, 2 dehumidify, 3 fan only, 4 heat | Keep all five. Dehumidify (2) = cooling with the fan at ultra-low |
| 28303 | — | Fan speed | 2 low, 3 medium, 4 high, 6 auto | Keep |
| 28306 | — | Timer (both rows say "off"; likely on and off) | — | Drop: reads 0 |
| 28307 | — | Timer | — | Drop: reads 0 |
| 28308 | 01 | Setpoint upper limit | Whole °C | Keep. Whole °F (rounded whole °C if 28420 = 0) |
| 28309 | 02 | Setpoint lower limit | Whole °C | Same as 28308 |
| 28310 | 03 | Cooling setpoint | TEMP1 | Keep. Tenths of a °F (72 °F reads 720); a write is rounded to the nearest whole °F |
| 28311 | 04 | Heating setpoint | TEMP1 | Same as 28310 |
| 28312 | 05 | Auto cooling setpoint | TEMP1 | Removed: reads mirror 28310, writes ignored |
| 28313 | 06 | Auto heating setpoint | TEMP1 | Removed: reads mirror 28311, writes ignored |
| 28314 | 07 | Heating fan-start coil temperature | TEMP1, 5–40 °C | Keep |
| 28315 | 08 | Cooling hot-coil fan stop | 0 / 1 | Keep |
| 28316 | 09 | Ultra-low fan speed | 0 / 1 | Keep |
| 28317 | 10 | Water valve fitted | 0 / 1 | Keep |
| 28318 | 11 | Floor heating | 0 / 1 | Drop: reads 0 |
| 28319 | 12 | Display units | 0 °C, 1 °F | Keep. Changes the panel only; Modbus units are set by 28420 |
| 28320 | 13 | Main controller | 0 / 1 | Drop: reads 1 (standalone) |
| 28321 | 14 | Unit address | 1–99, default 15 | Keep. A new address takes effect after the reply is sent |
| 28328 | 21 | Room temperature source | — (new) | New. 0 = thermistor, 1 = DHT22. Address follows the original pattern: register = 28307 + parameter number. From FW483, value 1 with a healthy DHT22 does not raise P4 when the room thermistor is missing. |

### Input registers (read 04)

| Address | Content | Original | New firmware |
| --- | --- | --- | --- |
| 46801 | Room temperature | TEMP1, but only whole-°C steps | Keep, now true 0.1 °C steps |
| 46802 | Coil temperature | TEMP1, but only whole-°C steps | Keep, now true 0.1 °C steps |
| 46803 | Current fan speed | 0 off, 1 ultra-low, 2 low, 3 medium, 4 high, 5 top, 6 auto | Keep |
| 46804 | Fan speed in rpm | 0–2000 | Keep. rpm = tach frequency × 60 ÷ pulses per revolution (12 pulses per revolution, so rpm = Hz × 5) |
| 46805 | Valve relay | 0 off, 1 on | Keep |
| 46806 | On/off relay to heat pump (CN5) | 0 open, 1 closed | Drop: reads 0 |
| 46807 | Heat request relay to heat pump (CN3) | 0 not heating, 1 heating | Drop: reads 0 |
| 46808 | Fan feedback fault (E0) | 0 / 1 | Keep |
| 46809 | Room sensor fault | 0 / 1 | Keep |
| 46810 | Coil sensor fault | 0 / 1 | Keep |
| 46811 | External humidity | — (new) | Tenths of a % RH (45.3 % reads 453) |
| 46812 | External temperature | — (new) | TEMP1. Always the DHT22; 46801 reports whichever source parameter 21 selects |
| 46813 | External sensor fault | — (new) | 1 = not connected or no valid reading (dehumidify locked out) |

### Firmware behavior

- **Bad requests:** a truly out-of-map address returns exception 02; an out-of-range value (including a setpoint outside the 01/02 limits) returns exception 03 and changes nothing.
- **Gap / stub reads return 0:** unused addresses inside the contiguous holding window (**28301–28514**) and unused inputs in the published input span (for example **28304**, **46830**) read as **0** rather than exception 02, so block polls stay simple (matrix B17). Dropped features likewise read 0 (or a fixed safe value); writes are often accepted and ignored.
- **28319 vs 28420:** **28319** (param 12) changes the **panel** °C/°F only. **28420** sets Modbus wire temperature units (`1` = tenths °F default, `0` = tenths °C). Confirmed on FW468 (matrix B12/B13).
- **Panel and Modbus share the same settings:** whichever changed a value last wins, and the display updates right away.
- **EEPROM wear:** a value is saved only when it actually changes, so frequent writes from home automation don't wear out the EEPROM.
- **Own echo:** the RS-485 receiver is always on, so the firmware ignores bytes it hears while it is transmitting.
- **End of a message:** 3.5 characters of silence, about 4 ms at 9600 baud.
- **Sensor faults:** room open/short → **P4**, **46809 = 1**, temps **32767**, valve closed, fan off. From FW483, **P4** follows the selected room reading: a healthy DHT22 used as the room source ignores a missing room thermistor. If the DHT22 fails and the thermistor is also missing, **P4** still applies. Coil open/short → **P5** on the digits (FW469), **46810 = 1**, valve closed in cooling, fan off.

### Manual issues to check with a capture

- **Field sizes:** the packet table lists address and function code as 16 bits each; standard Modbus RTU uses 8 bits for each.
- **Address offset:** confirmed on the unit: the register numbers are the addresses on the wire, not off by one.
- **Negative temperatures:** "bit 15 = 1 means minus" could mean standard two's complement (−5.0 °C = 0xFFCE) or sign-and-size (0x8032). Settle it by turning the coil pot below freezing during a capture. Until then, use two's complement.
- **Setpoint limits:** registers 28308/28309 list −9 to 96 °C, which doesn't match the panel's 60–99 °F. Probably copied from another model.
- **Stray note:** "P27 can't be 2 if P17 is 0" refers to parameters that aren't in this map; ignore it.

### Decisions for the Modbus map

- [x] Dehumidify mode (2): decided — keep it, as cooling with the fan at ultra-low.
- [x] Temperature encoding: decided — tenths of a °F, with a units switch (28420) to fall back to the original tenths of a °C (for example if the original board is swapped back in).
- [x] Floor heating (11) and main controller (13): decided — both dropped.
