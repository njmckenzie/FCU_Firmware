# Spare-board control logic (build step 6 / FF-23)

Climate valve + PI fan target on top of the proven fan / valve hardware path.

- **PB4 (package pin 17)** → ULN2003A IN3 → **RLY1** → water valve  
  MCU **high** = relay on. Reset / safe = **low** (off).
- Fan: **PD2 / pin 39** PWM (active low), **PE2 / pin 34** tach
- Decision code lives in `firmware/control/` — same sources the **PC harness** runs
- FW **46901 = 403**

**Do not flash without Nate’s OK.** Korad **12 V on EC6+**; ST-LINK **SWIM / GND / RST** only.

## Override + verbosity (plain English)

**28501 — Override enable (0 or 1)**  
Turns on “manual valve” mode. It **auto-clears after 30 minutes** or on restart. Not saved to EEPROM. *(New in our firmware — not original Chiltrix.)*

**28502 — Forced valve state (0 or 1)**  
While 28501 is on: **0 = closed**, **1 = open**. Minimum on/off times (**28411** / **28412**) still apply.

**28504 — Status verbosity (0 or 1)**  
- **0 (default):** compact — use **46920–46923** why/status codes only.  
- **1:** also fills **46924–46929** extra debug fields.  
Not saved to EEPROM. ASCII strings are not on the chip (flash/RAM); codes + this table are the human path.

**Safety still wins during override**  
Freeze guard (coil ≤ 36 °F close, reopen above 41 °F) and sensor faults still force the valve closed. With **unplugged** sensors (P4/P5), override will **not** open the valve — attach pots.

## What’s happening? (Poll these)

Existing live values stay as-is: **46805** valve, **46814–46815** PID%/target, **46907–46911** PID parts / timer / blocked bits.

| Reg | Always? | Meaning |
|-----|---------|---------|
| **46920** | yes | **valve_why** — why valve is open/closed (codes below) |
| **46921** | yes | **fan_why** — why fan is running/stopped |
| **46922** | yes | **status_bits** — packed flags |
| **46923** | yes | **eff_mode** — 0 auto→resolved, 1 cool, 2 dehum, 3 fan, 4 heat |
| **46924** | high only | Demand tenths °F (signed; cool: room−SP, heat: SP−room) |
| **46925** | high only | Climate want (0/1) before safety |
| **46926** | high only | Valve want after locks |
| **46927** | high only | Seconds fan held at minimum |
| **46928** | high only | Seconds since fan start |
| **46929** | high only | Seconds since last PID step |

### 46920 valve_why labels

| Code | Plain English |
|------|----------------|
| 0 | Closed — unit off |
| 1 | Closed — valve not fitted (param 10) |
| 2 | Closed — fan-only mode |
| 3 | Closed — dehumidify stub (needs DHT22) |
| 4 | Closed — no demand (within band) |
| 5 | Closed — past close threshold |
| 6 | Open — waiting fan-at-min close delay |
| 7 | Closed — freeze guard |
| 8 | Closed — room sensor fault (P4) |
| 9 | Closed — coil sensor fault (P5) in cool |
| 10 | Closed — min-off lock (want open) |
| 11 | Open — min-on lock (want close) |
| 12 | Open — climate demand / holding |
| 13 | Open — override forced |
| 14 | Closed — override forced |

### 46921 fan_why labels

| Code | Plain English |
|------|----------------|
| 0 | Off — unit off |
| 1 | Off — sensor fault |
| 2 | Off — freeze |
| 3 | Off — coil not useful |
| 4 | Off — valve closed (heat/dehum) |
| 5 | Off — E0 tach fault (PE2 / pin 34) |
| 6 | Run — fixed Fan speed / custom |
| 7 | Run — auto PI |
| 8 | Run — cool + valve closed → min rpm |
| 9 | Run — min-run hold |
| 10 | Run — PI hunting / saturated |

### 46922 status_bits

| Bit | Mask | Meaning |
|-----|------|---------|
| 0 | 1 | Valve on (PB4 / pin 17 high) |
| 1 | 2 | Override active |
| 2 | 4 | Freeze latched |
| 3 | 8 | Climate wants valve open |
| 4 | 16 | Fan run command |
| 5 | 32 | PID integral held (anti-windup) |
| 6 | 64 | PID hunting / saturated |
| 7 | 128 | Safety force-close (freeze or fault) |

### Example Poll

```
# Compact: version + why codes
mbpoll -a 15 -b 9600 -t 3 -r 46901 -c 1 /dev/ttyUSB0
mbpoll -a 15 -b 9600 -t 3 -r 46920 -c 4 /dev/ttyUSB0

# Turn on extras
mbpoll -a 15 -b 9600 -t 4 -r 28504 /dev/ttyUSB0 1
mbpoll -a 15 -b 9600 -t 3 -r 46924 -c 6 /dev/ttyUSB0
```

## Climate rules (this cut)

- **Cool:** open when room ≥ cool SP + open threshold (28408, default 0.5 °F); close when room ≤ SP − close threshold (28409). Auto fan also waits for fan-at-min close delay (28410).
- **Heat:** mirror image using heat SP.
- **Fan-only / unit off / valve not fitted:** valve closed.
- **Dehumidify:** valve stays closed until DHT22 (step 7).
- **Coil usefulness:** fan may run when |coil − room| is large enough (28416/28417); min run (28419).
- **Auto fan:** simple PI → **46814** % → **46815** rpm between 28405–28406.

## Other key registers

| Reg | R/W | Meaning |
|-----|-----|---------|
| **46805** | R | Valve relay live (0/1) — PB4 / pin 17 |
| **46814** | R | PID output % |
| **46815** | R | Fan target rpm |
| **46907–46909** | R | PID error / P / I (tenths) |
| **46910** | R | Valve lock s, else override s remaining |
| **46911** | R | Fan-blocked flags (1 coil, 2 min-run, 8 freeze, 16 fault, 32 valve) |
| **46904** | R | PE2 / pin 34 live level |
| **28501** | R/W | Override enable (30 min auto-clear) |
| **28502** | R/W | Forced valve while override on |
| **28504** | R/W | Verbosity 0/1 |
| **28408 / 28409** | R/W | Valve open / close thresholds (tenths °F) |
| **28411 / 28412** | R/W | Min on / off (s). Default **0** on spare; use **300** for 5 min |
| **46901** | R | Firmware version (**403**) |

## PC harness first

```
cd tools/control-harness && make run
```

## Nate bench (after OK to flash)

1. Confirm **spare** board (not the unit board).
2. Korad: **12 V / 0.3 A** on **EC6+**.
3. ST-LINK: **SWIM / GND / RST** only on **PROG1**.
4. Room + coil pots attached (so P4/P5 clear).
5. `cd firmware/spare-control-logic && make && make flash`
6. Expect **46901 = 403**. Watch **46920/46921** while changing pots / mode.

## Follow-ups

- EEPROM save for 28401–28419 tuning block
- Dehumidify / DHT22 / dew-point fan gate (step 7)
- Wax-lag room model polish; PID step-test tooling

## Build

```
make          # needs SDCC
make flash    # only with Nate OK — write, verify, -R
```

Artifact: `build/main.ihx`
