# Outer fan loop

This note describes the outer fan loop on spare image **FW487**. Register **46901** returns **487**.

The outer loop runs only when the fan setting is **Automatic**. It looks at the room temperature and chooses a demand. That demand becomes a target fan speed. A separate inner loop then drives the fan to that target.

Fixed fan speeds do not use this loop. The difference is described at the end.

## What the outer loop controls

About every **10 seconds**, the controller reads the room temperature and compares it with the active heat or cool setpoint.

The error is positive when the room still needs heating or cooling. In heat, that means the room is below the heat setpoint. In cool, that means the room is above the cool setpoint. The error is negative when the room has gone past the setpoint.

The loop turns that error into a demand from **0 percent** to **100 percent**. While Automatic fan is allowed to run, **0 percent** maps to the minimum speed and **100 percent** maps to the maximum speed. The defaults are **500 rpm** and **1600 rpm**. The target moves in a straight line between those two speeds.

A climate start begins at the minimum speed. The fan stays at that minimum for the first update interval, and then follows the demand.

The outer loop only chooses the target. It does not drive the motor directly.

## Proportional demand and stored demand

The demand has two parts.

**Proportional demand** follows the current error. With the default gain of **10 percent per °F**, a **1.0 °F** error adds **10 percent**, and a **0.1 °F** error adds **1 percent**. If the room has gone past the setpoint, proportional demand is negative, so it lowers the total demand.

**Stored demand** is the leftover part. It changes on the same 10 second updates. It remembers what the room has needed, so the fan can settle at a speed that holds the setpoint even after proportional demand has fallen to zero.

Total demand is proportional demand plus stored demand. The total is kept between **0 percent** and **100 percent**.

With the default integral time of **5 seconds**, a **1.0 °F** error adds **2.0 percent** to stored demand on each update. A **0.1 °F** error adds **0.2 percent**. A larger error adds more. A smaller integral time builds stored demand faster.

## Approach and setpoint rules

The controller checks these rules in this order on each update.

- If the room is past the setpoint, stored demand falls. With the default settings, each update subtracts **2.0 percent**. The fan slows. Stored demand stops at zero.
- If the room is still on the demand side, the error is no more than **1.5 °F**, and the error just got smaller, stored demand also falls by that same **2.0 percent**. This is the approach rule. The fan slows while the room is closing in on the setpoint.
- If the room is exactly at the setpoint, stored demand holds. Proportional demand is zero, so the fan stays at the speed that stored demand is asking for.
- If the room is still away from the setpoint, stored demand grows from the error. This includes a small error inside **0.5 °F**. The fan can keep adjusting until the room reaches the setpoint.
- That growth waits if the valve is closed, if the fan is blocked, or if demand is already **100 percent**. In those cases stored demand holds, so it does not keep climbing while the fan cannot use more speed.
- If integral time is set to **0**, stored demand does not grow. Leftover stored demand can still fall on the approach or after the room passes the setpoint.

Automatic fan stays on through the setpoint and a small swing past it. If the room goes a full **1.0 °F** past the active setpoint, Automatic fan may stop.

## Valve while Automatic fan is running

With Automatic fan, the valve stays open while the fan is running and the target speed is above zero. That includes the setpoint and a little past it, in both Auto heat and Auto cool.

After Automatic fan has stopped, the close threshold and the close delay can close the valve.

The valve minimum on and off times still apply. Safety closings still win, as described below.

## Faults and other stops

The outer loop does not override safety.

- A room sensor fault stops the fan and closes the valve.
- A coil sensor fault stops the fan. In cooling, a coil sensor fault also closes the valve.
- Freeze protection closes the valve in Cool or Dehumidify and stops the fan.
- An unuseful coil, the heating comfort floor, and fan tach fault **E0** still stop the fan.
- If the unit is off, or the fan setting is not Automatic, the outer loop clears its demand.

While the fan is blocked and the room still needs heating or cooling, stored demand holds. It does not keep growing during the block.

## How this differs from fixed fan speeds

Ultra-low, Low, Medium, High, and Custom do not run the outer loop. Each of those settings has one target speed while the fan is allowed to run. The defaults are **500**, **1000**, **1300**, and **1600 rpm**. Custom uses the speed in holding **28407**.

A fixed speed still stops when the room has achieved the active setpoint. That stop uses the close threshold, holding **28409**, default **0.3 °F** past the setpoint. The fan starts again when the room is past the open threshold, holding **28408**, default **0.5 °F**.

With a fixed speed, the valve closes on that same close threshold. Automatic fan keeps the valve open while its target speed is above zero.

The inner loop still runs for a fixed speed. It drives the fan to the fixed target. It does not choose that target from the room error.

## Settings and live readings

The outer-loop settings are holdings **28401** through **28406**, plus optional gain reference **28415**. They are saved, so they stay after a power cycle. The defaults are **Kp 10 percent per °F**, **Ti 5 seconds**, **Td 0**, and a **10 second** update interval.

Watch **46814** for the outer-loop demand, **46907** for the temperature error, and **46815** for the target speed.

The tuning notes for both fan loops are in the [user manual](user-manual.md#5-tuning-the-two-fan-loops).

## Step 1 investigation of the stored-demand math

This section records a read-only review of the FW487 outer-loop code. The firmware on `main` is still FW482. The file and line references below are from the FW487 source on pull request 129, branch `cursor/auto-fan-steady-hold-44c4`, commit `9608c8b`. Register **46901** on that image returns **487**.

The outer loop is `ctrl_tick_pid` in `firmware/control/control.c`, starting at line 894. Saved climate settings are in `firmware/spare-control-logic/climate_blob.c` and `firmware/spare-control-logic/climate_blob.h`. Holding writes are in `firmware/spare-control-logic/main.c`.

### Stored demand calculation

Stored demand is not kept directly in percent. The integrator is `st->pid_integ_tenth`, a signed `int` (`firmware/control/control.h` line 158).

While the room is still on the demand side, and the growth holds are clear, the code does this at `firmware/control/control.c` lines 1020-1023:

```
pid_integ_tenth += (err_tf * interval) / ti_s
pid_integ_tenth = clamp(pid_integ_tenth, 0, 10000)
```

`err_tf` is the signed error in tenths of a degree Fahrenheit. `interval` is holding **28404**. `ti_s` is holding **28402**.

The published integral part is then computed at line 1027:

```
pid_i_tenth = (pid_integ_tenth * kp_eff) / 1000
```

`kp_eff` is Kp times 100, after optional gain scheduling. `pid_i_tenth` is tenths of a percent. Holding **46909** publishes that value (`firmware/spare-control-logic/main.c` line 3052).

The 10 second update interval is included in the growth step. With the documented defaults, a 1.0 °F error is `err_tf = 10`, the interval is 10, and Ti is 5, so the integrator adds `(10 * 10) / 5 = 20`. With Kp 10, that adds 20 tenths of a percent, which is 2.0 percent per update.

Standard PI, `stored += Kp * error * dt / Ti`, would add `10 * 1.0 * 10 / 5 = 20` percent per update.

The current growth is therefore 10 times slower than standard PI. The missing factor is 10. It is not a missing `dt`. The interval is already in the formula. The factor of 10 comes from the unit conversion: the error is in tenths of a degree, and the later multiply divides by 1000. Those two steps leave the result one tenth of the standard formula.

If the interval had been omitted, the same defaults would add only 0.2 percent per update, not 2.0 percent. The observed 2 percent includes `dt`.

The total output is proportional plus integral only (`firmware/control/control.c` lines 1031-1033). The derivative time is stored, and holding **28403** can be read and written, but `td_s` is never used in the PID calculation. `firmware/control/control.c` mentions `td_s` only in the default at line 79.

When Automatic fan is not running, the published integral part is cleared (`firmware/control/control.c` lines 917-926). The integrator `pid_integ_tenth` is not cleared there. It is cleared only in `ctrl_init` at line 112.

### Where the 2 percent drain comes from

The drain is a separate fixed step. It is not `Kp * error * dt / Ti`.

At `firmware/control/control.c` lines 975-984:

```
ti_unwind = ti_s
if ti_unwind == 0: ti_unwind = 5
unwind_step = (10 * interval) / ti_unwind
if unwind_step < 1: unwind_step = 1
```

The `10` is hard-coded. It is 1.0 °F in tenths. The comment at lines 979-981 says the step is the same size a 1.0 °F error would add.

Ti and the interval are in that divide. Kp is not in the step. The step is then subtracted from the integrator (`firmware/control/control.c` lines 994-997).

With the defaults, `unwind_step` is 20. After the Kp conversion, that is 2.0 percent per update. The 2 percent drain matches the 2 percent growth only because both use the same scaled integrator. The drain size does not change with the actual error. A 0.2 °F overshoot and a 0.9 °F overshoot drain by the same step.

If Ti is 0, leftover stored demand still drains, using 5 seconds in place of Ti (`firmware/control/control.c` lines 976-977). Growth is skipped when Ti is 0 (`firmware/control/control.c` line 1020).

### Data type and resolution

Room temperature used by the controller is tenths of a degree Fahrenheit (`firmware/control/control.h` line 103, and the header comment at line 4).

The thermistor lookup returns tenths of a degree Fahrenheit (`firmware/spare-control-logic/main.c` lines 3514-3548).

The DHT22 sample is converted from tenths of a degree Celsius to tenths of a degree Fahrenheit (`firmware/control/dht22.c` lines 32-35 and 96). One DHT22 step of 0.1 °C becomes 0.1 or 0.2 °F after that integer conversion.

The heat and cool setpoints are whole degrees (`firmware/control/control.h` lines 105-106). The error is the difference in tenths.

Stored demand resolution is not a fixed percent. The integrator is an `int`, clamped from 0 to 10000 (`firmware/control/control.c` line 1023). One integrator count becomes `kp_eff / 1000` tenths of a percent.

With the default Kp of 10, one count is 0.1 percent. With Kp 20, one count is 0.2 percent. The clamp at 10000 counts is 100 percent only while Kp is 10. At Kp 20, 10000 counts would be 200 percent before the total output clamp.

Holding **46814** publishes whole percent. The code truncates tenths (`firmware/control/control.c` line 1033).

The control code is integer only. On this STM8 build, `int` is 16-bit, so the integrator and the published tenth-percent values must stay inside -32768 to 32767. The current clamp keeps the integrator inside that range.

### Holdings 28401-28406 and gain reference 28415

These are 16-bit holdings. A write stores the raw value unless a check below rejects it.

**28401**, Kp. The unit is Kp times 100. Divide the holding by 100 to get percent per degree Fahrenheit. The default is 1000, which is 10.00 percent per degree. The write at `firmware/spare-control-logic/main.c` lines 2641-2645 has no range check. The allowed write range is 0 through 65535. The value is saved in the climate blob as a 16-bit field (`firmware/spare-control-logic/climate_blob.h` line 24).

**28402**, integral time. The unit is seconds. The default is 5. The write at `firmware/spare-control-logic/main.c` lines 2647-2651 has no range check. 0 is accepted and means new growth is off. The allowed write range is 0 through 65535. The value is saved as a 16-bit field.

**28403**, derivative time. The unit is seconds. The default is 0. The write at `firmware/spare-control-logic/main.c` lines 2653-2657 has no range check. The control loop does not use this value. The value is saved as a 16-bit field.

**28404**, update interval. The unit is seconds. The default is 10. A write of 0 is rejected (`firmware/spare-control-logic/main.c` lines 2659-2662). Any other 16-bit value is accepted. If the control code ever sees 0, it uses 10 seconds (`firmware/control/control.c` lines 908-910). The value is saved as a 16-bit field.

**28405**, fan minimum speed. The unit is rpm. The default is 500. The write at `firmware/spare-control-logic/main.c` lines 2668-2673 has no range check, and it does not require the minimum to stay below the maximum. The allowed write range is 0 through 65535. This holding is saved in the settings blob, not the climate blob (`firmware/spare-control-logic/settings.h` lines 36-37 and `firmware/spare-control-logic/main.c` lines 1603-1606).

**28406**, fan maximum speed. The unit is rpm. The default is 1600. The write at `firmware/spare-control-logic/main.c` lines 2675-2680 has no range check. The allowed write range is 0 through 65535. This holding is saved in the settings blob (`firmware/spare-control-logic/settings.h` lines 38-39).

**28415**, gain scheduling reference. The unit is a whole number of degrees Fahrenheit. The default is 0, which turns the feature off. A write above 99 is rejected (`firmware/spare-control-logic/main.c` lines 2737-2741). The allowed range is 0 through 99. While the valve is open and the reference is not 0, Kp is scaled by reference divided by coil minus room, in whole degrees, and the scale is clamped between 0.5 and 2.0 (`firmware/control/control.c` lines 945-966). The scaled Kp is used for both proportional demand and the conversion of stored demand into percent. It does not change Ti.

The planned defaults, Kp 20 percent per degree and Ti 900 seconds, fit these holdings. Kp 20 is holding value 2000. Ti 900 is holding value 900. Both fit in 16 bits and in the current write path. Td 0 and interval 10 already fit.

### How saved settings are versioned

The climate blob holds **28401-28404**, **28410-28419**, and **28508**. It has magic `0xC5` and version `1` (`firmware/spare-control-logic/climate_blob.h` lines 19-20). Unpack accepts the image only when the magic and version match, the checksum matches, and the same write limits as the holding writes pass (`firmware/spare-control-logic/climate_blob.c` lines 85-118).

There is no climate-blob migration. A version other than 1 is rejected. `climate_load` then leaves the firmware defaults in RAM (`firmware/spare-control-logic/main.c` lines 2030-2040). If a later image bumped the version and rejected version 1, a unit that had saved Kp, Ti, close delay, or the other climate holdings would lose those saved values and come back on the defaults.

The settings blob, which holds **28405** and **28406**, does migrate. It accepts version 3 and version 4, and it writes version 4 (`firmware/spare-control-logic/main.c` lines 1566-1632, `firmware/spare-control-logic/settings.h` lines 11-13).

The fan-tune blob also migrates. It accepts version 1 and version 2 (`firmware/spare-control-logic/main.c` lines 1840-1851).

Stored demand itself is not saved. It lives in RAM and starts at 0 after reset.

### What contradicts the brief

The brief says standard PI would add 20 percent, and that a saved Ti of 5 seconds would integrate 10 times faster under the corrected formula if `dt` was previously omitted.

The 10 times difference is real. `dt` was not omitted. The interval is in the growth formula and in the drain formula. The factor of 10 is the leftover scale error described above.

The current reduction is not `stored += Kp * error * dt / Ti` on the negative side. Past the setpoint, and on the approach rule, the code subtracts the fixed 1.0 °F step.

The approach rule is still present. Inside 1.5 °F, if the error is positive and got smaller, stored demand falls by that same fixed step (`firmware/control/control.c` lines 987-989). At the setpoint, stored demand holds (`firmware/control/control.c` lines 1000-1003).

Ti equal to 0 does not set stored demand to 0. It stops new growth and keeps draining leftover demand as if Ti were 5 seconds.

Valve closed, a fan block, or output already at 100 percent freeze growth only on the positive-error growth path (`firmware/control/control.c` lines 1004-1024). The drain path still runs when the room is past the setpoint or on the approach rule, even if the valve is closed. A negative error already reduces stored demand. After the approach rule and the fixed drain are removed, a shared hold must not block a negative step.

Integer division already loses small steps. The growth add is `(err_tf * interval) / ti_s`, with no remainder. At Kp 20, Ti 900, and a 0.1 °F error, the correct increment is about 0.022 percent per update. The current integer add would be `(1 * 10) / 900 = 0`, so that step would disappear. Even the current defaults lose a fraction of a count on some errors, because the divide truncates.

Stored demand is clamped to 10000 integrator counts, not to 100 percent. The total is clamped to 0 through 100 percent after proportional and integral are added.

The current code never computes a derivative, even if holding **28403** is not 0.

The current defaults are Kp 10 percent per degree and Ti 5 seconds (`firmware/control/control.c` lines 77-78). The planned defaults are Kp 20 and Ti 900.

This note, above this investigation, describes the FW487 approach rule, the 2 percent steps, Kp 10, and Ti 5. Those sentences match the current FW487 code. They do not describe the planned formula.
