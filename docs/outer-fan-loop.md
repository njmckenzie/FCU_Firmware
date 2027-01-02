# Outer fan loop

This note describes the outer fan loop on spare image **FW491**. Register **46901** returns **491**.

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

**Proportional demand** follows the current error. With the default gain of **20 percent per °F**, a **1.0 °F** error adds **20 percent**, and a **0.1 °F** error adds **2 percent**. If the room has gone past the setpoint, proportional demand is negative, so it lowers the total demand.

**Stored demand** is the leftover part. It is the demand itself, not a running sum of the error. It changes on the same updates as the proportional part. It remembers what the room has needed, so the fan can settle at a speed that holds the setpoint even after proportional demand has fallen to zero.

On each update, stored demand changes by:

`Kp × error × interval / Ti`

With the default **Kp 20**, **Ti 900 seconds**, and a **10 second** interval, a **1.0 °F** error adds **0.2222 percent**. A **0.1 °F** error adds **0.0222 percent**. A **1.0 °F** error on the past side of the setpoint subtracts the same amount, as long as Automatic fan is still inside the **1.0 °F** stop. A larger error changes stored demand more. A smaller integral time builds or reduces stored demand faster.

The controller keeps fractions smaller than one tenth of a percent, so a small step is not thrown away. Holding **46909** still shows stored demand in tenths of a percent. Holding **46814** still shows the total demand in whole percent.

Total demand is proportional demand plus stored demand. The total is kept between **0 percent** and **100 percent**.

Changing **Kp**, or turning gain scheduling on, changes later steps only. The stored demand already saved is not rescaled.

If holding **28403**, the derivative time, is written, the value is saved and can be read back. It has no effect on the demand.

## How stored demand moves

The same step is used for a positive error and a negative error.

- If the room is still away from the setpoint, stored demand grows from the error. A falling error does not, by itself, make stored demand fall. The fan slows as the room approaches because the proportional part gets smaller, and because a later negative error reduces the store.
- If the room is exactly at the setpoint, the step is zero, so stored demand holds. Proportional demand is also zero, so the fan stays at the speed that stored demand is asking for.
- If the room has gone past the setpoint, and Automatic fan is still on, stored demand falls by the same formula. The reduction is larger when the room is farther past the setpoint. Stored demand stops at zero.
- While Automatic fan is waiting for the valve, stored demand stays **0**. Growth also waits if the fan is blocked and the valve is still open, or if total demand is already **100 percent**. In those cases a positive step is skipped, so stored demand does not keep climbing while the fan cannot use more speed. A negative step still reduces stored demand.
- If integral time is set to **0**, stored demand is set to **0**. The loop then uses proportional demand only.

Automatic fan stays on at the setpoint, and it stays on through a swing smaller than the close threshold. The close threshold is holding **28409**, default **0.3 °F**.

Automatic fan enters a satisfied stop in either of these cases:

- The room is past the setpoint by at least the close threshold, and total demand has stayed at **0** for **2 minutes**.
- The room is a full **1.0 °F** past the setpoint. That stop is immediate.

While the fan is satisfied, the target speed stays **0** and stored demand stays **0**. Staying at the setpoint does not restart the fan. The fan starts again when the room is at least **0.1 °F** short of the setpoint. In heat, with a **68 °F** setpoint, that restart is **67.9 °F**, and **68.0 °F** stays off. Cool uses the same gap on the other side, so **68.1 °F** restarts and **68.0 °F** stays off. Holding **28408** is not used for this Automatic restart. A restart begins at the minimum speed.

The valve is requested open at that same restart. Automatic fan does not wait for the **0.5 °F** open threshold. The minimum on and off times still apply. If the minimum off time is still holding the valve closed, Automatic fan stays off and stored demand stays **0** until the valve can open. Fixed fan speeds do not use that wait.

On power-up, on entering Automatic fan, and on a change between heat and cool, the satisfied state and the 2-minute timer reset. The fan runs if the room is short of the setpoint. Otherwise it starts satisfied.

A total demand above **0** clears the 2-minute timer. The timer also clears if the room is no longer past the close threshold.

## When stored demand is cleared

Stored demand is cleared in these cases:

- The unit is off.
- The fan setting is not Automatic.
- The active mode changes between heat and cool.
- Automatic fan enters the satisfied stop.
- Automatic fan is waiting for the valve to open, including while the minimum off time is still running. Stored demand stays **0** until the valve can open.

While the fan is blocked for a time, the valve is still open, and the room still needs heating or cooling, stored demand holds. It does not keep growing during that block, and it is not cleared just because the fan stopped for that block.

## Valve while Automatic fan is running

With Automatic fan, the valve is requested open whenever the fan is not satisfied. That includes a restart that is only **0.1 °F** short of the setpoint. The request does not wait for holding **28408**.

While Automatic fan is running and the target speed is above zero, the valve request stays open. That includes the setpoint and a little past it, in both Auto heat and Auto cool.

Once Automatic fan is satisfied, the valve closes after the close delay. The room does not have to stay past the close threshold for that close.

The valve minimum on and off times still apply. The defaults are **300 seconds** on and **300 seconds** off. If the valve has just closed, the minimum off time can keep the relay closed after Automatic fan has asked to restart. While that lock holds the valve closed, Automatic fan stays off. A fixed heat speed can still run with a closed valve if the coil is useful. Safety closings still win, as described below.

## Faults and other stops

The outer loop does not override safety.

- A room sensor fault stops the fan and closes the valve.
- A coil sensor fault stops the fan. In cooling, a coil sensor fault also closes the valve.
- Freeze protection closes the valve in Cool or Dehumidify and stops the fan.
- An unuseful coil, the heating comfort floor, and fan tach fault **E0** still stop the fan.
- If the unit is off, or the fan setting is not Automatic, the outer loop clears its demand.

## How this differs from fixed fan speeds

Ultra-low, Low, Medium, High, and Custom do not run the outer loop. Each of those settings has one target speed while the fan is allowed to run. The defaults are **500**, **1000**, **1300**, and **1600 rpm**. Custom uses the speed in holding **28407**.

A fixed speed still stops when the room has achieved the active setpoint. That stop uses the close threshold, holding **28409**, default **0.3 °F** past the setpoint. The fan starts again when the room is past the open threshold, holding **28408**, default **0.5 °F**. A fixed speed does not wait for the 2-minute zero-demand timer.

With a fixed speed, the valve closes on that same close threshold. Automatic fan keeps the valve open while its target speed is above zero. Once Automatic fan is satisfied, the valve closes after the close delay. The minimum on and off times still apply. Automatic fan waits for that open valve. A fixed speed does not.

The inner loop still runs for a fixed speed. It drives the fan to the fixed target. It does not choose that target from the room error.

## Settings and live readings

The outer-loop settings are holdings **28401** through **28406**, plus optional gain reference **28415**. They are saved, so they stay after a power cycle. The defaults are **Kp 20 percent per °F**, **Ti 900 seconds**, **Td 0**, and a **10 second** update interval.

A saved climate image from the previous firmware is accepted. If that image still has the old defaults, **Kp 10** and **Ti 5**, this firmware loads the new defaults instead. Any other saved pair keeps **Kp** and multiplies **Ti** by **10**, up to **65535**. A saved **Ti** of **0** stays **0**. Every other saved climate value is kept. An image already saved by this firmware is not converted again.

If this unit is later returned to older firmware, that older firmware rejects the new saved climate image and loads its own climate defaults.

Watch **46814** for the outer-loop demand, **46907** for the temperature error, **46909** for stored demand, and **46815** for the target speed.

The tuning notes for both fan loops are in the [user manual](user-manual.md#5-tuning-the-two-fan-loops).
