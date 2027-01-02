# FCU Firmware Project — Context for the Coding Agent

Handoff from the design phase (Nov 2026). This file is self-contained: it holds everything needed to start writing the firmware. Read it fully before writing code.

Owner: Nate. He is an engineer (naval architecture, PE) but not a firmware specialist.

**How Nate likes to work:**
- Plain-English explanations.
- Line breaks between items, so it is clear where one item ends and the next begins.
- Bench instructions as numbered steps, each naming the exact pin or connector.
- Always pair **port names with package pin numbers** in Nate-facing notes (e.g. **PE2 / pin 34**, **PD2 / pin 39**), not port alone.

---

## 1. Goal

Write replacement firmware for the control board of a **Chiltrix CXI hydronic fan coil unit** (FCU).

**What the unit does:**
- Reads the room temperature and the coil temperature.
- Runs a variable-speed fan.
- Drives a front-panel display.
- Talks Modbus RTU.
- Switches one relay that powers a water valve.

It has no compressor; the heat pump is separate.

**Project motivation:**
- Build **FCU Tamer** advanced control logic into the core unit (PID fan, humidity / dehumidify, finer temperature control, Modbus-tunable settings) instead of living only in an external controller.
- Improve **Modbus responsiveness** by talking to the FCU board directly and **eliminating daisy-chained Modbus** hops that add latency and failure points.
- Have the FCU display panel show the real room temp, not spoofed temp.
- Add ability to make future enhancements such as a different motor.

**Why replace the firmware (capability list):**
- On/off and heat/cool will be controlled over Modbus. The original used dry contacts for these, which will no longer be used.
- Measure temperature to 0.1° instead of whole degrees.
- Replace the original on/off valve control with PID control of the fan speed.
- Add a humidity sensor (DHT22) and a real dehumidify mode.
- Make tuning settings adjustable over Modbus.

**The original firmware cannot be backed up.**
- The chip's read protection (ROP) is set, so a read returns all zeros.
- Unlocking the chip erases it.
- **All development is done on a second, spare board.** The board in the unit keeps the original firmware as a fallback until the new firmware is proven.

---

## Status (spare board, Dec 2026)

Where the bench work stands. Details live under `firmware/` READMEs, `docs/user-manual.md`, and `docs/MXLK08 Fan Coil Firmware Spec.md`.

**Proven on the spare:**
- STM8S105 + **SDCC** + **stm8flash** (ST-LINK V2) on KubClaude.
- Display path: 74HC164 with PE1 true open-drain settle (**40** spins on every shift, FW479). Mux order is **digit 1 → LED → digit 2**. Each slot is held for **1 ms** (FW479). One idle frame is about **4 ms**. The update-generation bit is written only at timer init, not on every slot. Quarter-brightness lamps (FW477) stay one quarter of the lamp-slot time. A settings save keeps calling the display scan (FW478).
- **Digit 2 (PC7) = left**; **Digit 1 (PG0) = right**.
- Segment / LED map from segment-finder walk (after one M = active-low): digits share Q0=g … Q5=dp … Q7=c; **LED9 heat = Q3**, **LED7 cool = Q4**; LED1+2+3 share Q5. (No LED8.)
- Build-step images on **main**: display-walk, count-test, sensor-display, modbus-reads, settings-writes (FW 205), fan-loop (FW 310), valve-relay (FW 401).
- `firmware/spare-control-logic` — spare image **FW487** (`46901 = 487`): DHT22 default on **PROG1 SWIM → PD1 / package pin 38** (GND / +5 V on PROG1), selectable back to **CN6/PB0** via **28508**; **28503** forced fan under override (FW470+). Climate valve + PI fan + Gree IR. Matrix **B01–B19 / B21–B22 Passed** was scored through FW469 (B20 pending DHT on SWIM). FW477 dims the ultra-low fan lamps and the fan-only Cool and Heat lamps to about one quarter brightness. FW478 keeps the display scan running during a settings save. FW479 shortens the idle scan to about 4 ms per frame. FW480 averages tach periods before publishing rpm. FW481 exposes inner-fan PI holdings **28421–28428** and saves them in EEPROM. FW482 adds duty seeds **28429–28432**. FW483 lets a unit with **28328 = 1** and a healthy DHT22 run without a room thermistor; a missing thermistor does not raise **P4** in that case. FW484 winds stored Automatic-fan demand down while the room is at or past the active Cool or Heat setpoint; the fan still stops at the setpoint. FW485 saves holdings **28408** and **28409** to EEPROM, with the same 5 and 3 defaults. FW486 saves holdings **28401–28404**, **28410–28419**, and **28508** to EEPROM. After a restart, **28411** and **28412** come back as 300 seconds when they were never changed. FW487 keeps Automatic fan on near the active setpoint and settles it at a steady holding speed.
  - Climate **SP gate**: fixed Cool/Heat/Auto fan speeds still go to target **0** when the setpoint is achieved. From FW487, Automatic fan stays on near the setpoint and holds a steady speed. Fan-only unchanged; dehum uses RH/dew gates.
  - Modbus: **28420** wire °F/°C vs **28319** panel units; gap/stub reads return **0** (B17); settings menu / EEPROM / **28321** address (B14–B16).
  - Faults: **P4** room, **P5** coil (FW469 digit display), **E0** tach; room fault closes valve and stops fan; coil fault closes valve in cool and stops fan (B18/B19). From FW483, **P4** follows the selected room reading: a healthy DHT22 used as the room source ignores a missing room thermistor. If **28328 = 1** and the DHT22 fails, control falls back to a good thermistor. If both are bad, or **28328 = 0** and the thermistor is missing, **P4** still closes the valve and stops the fan.
  - IR (FW467+): stateless Gree apply — absolute °F `(b4 & 0x3F) + 60` (bit7 set), sticky units from **b4 bit6** (1 = °C), **b1** °C parity check. NEC learn map still present for Power/Mode/Fan/Up/Down.
  - DHT22 (FW472): default **PROG1 SWIM → PD1 / pin 38**; optional **CN6 → PB0 / pin 21** via **28508**. Tests **STM8 internal pull-up** first (no external resistor on the SWIM harness). **CFG_GCR.SWD** is delayed ~2 s after reset, or skipped if front-panel **Power** is held at power-up, so stm8flash can still attach.

**Still ahead:** PID step test in the unit, **B20** DHT room-source campaign, **B21** reset-cause scoring (see **46903** note), optional IR features (F.Cool / timers / sleep). Param 07 comfort floor is enforced in shared control (**46911** bit 64 / Fan Why 14). Gain scheduling (**28415**) is in FW475+. FW476+: cool/Auto cool with a hot coil clears a heat-latched `fan_allowed` and blocks the fan (**46911** bit 1 / SA04). Inner-fan holdings **28421–28432** save to EEPROM as of FW481–482. Holdings **28408** and **28409** save to EEPROM as of FW485. Holdings **28401–28404**, **28410–28419**, and **28508** save to EEPROM as of FW486. FW487 keeps Automatic fan on near the active setpoint and settles it at a steady holding speed.

**Safety (do not skip):**
- Unlock and flash **only with Nate’s explicit OK**, and only on the named board (spare until he says otherwise). Unlock erases the chip.
- Bench power: Korad **12 V / ~0.3 A on EC6+**. ST-LINK **SWIM / GND / RST only** — **do not** run Korad + ST-LINK **PROG1 +5 V** together.
- After every flash: write, verify, then `stm8flash … -R` so SWIM does not leave the MCU halted.

---

## 2. Hardware

### Boards

- **Main board MXLK08-P10:** microcontroller, power supply, relays, fan interface, Modbus, EEPROM.
- **Display board MXLK04-D10:** two 7-segment digits, indicator LEDs, 5 buttons, IR receiver, buzzer. It connects to the main board through CN1 (main board) ↔ CN8 (display board), a 14-pin cable.

### Chips

| Chip | Part | Role |
|---|---|---|
| Microcontroller | **STM8S105S6T6C** (LQFP44, 32 KB flash, 2 KB RAM, 1 KB data EEPROM) | Everything |
| Crystal | 11.0592 MHz on pins 2/3 | Divides exactly into 9600 baud |
| RS-485 transceiver | IC6 "6L8184" (MAX485 pinout) | Modbus |
| EEPROM | ATMLH032 marking → **AT24C02-class** (256 B, 1-byte addr, 8-byte pages; docs formerly said C32), I2C 0x50, WP tied low | Settings |
| Relay driver | ULN2003A (inverting sink: MCU high → relay on) | Relays and CN7 outputs |
| Optocouplers | IC3 (fan speed command out), IC4 (fan tach in), IC8 (NET1 input) | Isolation |
| Shift register | 74HC164 on the display board (**no output latch**) | Display segments and LEDs |
| 5 V regulator | UTC7805, fed from the isolated +12 V | Logic supply |

### Power and safety (important)

- **Mains-powered supply:** a TNY280 flyback.
- **The fan's supply is not isolated.** The fan runs from high-voltage DC referenced to the mains-side ground. Its 15 V signal supply is also on the mains side.
- **The logic side is isolated.** +12 V (relays, 7805 input) and +5 V (STM8) are separated from mains by the flyback transformer and the optocouplers.
- **Bench setup:** mains unplugged. A Korad bench supply puts **12 V with a 0.3 A limit on the +12 V rail** (EC6+ / 7805 input). The 5 V PROG1 pin is the alternative.
- **Never clip a scope ground** to the mains side or across the isolation barrier.
- **First mains power-up** of new firmware in the unit goes through a dim-bulb tester.
- **The ST-LINK can pause the chip** (gdb/OpenOCD). That freezes the display, Modbus and the fan loop, so it is for the bench only, never in the unit on mains.

### Programming

- **Programmer:** ST-LINK V2 and stm8flash, built from source on Kubuntu (machine "KubClaude"). It works: options and flash were read, and came back all zeros because of read protection.
- **PROG1 header pinout:** RST / GND / SWIM / +5V.
- **First flash:** unlock the chip with `stm8flash -c stlinkv2 -p <part> -u`, using the same part name that worked for the earlier read (likely `stm8s105?6`). **This erases the original firmware.** Spare board only, and confirm with Nate before running it.
- **Compiler:** **SDCC** (installed on KubClaude). Flash with `stm8flash -c stlinkv2 -p 'stm8s105?6'`.

---

## 3. STM8 pin map (LQFP44)

The pin numbers are the physical package pins. Nate's original count started at the wrong corner; this table is the corrected numbering.

| Pin | Port | Function | Notes |
|---|---|---|---|
| 1 | NRST | Reset | PROG1 |
| 2, 3 | PA1/PA2 | 11.0592 MHz crystal | |
| 9 | PA4 | ULN IN2 → RLY3 → CN5 (remote on/off contact to heat pump) | **Unused; hold low (off)** |
| 10 | PA5 | IC8 output ← NET1 isolated input | NET1: pin 1 = +12 V via O10 (~686 Ω), pin 2 = signal, pin 3 = GND. Unused |
| 11 | PA6 | ULN IN1 → RLY2 → CN3 (heat/cool contact to heat pump) | **Unused; hold low (off)** |
| 12 | VDDA | Analog supply (5 V) | ADC reference |
| 14 | PB7 | Unused | **Debug/timing pin for the scope** |
| 15 | PB6 | EEPROM SDA (bit-banged I2C) | |
| 16 | PB5 | EEPROM SCL (bit-banged I2C) | |
| 17 | PB4 | ULN IN3 → RLY1 → **water valve** | High = valve powered |
| 18 | PB3 (AIN3) | **Coil** thermistor | TEMP1 pins 1–2 |
| 19 | PB2 (AIN2) | **Room** thermistor | TEMP1 pins 3–4 |
| 20, 33, 40, 44 | — | ULN IN4–7 → CN7 outputs | Unused; hold off |
| 21 | PB0 (AIN0) | CN6 pin 2 → optional **DHT22 data** (**28508=0**) | Board has 2.4 kΩ series; FW472 default is PROG1/PD1 instead |
| 22 | PE6 | Buzzer (display board Q7) | Polarity and buzzer type not yet confirmed |
| 23 | PE5 | SW5 Power button | Active low |
| 24 | PC1 | SW4 Fan button | Active low |
| 25 | PC2 | SW1 Up button | Active low |
| 26 | PC3 | SW2 Down button | Active low |
| 27 | PC5 | SW3 M (mode) button | Active low |
| 30 | PC6 | LED group select (display Q5) | **Active low** |
| 31 | PC7 | Digit 2 select (display Q6) — **left** digit | **Active low** |
| 32 | PG0 | Digit 1 select (display Q3) — **right** digit | **Active low** |
| 34 | PE2 | Fan tach in (via IC4, 10 k pull-up, 1 k series, C10) | PE2 is a true open-drain pin (I2C SDA alternate function) |
| 35 | PE1 | 74HC164 data | **True open-drain pin** (I2C SCL alternate function); 19.5 k pull-up on the display board |
| 36 | PE0 | IR receiver REC1 | NEC demod (FW 418); command bytes learned via Modbus or `IR_DEF_*` |
| 37 | PD0 | 74HC164 clock | |
| 38 | PD1 (SWIM) | Programming **or** DHT22 data (FW472 default, **28508=1**) | PROG1 SWIM — unplug DHT before flash; RST required for recovery |
| 39 | PD2 (TIM3_CH1) | Fan speed PWM → IC3 → fan Vsp | **Active low** |
| 41 | PD4 | RS-485 driver enable (DE) via 1 k | High = transmit |
| 42 | PD5 | UART2 TX | |
| 43 | PD6 | UART2 RX (via 1 k) | |

**Why the EEPROM is bit-banged:** the STM8's hardware I2C pins (PE1/PE2) are used for display data and fan tach, so the EEPROM's two-wire bus runs in software on PB5/PB6.

**CN1 / CN8 cable (14 pins, display board numbering):**

| Pin | Signal | Pin | Signal |
|---|---|---|---|
| 1 | IR receiver | 8 | SW2 Down |
| 2 | '164 data | 9 | SW1 Up |
| 3 | '164 clock | 10 | SW4 Fan |
| 4 | Digit 1 select (**right**) | 11 | SW5 Power |
| 5 | Digit 2 select (**left**) | 12 | Buzzer |
| 6 | LED group select | 13 | +5 V |
| 7 | SW3 M | 14 | GND |

**Other connectors:**
- **CN2 (fan):**
  - red: HV DC
  - black: HV ground
  - white: +15 V (mains side)
  - yellow: Vsp (speed command, via IC3)
  - blue: tach (FG, via IC4)
  
  The air-intake grill switch is in series with the blue wire, so an open grill shows up as no tach, which is the E0 fault.
- **TEMP1:** pins 1–2 coil sensor, pins 3–4 room sensor. 5 kΩ at 25 °C NTC.
- **OUT1:** switched line out of RLY1 → external 120 V → 24 V transformer → **wax valve actuator** (slow: several minutes to open or close).

---

## 4. Measured behavior of the original (to match or improve)

### Display multiplexing (scope measurements)

- **Digit positions (spare, confirmed):** **Digit 2 (PC7) = left**, **Digit 1 (PG0) = right**. Tens on left; ones on right.
- **The cycle is 6 ms (about 167 Hz),** made of three 2 ms slots in this order: **digit 1 (right) → LED group → digit 2 (left).**
- **Each select line is low during its own slot, high otherwise:** low = on (PNP-style drivers). All select lines swing 0–5 V.
- **The '164 is loaded at each slot change** with 8 clock pulses, about 1.6 µs apart (about 12.5 µs per burst). The '164 reads data on the clock's rising edge.
- **The '164 has no output latch,** so the sequence at each slot change must be:
  1. All selects high (off).
  2. Shift 8 bits.
  3. Pull the next select low.
- **Segment / LED map:** see Project `docs/segment-finder-map.md` and `firmware/spare-*/display_map.h` (post–M walk; Q3 = LED9 heat).
- **Display LEDs:** LED9 red (heat), LED7 blue (cool), LED4–6 white, LED1–3 blue.

### Fan

- **Speeds:**

| Speed | rpm | Tach |
|---|---|---|
| Ultra-low | 500 | about 100 Hz |
| Low | 1000 | 199 Hz |
| Medium | 1300 | 258 Hz |
| High | 1600 | 318 Hz |

- **12 tach pulses per revolution, so rpm = tach Hz × 5.**
- **Closed loop:** the original adjusts the PWM to hold the tach frequency.
- **Fan PWM frequency and duty are not yet measured** (scope on pin 39).
- **E0 fault** when there is no tach.
- **Bench simulation of the tach:** a signal generator (3 V square wave) through a 470 Ω–1 kΩ resistor into IC4 pin 1, with ground on CN2's blue-wire pin. It must be running before power-up. Frequencies from 5 Hz to 1 kHz were accepted.

### Thermistors

- **Sensor:** 5 kΩ at 25 °C NTC. Beta is about 3407 (0–25 °C) and about 3470 (25–50 °C). The manual's resistance chart from −30 to 100 °C is in `docs/bring-up/Thermistor Table.xlsx`; `tools/therm.py` builds the table.
- **Room input:** 5.1 kΩ pull-up to VDDA (5 V), then a series resistor and a small filter capacitor into the ADC.
- **Coil input:** 4.7 kΩ pull-up.
- **One ADC step is about 0.17 °F near room temperature.** Average 16 or more readings to reach the 0.1° goal.
- **Faults:** **P4** = room sensor, **P5** = coil sensor (open or shorted). Replacement firmware shows both on the digits (P5 landed in FW469). Room fault: valve closed, fan off. Coil fault: valve closed in cooling, fan off.

### Valve (original logic)

- **Heating:** valve on at setpoint − 1, off at setpoint. **Cooling:** the mirror image.
- About a 30 s delay on each change, with whole-degree resolution.
- In heating, the fan waits for the coil to reach 77 °F (parameter 07); red LED9 blinks while the fan is held off.
- No freeze protection: a −8 °C coil had no effect.

### Modbus (original)

- **Format:** RTU, 9600 8N1, slave address = parameter 14 (default 15).
- **Function codes:** 03 (read holding), 04 (read input), 16 (write multiple).
- **Register numbers are the addresses on the wire,** not off by one. Confirmed on the unit.
- **Not yet confirmed:** how negative temperatures are encoded (two's complement or sign-and-size). Use two's complement until a below-freezing capture settles it.
- **Echo:** the RS-485 receiver's /RE is tied low, so the board hears its own transmissions. The firmware must ignore bytes received while transmitting.

---

## 5. Design decisions (all agreed with Nate)

### Units

- **Internal temperatures:** whole numbers in **tenths of °F** (72.4 °F = 724).
- **Setpoints:** whole °F, stored as °F.
- **Conversion to °C** happens only where data enters or leaves: DHT22 input, Modbus when the units switch = °C, and the display when parameter 12 = °C.
- **No floating point.** Use integer and fixed-point math only.

### Modes

- **Mode values:** 0 auto, 1 cool, 2 dehumidify, 3 fan only, 4 heat.
- **Auto** uses the cooling and heating setpoints (parameters 03/04). Parameters 05/06 are removed.
- **Dehumidify:**
  - Cooling with the fan at minimum speed, with the valve driven by humidity.
  - Only available while the DHT22 gives valid readings. Otherwise:
    - the M button skips it
    - the remote's request is ignored
    - a Modbus write of mode 2 returns exception 03
  - If the sensor fails during dehumidify, switch to cooling and flag the fault.

### Control logic ("Option C")

The PID drives the **fan speed** smoothly; the **valve** only switches on and off, rarely, because it is a slow wax actuator.

**Valve:**
- **Opens** when the room is past the setpoint by the open threshold (starting value 0.5 °F): below the setpoint in heating, above it in cooling.
- **Closes** when the fan has sat at minimum speed for the close delay (5 min) and the room is still past the setpoint the other way by the close threshold (0.3 °F).
- **Minimum on and off times:** 5 min each.
- **Freeze guard:** in cooling and dehumidify, close below a 36 °F coil; allow reopening above 41 °F.

**Fan:**
- **Speed:** any rpm between a minimum and a maximum (starting values 500 and 1600). Not limited to fixed steps. Whether it can safely go above 1600 rpm is untested; the original lists a "top" speed.
- **Auto fan = PID:**
  - Runs every 10 s (adjustable) on the 0.1° room reading.
  - Its 0–100 % output maps linearly to rpm between the minimum and the maximum.
  - Starts as **PI** (derivative = 0).
  - Anti-windup: the integral is held while the valve is closed or the fan is blocked.
  - Heating and cooling act in opposite directions.
- **Fixed speeds:** the Fan button steps through ultra-low, low, medium, high and auto. Over Modbus, any custom rpm can be set. A fixed speed uses the simple on/off valve rule.
- **Coil-usefulness rule** (replaces the original fixed fan-start temperature):
  - The fan may run only when the coil is useful: in heating, coil − room ≥ 10 °F; in cooling, room − coil ≥ 10 °F.
  - It stops when that difference falls to 5 °F.
  - Minimum run time 2 min. It starts at minimum speed.
- **Parameter 07** becomes an optional heating comfort floor (0 = off).
- **Climate fan setpoint gate:** fixed Cool/Heat/Auto fan speeds run only while there is SP demand (same hysteresis as the valve). When satisfied, a fixed-speed target is **0**. From FW487, Automatic fan stays on near the active setpoint and holds a steady speed. Dehumidify: fan stops unless valve open + RH above target + dew gate OK. Heating also still stops once the coil is no longer useful.
- **Optional gain scheduling** (off by default): the heat pump lowers the supply water temperature in mild weather (weather compensation). While the valve is open, scale Kp by reference ΔT ÷ (coil − room), clamped to 0.5–2×.

**Dehumidify details:**
- **Valve:**
  - Opens when relative humidity is above the target (parameter 22, default 50 %) plus a 3 % band.
  - Closes below the target minus the band.
  - Also closes if the room falls below the dehumidify temperature floor (68 °F).
- **Fan:** minimum speed, only while all three are true:
  - the valve is open
  - humidity is above the target
  - the coil is at least 2 °F below the room's **dew point** (1 °F hysteresis)
  
  Otherwise the fan is off, so water on a wet coil is not blown back into the room.
- **Dew point:** calculated from the DHT22's temperature and humidity. A simple approximation or a lookup table is fine; target accuracy is about 1 °F.

### External sensor: DHT22 (AM2302) — PROG1 SWIM / PD1 (FW472 default)

- **Default wiring (FW471+):** data on **PROG1 SWIM** (**PD1 / package pin 38**), ground on **PROG1 GND**, **+5 V on PROG1 +5**. Selectable alternate: **CN6 pin 2 → PB0 / package pin 21** via Modbus **28508** (0 = PB0, 1 = PD1).
- **Pull-up:** the SWIM harness has **no external pull-up** (resistor removed). Firmware drives the data pin open-drain for the start pulse, then releases to **input with the STM8 internal pull-up** and leaves that pull-up on whenever the pin is an input. Run hundreds of reads and watch **46978** (good) vs **46979/46980/46981** (no response / bad checksum / bad bit count). **If the internal pull-up is unreliable** (many no-response or checksum faults with a known-good sensor), add an external **4.7–10 kΩ** resistor from the DHT data line to **+5 V** and retest.
- **Flash / SWIM safety:**
  - **Unplug the DHT22 from PROG1 before flashing.** While firmware is running, SWIM looks like DHT start pulses; a connected sensor (or a stuck low) can confuse stm8flash and leave the MCU hard to talk to.
  - **RST must be connected** on PROG1 for stm8flash recovery (`-R` and attach after a bad session). SWIM + GND alone is not enough when the core is wedged.
  - Firmware delays **CFG_GCR.SWD** (SWIM→GPIO) by about **2 s** after reset. Hold the front-panel **Power** button at power-up to **skip** that disable so the debugger / stm8flash can still attach. A normal reset clears SWD again.
  - Unplug ST-LINK from PROG1 while the sensor runs on SWIM.
- **Protocol (single wire):**
  - The host pulls the line low for **1–2 ms**, then releases it (input + internal pull-up).
  - The sensor answers 80 µs low, then 80 µs high.
  - Then 40 bits follow. Each bit is 50 µs low, then high for about 26–28 µs (a 0) or about 70 µs (a 1). Bits are decoded by high duration (~50 µs threshold) with TIM2; Port D EXTI is armed for PD1 only when that pin is selected.
  - The 40 bits are: humidity ×10 (16 bits), temperature ×10 (16 bits), checksum (8 bits).
  - **Temperature sign is bit 15, sign-and-size, not two's complement.**
- **Reading rate:** at most one reading every 2 s (also wait ≥2 s after power-up / after SWD applies).
- **Faults:** 3 bad readings in a row = sensor fault.
- **Parameter 21, room temperature source:** 0 = built-in thermistor, 1 = DHT22. If the DHT22 is selected but fails, fall back to the thermistor and flag the DHT fault. While the DHT22 is selected and healthy, a missing room thermistor does not raise **P4**. The room thermistor may be absent only while the DHT22 is healthy. If both room readings fail, raise **P4**.

### Removed or dropped features

- Parameters 05/06 (auto setpoints).
- Timers (registers 28306/28307).
- Floor heating (parameter 11).
- Master/slave (parameter 13).
- Dry-contact relays RLY2/RLY3 (CN3/CN5).
- NET1 input.
- CN7 outputs.

---

## 6. Settings menu (keep the original's behavior)

- **Enter:** hold M for 10 s. The display shows parameter 01.
  - On units whose serial number begins with "242", it shows "0" instead: press Up to 66 (a password), then M.
- **Navigate:**
  - Up/Down steps through parameter numbers.
  - M shows the value.
  - Up/Down changes the value.
  - M saves it and returns to the parameter number.
- **Exit and save:** press Power while a parameter number is shown.
- **Exit without saving:** press Power while a value is shown.
- **Timeout:** 20 s with no press returns to the main screen.
- **Display limits:** 2 digits only, so values above 99 can't be shown (the °F ranges stop at 99 °F). Use the decimal point for tenths where useful.

**Main screen:**
- Power: on/off. When **off** (**28301=0**), digits and panel LEDs are blank (settings menu still lights if entered with hold-M).
- M: step through modes.
- Fan: step through fan speeds.
- Up/Down: the first press shows the setpoint, further presses change it.
- The setpoint screen returns to the main screen after a short timeout. The manual is inconsistent (5 s vs. 5 min); use 5–10 s.

**Parameters:**

| No. | Parameter | Default | Notes |
|---|---|---|---|
| 01 | Setpoint upper limit | 86 °F | |
| 02 | Setpoint lower limit | 46 °F | The manual's range is contradictory; pick a sensible range |
| 03 | Cooling setpoint | 78 °F | |
| 04 | Heating setpoint | 68 °F | |
| 05, 06 | — | — | Removed (numbers left unused) |
| 07 | Heating comfort floor | 0 = off | Was the fan-start coil temperature (77 °F) |
| 08 | Cooling hot-coil fan stop | 1 | Superseded by the coil-usefulness rule; keep the register |
| 09 | Ultra-low speed allowed | 1 | |
| 10 | Water valve fitted | 1 on this unit | |
| 11 | Floor heating | — | Dropped |
| 12 | Display units | 1 = °F | |
| 13 | Main controller | — | Dropped |
| 14 | Modbus address | 15 | 1–99 |
| 15–19 | Keypad lock, remote when locked, password settings | as original | Panel only |
| 20 | Auto-mode fan cycling | 0 | Panel only |
| 21 | Room temperature source | 0 | New: 0 thermistor, 1 DHT22 |
| 22 | Humidity target | 50 % | New |

**Remote-only features (IR):**
- F.Cool and F.Heat (cool or heat at High fan).
- Timed start-up and shut-down (1–11 h).
- Sleep mode.
- °C/°F toggle.
- Display on/off.

These are lowest priority, and the IR protocol still needs a scope capture.

---

## 7. Modbus register map (new firmware)

**General:**
- RTU, 9600 8N1, address = parameter 14.
- **Functions:** 03, 04, 06 (added), 16.
- **Exceptions:** unknown address → 02. Out-of-range value (including a setpoint outside the 01/02 limits) → 03, and nothing changes.
- **Removed features:** their registers stay readable at a fixed value, and writes are accepted and ignored.
- **Temperatures:** tenths of °F by default, or the original tenths of °C if register 28420 = 0. Faulty sensor = 32767. Negative values in two's complement.
- **Holding register numbering:** register = 28307 + parameter number.
- **EEPROM:** a value is saved only when it actually changes.
- **Panel and Modbus share the same settings;** the last writer wins.
- **A new address** (28321) takes effect after the reply has been sent.

### Holding registers (03 read; 06/16 write)

| Addr | Param | Content | New firmware |
|---|---|---|---|
| 28301 | — | On/off (0/1) | The only remote on/off |
| 28302 | — | Mode (0 auto, 1 cool, 2 dehumidify, 3 fan, 4 heat) | |
| 28303 | — | Fan speed (2 low, 3 medium, 4 high, 6 auto, **7 custom**) | 7 = use the rpm in 28407 |
| 28306–28307 | — | Timers | Dropped: read 0 |
| 28308 | 01 | Setpoint upper limit | Whole °F (rounded whole °C if 28420 = 0) |
| 28309 | 02 | Setpoint lower limit | Same |
| 28310 | 03 | Cooling setpoint | Temperature (720 = 72 °F); a write is rounded to the nearest whole °F |
| 28311 | 04 | Heating setpoint | Same |
| 28312 | 05 | Auto cooling setpoint | Reads mirror 28310; writes ignored |
| 28313 | 06 | Auto heating setpoint | Reads mirror 28311; writes ignored |
| 28314 | 07 | Heating comfort floor | |
| 28315 | 08 | Cooling hot-coil stop (0/1) | |
| 28316 | 09 | Ultra-low allowed (0/1) | |
| 28317 | 10 | Valve fitted (0/1) | |
| 28318 | 11 | Floor heating | Dropped: read 0 |
| 28319 | 12 | Display units (0 °C / 1 °F) | Panel only |
| 28320 | 13 | Main controller | Dropped: read 1 |
| 28321 | 14 | Unit address (1–99) | |
| 28328 | 21 | Room temperature source (0/1) | New |
| 28329 | 22 | Humidity target (% RH) | New, default 50 |

### Tuning registers (Modbus only, saved to EEPROM)

| Addr | Content | Units | Default |
|---|---|---|---|
| 28401 | PID Kp | ×0.01 (% fan per °F) | **1000** (10.00 %/°F) |
| 28402 | PID integral time | s | **5** |
| 28403 | PID derivative time | s | 0 |
| 28404 | PID interval | s | 10 |
| 28405 | Fan minimum speed | rpm | 500 |
| 28406 | Fan maximum speed | rpm | 1600 |
| 28407 | Custom fixed fan speed | rpm | — |
| 28408 | Valve open threshold | tenths of °F | 5 |
| 28409 | Valve close threshold | tenths of °F | 3 |
| 28410 | Valve close delay at minimum fan | s | 300 |
| 28411 | Valve minimum on time | s | 300 |
| 28412 | Valve minimum off time | s | 300 |
| 28413 | Humidity band | % RH | 3 |
| 28414 | Dehumidify temperature floor | whole °F | 68 |
| 28415 | Gain scheduling reference ΔT (0 = off) | whole °F | **0** |
| 28416 | Coil-useful on difference | whole °F | 10 |
| 28417 | Coil-useful off difference | whole °F | 5 |
| 28418 | Dew-point margin | tenths of °F | 20 |
| 28419 | Fan minimum run time | s | 120 |
| 28420 | Modbus temperature units (0 tenths °C, 1 tenths °F) | — | 1 |

### Bench override (holding, not saved)

Plain English for Nate:

- **28501** = override enable (0/1). Auto-clears after **30 min** or on restart. Not saved to EEPROM. **New in our firmware** (not original Chiltrix).
- **28502** = forced valve state (0/1) while override is on. Min on/off times (**28411/28412**) still apply.
- **28503** = forced fan rpm while override is on (**0** = force fan off). Honored from **FW470**. Clamped to fan max (**28406**). Not saved.
- **28504** = status verbosity (0 = compact why-codes only, 1 = also fill 46924–46929, 2 = also soft-UART on **PB7 / package pin 14**). Not saved.
- Freeze guard and sensor faults **still apply** during override (safety wins). Also used for the PID step test.

| Addr | Content | Notes |
|---|---|---|
| 28501 | Override enable (0/1) | Turns itself off after 30 min or on restart |
| 28502 | Forced valve (0/1) | Minimum on/off times still apply |
| 28503 | Forced fan rpm (0 = off) | FW470+; ignored on older builds |
| 28504 | Status verbosity (0/1/2) | 0 compact; 1 extra 46924–46929; 2 + PB7 soft-UART |

### Input registers (04 read)

| Addr | Content | Notes |
|---|---|---|
| 46801 | Room temperature | From the source selected by parameter 21; now true 0.1° steps |
| 46802 | Coil temperature | |
| 46803 | Current fan speed (0 off, 1 ultra-low, 2 low, 3 medium, 4 high, 5 top, 6 auto) | |
| 46804 | Fan rpm | Tach Hz × 5 |
| 46805 | Valve relay (0/1) | |
| 46806 | CN5 relay | Dropped: read 0 |
| 46807 | CN3 relay | Dropped: read 0 |
| 46808 | Fan feedback fault (E0) | |
| 46809 | Room sensor fault | |
| 46810 | Coil sensor fault | |
| 46811 | Humidity | Tenths of % RH |
| 46812 | DHT22 temperature | Always the DHT22 |
| 46813 | DHT22 fault (also means dehumidify is locked out) | |
| 46814 | PID output | % |
| 46815 | Fan target speed | rpm |
| 46816 | Room dew point | Temperature |

### Debug input registers

| Addr | Content |
|---|---|
| 46901 | Firmware version (102 = 1.02) |
| 46902 | Minutes since start |
| 46903 | On spare FW: **HSE/clock flag** (1 = HSE). Not reset cause until retargeted |
| 46904 | Longest main-loop pass (µs) |
| 46905 | Room ADC raw (×16 average) |
| 46906 | Coil ADC raw (×16 average) |
| 46907 | PID error (tenths of °F) |
| 46908 | PID P part (tenths of %) |
| 46909 | PID I part (tenths of %) |
| 46910 | Valve timer remaining (s) |
| 46911 | Fan-blocked flags: 1 coil not useful, 2 minimum-run hold, 4 above dew point, 8 freeze guard, 16 fault, 32 valve closed, 64 heating comfort floor |
| 46912 | Fan PWM duty (tenths of %) |
| 46913 | Tach frequency (tenths of Hz) |
| 46914 | DHT22 failed readings |
| 46915 | Modbus messages received for this unit |
| 46916 | Modbus CRC errors |
| 46917 | EEPROM writes since start |
| 46920 | valve_why code (see `firmware/spare-control-logic/README.md`) |
| 46921 | fan_why code |
| 46922 | status_bits (valve/ovrd/freeze/want/fan/hold_I/hunt/safety) |
| 46923 | effective mode |
| 46924–46929 | High-verbosity extras when **28504≥1** (demand, wants, timers); else 0 |
| 46930 | Why-event sequence (increments on each valve/fan why change) |
| 46931 | Next ring write index (0–7) |
| 46932–46939 | Ring slots: **lo byte = valve_why**, **hi byte = fan_why** (always on) |

### Console / ST-LINK (plain English)

- **ST-LINK V2 cannot print text.** PROG1 is **RST / GND / SWIM / +5 V** only. SWIM is for flash and gdb pause — there is no printf path on that wire.
- **Best path for control checks (no extra clip):** poll Modbus **46920/46921** live why-codes and the **46930–46939** event ring over the existing USB–RS-485 adapter (same as today).
- **Optional human-readable lines (no solder):** write **28504=2**, clip a USB–TTL adapter **RX** to **PB7 / package pin 14**, **GND** to **PROG1 GND**, open a serial terminal at **9600 8N1**. Lines look like `V0C F07` (hex why-codes) on each change. Leave ST-LINK on **SWIM / GND / RST** for programming only — it is not the console.
- **Do not use UART1 on PA4 / pin 9** — that pin drives ULN → RLY3 → CN5 and would chatter the unused relay.
- DHT22 on **CN6** stays as-is; do not repurpose that path for debug.

---

## 8. Firmware structure

**General:**
- C, built with **SDCC**.
- **No third-party libraries:** only a plain STM8S105 register header, not ST's full library, which needs patches for SDCC.
- Modbus, I2C, DHT22, PID, the display and everything else are written directly. Each is small.

**Timing:**
- 11.0592 MHz crystal (HSE).
- **TIM4 gives a 1 ms tick,** and a main loop runs each job on its own schedule:

| Every | Job |
|---|---|
| 1 ms | Button sampling, buzzer |
| 2 ms | Display: next slot |
| 100 ms | Thermistor averaging, fan speed loop |
| 1 s | Valve timers, coil-usefulness check, faults |
| 2 s | DHT22 reading |
| 10 s | PID |
| On demand | Modbus reply when a complete message has arrived |

- **Watchdog:** the independent watchdog resets the chip if the program hangs. After a reset, outputs start safe: valve closed, fan off.

**Modules:**
- **Display:** described in section 4.
- **Buttons:**
  - Debounced: 3 matching readings, 10 ms apart.
  - Detects a short press and a 10 s hold.
- **Thermistors:**
  - ADC1, 16 readings averaged.
  - A lookup table with interpolation converts to tenths of °F.
  - A reading outside the table's range is a fault.
- **Fan:**
  - TIM3 CH1 PWM on PD2, active low.
  - The tach period is timed with a port-E pin interrupt and a free-running timer.
  - A small PI loop adjusts the PWM to hold the target rpm.
  - No tach for 3 s = E0 fault, fan off.
- **Modbus:**
  - UART2, interrupt-driven.
  - A message ends after 3.5 characters of silence (about 4 ms).
  - DE high while transmitting; release it only after the last byte has fully left.
  - Ignore the board's own echo.
  - Check the CRC-16.
- **Settings:**
  - One block in the external EEPROM, with a version number and a checksum.
  - Factory defaults if the checksum is bad.
  - Write only values that changed (watch the 32-byte page boundaries).
- **Control:** kept separate from the hardware code, so it also compiles with gcc on a PC.

**Build order** (each step tested on the spare board before the next):
1. **Display test:** all segments and LEDs on, beep on any button.
2. **Sensors:** room and coil temperature on the display.
3. **Modbus reads.**
4. **Settings:** EEPROM, the settings menu, Modbus writes.
5. **Fan loop**, with the signal generator as the tach.
6. **Valve and control logic.** Run the PC test harness first.
7. **DHT22 and dehumidify.**
8. **IR remote.**
9. **First run in the unit:** dim-bulb tester, then normal operation, then the PID step test.

**PC test harness** (gcc, Linux or Windows):
- **Code:** `firmware/control/` (shared with MCU) + `tools/control-harness/` (`make run`).
- **Simulated room:**
  - Heat from the coil ∝ fan × (coil − room).
  - Loss to outdoors.
  - Wax valve lag.
  - Humidity drops when the coil is below the dew point.
- **Scenarios:**
  - cold morning start
  - mild day with cool water
  - a 3 °F setpoint change
  - sun warming the room
  - a stuck valve
  - an unplugged sensor
  - a humid day in dehumidify (follow-up with DHT22)
  - a coil nearing freezing
- **Output:** a CSV per scenario under `tools/control-harness/build/scenarios/`.
- **Unit tests (landed):** valve open/close, min on/off, freeze guard, coil fault, override vs freeze.
- **Unit tests (still ahead):**
  - Modbus messages and CRC
  - °C/°F conversion and rounding
  - thermistor table against the manual's chart
  - DHT22 decoding
  - dew point

**Debugging:**
- **ST-LINK with OpenOCD and an STM8 gdb:** bench only (pause freezes control).
- **PB7 / package pin 14:** scope timing tick by default; soft-UART TX when **28504=2** (see Console / ST-LINK above).
- **Modbus debug registers + why-event ring:** the main tool for controller performance checks.
- **The PC harness:** for control-logic changes.

**PC test tools:** mbpoll or QModMaster with a USB-RS485 adapter.

---

## 9. Open items (bench, not yet done)

1. **Segment map:** which '164 output drives which segment and LED. Needed for build step 1 to show real digits (all-on works without it).
2. **Fan PWM frequency and duty:** scope on STM8 pin 39 at Low, Medium and High.
3. **IR:** Gree absolute °F / bit6 units path is landed (FW467+). NEC learn defaults Power **188** / Mode **24** / Fan **0** / Up **48**; **Down** often still needs learn (**28505** / **28510–28514**). Optional F.Cool / timers / sleep still open.
4. **Negative-temperature encoding:** a below-freezing Modbus reading of the coil temperature.
5. **Buzzer:** polarity and type (active, or passive needing a tone).
6. **PID step test** (later, in the unit):
   - Valve held open.
   - Fan stepped, for example 800 → 1300 rpm.
   - Log the room temperature every 10 s until steady.
   - Note the coil temperature.
   - Gives the gain, dead time and time constant; then PI tuning.
7. **Whether the fan can safely run above 1600 rpm.**
8. **Spare board repair:** bad bridge diodes, and the large capacitor to replace (it was held with RTV). Only the mains side needs it; the low-voltage bench work runs on the 12 V supply.

---

## 10. Files in this folder

- `AGENT_CONTEXT.md`: this file.
- `docs/bring-up/Thermistor Table.xlsx`: the manual's resistance chart, with the voltage and ADC columns.
- `tools/therm.py`: the script that builds the thermistor table.
- `tools\control-harness\`: PC host tests for `firmware/control` (run before flashing climate logic).
- `firmware\control\`: hardware-independent valve / PI fan decision code (STM8 + PC).
- `reference\Chiltrix-CXI-manual.pdf`: the unit manual. Parameters are on pp. 29–31, troubleshooting on p. 37, and the resistance chart on p. 38.
- `reference\Chiltrix-Modbus-protocol.md`: the original Modbus document.
- `docs/`: user manual, firmware spec, board guide, test plan/matrix, `docs/bring-up/` (checklist + thermistor table), IR upload packs.

**Git caution:** this folder is in Proton Drive, and sync can corrupt a `.git` folder. Keep the code repository outside synced folders and push to GitHub.

## 11. Working rules for the agent

- **Never run the chip unlock or any flash command without Nate's explicit OK.** Confirm which board is connected first.
- **Don't assume unverified hardware facts.** The items in section 9 are unknown; make them easy to change in the code (for example `#define`s), and say so.
- **Keep the control code hardware-independent** so it can be tested on a PC first.
- **Safety before convenience:** outputs off on reset and on faults; the valve closes on a coil sensor fault in cooling.
