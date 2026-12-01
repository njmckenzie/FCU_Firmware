# Chiltrix / MXLK08-P10 FCU Controller: User Manual

This guide is for installers, building operators, and Home Assistant integrators.

The firmware it describes is the spare-board replacement image under `firmware/spare-control-logic`. Read register **46901** on the live unit for the current version number.

This is an operator guide. For design detail, pin maps, and bench procedures, see [Further reading](#further-reading).

---

## 1. What this controller does

The board is a hydronic fan coil unit (FCU) controller. There is no compressor on this board. A separate heat pump supplies hot or chilled water.

In normal operation the controller:

1. Reads room and coil temperatures from thermistors on connector **TEMP1**.
2. Optionally reads humidity (and a second temperature) from a DHT22 on connector **CN6**.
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
| Automatic | Cool and Heat LEDs flash in turn | Uses the Cool and Heat setpoints. Panel setpoint edit is disabled |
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

Modbus temperature encoding is separate (holding **28420**). See [Modbus](#5-modbus-overview-for-home-assistant).

---

## 3. How fan speed is selected in Auto mode

Two different “Auto” choices matter. Do not mix them up:

1. **Automatic mode** (the M-button climate mode) chooses whether the unit behaves as Cool or Heat from the room temperature and the Cool / Heat setpoints.
2. **Automatic fan** (the Fan-button speed setting) chooses how hard the fan runs while Cool or Heat is active.

This section is about **Automatic fan**.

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

## 4. Settings menu (operators)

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

## 5. Modbus overview for Home Assistant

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

Many tuning registers (**28401** and up) exist for PI gains, fan rpm limits, valve timing, and dehumidify bands. See the firmware spec for the full list. They are for commissioning, not day-to-day Home Assistant dashboards.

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
| 46901 | Firmware version | e.g. 469 |

### Gap reads return 0

If you read a **block** that includes unused stub addresses inside the firmware’s contiguous map (for example holding **28304**, or an unused input such as **46830**), those gaps return **0** rather than Modbus exception **02**. That matches matrix B17. Truly out-of-range addresses still raise exception **02**.

Dropped original features (timers, floor heating, remote dry-contact status, and similar) also read as **0** (or a fixed safe value). Writes to dropped holdings are often accepted and ignored (readback stays 0). Do not treat every zero as “feature disabled after a write.”

### Home Assistant tips

- Prefer polling **46801**, **46805**, **46808–46813**, and writing **28301 / 28302 / 28303 / 28310 / 28311**.
- Keep poll rates moderate. Settings save to EEPROM only when a value actually changes.
- Dehumidify mode (**28302 = 2**) is rejected with exception **03** if the DHT22 is unhealthy.
- Confirm **28420** matches how your Home Assistant templates interpret temperature registers.

---

## 6. Faults and safe behavior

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

### Safe behavior (replacement firmware, through FW469)

- After reset or power-up, outputs start **off** (valve closed, fan off) until control asks for them.
- Sensor faults and freeze protection still win over bench override registers.
- **E0:** the fan command is forced off. On current images, E0 can clear when tach returns without a reboot.
- **Freeze guard (cooling / dehumidify):** close the valve if the coil drops below about **36 °F**; allow reopen above about **41 °F**.
- **Room sensor fault (P4):** **46809 = 1**, temperature reads **32767**, valve closes, fan stops (no control without a room reading). Open or short behave the same.
- **Coil sensor fault (P5, FW469 display):** **46810 = 1**, coil temperature reads **32767**, valve closes in cooling (no freeze protection without a coil reading), fan stops.
- **DHT22 fail during dehumidify:** mode switches to Cool and **46813** sets. Matrix row **B20** (room source = DHT22 with fallback) is still deferred / not Pass-marked. Treat DHT room-source behavior as present in code but not yet campaign-closed.

**TEMP1 pin reminder:** pins **1–2** = coil (CT); pins **3–4** = room (AT). Removing the room sense line produces **P4**.

---

## 7. IR remote (operator notes)

Point the remote at the display. Power, Mode, Fan, temperature Up/Down, and the °C/°F control change the same live settings as the panel and Modbus.

What operators need to know:

- Each accepted remote command applies the current on/off, mode, fan, setpoint, and display units in one shot. Later presses replace that state. They do not “nudge” an old IR memory.
- Temperature Up and Down set the Cool or Heat setpoint in whole degrees Fahrenheit (the same degrees the panel uses).
- The remote’s °C/°F control changes what the panel shows. It does not by itself rewrite the stored setpoint.
- Holding **28322 = 1** ignores IR apply. Panel buttons still work.
- Clock, sleep, swing, and similar remote-only cosmetics are ignored so they do not disturb setpoints.

Bench bring-up registers (learn maps, raw IR dumps) are not part of day-to-day operation. See the control-logic README if you are capturing frames on the bench.

---

## 8. Further reading

| Document | Use when you need |
| --- | --- |
| [MXLK08 Fan Coil Firmware Spec](MXLK08%20Fan%20Coil%20Firmware%20Spec.md) | Full parameter list, control logic, complete Modbus map |
| [Appliance Control Board (MXLK08-P10) — Plain-English Guide](Appliance%20Control%20Board%20(MXLK08-P10)%20—%20Plain-English%20Guide.md) | Hardware tour, connectors, isolation, pin maps |
| [reference/Chiltrix-Modbus-protocol.md](../reference/Chiltrix-Modbus-protocol.md) | Original vendor Modbus table |
| [firmware/spare-control-logic/README.md](../firmware/spare-control-logic/README.md) | Live firmware revision notes, DHT22 hookup, IR diag |
| [FCU Controller Test Plan](FCU%20Controller%20Test%20Plan.md) + Test Matrix | Bench and in-unit verification |
| [bring-up/MXLK08-P10 Board Test Checklist.md](bring-up/MXLK08-P10%20Board%20Test%20Checklist.md) | Early board inspection and first-power notes |
| [docs/README.md](README.md) | Index of surviving top-level docs |
| [docs-consolidation-plan.md](docs-consolidation-plan.md) | How the documentation set should shrink over time |

OEM install detail (water temps, CX34 pairing): `reference/Chiltrix-CXI-manual.pdf`.

Developmental data (thermistor chart): `docs/bring-up/Thermistor Table.xlsx`.
