# Spare-board display walk

This program lights one output of the display shift register at a time. You watch the display and write down which segment or LED comes on. You do not put a meter on the segment wires.

Use the spare board on the bench. The board in the fan coil keeps its original firmware.

The names in `display_map.h` are still unknown. `0xFF` means not measured. The one-second pause is a choice, not a time taken from the original unit. The original display moves every 2 ms. This test holds each lamp so you can write.

Building this folder does not write the chip. These steps do not either.

## Bench steps

Do this with the Korad output off until step 7.

1. Use the spare board. Leave the board in the fan coil alone. Leave the spare board's mains input unplugged, and leave the fan plug out of CN2.

2. Plug the 14-pin cable into CN1 on the main board and CN8 on the display board.

3. Set the Korad to 12.0 V and a current limit of 0.3 A. Leave its output off. The positive lead goes to EC6 + in the next step.

4. Clip the Korad positive lead to the + lead of capacitor EC6 (silkscreen +12 V). That lead is the input of the UTC7805.

5. Clip the Korad negative lead to PROG1 pin GND.

6. Leave the ST-LINK unplugged from PROG1. PROG1's pins are RST, GND, SWIM, and +5 V. This test does not use them.

7. Turn the Korad output on. The draw should stay well under 0.3 A. The earlier idle reading was about 0.02 A, and one lamp does not add much. RLY1 (valve, PB4, package pin 17), RLY2 (PA6, package pin 11), and RLY3 (PA4, package pin 9) should stay silent. The fan pin PD2 (package pin 39) is held high, which is off. CN2 stays unplugged anyway. If the supply hits 0.3 A, or a relay clicks, turn the Korad output off.

Powering the board does not load this program. Until the spare chip is programmed, the display does whatever the old firmware does. On the last bench test it lit for about two seconds and then went dark. Programming is a separate step, and it erases the chip. These instructions do not do that.

Once this program is running:

8. Wait for the dark pause, about two seconds. All three selects are off (high): digit 1 on PG0 (package pin 32, CN1 pin 4), the LED group on PC6 (package pin 30, CN1 pin 6), and digit 2 on PC7 (package pin 31, CN1 pin 5).

9. The first lamp is shift-register output Q0 on digit 1. Digit 1's select goes low: PG0, package pin 32, CN1 pin 4. It stays about one second. Write what you see.

10. The next lamp is that same Q0 on the LED group. Its select goes low: PC6, package pin 30, CN1 pin 6. Write what you see.

11. The next lamp is that same Q0 on digit 2. Its select goes low: PC7, package pin 31, CN1 pin 5. Write what you see.

12. Repeat those three slots for Q1, then Q2, and so on through Q7. After Q7 on digit 2, the dark pause comes back, and Q0 on digit 1 starts again. A one-second dark in the middle means that output lit nothing in that slot. The long dark, about two seconds, is the start.

13. On a digit, write the segment letter, or "dp", or "nothing". On the LED group, write the LED number printed on the display board (the board on CN8): LED1, LED2, LED3, LED4, LED5, LED6, LED7, or LED9. Or write "nothing".

14. Put the output numbers into the defines in `display_map.h`. Leave anything you did not see as `0xFF`.

Segment letters, looking at a digit:

```
  a
f   b
  g
e   c
  d   dp
```

Data is PE1, package pin 35, CN1 pin 2. Clock is PD0, package pin 37, CN1 pin 3. You do not need to probe them.

## What to write down

Digit 1 is PG0, package pin 32, CN1 pin 4.

The LED group is PC6, package pin 30, CN1 pin 6.

Digit 2 is PC7, package pin 31, CN1 pin 5.

```
Q0   digit 1:          LED group:          digit 2:
Q1   digit 1:          LED group:          digit 2:
Q2   digit 1:          LED group:          digit 2:
Q3   digit 1:          LED group:          digit 2:
Q4   digit 1:          LED group:          digit 2:
Q5   digit 1:          LED group:          digit 2:
Q6   digit 1:          LED group:          digit 2:
Q7   digit 1:          LED group:          digit 2:
```

LED1, LED2, and LED3 are blue. LED4, LED5, and LED6 are the white speed lamps. LED7 is blue. LED9 is the red heat lamp.

## Build

From this folder, run `make`. That only compiles. It does not write the chip.

The default pause is `SLOT_DWELL_MS` in `display_map.h`. 1000 is about 0.995 s on this crystal. `CYCLE_GAP_MS` is the dark pause, about 1.99 s when set to 2000.
