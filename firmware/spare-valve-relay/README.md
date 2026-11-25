# Spare-board valve relay (build step 6 / FF-22)

Extends fan PWM + tach with **RLY1 water-valve** drive:

- **PB4 (package pin 17)** → ULN2003A IN3 → **RLY1** → OUT1 / valve actuator
- MCU **high** = relay on (valve powered). Reset / safe = **low** (off).
- Status on Modbus **46805** (0/1)
- Bench override via **28501** / **28502** (not saved to EEPROM)
- Keeps fan / display / Modbus / EEPROM from `spare-fan-loop` (FW 310 base)

FW **46901 = 401**. Climate open/close logic is **not** in this step — without override the valve stays closed.

## Power / probe rules

1. Korad **12 V / ~0.3 A on EC6+** only.
2. ST-LINK **SWIM / GND / RST** only — do **not** also feed PROG1 +5 V.
3. Flash **only with Nate’s OK** on the named board (spare). After flash: write, verify, then `stm8flash … -R`.
4. Scope ground stays on the **logic** side (never across the isolation barrier).

## Key registers

| Reg | R/W | Meaning |
|-----|-----|---------|
| **46805** | R | Valve relay live (0/1) — mirrors PB4 / pin 17 |
| **28501** | R/W | Override enable (0/1). Auto-clears after **30 min** or on restart |
| **28502** | R/W | Forced valve (0/1) while 28501=1. Min on/off still apply |
| 28411 | R/W | Min on time (s), RAM, default **0** (bench click). Use 300 for 5 min |
| 28412 | R/W | Min off time (s), RAM, default **0** |
| 46901 | R | Firmware version (**401**) |
| 46910 | R | Valve lock seconds, else override seconds remaining |

Fan / room / coil registers from step 5 are unchanged (46801–46804, 46808, 46911–46915, 28301/28303, …).

## Nate bench test (relay click)

Numbered steps. Each names the pin or connector.

1. Confirm the **spare** board is on the bench (not the unit board).
2. Korad: **12 V / 0.3 A** on **EC6+** (and EC6− / board ground).
3. ST-LINK: **SWIM / GND / RST** only on **PROG1** — no PROG1 +5 V with Korad.
4. With Nate’s OK: `cd firmware/spare-valve-relay && make && make flash`
5. USB-RS485 → board Modbus (addr **15**, **9600 8N1**). Check version:

```
mbpoll -a 15 -b 9600 -t 3 -r 46901 -c 1 /dev/ttyUSB0
```

Expect **401**.

6. Read valve status (should be **0** after reset):

```
mbpoll -a 15 -b 9600 -t 3 -r 46805 -c 1 /dev/ttyUSB0
```

7. Enable override and force valve **open**:

```
mbpoll -a 15 -b 9600 -t 4 -r 28501 /dev/ttyUSB0 1
mbpoll -a 15 -b 9600 -t 4 -r 28502 /dev/ttyUSB0 1
```

8. Confirm **46805 = 1**. Probe **PB4 / package pin 17** (or ULN IN3): expect **~5 V**. Listen for the **RLY1** click. Multimeter across the relay coil drive path should show the ULN sunk side active.
9. Force valve **closed**:

```
mbpoll -a 15 -b 9600 -t 4 -r 28502 /dev/ttyUSB0 0
```

Expect **46805 = 0**, **PB4 / pin 17 ~0 V**, second click.
10. Clear override (also forces closed):

```
mbpoll -a 15 -b 9600 -t 4 -r 28501 /dev/ttyUSB0 0
```

11. Optional min-time check: write `28411=5`, `28412=5`, then toggle 28502 — changes should hold for 5 s (46910 counts down).
12. Confirm fan/display still work (Fan button, 46804 rpm with tach gen if connected).

**No wax actuator needed** for this bring-up — the click and PB4 level are enough. OUT1 mains / 24 V transformer stay unpowered on the spare bench.

## Build / flash

```
make
make flash   # only with Nate OK — write, verify, -R (no unlock)
```

Artifact: `build/main.ihx`
