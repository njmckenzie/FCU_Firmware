# Chiltrix / MXLK08-P10 FCU Controller: User Manual

Draft for installers, building operators, and Home Assistant integrators.  
Firmware target: spare-board replacement image under `firmware/spare-control-logic` (see register **46901** for the live version number).

This is an operator guide. For full design detail, pin maps, and bench procedures, use the documents listed under [Further reading](#further-reading).

---

## 1. What this controller does

The board is a **hydronic fan coil unit (FCU) controller**. There is no compressor on this board. A separate heat pump supplies hot or chilled water.

In normal operation the controller:

1. Reads **room** and **coil** temperatures from thermistors on connector **TEMP1**.
2. Optionally reads **humidity** (and a second temperature) from a DHT22 on connector **CN6**.
3. Compares room temperature to the active setpoint (from the front panel, IR remote, or Modbus).
4. Opens or closes the water valve through relay **RLY1** (OUT1 powers an external 24 V valve transformer).
5. Sets the brushless DC fan speed through connector **CN2**.
6. Updates the front-panel display (board **MXLK04-D10** on cable **CN1** / display **CN8**).
7. Answers **Modbus RTU** on the RS-485 terminal block (**GND / 485A / 485B / +12V**).

**Board IDs (hardware):** PCB MXLK08-P10; common labels include 95005-310701 / 35005-310586.

**Unknown / not covered here:** full mains wiring diagrams, heat-pump outdoor reset curves, and brand-specific install manuals. Use the Chiltrix CXI install manual for plumbing and water temperatures.

---

## 2. Display and front panel

The display board has a **2-digit** readout, mode and fan LEDs, five buttons, a buzzer, and an IR receiver (**REC1**).

### Buttons (main screen)

| Button | Silkscreen / role | Main-screen action |
| --- | --- | --- |
| Power | SW5 | Start or stop the unit. Also saves and exits the settings menu. |
| M | SW3 | Steps through modes. Hold about **10 s** to enter settings. |
| Fan | SW4 | Steps fan speeds (when the mode allows). |
| Up | SW1 | First press shows the setpoint; further presses raise it. |
| Down | SW2 | First press shows the setpoint; further presses lower it. |

Setpoint edit applies in **Cool** and **Heat** only. It is ignored in Auto, Fan-only, and Dehumidify, and while Power is off. After idle (about **8 s** on the panel), the digits return to room temperature.

When Power is off, the digits and panel LEDs stay blank. Settings menu screens still light if you enter them.

### Modes

| Mode | Panel cues | Notes |
| --- | --- | --- |
| Cooling | Cool LED steady | Setpoint adjustable |
| Heating | Heat LED steady | Setpoint adjustable |
| Automatic | Cool and Heat LEDs flash in turn | Uses cool/heat setpoints; panel setpoint edit disabled |
| Ventilating (fan only) | Cool and Heat LEDs off | No auto fan; setpoint not adjustable |
| Dehumidifying | Cool LED on ~2 s, off ~1 s | Needs a healthy DHT22; fan gated by humidity and dew point |

### Fan speeds

| Setting | Indicator |
| --- | --- |
| High | High LED steady |
| Medium | Medium LED steady |
| Low | Low LED steady |
| Automatic | High / Medium / Low LEDs chase in turn |
| Ultra-low | No dedicated LED (used by auto / dehumidify logic) |

**Climate fan setpoint gate:** in Cool, Heat, and Auto (when those modes are actively heating or cooling), the fan runs only while there is setpoint demand. When the room has reached the active setpoint (close side of the valve hysteresis), the fan target goes to **0**, including fixed Low/Med/High. Fan-only mode is unchanged. Dehumidify uses humidity and dew-point gates instead.

### Display units (°C / °F)

Parameter **12** (Modbus holding **28319**) selects what the **panel** shows: `0` = °C, `1` = °F (default).  
Modbus temperature encoding is separate (holding **28420**). See [Modbus](#4-modbus-overview-for-home-assistant).

---

## 3. Settings menu (operators)

1. Hold **M** for about **10 seconds**. The display shows parameter **01** (some original units with serial prefix `242` ask for password `66` first; confirm on your unit if you see that).
2. Use **Up** / **Down** to choose parameter **01–20** (and newer numbers if present).
3. Press **M** to view the value.
4. Use **Up** / **Down** to change it.
5. Press **M** to save that value and return to the parameter number.
6. Press **Power** on a parameter number to exit and keep saved changes.
7. Press **Power** while a value is shown to exit without saving that edit (per original CXI behavior).
8. After about **20 s** with no presses, the menu times out and returns to the main screen.

Values live in EEPROM and survive power loss. Bench checks (matrix B14–B16) confirmed: M-save updates the matching Modbus register; Power while a value is shown discards that edit; a changed heat setpoint still reads correctly after a power cycle; writing **28321** changes the slave address after the reply (default **15**).

### Parameters that matter most for operators

| No. | Name | Typical use |
| --- | --- | --- |
| 01 / 02 | Setpoint upper / lower limit | Clamp what users can request |
| 03 / 04 | Cooling / heating target | Normal Cool and Heat setpoints |
| 07 | Heating fan-start coil temp | Comfort floor so heating does not blow cold air (see firmware notes if coil-usefulness replaced this) |
| 08 | Cooling hot-coil fan stop | Optional stop if coil is too warm for cooling |
| 09 | Ultra-low fan | Allow very low auto-fan step |
| 10 | Water valve fitted | Must be **1** if RLY1 should drive a valve |
| 12 | Display units | Panel °C vs °F (**28319**) |
| 14 | Address | Modbus slave address (**28321**), default **15** |
| 15 | Keypad / IR lock | On this firmware, **28322** is IR remote lockout; panel buttons still work |
| 21 | Room temperature source | `0` = TEMP1 room thermistor, `1` = DHT22 (falls back on fault) |
| 22 | Humidity target | Dehumidify RH target (%), also **28329** |

Parameters **05** and **06** (auto-mode separate targets) are unused in the replacement firmware: Auto uses **03** / **04**. Writes to the matching Modbus mirrors are ignored.

**Unknown:** exact password / keypad-lock behavior for parameters **16–19** on the replacement image. Treat as “check on unit” until verified.

---

## 4. Modbus overview for Home Assistant

### Link settings

| Setting | Value |
| --- | --- |
| Protocol | Modbus RTU over RS-485 |
| Baud | **9600** |
| Framing | **8N1** (8 data, no parity, 1 stop) |
| Slave address | Parameter **14** / holding **28321** (default **15**) |
| Function codes | **03** read holding, **04** read input, **06** write single, **16** write multiple |

Register numbers on the wire are the addresses in the tables below (not offset by one). Confirmed on the original unit.

### Temperature encoding

| Topic | Behavior |
| --- | --- |
| Holding **28420** | `1` (default) = Modbus temperatures in **tenths of °F** (724 = 72.4 °F). `0` = tenths of °C like the original Chiltrix map. |
| Holding **28319** | Panel display units only. Does **not** change Modbus scaling. |
| Faulty sensor | Temperature registers report **32767**. |
| Setpoints **28310** / **28311** | Stored as whole °F; over Modbus they appear as tenths (720 = 72 °F). Writes round to whole °F. |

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

Many tuning registers (**28401** and up) exist for PID, fan rpm limits, valve timing, and dehumidify bands. See the firmware spec for the full list. They are intended for commissioning, not day-to-day HA dashboards.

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
- Confirm **28420** matches how your HA templates interpret temperature registers.

---

## 5. Faults and safe behavior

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
- **E0:** fan command is forced off. On current images, E0 can clear when tach returns without requiring a reboot.
- **Freeze guard (cooling / dehumidify):** close the valve if the coil drops below about **36 °F**; allow reopen above about **41 °F**.
- **Room sensor fault (P4):** **46809 = 1**, temperature reads **32767**, valve closes, fan stops (no control without a room reading). Open or short behave the same.
- **Coil sensor fault (P5, FW469 display):** **46810 = 1**, coil temperature reads **32767**, valve closes in cooling (no freeze protection without a coil reading), fan stops.
- **DHT22 fail during dehumidify:** mode switches to cool and **46813** sets. Matrix row **B20** (room source = DHT22 with fallback) is still deferred / not Pass-marked; treat DHT room-source behavior as present in code but not yet campaign-closed.

**TEMP1 pin reminder:** pins **1–2** = coil (CT); pins **3–4** = room (AT). Removing the room sense line produces **P4**.

---

## 6. IR remote (operator notes)

The display IR receiver feeds **PE0 / package pin 36** on the STM8. The supported remote path is a **Gree-like** state frame used by the bench remote, not a deep protocol archaeology guide.

What operators need to know (stateless apply from FW467 onward):

1. Point the remote at the display. Power, Mode, Fan, and temperature Up/Down change the same live settings as the panel and Modbus.
2. On each valid Gree frame, the absolute Fahrenheit setpoint is `°F = (b4 & 0x3F) + 60` (byte **b4** bit7 must be set). The frame is rejected unless the **b1** °C nibble matches `trunc((°F − 32) × 5 / 9)`.
3. Panel **°C / °F** follows **b4 bit6** on that same frame: bit6 **1** → panel °C, bit6 **0** → panel °F (`units_f = !bit6`). Units stick with the bit; flipping units does not rewrite the setpoint by itself.
4. Holding **28322** = 1 ignores IR apply. Panel buttons still work.
5. Clock, sleep, swing, and similar remote-only cosmetics are ignored so they do not disturb setpoints.

**Unknown / advanced:** NEC learn map registers (**28505**, **28510–28514**) and IR diagnostic inputs (**46940+**) are for bench bring-up. See the control-logic README, not this manual.

---

## 7. Further reading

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
