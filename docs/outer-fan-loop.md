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
