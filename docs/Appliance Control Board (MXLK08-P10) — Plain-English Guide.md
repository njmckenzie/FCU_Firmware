# Appliance Control Board (MXLK08-P10) — Plain-English Guide

Oct 19, 2026 · @Nate

## Overview

This is a fan coil unit controller: it reads the room and coil temperatures, sets the speed of a brushless DC fan, signals the water valve through RLY1, and talks to a display and a Modbus building system. There is no compressor.

- **Board IDs:** PCB MXLK08-P10 (design dated 2013-05-23); labels 95005-310701 / 35005-310586, 2020-07-27 V1.6; 20000-430062, 2020-11-09.
- **Orientation used below:** component side up, AC input terminals at the bottom left, the fan cable (CN2) along the top, the white connector row (CN1, CN6, TEMP1) down the right edge.
- **Two safety zones:** everything from the AC terminals through the big capacitor, the TNY280 and the transformer primary is at mains voltage. The fan connector CN2 also carries high-voltage DC (confirmed). The microcontroller, 5V logic, sensors and Modbus side is isolated and safe to probe with power on.

**Before touching the high-voltage side:** unplug, then measure DC volts across the 33 µF and 4.7 µF capacitors and discharge them through a resistor (a few kΩ, a few watts) — never with a screwdriver.

&#91;image: Component side of the board: AC input and relays at the left, transformer and filter capacitors in the middle, fan cable (CN2) on the right\]

*Component side. The mains-voltage area runs from the AC terminals through the large 33 µF capacitor and the transformer.*

## How the unit works

A fan blows room air across a water coil; the board opens the valve when the room needs heating or cooling and sets the fan speed to match.

1. Read the room (ambient) and coil temperatures from the thermistors on TEMP1.
2. Compare the room temperature with the setpoint from the display or Modbus.
3. Close RLY1 when the room needs heat or cooling. RLY1 connects the fused mains line (ACL) to the OUT1 spade terminal, which powers an external 120V-to-24V transformer; its 24V drives the valve actuator. Open the relay and the transformer loses power, so the valve closes.
4. Set the fan speed through CN2, based on demand or the user's chosen speed.
5. Use the coil temperature for the usual fan-coil protections: no fan in heating mode until the coil is warm (prevents cold drafts), checking whether the pipes carry hot or chilled water, and possibly freeze protection.
6. Switch the remote on/off (CN5, via RLY3) and heat/cool (CN3, via RLY2) outputs, update the display (CN1) and answer Modbus. In the planned modification, on/off and heat/cool come over Modbus and RLY2/RLY3 are unused.

## Power flow at a glance

&#91;embedded content: power flow · AC input to 5V logic\]

Everything above the dashed line is at mains voltage, including the fan, its 15V supply and the fan signals (confirmed). Only the transformer and the optocouplers (PC817 feedback, IC3 speed, IC4 tach) cross the gap. The isolated 12V winding's rectifier is still to be traced.

## High-voltage input (bottom left)

This section turns wall AC into smooth high-voltage DC — about 170V on 120V mains, about 325V on 230V — and keeps switching noise from leaking back out the power cord.

| Part | What it is | Plain-English job |
| --- | --- | --- |
| ACL / ACN | Spade terminals | Line and neutral come in here. |
| Fuse (T5AL/250VAC) | 5A slow-blow fuse | Blows if something shorts. |
| Yellow box | X2 safety capacitor, across line and neutral | Shorts out high-frequency noise while barely touching 60 Hz power. Built to fail safely (self-healing film, fails open). Can hold a charge after unplugging. |
| Yellow disc | Likely a Y capacitor or MOV (unconfirmed) | Surge or noise suppression. |
| D1–D4 | Bridge rectifier (four diodes) | Steers both halves of the AC wave the same way, turning AC into bumpy DC. |
| 33 µF / 400V | Bulk capacitor | Main energy reservoir; fills the gaps between AC peaks. |
| L1 | Axial inductor (color-banded, looks like a resistor) | Blocks high-frequency noise between the two capacitors. Same value as L3. |
| EC3, 4.7 µF / 450V | Second bus capacitor | Local reservoir right at the switcher, so its fast current pulses stay in a tight loop. |

The 33 µF → L1 → 4.7 µF arrangement is a **pi filter** (capacitor–inductor–capacitor). The 400V/450V ratings and 250VAC fuse suggest a universal or 230V-input design.

## Switching power supply (upper left)

The TNY280PN chops the high-voltage DC about 132,000 times a second and sends bursts of energy through the transformer, which steps the voltage down and keeps the wall power isolated from the low-voltage side. If this section dies, nothing else on the board gets power.

| Part | What it is | Plain-English job |
| --- | --- | --- |
| IC13, TNY280PN | Power Integrations TinySwitch-III (largest in the family), DIP package | Controller and 700V switch in one chip. Powers itself from its own drain pin (no bias winding). Skips cycles when the output is high enough. Rated 20W enclosed / 36.5W open frame at 230V; 14W / 28.5W at 85–265V. |
| T1, QLK-EF20 | Flyback transformer (EF20 core) | Steps voltage down and provides isolation. |
| D5 | Clamp diode | One-way gate that opens when the turn-off spike rises too high. |
| 100 Ω ("101", back side) | Series damping resistor | Speed bump in line with D5 that stops ringing. |
| PC2 | Ceramic capacitor (higher voltage, larger body) | Sponge that soaks up each spike. |
| 100 kΩ ("104", back side) | Bleed resistor across PC2 | Slowly drains PC2 so it is ready for the next spike. |
| IC14, PC817 (Sharp) | Optocoupler | Carries the "we have enough voltage" signal across the isolation gap by light. |
| 3-leg TO-92 by IC14 | Likely a TL431 (unconfirmed) | Watches the output and drives the PC817's LED. |
| CY3 (blue disc) | Y-rated safety capacitor across the isolation barrier | Gives switching noise a short path home so cables don't radiate it. Must be replaced only with a Y-rated part. |

&#91;image: Power supply section: QLK-EF20 transformer, TNY280 in front of it with D5 and PC2, the 33 µF and 4.7 µF capacitors, and the relays labelled RLY1\]

*Switching supply: the yellow-taped transformer (T1, QLK-EF20), the TNY280 just in front of it, the D5/PC2 clamp beside it, and the 33 µF bulk capacitor with L1 at its base.*

**Spike clamp:** TNY280 drain → D5 → 100 Ω → PC2 with 100 kΩ across it → back to the high-voltage DC bus. If D5 or PC2 fails, the TNY280 usually follows soon after.

**Feedback loop:** output voltage → TL431 → PC817 LED → light → phototransistor → TNY280 EN/UV pin → skip or fire the next cycle.

## Low-voltage outputs (center)

The transformer puts out rapid bursts, not smooth DC; this section rectifies them and smooths them into steady rails — +15V (fan control, CN2), +12V (relay coils, Modbus terminal) and +5V (logic). The capacitors are wired **in parallel** (each from its rail to ground), not in series.

| Part | What it is | Plain-English job |
| --- | --- | --- |
| D8 | Output rectifier diode | Turns the transformer's bursts into one-way pulses. |
| EC9, 470 µF / 35V | First output capacitor (upstream, per your trace) | Takes the full pulses; does the heavy smoothing. Runs hardest. |
| L3 | Axial inductor, same value as L1 | Blocks leftover high-frequency spikes. |
| EC7, 470 µF / 35V | Second output capacitor | Delivers the fan's +15V (CN2 white wire), referenced to the high-voltage ground. |
| L2 | Black drum inductor | Possibly one more filter stage before EC5/EC6 (unconfirmed). |
| EC5, EC6, 470 µF / 25V | Capacitors, believed on the 7805's input side (EC6 confirmed: its + lead feeds the 7805 input, silkscreen "+12V", plus every relay coil and ULN2003A COM, and its − lead is on PROG1 GND; EC5 still to check) | Keep the regulator's input steady; two caps share ripple current. |
| IC7, UTC7805 | 5V linear regulator, on the finned heat sink | Burns off the excess voltage as heat to give a quiet, steady 5V. Pins (printed face, legs down): input, ground (+ tab), output. |
| EC10 | Small capacitor beside the 7805 | Likely the 5V output capacitor that keeps the regulator stable. |
| ZD3, ZD4, 1N4737 | 7.5V, 1W zener diodes | Voltage-shaping, not spike clamps: either two in series making \~15V, or a dropper that cuts the 7805's input so it runs cooler. |
| ZD5 | Zener, marking unreadable | Likely the same 7.5V part. |
| R50 | Large power resistor near CN2 | Probably works with the zeners as a resistor + zener regulator. |
| D9 | Diode near R50 | Possibly rectifies a second transformer winding (unconfirmed). |
| PC3, PC4 | Small ceramic capacitors (smaller than PC2) | Likely a snubber across D8 and a feedback-loop stabilizer. |

**Confirmed:** EC9 → L3 → EC7 is a separate, non-isolated +15V supply for the fan. Its negative and CN2's AGND both connect to the 33 µF capacitor's negative (the high-voltage ground) and are open to PROG1 GND. Treat EC7/EC9 as mains-referenced whenever the board is powered. The isolated 12V that feeds the relays and the 7805 must come from a different winding, not yet traced.

&#91;image: Right edge of the board: CN2 with VS, AGND and +15V labels, R50, D9, zeners ZD3 to ZD5, the 7805 on its heat sink, and optocouplers IC3 and IC4\]

*Fan side: CN2 (labelled VS / AGND / +15V), R50 and D9, the 1N4737 zeners ZD3–ZD5, the UTC7805 on its heat sink, and the fan optocouplers IC3 and IC4 at the bottom.*

## Control and connections

The STM8 microcontroller on the back is the board's brain: it reads the sensors and inputs, drives the relays, fan and display, and talks Modbus. Everything that thinks or senses runs on the 5V rail.

| Part | What it is | Plain-English job |
| --- | --- | --- |
| IC2 (back side, large square chip) | STM8 microcontroller | Runs the appliance's program. |
| PROG1 (RST / GND / SWIM / +5V) | Programming header | Factory programming port (SWIM = ST's one-wire debug). Its +5V and GND pins are the easiest place to check the 5V rail. |
| CST1, 11.0592 MHz | Crystal | Sets the chip's timing; this frequency divides evenly into serial baud rates. |
| RLY1, RLY2, RLY3 | JZC-32F relays: 12V coil, one normally-open contact (4 pins, no NC) | RLY1 signals the water valve to open (it closes a contact; it does not power the valve). RLY3 switches the remote on/off output (CN5) and RLY2 the remote heat/cool output (CN3). Coils are 12V, about 300 Ω each, fed from EC6 +; both will be unused in the planned modification. The MCU drives each coil through the ULN2003A driver chip on the back. |
| Gray terminal block (GND / 485A / 485B / +12V) | Modbus over RS-485, plus 12V out | Talks to a wall controller over two wires; 12V can power it. ZD1/ZD2 guard the data lines. |
| CN1 (wide connector) | Display connector (confirmed) | 14 pins, numbered as printed on the display board: 14 = GND, 13 = +5V, 3 = no connection found; the other 11 go straight to STM8 pins 22–27, 30–32, 35 and 36. The display board carries a 74HC164 shift register: the STM8 clocks 8 bits of segment data into it over two or three lines, and most likely drives the digit selects and reads the buttons directly on the rest. |
| CN2 (VS / AGND / +15V, 5 wires) | Brushless DC fan (confirmed) | Red = high-voltage DC motor power (confirmed); black = ground; white = +15V control power; yellow = speed command; blue = speed feedback. |
| IC3, IC4 | Optocouplers beside CN2 | Isolate the fan signals (fan-side pins confirmed on AGND). IC3: the MCU lights the LED; its transistor feeds +15V through 5.1 kΩ into the yellow speed line. IC4: the fan's blue tach line pulls the LED low (fed from +15V through 2.4 kΩ); its transistor signals the MCU. |
| CN3 | Heat/cool (per manual) | Relay output, switched by RLY2. Unused in the modification: heat/cool will be set over Modbus. |
| CN5 | Remote on/off | Relay output, switched by RLY3. Unused in the modification: on/off will be set over Modbus. |
| TEMP1 | Temperature sensor input | Room (ambient) and coil temperature sensors. Pins 3–4 = room sensor (AT), pins 1–2 = coil sensor (CT), confirmed on the bench (removing pin 4 gives P4, the room-sensor fault). Pins 1 and 3 are ground; pins 2 and 4 run through 33 kΩ (333) resistors to STM8 pins 18 (PB3, ADC channel 3, coil) and 19 (PB2, ADC channel 2, room). Each signal pin has a 4.7 kΩ pull-up to +5V (measured in circuit), forming the divider with the sensor; the 33 kΩ is a series resistor into the ADC. Both sensors are 5 kΩ-at-25 °C NTC thermistors (manual section 11, Resistance Chart; Beta about 3470). |
| CN6, NET1 | Other connectors | CN6 pin 2 goes to STM8 pin 21 (PB0, an analog input), with a 10 kΩ pull-up to +5V and its other pin on ground, so CN6 is a sensor or switch input. NET1 is a 3-wire input: one end pin is +12V (through part O10), the other end is ground, and the middle pin drives IC8's LED, so an external device signals STM8 pin 10 by pulling the middle pin low. Pin numbering on both connectors is assumed (no marking). |
| IC8, EL817 | Optocoupler near TEMP1 | Isolated input: its LED is driven from NET1 pin 2, its transistor signals STM8 pin 10 (PA5). |
| IC1, IC6 (back side, 8-pin) | Support chips | One is the Atmel EEPROM (ATMLH032); the other is likely the RS-485 transceiver (marked 6L8184, unconfirmed). See Main chips. |

&#91;image: Control area: RS-485 terminal block, PROG1 header, 11.0592 MHz crystal, IC8, TEMP1, NET1, CN6 and CN1\]

*Control and connections: the Modbus terminal block (GND / 485A / 485B / +12V), the PROG1 programming header, crystal CST1, IC8, TEMP1 at the lower left, and NET1, CN6 and CN1 along the bottom.*

## Main chips

Four chips do the control work: the STM8S105 decides, the ULN2003A switches the relays, the Atmel EEPROM remembers settings, and an RS-485 transceiver handles Modbus.

| Chip (marking) | What it is | Job on this board |
| --- | --- | --- |
| STM8S105S6T6C (IC2, back side, 44-pin LQFP) | ST 8-bit microcontroller: up to 16 MHz, 32 KB program flash, 2 KB RAM, 1 KB built-in data EEPROM, 10-bit analog-to-digital converter, UART, SPI and I2C | The brain. Reads the thermistor through its ADC, runs the display, talks Modbus through its UART, and tells the ULN2003A which relays to turn on. Programmed through the SWIM pin on PROG1. Read-out protection is on (confirmed with an ST-LINK V2 and stm8flash: option bytes and all 32 KB of flash read back as zeros), so the factory firmware cannot be backed up; removing the protection erases it. |
| ULN2003A (back side) | 7-channel Darlington transistor array, about 500 mA per channel, with built-in clamp diodes | Relay driver. Each MCU pin switches one channel, which pulls a 12V relay coil to ground; the internal diodes absorb the coil's turn-off kick. Spare channels may drive a buzzer or LEDs. |
| ATMLH032 (8-pin, back side) | Atmel (now Microchip) serial EEPROM. Top line decodes as ATML = Atmel, H = industrial grade, 0 / 32 = made in 2020, week 32. The second line gives the part, e.g. "02C" = AT24C02C. | Non-volatile memory for settings, setpoints and calibration that survive power-off. Talks to the MCU over two wires (I2C). The 2020 date matches the board's 2020-11-09 label. |
| 6L8184 (8-pin) | Not identified; this line is probably a date or lot code, with the part name on another line | If its pins connect to the 485A / 485B terminals, it is the RS-485 transceiver (MAX485-type): it converts the MCU's serial signal to the two-wire differential bus. |

&#91;image: Solder side: the STM8S105 (IC2) with solder thieves at its corners, 8-pin chips IC6 and IC1 at the left, the R47/R43/R44 group and the CN1 pin column at the right\]

*Solder side: the STM8S105 (IC2) in the centre, IC6 (RS-485) at the upper left, IC1 (likely the EEPROM) at the left, and the solder spike above R44 at the upper right.*

**To confirm the RS-485 chip (unpowered):** continuity from its pins to 485A and 485B. On most RS-485 transceivers, pin 6 = A and pin 7 = B. Then read any other lines printed on the chip.

Source: [Microchip AT24C package marking information](https://onlinedocs.microchip.com/oxy/GUID-034CEF0C-10FB-4F15-8381-13C5702764C5-en-US-1/GUID-B671B486-900A-4BC7-B78E-4B15F12CE947-high.pdf)

## Display board (MXLK04-D10)

The display board is a separate panel (PCB MXLK04-D10, label 82300061, 2020-08-05) with a 2-digit display, eight indicator LEDs, five buttons, a buzzer and an infrared remote receiver. It connects to the main board's CN1 through its own 14-pin connector, CN8; pin 1 is at the right end and pin 14 (marked with a triangle) at the left.

&#91;image: Display board front: 2-digit 7-segment display, LED4 to LED7 and LED9, buttons SW1 to SW5, buzzer BUZ1, SMD LEDs LED1 to LED3 and the infrared receiver REC1 on sleeved leads\]

&#91;image: Display board back: 74HC164 (IC6), resistor rows R30 to R37, transistors Q3, Q5, Q6 and connector CN8 with its 14-wire cable\]

| Part | What it is | Likely role |
| --- | --- | --- |
| IC6, 74HC164 (back) | 8-bit shift register, no output latch | Takes segment data one bit at a time from the STM8 and drives 8 lines at once |
| R30–R37 (back) | Eight resistors in a row | Likely one current-limit resistor per segment line |
| 2-digit 7-segment display | Two digits with decimal points | The spare firmware lights one digit, then the lamp group, then the other digit. Each stays on for about 1 ms, and the scan repeats about every 4 ms, so the display is meant to look steady. |
| Q3, Q6 (back) | Small transistors | Likely the two digit-select switches |
| Q5 (back) | Small transistor | Likely switches the group of indicator LEDs |
| Q7 with R44, R45, R47 (back, beside the buzzer) | Small transistor | Buzzer driver |
| LED4–LED7, LED9; LED1–LED3 (SMD) | Indicator LEDs | These are the mode and fan lamps. On the current spare firmware, fan-only mode lights the Cool and Heat lamps at about one quarter brightness. Ultra-low fan speed lights all three fan lamps at about one quarter brightness. On the main screen, the three small room lamps stay at full brightness while the unit is on. |
| SW1–SW5 | Push buttons | User controls |
| BUZ1 | Buzzer | Beeps on key presses and alerts |
| REC1 | Infrared remote receiver | Turns remote-control signals into pulses the STM8 decodes |
| C1 47 µF, C31 10 µF; C20–C24 (back) | Capacitors | Supply smoothing; the small ones likely filter the button and IR lines |

**CN8 pin map (traced).** The display refreshes in three phases — digit 1, digit 2, LED group — with the 74HC164 supplying the 8 segment or LED lines for each phase.

| CN8 pin | STM8 pin | Function |
| --- | --- | --- |
| 1 | 36 (PE0) | IR receiver output (REC1, via R43) |
| 2 | 35 (PE1) | 74HC164 data (19.5 kΩ pull-up on the display board) |
| 3 | 37 (PD0) | 74HC164 clock |
| 4 | 32 (PG0) | Digit 1 select (Q3) — **right** |
| 5 | 31 (PC7) | Digit 2 select (Q6) — **left** |
| 6 | 30 (PC6) | LED group select (Q5) |
| 7 | 27 (PC5) | Button SW3 (pressed = low) |
| 8 | 26 (PC3) | Button SW2, Down |
| 9 | 25 (PC2) | Button SW1 (pressed = low) |
| 10 | 24 (PC1) | Button SW4, Fan |
| 11 | 23 (PE5) | Button SW5, Power |
| 12 | 22 (PE6) | Buzzer (Q7) |
| 13 | — | +5V; also the 74HC164 clear pin and REC1's supply (via R46) |
| 14 | — | GND |

## Grounds and isolation

The board has two separate grounds, and measurements must never mix them.

- **High-voltage (primary) ground:** the negative lead of the 33 µF capacitor. Tied to the mains through the bridge. The TNY280 and the fan's motor power are referenced to it. Not safe to touch with power on.
- **Low-voltage (secondary) ground:** shared by the 5V logic, the MCU, sensors, display, Modbus and (likely) the 12V relay rail. PROG1 GND, the 7805's middle pin and the terminal block GND are all on it.

The transformer and the optocouplers (PC817, IC3/IC4, EL817) keep the two sides apart; CY3 bridges them only for high-frequency noise. Confirmed by continuity: CN2's AGND, the fan's +15V supply (EC9 → L3 → EC7) and the fan-side pins of IC3 and IC4 are all on the high-voltage ground, and the two grounds measure open to each other.

**Measuring rule:** low-voltage readings → black lead on PROG1 GND or the terminal block GND. High-voltage readings → the big capacitor's negative lead, with care. Never clip a mains-earthed scope ground to the high-voltage side without an isolation transformer.

## Open questions

- Which winding and rectifier supply the isolated 12V for the relays and the 7805?
- Are EC5 and EC6 both on the 7805's input, and does L2 sit between them and EC7/EC9?
- Are ZD3/ZD4 a series 15V regulator or a dropper ahead of the 7805? What is ZD5?
- Does the existing Modbus register map already include on/off and heat/cool? Capturing bus traffic from the original board would show it.
- What are R50 and D9 feeding — the CN2 VS/+15V lines?
- Is the 3-leg part by IC14 a TL431, and what is the yellow disc at the AC input (Y cap or MOV)?
- What are CN6, NET1 and the silver dot by EC10?
- Which fan coil unit brand and model is this from? Web searches for MXLK08-P10 and the label numbers found nothing.
