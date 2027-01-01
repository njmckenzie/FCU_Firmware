# Outer fan loop

This note describes the outer fan loop on the firmware that is on `main` today. That spare image is **FW482**. Register **46901** returns **482**.

The outer loop runs only when the fan setting is **Automatic**. It looks at the room temperature and chooses a demand. That demand becomes a target fan speed. A separate inner loop then drives the fan to that target.

Fixed fan speeds do not use this loop. The difference is described at the end.

## What the outer loop controls

About every **10 seconds**, the controller reads the room temperature and compares it with the active heat or cool setpoint.

The error is positive when the room still needs heating or cooling. In heat, that means the room is below the heat setpoint. In cool, that means the room is above the cool setpoint. If the room is at the setpoint or past it, the outer loop treats the error as zero.

The loop turns that error into a demand from **0 percent** to **100 percent**. While Automatic fan is allowed to run, **0 percent** maps to the minimum speed and **100 percent** maps to the maximum speed. The defaults are **500 rpm** and **1600 rpm**. The target moves in a straight line between those two speeds.

The outer loop only chooses the target. It does not drive the motor directly.

## Proportional demand and stored demand

The demand has two parts.

**Proportional demand** follows the current error. With the default gain of **10 percent per °F**, a **1.0 °F** error adds **10 percent**, and a **0.1 °F** error adds **1 percent**. When the treated error is zero, proportional demand is zero.

**Stored demand** is the leftover part. It changes on the same 10 second updates. While the room is still on the demand side of the setpoint, stored demand grows from the error. With the default integral time of **5 seconds**, a **1.0 °F** error adds **2.0 percent** on each update. A **0.1 °F** error adds **0.2 percent**. A larger error adds more. A smaller integral time builds stored demand faster.

Total demand is proportional demand plus stored demand. The total is kept between **0 percent** and **100 percent**.

Stored demand does not fall on its own while the unit stays in Automatic fan and in Cool or Heat. When the treated error is zero, the update adds nothing, so the store holds. The store is cleared if the unit is off, if the fan setting is not Automatic, or if the effective mode is not Cool or Heat.

## Approach and setpoint rules

On this firmware, the approach is only the falling error. As the room gets closer to the setpoint, proportional demand falls. Stored demand keeps growing while any positive error remains, unless a hold rule below stops that growth. There is no separate rule that winds stored demand down as the room approaches.

The setpoint stop is separate from the demand calculation. Automatic fan uses the same open and close thresholds as a fixed speed. The fan may run while the room still needs climate action. When the room has gone past the active setpoint by the close threshold, holding **28409**, default **0.3 °F**, the fan target goes to **0**. The fan starts again when the room is past the open threshold, holding **28408**, default **0.5 °F**.

Because the fan stops at that close threshold, Automatic fan on this firmware does not stay on to hold the setpoint.

Stored demand holds, and does not grow, in these cases:

- The valve is closed.
- The fan is blocked by a coil, fault, freeze, valve, or comfort-floor block.
- Demand is already **100 percent**.
- Integral time is set to **0**.

## Valve and Automatic fan

The valve opens when the room is past the active setpoint by the open threshold, default **0.5 °F**.

With Automatic fan, the valve does not close as soon as the room reaches the close threshold. The close also waits until the fan has been at minimum speed, or off, for the close delay, holding **28410**, default **300 seconds**. The valve minimum on and off times, holdings **28411** and **28412**, still apply.

The valve close uses the close threshold, the wait at minimum speed, and the close delay.

## Faults and other stops

The outer loop does not override safety.

- A room sensor fault stops the fan and closes the valve.
- A coil sensor fault stops the fan. In cooling, a coil sensor fault also closes the valve.
- Freeze protection closes the valve in Cool or Dehumidify and stops the fan.
- An unuseful coil, the heating comfort floor, and fan tach fault **E0** still stop the fan.
- When the setpoint gate has stopped the fan, the fan target stays **0** until the open threshold is met again.

While the fan is blocked and the room still needs heating or cooling, stored demand holds.

## How this differs from fixed fan speeds

Ultra-low, Low, Medium, High, and Custom do not run the outer loop. Each of those settings has one target speed while the fan is allowed to run. The defaults are **500**, **1000**, **1300**, and **1600 rpm**. Custom uses the speed in holding **28407**.

Fixed speeds and Automatic fan both stop when the room has achieved the active setpoint. Both use the same close threshold and the same open threshold for that start and stop.

The valve close is the difference. A fixed speed closes the valve on the close threshold, subject to the minimum on and off times. Automatic fan also waits for the fan to be at minimum and for the close delay.

The inner loop still runs for a fixed speed. It drives the fan to the fixed target. It does not choose that target from the room error.

## Settings and live readings

The outer-loop settings are holdings **28401** through **28406**, plus optional gain reference **28415**. They are saved, so they stay after a power cycle. The defaults are **Kp 10 percent per °F**, **Ti 5 seconds**, **Td 0**, and a **10 second** update interval.

Watch **46814** for the outer-loop demand, **46907** for the temperature error, and **46815** for the target speed.

The tuning notes for both fan loops are in the [user manual](user-manual.md#5-tuning-the-two-fan-loops).
