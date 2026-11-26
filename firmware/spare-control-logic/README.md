# Spare-board DHT22 + dehumidify (build step 7 / FF-24)

Climate valve + PI fan (step 6) plus DHT22 humidity and dehumidify mode.

- **PB4 (package pin 17)** → ULN2003A IN3 → **RLY1** → water valve  
- Fan: **PD2 / pin 39** PWM (active low), **PE2 / pin 34** tach  
- **DHT22 / AM2302 on CN6:**  
  - **CN6 pin 2** → **PB0 / package pin 21** (data)  
  - **CN6 pin 1** = GND  
  - **+5 V from PROG1** (do not swap VCC onto the data pin)  
- FW **46901 = 405** (404 start-pulse was too easy to miss / OD fix)

**Do not flash without Nate’s OK.** Korad **12 V on EC6+**; ST-LINK **SWIM / GND / RST** only.  
When PROG1 +5 V feeds the DHT22, do not also run Korad + ST-LINK PROG1 +5 V together for programming — power/program as Nate directs.

**FW 405 DHT fix:** host start pulse is a synchronous **~18 ms open-drain low** on **PB0 / pin 21** every 2 s (must show as a clear dip on CN6 pin 2 / pin 21). If the line stays flat at 5 V after flashing **405**, scope **package pin 21** directly — if pin 21 dips but CN6 does not, the series path is open.

## DHT22 / humidity Modbus (Poll these)

| Reg | R/W | Meaning |
|-----|-----|---------|
| **46811** | R | Humidity, tenths % RH (552 = 55.2 %) |
| **46812** | R | DHT22 temperature, tenths °F (always DHT22; 32767 if invalid) |
| **46813** | R | DHT22 fault (1 = fault; also locks out dehumidify) |
| **46816** | R | Room dew point, tenths °F |
| **46914** | R | DHT22 failed-reading count |
| **46919** | R | Lo = EEPROM load flag; **hi = DHT bits captured last try** (40 = full frame) |
| **28328** | R/W | Room temp source: 0 thermistor, 1 DHT22 (falls back on fault) |
| **28329** | R/W | Humidity target % RH (default 50) |
| **28413** | R/W | Humidity band % RH (default 3) |
| **28414** | R/W | Dehumidify temp floor, whole °F (default 68) |
| **28418** | R/W | Dew-point margin, tenths °F (default 20 = 2.0 °F) |
| **28302** | R/W | Mode; **2 = dehumidify** — write rejected (exc 03) if DHT fault |
| **46901** | R | Firmware version (**405**) |

Also: **46801** room (source per 28328), **46805** valve, **46911** fan-blocked (bit **4** = dew gate), **46920/46921** why-codes.

## Dehumidify rules

- Valve opens when RH > target + band; closes below target − band; also closes if room < floor (68 °F).
- Fan at **minimum** only while valve open **and** RH > target **and** coil ≤ dew − margin (1 °F hysteresis). Else fan off.
- DHT fail ×3 → **46813=1**; if mode was dehum → switch to **cool**.
- M button skips dehum when DHT unhealthy; Modbus mode=2 returns exception 03.

### Extra why-codes (46920 / 46921)

| 46920 | Meaning |
|------|---------|
| 3 | Dehum — humidity satisfied / dry |
| 15 | Dehum — room below temperature floor |
| 16 | Dehum — humidity demand (valve open) |
| 17 | Dehum — DHT22 fault |

| 46921 | Meaning |
|------|---------|
| 11 | Off — coil above dew-point gate |
| 12 | Run — dehum min rpm |

## Override + verbosity (unchanged)

**28501** override enable (30 min auto-clear). **28502** forced valve. **28504** verbosity. Freeze/faults still win.

## PC harness first

```
cd tools/control-harness && make run
```

## Nate bench (after OK to flash)

1. Confirm **spare** board. DHT22: CN6 pin1 GND, CN6 pin2 data→PB0/pin21, **+5 V from PROG1**.
2. Korad: **12 V / 0.3 A** on **EC6+** (or as Nate specifies with PROG1 +5 V for the sensor).
3. ST-LINK: **SWIM / GND / RST** only when flashing.
4. `cd firmware/spare-control-logic && make && make flash`
5. Expect **46901 = 405**.

### Retest after flash

```
# Must be 405 (404 had a weak/async start; 403 stubs 46813=1 forever)
mbpoll -a 15 -b 9600 -t 3 -r 46901 -c 1 /dev/ttyUSB0

# Humidity, DHT temp, fault, dew (wait ≥2 s; watch for ~18 ms lows on CN6 pin 2)
mbpoll -a 15 -b 9600 -t 3 -r 46811 -c 6 /dev/ttyUSB0

# Fail count + bits-seen (46919 hi byte)
mbpoll -a 15 -b 9600 -t 3 -r 46914 -c 1 /dev/ttyUSB0
mbpoll -a 15 -b 9600 -t 3 -r 46919 -c 1 /dev/ttyUSB0
```

Expect: **46813=0**, **46811** ~ room RH×10, **46812** near room temp, **46816** dew < room when RH < 100%.  
Scope: CN6 pin 2 / **PB0 pin 21** should drop for **~18 ms every 2 s**.  
If **46919** hi byte stays 0 while **46914** climbs: no edges after the start pulse (sensor silent / wiring).

Optional dehum: `mbpoll -a 15 -b 9600 -t 4 -r 28302 /dev/ttyUSB0 2` then watch **46920/46921/46805**.

## Build

```
make          # needs SDCC
make flash    # only with Nate OK — write, verify, -R
```

Artifact: `build/main.ihx`
