# Chiltrix / MXLK08-P10 FCU Controller: User Manual

This guide is for installers, building operators, and Home Assistant integrators.

The firmware it describes is the spare-board replacement image under `firmware/spare-control-logic`. Read register **46901** on the live unit for the current version number.

This is an operator guide. For design detail, pin maps, and bench procedures, see [Further reading](#further-reading).

---

## 1. What this controller does

The board is a hydronic fan coil unit (FCU) controller. There is no compressor on this board. A separate heat pump supplies hot or chilled water.

In normal operation the controller:

1. Reads room and coil temperatures from thermistors on connector **TEMP1**.
2. Optionally reads humidity (and a second temperature) from a DHT22 on connector **CN6** (or on **PROG1 SWIM** when that pin is selected).
3. Compares the room temperature to the active setpoint from the front panel, the IR remote, or Modbus.
4. Opens or closes the water valve through relay **RLY1** (OUT1 powers an external 24 V valve transformer).
5. Sets the brushless DC fan speed through connector **CN2**.
6. Updates the front-panel display (board **MXLK04-D10** on cable **CN1** / display **CN8**).
7. Answers Modbus RTU on the RS-485 terminal block (**GND / 485A / 485B / +12V**).

**Board IDs (hardware):** PCB MXLK08-P10. Common labels include 95005-310701 / 35005-310586.

**Not covered here:** full mains wiring diagrams, heat-pump outdoor reset curves, and brand-specific install manuals. Use the Chiltrix CXI install manual for plumbing and water temperatures.

---

## 2. Display and front panel

The display board has a 2-digit readout, mode and fan LEDs, five buttons, a buzzer, and an IR receiver (**REC1**).

### Buttons (main screen)

| Button | Silkscreen / role | What it does on the main screen |
| --- | --- | --- |
| Power | SW5 | Starts or stops the unit. Also saves and exits the settings menu. |
| M | SW3 | Steps through modes. Hold about **10 s** to enter settings. |
| Fan | SW4 | Steps through fan speeds when the mode allows it. |
| Up | SW1 | First press shows the setpoint. Further presses raise it. |
| Down | SW2 | First press shows the setpoint. Further presses lower it. |

You can edit the setpoint in **Cool** and **Heat** only. The panel ignores setpoint edits in Auto, Fan-only, and Dehumidify, and while Power is off.

After about **8 s** with no presses, the digits return to room temperature.

When Power is off, the digits and panel LEDs stay blank. Settings menu screens still light if you enter them.

### Modes

| Mode | Panel cues | Notes |
| --- | --- | --- |
| Cooling | Cool LED steady | Setpoint is adjustable |
| Heating | Heat LED steady | Setpoint is adjustable |
| Automatic | Cool and Heat LEDs flash in turn | Uses the Cool and Heat setpoints. Panel setpoint edit is disabled. See [Automatic mode](#3-how-automatic-mode-works) |
| Ventilating (fan only) | Cool and Heat LEDs off | No climate valve. Setpoint is not adjustable |
| Dehumidifying | Cool LED on ~2 s, off ~1 s | Needs a healthy DHT22. Fan follows humidity and dew-point rules |

**Automatic mode** picks Cool or Heat from the Cool setpoint (parameter **03**) and the Heat setpoint (parameter **04**). Separate Auto-mode targets (old parameters **05** / **06**) are unused.

### Fan speed labels on the panel

| Setting | Indicator |
| --- | --- |
| High | High LED steady |
| Medium | Medium LED steady |
| Low | Low LED steady |
| Automatic | High / Medium / Low LEDs chase in turn |
| Ultra-low | No dedicated LED (used inside Auto fan and dehumidify) |

### Display units (°C / °F)

Parameter **12** (Modbus holding **28319**) selects what the **panel** shows: `0` = °C, `1` = °F (default).

Modbus temperature encoding is separate (holding **28420**). See [Modbus](#6-modbus-overview-for-home-assistant).

---

## 3. How Automatic mode works

Two different “Auto” choices matter. Do not mix them up:

1. **Automatic mode** (the M-button climate mode, Modbus **28302 = 0**) chooses whether the unit behaves as Cool, Heat, or briefly Fan-only from the room temperature and the Cool / Heat setpoints.
2. **Automatic fan** (the Fan-button speed setting, Modbus **28303 = 6**) chooses how hard the fan runs while Cool or Heat is active. See [Automatic fan](#4-how-fan-speed-is-selected-in-automatic-fan).

This section is about **Automatic mode** (climate).

### Setpoints Automatic mode uses

Automatic mode does **not** use separate Auto targets. It uses:

- Cool setpoint = parameter **03** / holding **28310** (whatever was last set in Cool)
- Heat setpoint = parameter **04** / holding **28311** (whatever was last set in Heat)

Old parameters **05** / **06** (holdings **28312** / **28313**) still appear on the map for compatibility. They **read as mirrors** of **28310** / **28311**. Writes to them are ignored.

The panel will not let you change the setpoint while Automatic mode is selected. Switch to Cool or Heat, set the targets, then return to Automatic.

### How the controller picks Cool or Heat

On every control tick the firmware computes an **effective mode** from the room temperature (whole °F) and the two setpoints:

1. If room ≥ Cool setpoint → effective **Cool**.
2. Else if room ≤ Heat setpoint → effective **Heat**.
3. Else the room is between the two setpoints. The firmware takes the midpoint of Cool and Heat:
   - room above the midpoint → effective **Cool**
   - room below the midpoint → effective **Heat**
   - room exactly on the midpoint → effective **Fan-only** (no climate valve)

That effective mode is what the valve and fan logic then follow. You can read it live on input **46923**.

### What happens after it picks Cool or Heat

Once Automatic mode has an effective Cool or Heat action, the rest of climate control is the same as if you had selected Cool or Heat on the panel:

- The **valve** opens when the room is past the active setpoint by the open threshold (holding **28408**, default **0.5 °F**), and closes on the close threshold / delay path (holdings **28409** / **28410**), with minimum on/off times (**28411** / **28412**).
- The **fan** follows the Fan-button setting (fixed speed or Automatic fan). In Cool / Heat / Automatic (while effectively cooling or heating), the climate **setpoint gate** still applies: when the room has achieved the active setpoint, fan target goes to **0**.
- Freeze protection, coil usefulness, and sensor faults still win over climate demand.

So Automatic mode is a Cool/Heat selector, not a separate control algorithm. Between the Cool and Heat setpoints the unit usually sits satisfied (valve closed, fan off) even though the effective mode may still report Cool or Heat until the room crosses the midpoint exactly into Fan-only.

### Panel cues while Automatic is selected

- Cool and Heat LEDs keep flashing in turn on the main screen. That means “Automatic mode is selected,” not which effective action is live.
- Use Modbus **46923** (effective mode) and the why-codes in [Diagnostics](#7-diagnostics-fan-why-valve-why-and-status) if you need to see the live Cool / Heat / Fan decision.

---

## 4. How fan speed is selected in Automatic fan

This section is about **Automatic fan** (Fan-button speed = Automatic / Modbus **28303 = 6**), not Automatic climate mode.

### What Automatic fan does

When the fan setting is **Automatic**, the controller runs a PI (proportional–integral) loop on the room temperature about every **10 seconds**.

The loop’s output is a demand from **0 % to 100 %**. That demand maps in a straight line to fan speed between the configured minimum and maximum rpm (defaults **500** and **1600**).

So:

- A larger temperature error (room farther from the active setpoint) raises fan speed.
- As the room approaches the setpoint, fan speed falls toward the minimum.
- The integral term fills in small leftover error. The firmware holds the integral while the valve is closed or the fan is blocked, so it does not wind up uselessly.

Heating and cooling use opposite error signs, so the same loop works in both directions.

You will see the High / Medium / Low LEDs chase while Automatic fan is selected. That chase means “Auto,” not a literal stepped speed.

### Fixed speeds vs Automatic fan

| Fan setting | What the controller does |
| --- | --- |
| Ultra-low / Low / Medium / High | Runs that fixed rpm while climate demand allows it |
| Automatic | Continuously adjusts rpm from the PI loop between min and max |
| Custom (Modbus **28303 = 7**) | Runs the rpm in holding **28407** while climate demand allows it |

Fixed speeds still obey the climate **setpoint gate** described next. Automatic fan does too.

### When the fan stops (climate setpoint gate)

In **Cool**, **Heat**, and **Automatic mode** (while it is effectively cooling or heating), the fan runs only while the room still needs climate action.

When the room has achieved the active setpoint (the close side of the same open/close band the valve uses), the fan target goes to **0**. That stop applies to:

- Automatic fan
- Fixed Low / Medium / High / Ultra-low
- Custom rpm

There is no longer a Cool path that keeps the fan at minimum after the valve closes just because the room is satisfied.

**Exceptions:**

- **Fan-only (ventilating):** the fan keeps running at the selected fixed speed. The climate setpoint gate does not apply.
- **Dehumidify:** the fan does **not** follow the Cool/Heat setpoint gate. It uses humidity and dew-point rules instead (see below).

### Other reasons the fan may stay off

Even when setpoint demand exists, the fan can stay off (or briefly hold at minimum) for safety and comfort:

- The coil is not useful yet (for example, heating with a cold coil, so the unit does not blow cold air).
- Heating comfort floor (**parameter 07** / **28314**) is set and the coil is still below that absolute temperature (0 = off).
- Freeze protection has closed the valve in Cool or Dehumidify.
- A room or coil sensor fault is active.
- Fan tach fault **E0** forces the fan command off.

### Dehumidify fan behavior (the exception)

In Dehumidify the fan does not track Cool/Heat setpoint demand.

It runs at **minimum** speed only while all of these are true:

- The valve is open for drying.
- Room humidity is above the humidity target.
- The coil is cold enough relative to the room dew point.

Otherwise the fan stops, so a wet coil does not put moisture back into the room.

Dehumidify is available only while the DHT22 is healthy. If that sensor fails during dehumidify, the unit switches to Cool and raises the DHT fault flag.

---

## 5. Settings menu (operators)

1. Hold **M** for about **10 seconds**. The display shows parameter **01** (some original units with serial prefix `242` ask for password `66` first; confirm on your unit if you see that).
2. Use **Up** / **Down** to choose a parameter number.
3. Press **M** to view the value.
4. Use **Up** / **Down** to change it.
5. Press **M** to save that value and return to the parameter number.
6. Press **Power** on a parameter number to exit and keep saved changes.
7. Press **Power** while a value is shown to exit without saving that edit (original CXI behavior).
8. After about **20 s** with no presses, the menu times out and returns to the main screen.

Values live in EEPROM and survive power loss.

Bench checks (matrix B14–B16) confirmed:

- An M-save updates the matching Modbus register.
- Power while a value is shown discards that edit.
- A changed heat setpoint still reads correctly after a power cycle.
- Writing **28321** changes the slave address after the reply (default **15**).

### Parameters that matter most for operators

| No. | Name | Typical use |
| --- | --- | --- |
| 01 / 02 | Setpoint upper / lower limit | Clamp what users can request |
| 03 / 04 | Cooling / heating target | Normal Cool and Heat setpoints (also used by Automatic mode) |
| 07 | Heating comfort floor | Optional absolute floor so heating does not blow cold air (0 = off) |
| 08 | Cooling hot-coil fan stop | Optional stop if the coil is too warm for cooling |
| 09 | Ultra-low fan | Allow the very low Auto-fan / dehumidify speed |
| 10 | Water valve fitted | Must be **1** if RLY1 should drive a valve |
| 12 | Display units | Panel °C vs °F (**28319**) |
| 14 | Address | Modbus slave address (**28321**), default **15** |
| 15 | Keypad / IR lock | On this firmware, **28322** locks out the IR remote. Panel buttons still work |
| 21 | Room temperature source | `0` = TEMP1 room thermistor, `1` = DHT22 (falls back on fault) |
| 22 | Humidity target | Dehumidify RH target (%), also **28329** |

Parameters **05** and **06** (separate Auto-mode targets) are unused. Automatic mode uses **03** / **04**. Writes to the matching Modbus mirrors are ignored.

**Unknown:** exact password / keypad-lock behavior for parameters **16–19** on the replacement image. Treat as “check on unit” until verified.

---

## 6. Modbus overview for Home Assistant

### Link settings

| Setting | Value |
| --- | --- |
| Protocol | Modbus RTU over RS-485 |
| Baud | **9600** |
| Framing | **8N1** (8 data, no parity, 1 stop) |
| Slave address | Parameter **14** / holding **28321** (default **15**) |
| Function codes | **03** read holding, **04** read input, **06** write single, **16** write multiple |

Register numbers on the wire are the addresses in the tables below (not offset by one). That matches the original unit.

### Temperature encoding

| Topic | Behavior |
| --- | --- |
| Holding **28420** | `1` (default) = Modbus temperatures in **tenths of °F** (724 = 72.4 °F). `0` = tenths of °C like the original Chiltrix map |
| Holding **28319** | Panel display units only. Does **not** change Modbus scaling |
| Faulty sensor | Temperature registers report **32767** |
| Setpoints **28310** / **28311** | Stored as whole °F. Over Modbus they appear as tenths (720 = 72 °F). Writes round to whole °F |

### Key holding registers (FC 03 / 06 / 16)

| Addr | Content | Values / units |
| --- | --- | --- |
| 28301 | On / off | 0 off, 1 on |
| 28302 | Mode | 0 auto, 1 cool, 2 dehumidify, 3 fan, 4 heat |
| 28303 | Fan speed | 2 low, 3 medium, 4 high, 6 auto (7 = custom rpm via **28407** when supported) |
| 28308 / 28309 | Max / min setpoint limits | Whole °F (or °C if **28420** = 0) |
| 28310 | Cooling setpoint | TEMP1 (tenths) |
| 28311 | Heating setpoint | TEMP1 (tenths) |
| 28319 | Display units | 0 °C, 1 °F |
| 28321 | Slave address | 1–99; takes effect after the reply |
| 28322 | IR remote lockout | 0 allow IR, 1 ignore IR apply |
| 28328 | Room temp source | 0 thermistor, 1 DHT22 |
| 28329 | Humidity target | % RH |
| 28420 | Modbus temp units | 0 tenths °C, 1 tenths °F |

### Other holding registers (not listed above)

These are implemented on the spare-control-logic image. Day-to-day Home Assistant dashboards usually do not need them; commissioning and bench work do.

| Addr | Content | Values / units / notes |
| --- | --- | --- |
| 28306 / 28307 | Timers (original) | Dropped: read **0**; writes accepted and ignored |
| 28312 | Auto cool setpoint (param 05) | Reads mirror of **28310**; writes ignored |
| 28313 | Auto heat setpoint (param 06) | Reads mirror of **28311**; writes ignored |
| 28314 | Heating comfort floor (param 07) | Whole °F (0 = off) |
| 28315 | Cooling hot-coil fan stop (param 08) | 0 / 1 |
| 28316 | Ultra-low fan allowed (param 09) | 0 / 1 |
| 28317 | Water valve fitted (param 10) | 0 / 1 |
| 28318 | Floor heating (param 11) | Dropped: read **0** |
| 28320 | Main controller (param 13) | Dropped: read **1** (standalone) |
| 28323 | IR remote inferred °F | Whole °F shadow used by the IR path; 0 = unknown |
| 28401 | PID Kp | × 0.01 (default **1000** = 10.00 %/°F) |
| 28402 | PID integral time | seconds (default **5**) |
| 28403 | PID derivative time | seconds (default 0 = PI) |
| 28404 | PID update interval | seconds (default 10) |
| 28405 | Fan minimum speed | rpm (default 500) |
| 28406 | Fan maximum speed | rpm (default 1600) |
| 28407 | Custom fixed fan speed | rpm (used when **28303 = 7**) |
| 28408 | Valve open threshold | tenths of °F (default 5 = 0.5 °F) |
| 28409 | Valve close threshold | tenths of °F (default 3 = 0.3 °F) |
| 28410 | Valve close delay at min fan | seconds (default 300) |
| 28411 | Valve minimum on time | seconds (default 300) |
| 28412 | Valve minimum off time | seconds (default 300) |
| 28413 | Humidity band | % RH (default 3) |
| 28414 | Dehumidify temperature floor | whole °F (default 68) |
| 28415 | Gain scheduling reference ΔT | whole °F (default **0** = off) |
| 28416 | Coil-useful on difference | whole °F (default 10) |
| 28417 | Coil-useful off difference | whole °F (default 5) |
| 28418 | Dew-point margin | tenths of °F (default 20 = 2.0 °F) |
| 28419 | Fan minimum run time | seconds (default 120) |
| 28501 | Bench override enable | 0 / 1; auto-clears after 30 min or on restart; not saved |
| 28502 | Forced valve while override on | 0 closed, 1 open (min on/off still apply) |
| 28503 | Forced fan rpm while override on | 0 = force fan off (FW470+); clamped to **28406** |
| 28504 | Status verbosity | 0 compact; 1 fill **46924–46929**; 2 also soft-UART on PB7 |
| 28505 | IR learn next key | 0 off; 1 Power; 2 Mode; 3 Fan; 4 Up; 5 Down |
| 28506 | IR pulse dump start index | 0…139 |
| 28507 | IR raw dump arm | 1 = raw tick dump mode |
| 28508 | DHT data pin select | 0 = CN6/PB0; 1 = PROG1 SWIM/PD1 (default on current images) |
| 28510–28514 | Mapped NEC cmds | Power / Mode / Fan / Up / Down |

Freeze protection and sensor faults still win while bench override is on.

### Key input registers (FC 04)

| Addr | Content | Notes |
| --- | --- | --- |
| 46801 | Room temperature | Source follows **28328** |
| 46802 | Coil temperature | TEMP1 |
| 46803 | Current fan speed code | 0 off … 6 auto |
| 46804 | Fan rpm | Measured |
| 46805 | Valve relay | 0 closed, 1 open |
| 46808 | Fan feedback fault (E0) | 0 / 1 |
| 46809 | Room sensor fault | 0 / 1 |
| 46810 | Coil sensor fault | 0 / 1 |
| 46811 | Humidity | Tenths % RH (552 = 55.2 %) |
| 46812 | DHT22 temperature | Always the external sensor; **32767** if invalid |
| 46813 | DHT22 fault | 1 = unhealthy; dehumidify locked out |
| 46901 | Firmware version | e.g. 472 |

### Other input registers (not listed above)

| Addr | Content | Notes |
| --- | --- | --- |
| 46806 | CN5 on/off relay stub | Dropped: read **0** |
| 46807 | CN3 heat-request relay stub | Dropped: read **0** |
| 46814 | PID output | % |
| 46815 | Fan target speed | rpm |
| 46816 | Room dew point | TEMP1 (tenths) |
| 46902 | Minutes since start | Wraps at 65535 |
| 46903 | Clock / HSE flag | **1** = HSE running on spare image (not reset-cause) |
| 46904 | PE2 tach pin live shadow | Live PE2 level used by tach path |
| 46905 | Room thermistor raw ADC | Averaged counts × 16 |
| 46906 | Coil thermistor raw ADC | Averaged counts × 16 |
| 46907 | PID error | Tenths of °F (sign per mode) |
| 46908 | PID proportional part | Tenths of % |
| 46909 | PID integral part | Tenths of % |
| 46910 | Valve lock / override timer | Seconds remaining (min on/off preferred; else override) |
| 46911 | Fan-blocked flags | Bit mask — see [Diagnostics](#7-diagnostics-fan-why-valve-why-and-status) |
| 46912 | Fan PWM duty | Tenths of % |
| 46913 | Tach frequency | Tenths of Hz |
| 46914 | DHT22 failed-reading count | All fail reasons |
| 46915 | Modbus OK message count | For this slave address |
| 46916 | Modbus CRC error count | |
| 46917 | EEPROM writes since start | |
| 46918 | EEPROM error flag | |
| 46919 | EEPROM load + DHT bits | Lo = EEPROM load flag; hi = bits captured last DHT try (40 = full frame) |
| 46920 | Valve Why code | See diagnostics |
| 46921 | Fan Why code | See diagnostics |
| 46922 | Status bits | See diagnostics |
| 46923 | Effective mode | Same codes as **28302** (0 auto…4 heat), after Automatic-mode selection |
| 46924 | Climate demand | Tenths of °F; **0** unless **28504 ≥ 1** |
| 46925 | Climate want | 0 / 1; verbosity-gated |
| 46926 | Valve want | 0 / 1; verbosity-gated |
| 46927 | Seconds at fan minimum | Verbosity-gated |
| 46928 | Fan run seconds | Verbosity-gated |
| 46929 | PID age seconds | Verbosity-gated |
| 46930 | Why-event sequence | Increments on each valve/fan why change |
| 46931 | Why-ring next write index | 0–7 |
| 46932–46939 | Why-event ring | Lo byte = Valve Why; hi byte = Fan Why |
| 46940 | Last IR address | Lo = addr; hi = inv |
| 46941 | Last IR command / status | Lo = cmd; hi = status (0 idle, 1 ok, 2 bad, 3 repeat, 4 learn-armed) |
| 46942 | IR frame / burst count | |
| 46943 | Live PE0 IR pin level | Idle should read **1** |
| 46944 | IR map saved / learn slot | Lo = map OK; hi = learn slot |
| 46945 | Last matched IR key | 0 Power … 4 Down, or 255 |
| 46946 | IR pulse count / fail | Lo = pulses; hi = fail reason |
| 46947 | IR leader-low ticks | |
| 46948 | IR leader-high ticks | |
| 46949–46972 | IR pulse dump window | Paged from **28506** |
| 46973 | IR bit / gap prove | Lo = bit count; hi = max half-period |
| 46974–46977 | Gree state bytes | Paired bytes 0–1 … 6–7 |
| 46978 | DHT good-read count | |
| 46979 | DHT fail: no response | |
| 46980 | DHT fail: bad checksum / range | |
| 46981 | DHT fail: incomplete bits | |
| 46982 | DHT EXTI edge count | Debug |
| 46983 | DHT pin mirror | Same meaning as **28508** |
| 46984 | SWIM / SWD state | Bit0 = SWD applied; bit1 = Power-hold skip |

### Gap reads return 0

If you read a **block** that includes unused stub addresses inside the firmware’s contiguous map (for example holding **28304**, or an unused input such as **46830**), those gaps return **0** rather than Modbus exception **02**. That matches matrix B17. Truly out-of-range addresses still raise exception **02**.

Dropped original features (timers, floor heating, remote dry-contact status, and similar) also read as **0** (or a fixed safe value). Writes to dropped holdings are often accepted and ignored (readback stays 0). Do not treat every zero as “feature disabled after a write.”

### Home Assistant tips

- Prefer polling **46801**, **46805**, **46808–46813**, and writing **28301 / 28302 / 28303 / 28310 / 28311**.
- Keep poll rates moderate. Settings save to EEPROM only when a value actually changes.
- Dehumidify mode (**28302 = 2**) is rejected with exception **03** if the DHT22 is unhealthy.
- Confirm **28420** matches how your Home Assistant templates interpret temperature registers.
- For “why is the fan / valve doing that?” poll **46920** / **46921** (and optionally the **46930–46939** ring).

---

## 7. Diagnostics: Fan Why, Valve Why, and status

These codes explain *why* the valve and fan are in their current states. They are always available over Modbus. They are meant for installers, commissioning, and Home Assistant troubleshooting — not for day-to-day occupants.

### Live why-codes

| Register | Name | Meaning |
| --- | --- | --- |
| **46920** | Valve Why | Why the water valve is open or closed |
| **46921** | Fan Why | Why the fan is running or stopped |
| **46922** | Status bits | Compact live flags |
| **46923** | Effective mode | Mode after Automatic selection (Cool / Heat / Fan / …) |

Poll example (slave **15**, USB–RS485):

```
mbpoll -a 15 -b 9600 -t 3 -r 46920 -c 4 /dev/ttyUSB0
```

### Valve Why (**46920**)

Read this when the water valve is not doing what you expect. The code is the firmware’s current reason for the valve being open or closed (priority is safety first, then off / override / lock, then climate or dehumidify).

| Code | What it means in practice |
| --- | --- |
| 0 | Power is off. The unit is not running, so the valve stays closed. |
| 1 | “Valve fitted” is cleared (parameter **10** / holding **28317** = 0). Firmware will not command the water valve on this board. |
| 2 | Mode is Fan-only (ventilating). There is no climate water control in this mode, so the valve stays closed. |
| 3 | Dehumidify is selected and humidity is already satisfied (in band / dry). The valve is closed because more drying is not needed. |
| 4 | Cool or Heat has no open demand yet. The room is still inside the deadband (it has not crossed the open threshold in **28408**), so the valve stays closed. |
| 5 | The room has crossed the close threshold (**28409**). Demand is on the satisfied / close side of the band, so the valve is closed. |
| 6 | The valve is still open, but close demand is active and Automatic fan is waiting out the fan-at-min close delay (**28410**). Once the fan has been at minimum long enough, the valve can close. |
| 7 | Freeze guard has latched. The coil got too cold, so the valve is forced closed until the coil warms enough to clear freeze. |
| 8 | Room sensor fault (**P4**). The valve is closed for safety because room temperature is not trustworthy. |
| 9 | Coil sensor fault (**P5**) while cooling or dehumidifying. The valve is closed because freeze protection cannot run without a usable coil reading. |
| 10 | Minimum off time is still counting (**28412**). The valve wants to open, but it stays locked closed until that timer finishes. |
| 11 | Minimum on time is still counting (**28411**). The valve wants to close, but it stays locked open until that timer finishes. |
| 12 | Climate demand has the valve open: the room is past the open threshold, or the valve is holding open while demand remains. |
| 13 | Bench override is forcing the valve open (**28501** + **28502** = open). Minimum on/off timers can still delay the actual relay. |
| 14 | Bench override is forcing the valve closed (**28501** + **28502** = closed). |
| 15 | Dehumidify is selected, but the room is below the temperature floor (**28414**). The valve stays closed so drying does not overcool the space. |
| 16 | Dehumidify humidity demand is active. The valve is open so chilled water can dry the air. |
| 17 | Dehumidify cannot run because the DHT22 is faulted or humidity is invalid. Firmware also switches the unit to Cool. |

### Fan Why (**46921**)

Read this when the fan is running, stopped, or stuck at an unexpected speed. The code is the firmware’s current reason for the fan command (blocked / off reasons win over run reasons).

| Code | What it means in practice |
| --- | --- |
| 0 | The fan is off because the unit is off, or the current mode has no run request. |
| 1 | A sensor fault is blocking the fan (room and/or coil path as applicable). Fix or clear the fault before expecting airflow. |
| 2 | Freeze guard has the fan off (together with freeze closing the valve in Cool / Dehumidify). |
| 3 | Coil usefulness gate: the coil is not useful yet (for example heating while the coil is still cold). The fan stays off so the unit does not blow the wrong temperature air. Watch **28416** / **28417** and coil vs room ΔT. |
| 4 | Heat or Dehumidify path with the valve closed. The fan stays off until the valve opens (no heat or drying water available). |
| 5 | Fan tach fault **E0** is latched. The live **46921** read reports **5** even if control had another provisional reason. |
| 6 | The fan is running at a fixed Fan-button speed (Low / Medium / High / Ultra-low) or at the custom rpm setting (**28407**). |
| 7 | Automatic fan is running under the PI speed loop: error from setpoint maps into a target rpm between min and max. |
| 8 | Climate Cool / Heat setpoint gate: the room has achieved the active setpoint (close side of the same band the valve uses), so fan target is **0**. Fixed speeds and Automatic fan both stop for this reason. |
| 9 | Minimum-run hold: after the fan starts, it stays at least at minimum for the min-run timer (**28419**) before it is allowed to stop for a non-safety reason. |
| 10 | Automatic fan PI is hunting or saturated (the loop is fighting limits / integral hold). Useful when speed looks stuck high or is oscillating. |
| 11 | Dehumidify dew-point gate: the coil is not cold enough relative to room dew point (**28418** margin). The fan stays off so a wet coil does not put moisture back into the room. |
| 12 | Dehumidify is actively drying at minimum rpm: valve open, humidity above target, and dew-point gate OK. |
| 13 | Bench override is forcing a fan rpm (**28501** + **28503**). Writing **0** to **28503** while override is on forces the fan off. |
| 14 | Heating comfort floor: coil is below **parameter 07** / **28314** (absolute °F). The fan stays off so the unit does not blow cold air even when coil−room ΔT looks useful. |

When **E0** is latched, the live **46921** read reports **5** even if the control path had another provisional reason.

### Status bits (**46922**)

| Bit | Mask | Meaning |
| --- | --- | --- |
| 0 | 1 | Valve on |
| 1 | 2 | Bench override active |
| 2 | 4 | Freeze latched |
| 3 | 8 | Climate want |
| 4 | 16 | Fan run |
| 5 | 32 | PID integral held |
| 6 | 64 | PID hunting |
| 7 | 128 | Safety forcing valve closed (freeze or fault) |

### Fan-blocked flags (**46911**)

These bits explain what is holding the fan off (or in a hold) even when climate would otherwise run it:

| Bit | Mask | Meaning |
| --- | --- | --- |
| 0 | 1 | Coil not useful |
| 1 | 2 | Minimum-run hold |
| 2 | 4 | Above dew-point gate (dehumidify) |
| 3 | 8 | Freeze guard |
| 4 | 16 | Sensor fault |
| 5 | 32 | Valve closed |
| 6 | 64 | Heating comfort floor (param 07 / 28314) |

### Why-event ring (**46930–46939**)

Every time Valve Why or Fan Why changes, the firmware:

1. Increments sequence **46930**.
2. Writes a ring slot at index **46931** (then advances 0…7).
3. Stores **lo byte = Valve Why**, **hi byte = Fan Why** in **46932–46939**.

Poll the ring when **46930** changes. Compact verbosity (**28504 = 0**) still fills the ring; only **46924–46929** are gated by verbosity.

Optional text console (bench clip, not required): write **28504 = 2**, clip USB–TTL **RX** to **PB7 / package pin 14** and **GND** to **PROG1 GND**, open **9600 8N1**. Lines look like `V0C F07` (hex Valve Why / Fan Why) on each change. ST-LINK is for programming only — it is not a text console.

### Other diagnostics that belong here

| Topic | Where to look |
| --- | --- |
| Panel fault codes **E0 / P4 / P5** | [Faults](#8-faults-and-safe-behavior) |
| DHT health / pin | **46811–46813**, **46914**, **46919**, **46978–46984**, **28508** |
| PID live parts | **46814**, **46907–46909** |
| IR capture / learn | **46940–46977**, **28505–28507**, **28510–28514** |
| Effective Automatic decision | **46923** |

---

## 8. Faults and safe behavior

### Panel fault codes

| Code | Meaning | Typical cause |
| --- | --- | --- |
| **P4** | Room sensor fault | Open or shorted room thermistor on **TEMP1** pins **3–4** |
| **P5** | Coil sensor fault | Open or shorted coil thermistor on **TEMP1** pins **1–2** |
| **E0** | Fan feedback fault | No valid tach on the fan path for about **3 s** (grill open or motor/tach problem) |

Priority on the digits (when Power is on): **E0**, then **P4**, then **P5**, then setpoint preview, then room temperature.

### Modbus fault flags

| Register | Flag |
| --- | --- |
| 46808 | E0 fan feedback |
| 46809 | Room sensor |
| 46810 | Coil sensor |
| 46813 | External DHT22 |

### Safe behavior (replacement firmware, through FW469+)

- After reset or power-up, outputs start **off** (valve closed, fan off) until control asks for them.
- Sensor faults and freeze protection still win over bench override registers.
- **E0:** the fan command is forced off. On current images, E0 can clear when tach returns without a reboot.
- **Freeze guard (cooling / dehumidify):** close the valve if the coil drops below about **36 °F**; allow reopen above about **41 °F**.
- **Room sensor fault (P4):** **46809 = 1**, temperature reads **32767**, valve closes, fan stops (no control without a room reading). Open or short behave the same.
- **Coil sensor fault (P5, FW469 display):** **46810 = 1**, coil temperature reads **32767**, valve closes in cooling (no freeze protection without a coil reading), fan stops.
- **DHT22 fail during dehumidify:** mode switches to Cool and **46813** sets. Matrix row **B20** (room source = DHT22 with fallback) is still deferred / not Pass-marked. Treat DHT room-source behavior as present in code but not yet campaign-closed.

**TEMP1 pin reminder:** pins **1–2** = coil (CT); pins **3–4** = room (AT). Removing the room sense line produces **P4**.

---

## 9. Flashing new firmware to an existing FCU

This section is for updating the replacement image on a board that already runs (or will run) the spare-control-logic firmware. It is docs-only guidance — flash only when the board owner has approved the exact unit and image.

### What you need

| Item | Role |
| --- | --- |
| Host PC with **SDCC** and **stm8flash** | Build `firmware/spare-control-logic` and talk to the chip |
| **ST-LINK V2** | SWIM programmer |
| Access to board header **PROG1** | Pin order **RST / GND / SWIM / +5V** |
| Safe low-voltage power | Bench: Korad **12 V / ~0.3 A** on **EC6+**. In a unit: **mains unplugged** before opening and before attaching ST-LINK |
| USB–RS485 adapter (recommended) | Confirm version on **46901** after the flash |
| Optional DHT22 harness | Unplug from **PROG1** before every flash if it shares the SWIM pin |

### Power and wiring rules

1. **Identify the board** (spare vs installed FCU) before any unlock or write.
2. **Mains unplugged** for any installed unit. Do not attach ST-LINK while the FCU is on building power.
3. Bench power: Korad **12.0 V** on **EC6+**, return on **PROG1 GND**, current limit about **0.3 A**.
4. ST-LINK wires: **SWIM / GND / RST only**.
5. **Do not** feed **PROG1 +5 V** from the ST-LINK at the same time as Korad (or unit) **12 V** on the relay / 7805 rail.
6. If a DHT22 is wired to **PROG1 SWIM** (current default pin select **28508 = 1**), **unplug the sensor from PROG1 before flashing**. A connected DHT (or a stuck-low data line) can confuse stm8flash and leave the MCU hard to recover.
7. Keep **RST** connected for recovery. SWIM + GND alone is not enough when the core is wedged.
8. After flashing, unplug ST-LINK before putting a DHT22 back on SWIM.

### First flash of an OEM (read-protected) chip

Factory images usually have read-out protection (ROP) on. A dump reads as zeros. Unlocking **erases** the original firmware permanently — there is no backup path through SWIM.

```
stm8flash -c stlinkv2 -p 'stm8s105?6' -u
```

Run unlock only with explicit approval on the named board. After unlock, load the new image with the normal write / verify / reset sequence below.

### Build and flash (already-unlocked / replacement image)

From the repo:

```
cd firmware/spare-control-logic
make
make flash
```

`make flash` runs, in order:

1. Write `build/main.ihx`
2. Verify
3. `stm8flash … -R` reset so SWIM does not leave the MCU halted

Equivalent manual commands:

```
stm8flash -c stlinkv2 -p 'stm8s105?6' -w build/main.ihx
stm8flash -c stlinkv2 -p 'stm8s105?6' -v build/main.ihx
stm8flash -c stlinkv2 -p 'stm8s105?6' -R
```

### If stm8flash will not attach

Current images delay disabling SWIM for about **2 s** after reset. Hold the front-panel **Power** button at power-up to **skip** that SWIM→GPIO handoff so the programmer can still attach. A normal reset clears that skip again.

Confirm **RST**, **GND**, and **SWIM** are on **PROG1**, the DHT is unplugged from SWIM, and only one 5 V / 12 V feed is active per the rules above.

### After the flash

1. Leave ST-LINK disconnected for normal run (or at least do not leave the MCU halted under SWIM).
2. Restore any DHT22 wiring only after programming is finished.
3. On Modbus (**9600 8N1**, default slave **15**), read **46901** and confirm it matches the image you meant to load (for example **472** on the tip described by this manual).
4. Spot-check **46801** (room), **46805** (valve), and Power / Mode LEDs against **28301** / **28302**.
5. First return of a newly flashed board to **mains** in an installed FCU should go through the project’s usual safe power-up path (dim-bulb / limited first power), not a casual breaker flip.

### What this flash does not change

EEPROM settings (setpoints, address, IR map, and similar) are separate from program flash. Still verify critical settings after a major upgrade. Bench override holdings (**28501–28504** and friends) are not saved across restart.

---

## 10. IR remote (operator notes)

Point the remote at the display. Power, Mode, Fan, temperature Up/Down, and the °C/°F control change the same live settings as the panel and Modbus.

What operators need to know:

- Each accepted remote command applies the current on/off, mode, fan, setpoint, and display units in one shot. Later presses replace that state. They do not “nudge” an old IR memory.
- Temperature Up and Down set the Cool or Heat setpoint in whole degrees Fahrenheit (the same degrees the panel uses).
- The remote’s °C/°F control changes what the panel shows. It does not by itself rewrite the stored setpoint.
- Holding **28322 = 1** ignores IR apply. Panel buttons still work.
- Clock, sleep, swing, and similar remote-only cosmetics are ignored so they do not disturb setpoints.

Bench bring-up registers (learn maps, raw IR dumps) are not part of day-to-day operation. See the control-logic README if you are capturing frames on the bench.

---

## 11. Further reading

| Document | Use when you need |
| --- | --- |
| [MXLK08 Fan Coil Firmware Spec](MXLK08%20Fan%20Coil%20Firmware%20Spec.md) | Full parameter list, control logic, complete Modbus map |
| [Appliance Control Board (MXLK08-P10) — Plain-English Guide](Appliance%20Control%20Board%20(MXLK08-P10)%20—%20Plain-English%20Guide.md) | Hardware tour, connectors, isolation, pin maps |
| [reference/Chiltrix-Modbus-protocol.md](../reference/Chiltrix-Modbus-protocol.md) | Original vendor Modbus table |
| [firmware/spare-control-logic/README.md](../firmware/spare-control-logic/README.md) | Live firmware revision notes, DHT22 hookup, IR diag, flash cautions |
| [FCU Controller Test Plan](FCU%20Controller%20Test%20Plan.md) + Test Matrix | Bench and in-unit verification |
| [bring-up/MXLK08-P10 Board Test Checklist.md](bring-up/MXLK08-P10%20Board%20Test%20Checklist.md) | Early board inspection and first-power notes |
| [docs/README.md](README.md) | Index of surviving top-level docs |
| [docs-consolidation-plan.md](docs-consolidation-plan.md) | How the documentation set should shrink over time |

OEM install detail (water temps, CX34 pairing): `reference/Chiltrix-CXI-manual.pdf`.

Developmental data (thermistor chart): `docs/bring-up/Thermistor Table.xlsx`.
