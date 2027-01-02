# Chiltrix / MXLK08-P10 FCU Controller: User Manual

This guide is for installers, building operators, and Home Assistant integrators.

The firmware it describes is the spare-board replacement image under `firmware/spare-control-logic`. This manual matches that image at version **490**. On a live unit, read register **46901** to see which version is actually running.

This is an operator guide. For design detail, pin maps, and bench procedures, see [Further reading](#12-further-reading).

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
| Power | SW5 | Press it to start or stop the unit. It also saves the settings menu and leaves that menu. |
| M | SW3 | Press it to step through the modes. Hold it for about 10 seconds to open the settings menu. |
| Fan | SW4 | Press it to step through the fan speeds when the mode allows a speed change. |
| Up | SW1 | The first press shows the setpoint. Further presses raise it. |
| Down | SW2 | The first press shows the setpoint. Further presses lower it. |

You can edit the setpoint in **Cool** and **Heat** only. The panel ignores setpoint edits in Auto, Fan-only, and Dehumidify, and while Power is off.

After about **8 s** with no presses, the digits return to room temperature.

When Power is off, the digits and panel LEDs stay blank. Settings menu screens still light if you enter them.

### Modes

| Mode | Panel cues | Notes |
| --- | --- | --- |
| Cooling | The Cool lamp stays on at full brightness. | You can change the setpoint. |
| Heating | The Heat lamp stays on at full brightness. | You can change the setpoint. |
| Automatic | The Cool lamp and the Heat lamp take turns, about twice a second. | The unit uses the Cool and Heat setpoints. You cannot change the setpoint from the panel. See [Automatic mode](#3-how-automatic-mode-works). |
| Ventilating (fan only) | The Cool lamp and the Heat lamp both glow at about one quarter of full brightness. | The water valve stays closed. You cannot change the setpoint. |
| Dehumidifying | The Cool lamp is on for about 2 seconds, then off for about 1 second. | This mode needs a healthy DHT22. The fan follows the humidity and dew-point rules in [section 4](#4-how-fan-speed-is-selected-in-automatic-fan). |

**Automatic mode** picks Cool or Heat from the Cool setpoint (parameter **03**) and the Heat setpoint (parameter **04**). Separate Auto-mode targets (old parameters **05** / **06**) are unused.

### Fan speed labels on the panel

| Setting | Indicator |
| --- | --- |
| High | The High lamp stays on at full brightness. |
| Medium | The Medium lamp stays on at full brightness. |
| Low | The Low lamp stays on at full brightness. |
| Automatic | The High, Medium, and Low lamps take turns. That pattern means Automatic fan. It is not a stepped speed. |
| Ultra-low | The High, Medium, and Low lamps all glow together at about one quarter of full brightness. |

Ultra-low is a step on the Fan button. Its Modbus code is **28303 = 1**, and the fan runs at 500 rpm unless the minimum speed setting is higher. A custom speed set only from Modbus (**28303 = 7**) does not light a speed lamp.

### How the digits and lamps are scanned

The panel lights one digit, then the lamp group, then the other digit. Each of those stays on for about 1 millisecond, and the whole scan repeats about every 4 milliseconds. The scan is meant to look steady.

On the main screen, the three small room lamps stay at full brightness while the unit is on. The dim lamps above are about one quarter as bright as a lamp at full brightness. That quarter brightness has been in the spare image since version 477.

When you change the mode or the fan speed, the controller saves the new setting. The digits and lamps keep scanning during that save, so the panel should not strobe or go dark. That save behavior has been in the spare image since version 478. The faster scan has been in the spare image since version 479.

### Display units (°C / °F)

Parameter **12** (Modbus holding **28319**) selects what the **panel** shows: `0` = °C, `1` = °F (default).

Modbus temperature encoding is separate (holding **28420**). See [Modbus](#7-modbus-overview-for-home-assistant).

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

- The **valve** opens when the room is past the active setpoint by the open threshold (holding **28408**, default **0.5 °F**), with minimum on/off times (**28411** / **28412**). With a **fixed** fan speed, the valve closes on the close threshold (holding **28409**). With **Automatic fan**, the valve is requested open as soon as the fan is not satisfied, including a restart that is only **0.1 °F** short of the setpoint. The valve stays open while the steady fan speed is above zero, including at the setpoint and a little past it. Once Automatic fan is satisfied, the valve closes after the close delay (holding **28410**). The room does not have to stay past the close threshold for that close. If the minimum off time is still holding the valve closed, Automatic fan stays off until the valve can open.
- The **fan** follows the Fan-button setting (fixed speed or Automatic fan). In Cool / Heat / Automatic (while effectively cooling or heating), a **fixed** speed still stops when the room has achieved the active setpoint. **Automatic fan** settles toward a steady speed near that setpoint, then stops when the room is satisfied. See [Automatic fan](#4-how-fan-speed-is-selected-in-automatic-fan).
- Freeze protection, coil usefulness, and sensor faults still win over climate demand.

So Automatic mode is a Cool/Heat selector, not a separate control algorithm. Between the Cool and Heat setpoints the valve is usually closed. A fixed fan speed stays off there. Automatic fan also stays off after its satisfied stop, which is the usual case in that middle band.

### Panel cues while Automatic is selected

- Cool and Heat LEDs keep flashing in turn on the main screen. That means “Automatic mode is selected,” not which effective action is live.
- Use Modbus **46923** (effective mode) and the why-codes in [Diagnostics](#8-diagnostics-fan-why-valve-why-and-status) if you need to see the live Cool / Heat / Fan decision.

---

## 4. How fan speed is selected in Automatic fan

This section is about **Automatic fan** (Fan-button speed = Automatic / Modbus **28303 = 6**), not Automatic climate mode.

### What Automatic fan does

When the fan setting is **Automatic**, the controller runs a PI (proportional–integral) loop on the room temperature about every **10 seconds**.

The loop’s output is a demand from **0 % to 100 %**. That demand maps in a straight line to fan speed between the configured minimum and maximum rpm (defaults **500** and **1600**).

In practice, these things follow:

- A larger temperature error (room farther from the active setpoint) raises fan speed.
- As the room approaches the setpoint, fan speed falls instead of staying high. That slower approach helps keep the room from overshooting.
- A start begins at the minimum speed. The fan then climbs only as the loop asks for more air.
- Near the setpoint, Automatic fan can stay on and settle at the speed that holds the setpoint. The room may swing a little around that setpoint.
- While the room is still away from the setpoint, stored demand grows from the error. At the setpoint, stored demand holds. If the room goes past the setpoint, stored demand falls.
- Automatic fan stops when the room is past the setpoint by the close threshold, holding **28409**, default **0.3 °F**, and total demand has stayed at **0** for **2 minutes**. It also stops at once if the room goes a full **1.0 °F** past the setpoint. While it is stopped this way, the target speed and stored demand stay at **0**.
- After that stop, Automatic fan starts again when the room is at least **0.1 °F** short of the setpoint. At a **68 °F** heat setpoint, **68.0 °F** stays off and **67.9 °F** restarts. Cool uses the same gap on the other side. The restart begins at the minimum speed, and the valve is requested open at the same time. The restart does not wait for holding **28408**. If the minimum off time is still holding the valve closed, the fan stays off and stored demand stays **0** until the valve can open. Faults, freeze protection, the comfort floor, and an unuseful coil still stop the fan sooner.

Heating and cooling use opposite error signs, so the same loop works in both directions.

You will see the High / Medium / Low LEDs chase while Automatic fan is selected. That chase means “Auto,” not a literal stepped speed.

That room-temperature loop is the **outer loop**. It only chooses the target speed. A second **inner loop** then drives the fan to that target. The demand, stored-demand rules, valve hold, faults, and the difference from fixed speeds are in [Outer fan loop](outer-fan-loop.md). Both loops are also described in [Tuning the two fan loops](#5-tuning-the-two-fan-loops).

### Fixed speeds vs Automatic fan

| Fan setting | What the controller does |
| --- | --- |
| Ultra-low, Low, Medium, or High | The fan runs at that fixed speed while climate demand allows it. |
| Automatic | The fan speed moves continuously between the minimum and the maximum, following the PI loop. |
| Custom (Modbus **28303 = 7**) | The fan runs at the speed in holding **28407** while climate demand allows it. |

Fixed speeds still stop when the room has achieved the active setpoint. Automatic fan uses the satisfied stop described above.

### When the fan stops (climate setpoint gate)

In **Cool**, **Heat**, and **Automatic mode** (while it is effectively cooling or heating), a **fixed** fan speed runs only while the room still needs climate action.

When the room has achieved the active setpoint (the close side of the same open/close band the valve uses), a fixed speed target goes to **0**. That stop applies to:

- Fixed Low / Medium / High / Ultra-low
- Custom rpm

Automatic fan uses the satisfied stop described above. It does not stop on the close threshold alone. The close threshold starts the 2-minute wait only after total demand has fallen to **0**. A full degree past the setpoint still stops it at once.

There is no Cool path that keeps a fixed fan at minimum after the valve closes just because the room is satisfied.

**Exceptions:**

- **Fan-only (ventilating):** the fan keeps running at the selected fixed speed. The climate setpoint gate does not apply.
- **Dehumidify:** the fan does **not** follow the Cool/Heat setpoint gate. It uses humidity and dew-point rules instead (see below).

### Other reasons the fan may stay off

Even when the fan would otherwise run, it can stay off (or briefly hold at minimum) for safety and comfort:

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

## 5. Tuning the two fan loops

The fan uses two loops. They do different jobs.

The **outer loop** decides the target speed. It runs only when the fan setting is Automatic. About every 10 seconds it looks at how far the room is from the setpoint and picks a demand from 0 to 100 percent. That demand becomes a target speed between the minimum and maximum rpm.

The **inner loop** makes the fan reach that target. It runs whenever the fan is on, including Low, Medium, High, and Ultra-low. About every tenth of a second it compares the measured speed with the target and adjusts the motor drive.

Fixed speeds skip the outer loop. The target is simply 500, 1000, 1300, or 1600 rpm. A custom speed does the same. The inner loop still runs. A fuller description of the outer loop is in [Outer fan loop](outer-fan-loop.md).

These settings are changed from Modbus. They are saved, so they stay after a power cycle. The numbers below are the firmware defaults. A unit that has already been tuned may show different saved values. The register list is in [Modbus](#7-modbus-overview-for-home-assistant).

### Outer loop

| Setting | What it does | Default |
| --- | --- | --- |
| **28401** Kp | How hard the fan demand reacts to each degree the room is off the setpoint. A larger number raises the proportional part sooner, and it also makes each stored-demand step larger. Changing Kp does not rescale the stored demand already saved. | 20.00 percent per °F |
| **28402** integral time | How quickly stored demand changes while the room is off the setpoint. A smaller number changes it faster. The same setting is used when the room is past the setpoint. 0 sets stored demand to 0 and leaves proportional demand only. | 900 seconds |
| **28403** derivative | Saved and readable. It has no effect on the demand. | 0 |
| **28404** update interval | How often the outer loop takes a new room reading. | 10 seconds |
| **28405** / **28406** | Lowest and highest Automatic-fan speed. | 500 and 1600 rpm |
| **28415** gain reference | Optional. Leave it at 0 unless you are doing a bench tune. | 0, off |

Watch **46814** for the outer-loop demand, **46907** for the temperature error, and **46815** for the target speed.

If Automatic fan stays high after the room is close to the setpoint, the integral time may be too short, or Kp may be too large. If the room takes a long time to settle and the fan stays timid, Kp may be too small, or the integral time may be too long. As the room approaches, the fan should slow. If the room goes past the setpoint, stored demand should fall. At the setpoint, the fan should stay on at the speed that holds that setpoint. After the room stays past the close threshold and demand has been **0** for **2 minutes**, the fan should stop.

A unit updated from the previous firmware keeps its other saved climate settings. If that unit still had the old defaults, Kp 10 and Ti 5 seconds, this firmware loads the new defaults. Any other saved Kp is kept, and the saved Ti is multiplied by 10. If the unit is later returned to older firmware, that older firmware rejects the new saved climate image and loads its own climate defaults.

### Inner loop

The inner loop starts from a **seed**. The seed is the motor drive that usually produces that speed. If the measured speed is then off the target, the loop trims the drive.

| Setting | What it does | Default |
| --- | --- | --- |
| **28429** to **28432** | Seed drive at 500, 1000, 1300, and 1600 rpm. Speeds in between use a straight line between the two nearest seeds. | 25.6, 37.8, 44.8, and 54.3 percent |
| **28421** Kp | How much the drive changes for each rpm of error. A larger number corrects faster and also follows the rpm reading more closely. The register stores 1.00 as 100. | 1.00 |
| **28422** integral divisor | How strongly leftover speed error trims the drive. A larger number trims more slowly. 0 turns this part off. | 64 |
| **28423** deadband | When the speed is this close to the target, the slow trim eases back toward zero. | 25 rpm |
| **28424** loop time | How often the inner loop runs. | 100 ms |
| **28425** duty floor | Lowest drive while the fan is running. | 10.0 percent |
| **28426** tach average | How many tach pulses are averaged before the speed is published. A larger number makes the speed reading steadier and slower to notice a change. | 8 |
| **28427** slew | Largest drive change per loop step. 0 means no limit. | 0 |
| **28428** restore | Write 1 to put the inner-loop settings and seeds back to these defaults. | — |

Watch **46815** for the target, **46804** for the measured speed, and **46912** for the motor drive.

If the fan sits a little off the target and stays there, the seed for that speed is probably wrong. Change the seed first. If the drive keeps jumping while the fan sounds steady, the inner loop is chasing the speed reading. Lower Kp, raise the integral divisor, or average more tach pulses.

The measured speed can step by about 12 rpm at Low and about 32 rpm at High. The tach is timed in whole milliseconds, so the reading can move even when the fan itself is steady.

Change one setting at a time, and watch the fan for a minute or two before the next change.

---

## 6. Settings menu (operators)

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
| 21 | Room temperature source | `0` = TEMP1 room thermistor, `1` = DHT22. While this is `1` and the DHT22 is healthy, a missing or faulted room thermistor does not raise **P4**. The unit keeps running, and room temperature follows the DHT22. If the DHT22 is disconnected or fails, the unit uses the internal room sensor for control, and the setting itself stays at `1`. If that thermistor is also missing or faulted, the unit shows **P4**, closes the valve, and stops the fan. After the DHT22 is reconnected and healthy, room temperature returns to the DHT22. If the room stays on the internal sensor, set parameter **21** or Modbus **28328** back to `1`. Connecting the sensor does not change that setting. While this is `0`, a missing room thermistor still shows **P4**. |
| 22 | Humidity target | Dehumidify RH target (%), also **28329** |

Parameters **05** and **06** (separate Auto-mode targets) are unused. Automatic mode uses **03** / **04**. Writes to the matching Modbus mirrors are ignored.

**Unknown:** exact password / keypad-lock behavior for parameters **16–19** on the replacement image. Treat as “check on unit” until verified.

---

## 7. Modbus overview for Home Assistant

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
| Holding **28420** | The default is 1. Temperatures are then in tenths of a degree Fahrenheit, so 724 means 72.4 °F. A value of 0 means tenths of a degree Celsius, which matches the original Chiltrix map. |
| Holding **28319** | This chooses what the panel shows. It does not change how temperatures are scaled on Modbus. |
| Faulty sensor | A faulty sensor makes the temperature registers read 32767. |
| Setpoints **28310** / **28311** | These setpoints are stored as whole degrees Fahrenheit. On Modbus they appear as tenths, so 720 means 72 °F. A write is rounded to a whole degree Fahrenheit. |

### Key holding registers (FC 03 / 06 / 16)

| Addr | Content | Values / units |
| --- | --- | --- |
| 28301 | On / off | 0 means off. 1 means on. |
| 28302 | Mode | 0 is automatic, 1 is cool, 2 is dehumidify, 3 is fan only, and 4 is heat. |
| 28303 | Fan speed | 1 is ultra-low, 2 is low, 3 is medium, 4 is high, 6 is automatic, and 7 is a custom speed from **28407**. |
| 28308 / 28309 | Max / min setpoint limits | The limits are whole degrees Fahrenheit, or Celsius when **28420** is 0. |
| 28310 | Cooling setpoint | The value is in tenths. 720 means 72 °F when **28420** is 1. |
| 28311 | Heating setpoint | The value is in tenths. 680 means 68 °F when **28420** is 1. |
| 28319 | Display units | 0 means Celsius on the panel. 1 means Fahrenheit on the panel. |
| 28321 | Slave address | The address can be 1 through 99. The new address is used after this reply. |
| 28322 | IR remote lockout | 0 allows infrared commands. 1 ignores them. The panel buttons still work. |
| 28328 | Room temp source | 0 uses the room thermistor. 1 uses the DHT22. While this is 1 and the DHT22 is healthy, a missing or faulted room thermistor does not raise **P4**. Room temperature then follows the DHT22. If the DHT22 is disconnected or fails, control falls back to the internal thermistor and this setting stays at 1. If that thermistor is also missing or faulted, the unit shows **P4**, closes the valve, and stops the fan. After the DHT22 is reconnected and healthy, room temperature returns to the DHT22. If it does not, write **28328 = 1**. Connecting the sensor does not select it. While this is 0, a missing room thermistor still shows **P4**. |
| 28329 | Humidity target | The target is a percent relative humidity. |
| 28420 | Modbus temp units | 0 means tenths of a degree Celsius. 1 means tenths of a degree Fahrenheit. |

### Other holding registers (not listed above)

These are implemented on the spare-control-logic image. Day-to-day Home Assistant dashboards usually do not need them; commissioning and bench work do.

| Addr | Content | Values / units / notes |
| --- | --- | --- |
| 28306 / 28307 | Timers (original) | These registers are not used. A read returns 0. A write is accepted and then ignored. |
| 28312 | Auto cool setpoint (param 05) | A read returns the same value as **28310**. A write is ignored. |
| 28313 | Auto heat setpoint (param 06) | A read returns the same value as **28311**. A write is ignored. |
| 28314 | Heating comfort floor (param 07) | The value is a whole number of degrees Fahrenheit. 0 turns this limit off. |
| 28315 | Cooling hot-coil fan stop (param 08) | The menu stores 0 or 1. The spare image does not use this value to stop the fan. |
| 28316 | Ultra-low fan allowed (param 09) | The menu stores 0 or 1. The Fan button can still select ultra-low either way. |
| 28317 | Water valve fitted (param 10) | 0 means no valve is fitted. 1 means a valve is fitted. |
| 28318 | Floor heating (param 11) | This register is not used. A read returns 0. |
| 28320 | Main controller (param 13) | This register is not used. A read returns 1, which means standalone. |
| 28323 | IR remote inferred °F | This is the whole-degree Fahrenheit value the infrared path is using. 0 means it is unknown. |
| 28401 | PID Kp | Divide the register by 100. The default is 2000, which means 20.00 percent per degree Fahrenheit. |
| 28402 | PID integral time | The time is in seconds. The default is 900 seconds. 0 sets stored demand to 0. |
| 28403 | PID derivative time | The time is in seconds. The default is 0. The value is saved and can be read back. It has no effect on the demand. |
| 28404 | PID update interval | The interval is in seconds. The default is 10 seconds. |
| 28405 | Fan minimum speed | The speed is in revolutions per minute. The default is 500. |
| 28406 | Fan maximum speed | The speed is in revolutions per minute. The default is 1600. |
| 28407 | Custom fixed fan speed | The speed is in revolutions per minute. It is used when **28303** is 7. |
| 28408 | Valve open threshold | The threshold is in tenths of a degree Fahrenheit. The default is 5, which means 0.5 °F. Fixed fan speeds still start on this threshold. Automatic fan restarts at 0.1 °F short of the setpoint and does not use this holding for that restart. |
| 28409 | Valve close threshold | The threshold is in tenths of a degree Fahrenheit. The default is 3, which means 0.3 °F. |
| 28410 | Valve close delay | The delay is in seconds. The default is 300 seconds. Automatic fan keeps the valve open while the fan speed is above zero. Once Automatic fan is satisfied, this delay holds the valve open before it closes. |
| 28411 | Valve minimum on time | The time is in seconds. The default is 300 seconds. |
| 28412 | Valve minimum off time | The time is in seconds. The default is 300 seconds. |
| 28413 | Humidity band | The band is in percent relative humidity. The default is 3. |
| 28414 | Dehumidify temperature floor | The floor is a whole number of degrees Fahrenheit. The default is 68. |
| 28415 | Gain scheduling reference | The reference is a whole number of degrees Fahrenheit. The default is 0, which turns gain scheduling off. |
| 28416 | Coil-useful on difference | The difference is a whole number of degrees Fahrenheit. The default is 10. |
| 28417 | Coil-useful off difference | The difference is a whole number of degrees Fahrenheit. The default is 5. |
| 28418 | Dew-point margin | The margin is in tenths of a degree Fahrenheit. The default is 20, which means 2.0 °F. |
| 28419 | Fan minimum run time | The time is in seconds. The default is 120 seconds. |
| 28420 | Modbus temperature units | 0 sends tenths of a degree Celsius. 1 sends tenths of a degree Fahrenheit. The default is 1. |
| 28421 | Inner fan Kp | Divide the register by 100. The default is 100, which means 1.00 tenth of a percent of duty per rpm of error. |
| 28422 | Inner fan Ki divisor | The integral term is divided by this number. A larger number is a weaker integral. 0 turns the integral off. The default is 64. |
| 28423 | Inner fan deadband | The deadband is in revolutions per minute. Inside this band the integral bleeds toward zero. Proportional still uses the full error. The default is 25. |
| 28424 | Inner fan loop time | The time is in milliseconds. The default is 100. |
| 28425 | Inner fan duty floor | The floor is in tenths of a percent. The default is 100, which means 10.0 percent. |
| 28426 | Tach average count | This is how many tach periods are averaged before rpm is published. The default is 8. |
| 28427 | Inner fan duty slew | This is the largest duty step per loop, in tenths of a percent. 0 means no slew limit. The default is 0. |
| 28428 | Restore inner fan defaults | Write 1 to restore the firmware defaults for **28421–28427** and **28429–28432** and save them. A read returns 0. |
| 28429 | Duty seed at 500 rpm | The seed is in tenths of a percent. The default is 256, which means 25.6 percent. |
| 28430 | Duty seed at 1000 rpm | The seed is in tenths of a percent. The default is 378, which means 37.8 percent. |
| 28431 | Duty seed at 1300 rpm | The seed is in tenths of a percent. The default is 448, which means 44.8 percent. |
| 28432 | Duty seed at 1600 rpm | The seed is in tenths of a percent. The default is 543, which means 54.3 percent. Intermediate target speeds interpolate between these four seeds. |
| 28501 | Bench override enable | 0 turns the override off. 1 turns it on. It clears itself after 30 minutes or when the board restarts. It is not saved. |
| 28502 | Forced valve while override is on | 0 forces the valve closed. 1 forces it open. The minimum on and off times still apply. |
| 28503 | Forced fan speed while override is on | The value is in revolutions per minute. 0 forces the fan off. The speed is limited to **28406**. This has worked since version 470. |
| 28504 | Status verbosity | 0 is the compact report. 1 also fills **46924** through **46929**. 2 does that and also sends text on PB7. |
| 28505 | IR learn next key | 0 is off. 1 is Power, 2 is Mode, 3 is Fan, 4 is Up, and 5 is Down. |
| 28506 | IR pulse dump start index | The index can be 0 through 139. |
| 28507 | IR raw dump arm | Write 1 to capture a raw timing dump. |
| 28508 | DHT data pin select | 0 uses CN6 / PB0. 1 uses PROG1 SWIM / PD1. Current images default to 1. |
| 28510–28514 | Mapped NEC commands | These five registers store the learned codes for Power, Mode, Fan, Up, and Down. |

Freeze protection and sensor faults still win while bench override is on.

### Key input registers (FC 04)

| Addr | Content | Notes |
| --- | --- | --- |
| 46801 | Room temperature | The source is the one selected by **28328**. While **28328** is 1 and the DHT22 is healthy, this follows the DHT22 even if the room thermistor is missing. A room fault makes this read 32767. |
| 46802 | Coil temperature | This is the coil thermistor on connector TEMP1, in the same units as the room temperature. |
| 46803 | Current fan speed code | 0 when the unit is off. Otherwise the same codes as **28303**. |
| 46804 | Fan rpm | This is the measured fan speed in revolutions per minute. |
| 46805 | Valve relay | 0 means the valve is closed. 1 means it is open. |
| 46808 | Fan feedback fault (E0) | 0 means no fault. 1 means the fan feedback fault is active. |
| 46809 | Room sensor fault | 0 means no fault. 1 means the room reading used for control has failed. While **28328** is 1 and the DHT22 is healthy, a missing room thermistor does not set this flag. |
| 46810 | Coil sensor fault | 0 means no fault. 1 means the coil sensor is faulted. |
| 46811 | Humidity | The value is in tenths of a percent relative humidity. 552 means 55.2 percent. |
| 46812 | DHT22 temperature | This is always the external sensor. It reads 32767 when the reading is not valid. |
| 46813 | DHT22 fault | 1 means the sensor is unhealthy and dehumidify is locked out. |
| 46901 | Firmware version | The current spare image returns 490. |

### Other input registers (not listed above)

| Addr | Content | Notes |
| --- | --- | --- |
| 46806 | CN5 on/off relay stub | This relay is not driven. A read returns 0. |
| 46807 | CN3 heat-request relay stub | This relay is not driven. A read returns 0. |
| 46814 | PID output | The output is a percent. |
| 46815 | Fan target speed | The target is in revolutions per minute. |
| 46816 | Room dew point | The value is in tenths of a degree, in the same units as **28420**. |
| 46902 | Minutes since start | The count returns to 0 after 65535. |
| 46903 | Clock flag | 1 means the high-speed crystal is running. This is not a reset-cause code. |
| 46904 | Tach pin level | This is the live level of tach pin PE2. |
| 46905 | Room thermistor raw reading | This is the averaged analog reading, in counts times 16. |
| 46906 | Coil thermistor raw reading | This is the averaged analog reading, in counts times 16. |
| 46907 | PID error | The error is in tenths of a degree Fahrenheit. The sign depends on the mode. A positive value means the room still needs heating or cooling. Zero means the room is at the setpoint. A negative value means the room has gone past the setpoint. On Modbus, a negative error appears as a large unsigned number. |
| 46908 | PID proportional part | The value is in tenths of a percent. It can be negative when the room has gone past the setpoint. On Modbus, a negative part appears as a large unsigned number. |
| 46909 | PID integral part | The value is in tenths of a percent. It is the stored demand, shown without the smaller fraction the loop keeps internally. |
| 46910 | Valve lock or override timer | The value is the number of seconds still left. A minimum on or off timer is shown when one of those is running. Otherwise the override timer is shown. |
| 46911 | Fan-blocked flags | This is a bit mask. See [Diagnostics](#8-diagnostics-fan-why-valve-why-and-status). |
| 46912 | Fan PWM duty | The duty is in tenths of a percent. |
| 46913 | Tach frequency | The frequency is in tenths of a hertz. |
| 46914 | DHT22 failed-reading count | This counts every reason a DHT22 read failed. |
| 46915 | Modbus OK message count | This counts good messages for this slave address. |
| 46916 | Modbus CRC error count | How many frames failed the CRC check. |
| 46917 | EEPROM writes since start | How many times settings have been written since power-up. |
| 46918 | EEPROM result code | 0 means no error. Other values are bench error codes from the last EEPROM operation. |
| 46919 | EEPROM load + DHT bits | The low byte is the EEPROM load flag. The high byte is how many DHT bits were captured on the last try. 40 means a full frame. |
| 46920 | Valve Why code | See the diagnostics section for the meaning of each code. |
| 46921 | Fan Why code | See the diagnostics section for the meaning of each code. |
| 46922 | Status bits | See the diagnostics section for the bit meanings. |
| 46923 | Effective mode | Uses the same codes as **28302** (0 automatic through 4 heat), after Automatic mode has chosen an action. |
| 46924 | Climate demand | Tenths of a degree Fahrenheit. The value stays 0 unless **28504** is 1 or higher. |
| 46925 | Climate want | 0 or 1. This register is filled only when **28504** is 1 or higher. |
| 46926 | Valve want | 0 or 1. This register is filled only when **28504** is 1 or higher. |
| 46927 | Seconds at fan minimum | This register is filled only when **28504** is 1 or higher. |
| 46928 | Fan run seconds | This register is filled only when **28504** is 1 or higher. |
| 46929 | PID age seconds | This register is filled only when **28504** is 1 or higher. |
| 46930 | Why-event sequence | This number increases each time the valve reason or the fan reason changes. |
| 46931 | Why-ring next write index | The next slot to write, from 0 through 7. |
| 46932–46939 | Why-event ring | The low byte is the Valve Why code. The high byte is the Fan Why code. |
| 46940 | Last IR address | The low byte is the address. The high byte is the inverted address. |
| 46941 | Last IR command / status | The low byte is the command. The high byte is the status: 0 idle, 1 ok, 2 bad, 3 repeat, 4 learn-armed. |
| 46942 | IR frame / burst count | How many infrared bursts have been counted since power-up. |
| 46943 | Live PE0 IR pin level | The pin should read 1 while the receiver is idle. |
| 46944 | IR map saved / learn slot | The low byte says whether the learned map was saved. The high byte is the learn slot. |
| 46945 | Last matched IR key | 0 is Power, then Mode, Fan, Up, and Down. 255 means no key matched. |
| 46946 | IR pulse count / fail | The low byte is the pulse count. The high byte is the fail reason. |
| 46947 | IR leader-low ticks | Timer counts for the low half of the infrared leader. This is a bench register. |
| 46948 | IR leader-high ticks | Timer counts for the high half of the infrared leader. This is a bench register. |
| 46949–46972 | IR pulse dump window | These registers show one page of the infrared pulse dump. Holding **28506** chooses the page. |
| 46973 | IR bit / gap prove | The low byte is the bit count. The high byte is the longest half-period seen. |
| 46974–46977 | Gree state bytes | These four registers hold Gree state bytes 0 through 7, two bytes in each register. |
| 46978 | DHT good-read count | How many DHT22 readings have succeeded. |
| 46979 | DHT fail: no response | How many DHT22 reads failed because the sensor did not answer. |
| 46980 | DHT fail: bad checksum / range | How many DHT22 reads failed the checksum or were out of range. |
| 46981 | DHT fail: incomplete bits | How many DHT22 reads did not collect a full set of bits. |
| 46982 | DHT edge count | This is a bench count of DHT pin-change edges. |
| 46983 | DHT pin mirror | This shows the same pin choice as holding **28508**. |
| 46984 | SWIM / SWD state | Bit 0 means the SWIM pin has been handed to normal use. Bit 1 means Power was held at startup so that handoff was skipped. |

### Gap reads return 0

If you read a **block** that includes unused stub addresses inside the firmware’s contiguous map (for example holding **28304**, or an unused input such as **46830**), those gaps return **0** rather than Modbus exception **02**. That matches matrix B17. Truly out-of-range addresses still raise exception **02**.

Dropped original features (timers, floor heating, remote dry-contact status, and similar) also read as **0** (or a fixed safe value). Writes to dropped holdings are often accepted and ignored (readback stays 0). Do not treat every zero as “feature disabled after a write.”

### Home Assistant tips

- Prefer polling **46801**, **46805**, **46808–46813**, and writing **28301 / 28302 / 28303 / 28310 / 28311**.
- Keep poll rates moderate. Settings save to EEPROM only when a value actually changes.
- Dehumidify mode (**28302 = 2**) is rejected with exception **03** if the DHT22 is unhealthy.
- Confirm **28420** matches how your Home Assistant templates interpret temperature registers.
- For “why is the fan / valve doing that?” poll **46920** / **46921** (and optionally the **46930–46939** ring).
- Ready-to-copy YAML uses one shared serial hub and one loaded package file per FCU. See [home-assistant/README.md](home-assistant/README.md).

---

## 8. Diagnostics: Fan Why, Valve Why, and status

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
| 4 | Cool or Heat has no open demand yet. With a fixed fan speed, the room is still inside the deadband (it has not crossed the open threshold in **28408**), so the valve stays closed. Automatic fan can request the valve open before that threshold, once the room is 0.1 °F short of the setpoint. |
| 5 | The room has crossed the close threshold (**28409**). Demand is on the satisfied / close side of the band, so the valve is closed. |
| 6 | The valve is still open, but close demand is active and the controller is waiting out the close delay (**28410**). With Automatic fan, this wait applies after the fan has stopped. While Automatic fan is still running above zero speed, the valve stays open. |
| 7 | Freeze guard has latched. The coil got too cold, so the valve closes at once, even if minimum on is still counting, and then the minimum-off time starts. The valve stays closed until the coil warms enough to clear freeze and that off time has finished. |
| 8 | Room sensor fault (**P4**). The valve closes at once for safety, even if minimum on is still counting, because room temperature is not trustworthy. The close starts the minimum-off time. |
| 9 | Coil sensor fault (**P5**) while cooling or dehumidifying. The valve closes at once, even if minimum on is still counting, because freeze protection cannot run without a usable coil reading. The close starts the minimum-off time. |
| 10 | Minimum off time is still counting (**28412**). The valve wants to open, but it stays locked closed until that timer finishes. |
| 11 | Minimum on time is still counting (**28411**). A normal close, including power-off, waits and the valve stays locked open until that timer finishes. A freeze or a room or coil sensor fault does not wait. |
| 12 | Climate demand has the valve open: the room is past the open threshold, Automatic fan is not satisfied, or the valve is holding open while demand remains. |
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
| 8 | Climate Cool / Heat setpoint stop: the fan target is **0**. A fixed speed shows this after the room has achieved the active setpoint. Automatic fan shows this after the satisfied stop, including the 2-minute zero-demand stop and the immediate **1.0 °F** stop. |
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
| 0 | 1 | The water valve is on. |
| 1 | 2 | Bench override is active. |
| 2 | 4 | Freeze protection is latched. |
| 3 | 8 | Climate control wants the valve. |
| 4 | 16 | The fan is running. |
| 5 | 32 | The PID integral is being held. |
| 6 | 64 | The PID loop is hunting. |
| 7 | 128 | Safety is forcing the valve closed because of freeze protection or a sensor fault. |

### Fan-blocked flags (**46911**)

These bits explain what is holding the fan off (or in a hold) even when climate would otherwise run it:

| Bit | Mask | Meaning |
| --- | --- | --- |
| 0 | 1 | The coil is not useful yet. |
| 1 | 2 | The fan is in its minimum-run hold. |
| 2 | 4 | In dehumidify, the coil is above the dew-point gate. |
| 3 | 8 | Freeze protection is holding the fan. |
| 4 | 16 | A sensor fault is holding the fan. |
| 5 | 32 | The valve is closed. |
| 6 | 64 | The coil is below the heating comfort floor (parameter 07 / **28314**). |

### Why-event ring (**46930–46939**)

Every time Valve Why or Fan Why changes, the firmware:

1. It increases the sequence number in **46930**.
2. It writes a ring slot at the index in **46931**, then moves that index on through 0 to 7.
3. It stores the Valve Why code in the low byte and the Fan Why code in the high byte of **46932** through **46939**.

Poll the ring when **46930** changes. Compact verbosity (**28504 = 0**) still fills the ring; only **46924–46929** are gated by verbosity.

Optional text console (bench clip, not required): write **28504 = 2**, clip USB–TTL **RX** to **PB7 / package pin 14** and **GND** to **PROG1 GND**, open **9600 8N1**. Lines look like `V0C F07` (hex Valve Why / Fan Why) on each change. ST-LINK is for programming only — it is not a text console.

### Other diagnostics that belong here

| Topic | Where to look |
| --- | --- |
| Panel fault codes **E0 / P4 / P5** | [Faults](#9-faults-and-safe-behavior) |
| DHT health / pin | **46811–46813**, **46914**, **46919**, **46978–46984**, **28508** |
| PID live parts | **46814**, **46907–46909** |
| IR capture / learn | **46940–46977**, **28505–28507**, **28510–28514** |
| Effective Automatic decision | **46923** |

---

## 9. Faults and safe behavior

### Panel fault codes

| Code | Meaning | Typical cause |
| --- | --- | --- |
| **P4** | The room reading used for control has failed. | While parameter **21** / **28328** is 0, the room thermistor on **TEMP1** pins 3 and 4 is open or shorted. While that setting is 1 and the DHT22 is healthy, a missing room thermistor does not show **P4**. If the DHT22 has also failed and the thermistor is missing or faulted, **P4** appears. |
| **P5** | The coil sensor has failed. | The coil thermistor on **TEMP1** pins 1 and 2 is open or shorted. |
| **E0** | The fan feedback has failed. | The fan path has had no valid tach signal for about 3 seconds. The grille may be open, or the motor or tach wiring may be at fault. |

Priority on the digits (when Power is on): **E0**, then **P4**, then **P5**, then setpoint preview, then room temperature.

### Modbus fault flags

| Register | Flag |
| --- | --- |
| 46808 | This flag is the E0 fan-feedback fault. |
| 46809 | This flag is the room-sensor fault. |
| 46810 | This flag is the coil-sensor fault. |
| 46813 | This flag is the external DHT22 fault. |

### Safe behavior (replacement firmware)

These rules apply on the current spare image (version 490) and on images from version 469 onward, except that version 483 changes when a missing room thermistor shows **P4**.

- After reset or power-up, outputs start **off** (valve closed, fan off) until control asks for them.
- Sensor faults and freeze protection still win over bench override registers.
- **E0:** the fan command is forced off. On current images, E0 can clear when tach returns without a reboot.
- **Freeze guard (cooling / dehumidify):** close the valve if the coil drops below about **36 °F**; allow reopen above about **41 °F**.
- **Room sensor fault (P4):** **46809 = 1**, temperature reads **32767**, valve closes, fan stops (no control without a room reading). Open or short behave the same. While parameter **21** / **28328** is 1 and the DHT22 is healthy, a missing room thermistor does not produce **P4**. The room thermistor may be absent only while the DHT22 is healthy. If the DHT22 then fails and the thermistor is also missing or faulted, **P4** appears, the valve closes, and the fan stops. While **28328** is 0, a missing room thermistor still shows **P4**.
- **Coil sensor fault (P5, FW469 display):** **46810 = 1**, coil temperature reads **32767**, valve closes in cooling (no freeze protection without a coil reading), fan stops. This coil fault path is unchanged.
- **DHT22 fail during dehumidify:** mode switches to Cool and **46813** sets. Matrix row **B20** (room source = DHT22 with fallback) is still deferred / not Pass-marked. Treat DHT room-source behavior as present in code but not yet campaign-closed.
- **DHT22 disconnected while it is the room source:** room control falls back to the internal thermistor if that thermistor is good. Parameter **21** / **28328** stays at 1. After the sensor is reconnected and **46813** is 0, room temperature should follow the DHT22 again. If the room stays on the internal sensor, write **28328 = 1**. Connecting the sensor does not change that setting. If the room thermistor is also missing or faulted, the unit shows **P4** instead of falling back.

**TEMP1 pin reminder:** pins **1–2** = coil (CT); pins **3–4** = room (AT). Removing the room sense line produces **P4** unless parameter **21** / **28328** is 1 and the DHT22 is healthy.

---

## 10. Flashing new firmware to an existing FCU

This section is for updating the replacement image on a board that already runs (or will run) the spare-control-logic firmware. It is docs-only guidance — flash only when the board owner has approved the exact unit and image.

### What you need

| Item | Role |
| --- | --- |
| Host PC with **SDCC** and **stm8flash** | Use this computer to build `firmware/spare-control-logic` and to talk to the chip. |
| **ST-LINK V2** | This is the SWIM programmer. |
| Access to board header **PROG1** | The pin order is RST, GND, SWIM, and +5 V. |
| Safe low-voltage power | On the bench, use a Korad supply at 12 V and about 0.3 A on **EC6+**. In a unit, unplug the mains before you open the unit and before you attach the ST-LINK. |
| USB–RS485 adapter (recommended) | Use this to confirm the version on **46901** after the flash. |
| Optional DHT22 harness | Unplug it from **PROG1** before every flash if it shares the SWIM pin. |

### Power and wiring rules

1. **Identify the board** (spare vs installed FCU) before any unlock or write.
2. **Mains unplugged** for any installed unit. Do not attach ST-LINK while the FCU is on building power.
3. Bench power: Korad **12.0 V** on **EC6+**, return on **PROG1 GND**, current limit about **0.3 A**.
4. ST-LINK wires: **SWIM / GND / RST only**. See [Connecting the ST-LINK](#connecting-the-st-link).
5. **Do not** feed **PROG1 +5 V** from the ST-LINK at the same time as Korad (or unit) **12 V** on the relay / 7805 rail.
6. If a DHT22 is wired to **PROG1 SWIM** (current default pin select **28508 = 1**), **unplug the sensor from PROG1 before flashing**. A connected DHT (or a stuck-low data line) can confuse stm8flash and leave the MCU hard to recover.
7. Keep **RST** connected for recovery. SWIM + GND alone is not enough when the core is wedged. If clipping **RST** turns the display off, stop and use the RST checks below.
8. After flashing, unplug ST-LINK before putting a DHT22 back on SWIM.

### Connecting the ST-LINK

The board header is **PROG1**. Its four pins are **RST**, **GND**, **SWIM**, and **+5 V**.

Connect only these three wires:

| ST-LINK signal | Board pin | Chip pin |
| --- | --- | --- |
| **GND** | **PROG1 GND** | Ground |
| **SWIM** | **PROG1 SWIM** | **PD1 / package pin 38** |
| **RST** | **PROG1 RST** | **NRST / package pin 1** |

Leave the ST-LINK **5 V** and **3.3 V** pins disconnected. The board already has its own supply. Also unplug any DHT22 from **PROG1** before you connect the programmer. The sensor and **SWIM** share **PD1 / package pin 38**.

Use the pins labeled **SWIM**, **RST**, and **GND**. A genuine ST-LINK/V2 has a small 4-pin SWIM connector for this chip. Do not use its 20-pin ARM connector. Many USB-stick programmers have two rows. The other row is for STM32 boards, usually labeled **SWDIO** and **SWCLK**. Those pins will not program this board. Follow the print on your programmer. Do not count pin numbers, because the labels differ from one stick to another.

Before a flash, the display should be on with **RST**, **SWIM**, and **GND** connected. If the display is dark as soon as **RST** is clipped, the programmer is holding the chip in reset.

### If the display stays dark or the programmer will not attach

**RST turns the display off.** Unplug the **RST** wire. If the display comes back, the programmer is holding reset low. Unplug the ST-LINK from USB and plug it back in. With **RST** still off the board, meter the programmer’s **RST** pin against its **GND**. It should not sit near 0 V. If it does, use a different ST-LINK. Do not flash while **RST** is holding the chip in reset. SWIM and GND alone can sometimes attach after a power cycle, but a stuck chip still needs **RST** for recovery.

**Power was held at power-up, and the display stayed dark.** Release **Power**. Holding **Power** at startup keeps the programming pin open, and after a moment that same hold counts as a Power press. If the unit was on, that press turns it off and blanks the display. Press **Power** once to turn the unit back on. Prefer a normal power-up, then attach within about 2 seconds. Use the Power hold only if that first window is missed, and release **Power** once the programmer is talking.

**The flash finished, but the display stays dark.** The programmer can leave the chip halted even when **RST** is not held low. Reset the chip, or power-cycle the board, then unplug the ST-LINK. Leave **RST** disconnected for that power cycle if clipping **RST** had turned the display off.

**The programmer still cannot see the chip.** Confirm the three wires are on the **SWIM** labels, the DHT22 is unplugged, and the board is powered. Reseat the clips. If the USB device itself is missing, unplug and reseat the ST-LINK, then try again.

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

Current images delay disabling SWIM for about **2 s** after reset. Power-cycle and attach in that window first. If that misses, hold the front-panel **Power** button at power-up to keep the programming pin open, then release **Power** once the programmer is talking. A held **Power** button can also turn the unit off and blank the display. A normal reset clears the skip again.

Confirm **RST**, **GND**, and **SWIM** are on the pins labeled for this chip, the DHT is unplugged from SWIM, the display stays on with **RST** connected, and only one 5 V / 12 V feed is active per the rules above. The symptom checks are in [Connecting the ST-LINK](#connecting-the-st-link).

### After the flash

1. Leave ST-LINK disconnected for normal run (or at least do not leave the MCU halted under SWIM).
2. Restore any DHT22 wiring only after programming is finished.
3. On Modbus (**9600 8N1**, default slave **15**), read **46901** and confirm it matches the image you meant to load. The tip described by this manual returns **490**.
4. Spot-check **46801** (room), **46805** (valve), and Power / Mode LEDs against **28301** / **28302**.
5. First return of a newly flashed board to **mains** in an installed FCU should go through the project’s usual safe power-up path (dim-bulb / limited first power), not a casual breaker flip.

### What this flash does not change

EEPROM settings (setpoints, address, IR map, and similar) are separate from program flash. Still verify critical settings after a major upgrade. Bench override holdings (**28501–28504** and friends) are not saved across restart.

---

## 11. IR remote (operator notes)

Point the remote at the display. Power, Mode, Fan, temperature Up/Down, and the °C/°F control change the same live settings as the panel and Modbus.

What operators need to know:

- Each accepted remote command applies the current on/off, mode, fan, setpoint, and display units in one shot. Later presses replace that state. They do not “nudge” an old IR memory.
- Temperature Up and Down set the Cool or Heat setpoint in whole degrees Fahrenheit (the same degrees the panel uses).
- The remote’s °C/°F control changes what the panel shows. It does not by itself rewrite the stored setpoint.
- Holding **28322 = 1** ignores IR apply. Panel buttons still work.
- Clock, sleep, swing, and similar remote-only cosmetics are ignored so they do not disturb setpoints.

Bench bring-up registers (learn maps, raw IR dumps) are not part of day-to-day operation. See the control-logic README if you are capturing frames on the bench.

---

## 12. Further reading

| Document | Use when you need |
| --- | --- |
| [Outer fan loop](outer-fan-loop.md) | Automatic-fan demand, stored demand, setpoint hold, valve hold, and faults |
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
