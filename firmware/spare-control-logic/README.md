# Spare-board control logic (build step 6 / FF-23)

Climate valve + PI fan target on top of the proven fan / valve hardware path.

- **PB4 (package pin 17)** → ULN2003A IN3 → **RLY1** → water valve  
  MCU **high** = relay on. Reset / safe = **low** (off).
- Fan: **PD2 / pin 39** PWM (active low), **PE2 / pin 34** tach
- Decision code lives in `firmware/control/` — same sources the **PC harness** runs
- FW **46901 = 402**

**Do not flash without Nate’s OK.** Korad **12 V on EC6+**; ST-LINK **SWIM / GND / RST** only.

## Override registers (plain English)

**28501 — Override enable (0 or 1)**  
Turns on “manual valve” mode. It **auto-clears after 30 minutes** or on restart. Not saved to EEPROM.

**28502 — Forced valve state (0 or 1)**  
While 28501 is on: **0 = closed**, **1 = open**. Minimum on/off times (**28411** / **28412**) still apply, so the relay will not chatter.

**Safety still wins during override**  
Freeze guard (coil ≤ 36 °F close, reopen above 41 °F) and sensor faults still force the valve closed. On a spare board with **unplugged** room/coil sensors you will see P4/P5 and override will **not** open the valve — attach the pots (or use FW 401 for click-only).

## Climate rules (this cut)

- **Cool:** open when room ≥ cool SP + open threshold (28408, default 0.5 °F); close when room ≤ SP − close threshold (28409). Auto fan also waits for fan-at-min close delay (28410).
- **Heat:** mirror image using heat SP.
- **Fan-only / unit off / valve not fitted:** valve closed.
- **Dehumidify:** valve stays closed until DHT22 (step 7).
- **Coil usefulness:** fan may run when |coil − room| is large enough (28416/28417); min run (28419).
- **Auto fan:** simple PI → **46814** % → **46815** rpm between 28405–28406.

## Key Modbus registers

| Reg | R/W | Meaning |
|-----|-----|---------|
| **46805** | R | Valve relay live (0/1) — PB4 / pin 17 |
| **46814** | R | PID output % |
| **46815** | R | Fan target rpm |
| **46907–46909** | R | PID error / P / I (tenths) |
| **46910** | R | Valve lock s, else override s remaining |
| **46911** | R | Fan-blocked flags (1 coil, 2 min-run, 8 freeze, 16 fault, 32 valve) |
| **46904** | R | PE2 / pin 34 live level (moved here from 46911) |
| **28501** | R/W | Override enable (30 min auto-clear) |
| **28502** | R/W | Forced valve while override on |
| **28408 / 28409** | R/W | Valve open / close thresholds (tenths °F) |
| **28411 / 28412** | R/W | Min on / off (s). Default **0** on spare for quick tests; use **300** for 5 min |
| **46901** | R | Firmware version (**402**) |

## PC harness first

```
cd tools/control-harness && make run
```

Unit tests + scenario CSVs. Prefer this for control tweaks before any flash.

## Nate bench (after OK to flash)

1. Confirm **spare** board (not the unit board).
2. Korad: **12 V / 0.3 A** on **EC6+**.
3. ST-LINK: **SWIM / GND / RST** only on **PROG1**.
4. Room + coil pots attached (so P4/P5 clear).
5. `cd firmware/spare-control-logic && make && make flash`
6. Check version:

```
mbpoll -a 15 -b 9600 -t 3 -r 46901 -c 1 /dev/ttyUSB0
```

Expect **402**.

7. Set cool mode / setpoint below room (or heat above) and watch **46805** / **PB4 pin 17**. For a quick override click with pots fitted:

```
mbpoll -a 15 -b 9600 -t 4 -r 28501 /dev/ttyUSB0 1
mbpoll -a 15 -b 9600 -t 4 -r 28502 /dev/ttyUSB0 1
```

## Follow-ups

- EEPROM save for 28401–28419 tuning block
- Dehumidify / DHT22 / dew-point fan gate (step 7)
- Wax-lag room model polish; PID step-test tooling
- Full gain scheduling

## Build

```
make          # needs SDCC
make flash    # only with Nate OK — write, verify, -R
```

Artifact: `build/main.ihx`
