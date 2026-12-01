# MXLK08-P10 Board Test Checklist

Oct 20, 2026 · @Nate

Working checklist for the fan coil controller board, moved out of the plain-English guide. Do the unpowered checks with the board unplugged and both big capacitors discharged; continuity beeps only below roughly 30–100 Ω, so use ohms mode for paths through resistors.

## Back-side inspection

The solder side looks like normal factory wave-soldered work; these spots deserve a closer look.

- [x] **Solder spike above R44 (10 kΩ, "103")** — a pointed joint tail aimed at R44's pad, possibly touching. Check for a gap; reflow with flux or snip the tip.
- [x] **Brown blotch left of the STM8 (IC2)** — clean with isopropyl alcohol. If it wipes off, it was flux; if the part is cracked or charred, it is suspect.
- [x] **Glossy patch, upper left** — flux residue or conformal coating. Clean with alcohol to prevent moisture leakage over time.
- [x] **STM8 pins** — inspect all four sides with a magnifier for solder bridges.

Normal features that look odd: the silver triangles at the STM8's corners are solder thieves; silver dots may be vias, test points or fiducials (the one by EC10 is still to be identified).

## Unpowered checks

Ground checks are done; the remaining items are the power path, the possible short and component health.

**1. Ground and isolation (continuity)**

- [x] CN2 black ↔ 33 µF capacitor negative — beeps: the fan ground is the high-voltage ground.
- [x] CN2 black ↔ PROG1 GND — open: the two grounds are separate.
- [x] EC7/EC9 negative ↔ AGND — beeps: the fan's 15V supply is on the high-voltage side.

**2. Power-path wiring (continuity)**

- [x] EC6 + ↔ 7805 input (left pin, "+12V") — beeps; EC6 + also feeds every relay coil and ULN2003A pin 9.
- [ ] EC5 + ↔ 7805 input — beep = EC5 is also on the regulator input.
- [ ] 7805 output (right pin) ↔ EC10 + — beep = EC10 is the 5V output capacitor.
- [ ] Where L2 sits — between the EC7/EC9 group and EC5/EC6, or elsewhere.
- [ ] Which diode and transformer winding feed EC6 (the isolated 12V).
- [ ] ZD3 ↔ ZD4 end to end — joined = two 7.5V zeners in series (about 15V); ZD4 to the 7805 input = a voltage dropper.
- [ ] Silver dot by EC10 ↔ EC10 + and − — beep on + = 5V test point or via; no trace and no beep = fiducial.
- [x] Relay contacts at rest — JZC-32F, 4 pins, single normally-open contact (no NC). Pin 1 = EC6 +, pin 2 = ULN2003A output, pins 3–4 = the contact. RLY1: fused line (ACL) ↔ OUT1 spade. RLY3: the two CN5 pins. RLY2: the two CN3 pins.
- [x] CN1 pin 13 (display-board numbering) ↔ PROG1 +5V — confirms the supply for the 10 kΩ tach pull-up.
- [x] TEMP1 33 kΩ (333) resistors — series resistors into the ADC; the divider pull-ups are 4.7 kΩ to +5V.
- [ ] Thermistor values: measure each sensor at room temperature at the cable plug (warm one in your hand to confirm which is AT).

**3. Possible short**

- [ ] Solder spike ↔ R44's nearest pad — beep = short, unless the traces show the same net.
- [ ] R44 in ohms mode — about 10 kΩ or a bit less; near 0 Ω = bypassed.

**4. Component health (diode test and ohms)**

- [ ] D1–D4 — about 0.5–0.7V forward, OL reversed. 0V both ways = shorted, OL both ways = open.
- [ ] D5 — about 0.4–0.7V forward, OL reversed.
- [ ] 100 Ω ("101") and 100 kΩ ("104") clamp resistors — right ballpark, never open.
- [ ] TNY280 drain ↔ source — near 0 Ω = the internal switch has failed (check the fuse and L1 too).
- [ ] L1 — should read near 0 Ω; open = failed.
- [ ] PC817 pins 1–2 (LED) — about 1.0–1.2V forward, OL reversed.
- [ ] ZD3, ZD4, ZD5 — about 0.6–0.7V forward, OL reversed (the meter cannot reach the 7.5V zener point).
- [ ] Electrolytics — no bulging tops or crust; capacitance or ESR out of circuit if a meter is available.

## Powered tests (later)

Measure on the low-voltage side only, black lead on PROG1 GND. The fan wires (CN2) and EC7/EC9 sit at mains potential whenever the machine is powered.

**Bench (mains disconnected, current-limited supply)**

**Bench result, 2026-11-14 (12.0V into the terminal block +12V, 0.30A limit):** idle current 0.02A; PROG1 +5V reads 4.976V; the display flashed for about 2 seconds, then went dark (likely a power-on lamp test, then standby); all three relays clicked when their ULN2003A pins were grounded.

**After pressing Power (SW5):** within 2–3 seconds the display shows **P5**; white LED4, LED5 and LED6 flash in sequence; blue LED7 is steady; SMD LED1–LED3 by the power button are steady blue; supply current steady at 0.06A (0.04A above idle — possibly the valve relay on, to confirm).

**Fault codes (from the manual):** P4 = room (ambient) sensor open or shorted; P5 = coil sensor open or shorted. Up/Down cycle between the two codes; Fan and M beep with no display change. OUT1 to fuse: no continuity, so the valve relay is off and the 0.06A is LEDs and display. Both faults are expected with no sensors attached.

**With potentiometers on TEMP1 (2026-11-18):** P4 and P5 cleared. Next fault: air intake grill open, or no fan motor feedback signal. Next checks: short CN6 (likely the grill switch input), then simulate fan tach pulses into IC4.

**Fan feedback simulation (2026-11-21):** the grill switch is in series with the fan's blue feedback wire, so "grill open" and "no fan feedback" are the same fault. A 3V, 50% square wave from the 2C53T generator into IC4's LED (through a series resistor, mains unplugged) clears it when the board is started with the pulses already running. 100, 200 and 500 Hz all work at Low, Medium, High and Auto fan. The running white-LED pattern means Auto fan. CN6 is not the grill switch.

**Low-frequency limit and speed command:** 20, 10 and 5 Hz feedback also clear the fault. At 50 Hz, the speed command (average DC at the STM8 end of the 561 resistor, pin 39) starts around 2.5–3V at every fan setting and steps down to 1.03V over about 60 seconds (about 79% on-time, likely the maximum). That pattern points to closed-loop speed control: the board raises the command because the fake fan never speeds up.

**Target feedback frequencies (speed command holds steady):** Low 199 Hz, Medium 258 Hz, High 318 Hz — about 60 Hz apart, faster feedback for higher speed as expected (the speed LEDs are labelled the opposite way to first assumed).

**Sensor assignment corrected:** TEMP1 pins 3–4 are the room sensor (removing pin 4 gives P4); pins 1–2 are the coil sensor. So STM8 pin 19 reads room temperature and pin 18 reads coil temperature. The display follows the room sensor.

**Room sensor spot check (B5K pot on TEMP1 pins 3–4, voltage at pin 4):** display 16 °C = 1.55V, 22 °C = 1.47V, 25 °C = 1.35V, 32 °C = 1.27V. The trend is right but the voltages are about half what a 4.7 kΩ pull-up to 5V predicts (25 °C should be about 2.58V), so the input circuit differs from the assumed divider. Next: measure the STM8 end of the 333 resistor and the pot's actual resistance at one setting.

**Resolved: the display reads °F.** Pot resistance measured disconnected: 4.8 kΩ → 78, 3.97 kΩ → 87, 2.99 kΩ → 02, 1.87 kΩ → 25. These match the manual's table converted to °F (about 79, 86, 101 and 126 °F); above 99 °F only the last two digits show. The room sensor input is a plain divider: 5.1 kΩ pull-up to VDDA (4.98 V), and the original firmware follows the manual's resistance chart.

**Room sensor short-circuit limit:** P4 appears at roughly 0.12 kΩ (about 0.12V at the pin, ADC count about 24). The open-circuit limit could not be reached with the 5 kΩ pot.

**Heating-mode test (display switched to °C, whole degrees only):** room pot 5.4 kΩ (23 °C), setpoint 27 °C. Red LED9 blinks when the coil is too cold: with setpoint 27 it starts blinking at about 5.2 kΩ on the coil pot (about 24 °C); with setpoint 25, at about 5.05 kΩ (about 24.7 °C). Warming the coil pot stops the blinking — likely the cold-draft protection holding the fan off until the coil is warm. No clear supply-current jump seen yet for the valve relay.

**Valve relay (ULN2003A pin 14):** 12V (off) when heat is turned off from the remote; 0.7V (on) as soon as heat is turned on, and it stays on whether the room pot is above or below the setpoint. To check: control from the panel instead of the remote, wait several minutes with the room well above setpoint, and repeat in cooling mode.

**Follow-up:** setpoint 16 °C (well below the room pot) for 7 minutes — valve relay (pin 14) still on. Correction: the earlier pin 14 readings were taken on the wrong pin. The valve relay (pin 14) does click when the setpoint crosses the room temperature, so the valve is controlled thermostatically. Next: find the on and off points (deadband) in heat and cool.

**Heating deadband (setpoint 25 °C):** valve turns on when the room falls to 24 °C (setpoint − 1) and off when it rises to 25 °C (setpoint), each after a delay of about 30–35 seconds.

**Cooling deadband:** valve turns off when the room falls to 22 °C and back on at 23 °C (setpoint and setpoint + 1, assuming a 22 °C setpoint), each after about 30 seconds — the mirror of heating. A very cold coil (coil pot 20 kΩ, about −8 °C) has no effect: the original firmware shows no freeze protection.

- [x] Bench relay click test: 12V into EC6 +, current limit about 300 mA. Briefly ground ULN2003A pins 14, 15 and 16 in turn; RLY1, RLY3 and RLY2 should each click (about 40 mA per coil).
- [ ] With each relay energized, confirm which contact pins close to the valve output, CN5 and CN3.
- [ ] Original firmware on the bench: watch STM8 pins 17, 9 and 11 change as the valve, on/off and heat/cool relays switch.

**In the machine (mains on)**

- [ ] Relay rail voltage: EC6 + to PROG1 GND (expect roughly 12–15V).
- [ ] PROG1 +5V — 4.8–5.2V.
- [ ] 7805 input — about 7–9V suggests the zener dropper; about 12–15V suggests the zeners are not in its path.
- [ ] Voltage across ZD3 and across ZD4 — about 7.5V each = conducting as designed.
- [ ] RLY1 contacts — close when the board calls for the valve to open.
- [ ] Fan characterization, STM8 side only: PWM on pin 39 and tach pulses on pin 34 at each fan speed, referenced to PROG1 GND.
- [ ] CN2 +15V and red ↔ black DC volts — battery-powered multimeter only, black lead on AGND, nothing else connected, hands clear. Never the scope.
- [ ] Capture Modbus traffic (USB-to-RS-485 adapter on 485A/485B) and CN1 display traffic with the original firmware running.
- [ ] Thermistor calibration: display reading against a reference thermometer at a few temperatures.
