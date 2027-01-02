# Spare-board DHT22 + dehumidify (build step 7 / FF-24)

Climate valve + PI fan (step 6) plus DHT22 humidity and dehumidify mode.

- **PB4 (package pin 17)** → ULN2003A IN3 → **RLY1** → water valve  
- Fan: **PD2 / pin 39** PWM (active low), **PE2 / pin 34** tach  
- **DHT22 / AM2302 (FW472):**  
  - Default **PROG1 SWIM** → **PD1 / package pin 38** (data); **PROG1 GND** / **+5 V**  
  - Selectable **CN6/PB0** via **28508** (0=PB0, 1=PD1)  
  - **No external pull-up** on the SWIM harness — firmware uses STM8 **internal pull-up** first  
  - If internal pull-up proves unreliable over many reads, add **4.7–10 kΩ** data→+5 V  
  - **Unplug DHT from SWIM before flashing**; connect **RST** for stm8flash recovery  
  - SWD disable delayed ~2 s after reset; hold **Power** at boot to keep SWIM for flash/debug  
- Current image: register **46901 = 491**. Once Automatic fan is satisfied, the valve closes after the close delay. A freeze, a room fault, or a cooling or dehumidify coil fault closes the valve at once, even while minimum-on is running, and then starts the full minimum-off time. A normal power-off still waits out minimum-on. Invalid saved setpoint limits and setpoints are replaced with the safe defaults. A limit write that would invert the range is rejected. Each digit and the lamp group stay on for about 1 ms, and one full scan takes about 4 ms, so the panel is meant to look steady. A mode or fan change still scans the display while the setting is saved, so the panel should not strobe. That save scan has been in the image since FW478. Ultra-low speed lights all three fan lamps at about one quarter brightness. Fan-only mode lights the Cool and Heat lamps at about one quarter brightness. Both of those dim lamps have been in the image since FW477. Gain scheduling is **28415**. From FW488, the PID defaults are an integral time of 900 seconds and a gain of 20 percent per degree Fahrenheit.
- Inner fan loop (FW480–482): tach rpm is an average of whole-millisecond periods. Holdings **28421–28427** set Kp, Ki divisor, deadband, loop time, duty floor, tach average, and slew. Holdings **28429–28432** set the duty seeds at 500 / 1000 / 1300 / 1600 rpm. Those values save to EEPROM. Write **28428 = 1** to restore the firmware defaults.
- Room source (FW483): while **28328 = 1** and the DHT22 is healthy, a missing room thermistor does not raise **P4**. Room temperature follows the DHT22. If the DHT22 fails, control falls back to a good thermistor and **28328** stays 1. If both room readings are bad, the unit shows **P4**, closes the valve, and stops the fan. While **28328 = 0**, a missing thermistor still shows **P4**. Coil fault **P5** is unchanged.
- Stored demand (FW484): while the room is at or past the active Cool or Heat setpoint, Automatic-fan stored demand winds down over time. The fan still stops at the setpoint. A later small dip starts from the reduced store. Faults still close the valve and stop the fan.
- Fan gaps (FW485): holdings **28408** and **28409** save to EEPROM. A write stays after a power cycle. The defaults stay 5 and 3 tenths of a degree Fahrenheit. Fixed fan speeds still start and stop with those two values. From FW487, Automatic fan holds near the setpoint instead of stopping on the close gap.
- Climate holdings (FW486): holdings **28401–28404**, **28410–28419**, and **28508** save to EEPROM. A write stays after a power cycle. The defaults stay the same. After a restart, **28411** and **28412** come back as 300 seconds when they were never changed. Control still uses those holdings the same way.
- Automatic fan hold (FW487): Automatic fan stays on near the active setpoint and settles at the speed that holds that setpoint. The room may swing a little around that setpoint. As the room approaches, the fan slows. A start begins at minimum speed. While the room is still away from the setpoint, including inside 0.5 °F, stored demand keeps adjusting. At the setpoint, stored demand holds. Fixed speeds still stop on the close side of the setpoint. Faults still stop the fan. A cooling coil fault still closes the valve. While the fan speed is above zero, the valve stays open.
- Stored demand (FW488): Automatic-fan stored demand changes by Kp times the error times the update interval, divided by Ti. The approach rule and the fixed unwind step are gone. Defaults are Kp 2000 and Ti 900 seconds. Td is saved and has no effect. Stored demand is cleared when the unit is off, the fan leaves Automatic, the mode changes between heat and cool, or Automatic fan stops at 1.0 °F past the setpoint. A previous climate image is accepted and migrated. Rolling back to older firmware rejects the new climate image and loads that firmware's climate defaults.

**Do not flash without Nate’s OK.** Korad **12 V on EC6+**; ST-LINK **SWIM / GND / RST** only when programming.  
When PROG1 +5 V feeds the DHT22, do not also run Korad + ST-LINK PROG1 +5 V together for programming — power/program as Nate directs.

**FW 406:** ~18 ms OD start on **PB0 / pin 21**, then tight TIM2 poll of the 40 bit pulses (EXTI dropped edges). Global IRQs stay on.

**FW 408:** TIM2 register addresses were the **STM8S003/LD** map; on **STM8S105** that made `tim2_cnt()` read PSCR (flat). First DHT poll (~2 s) then spun forever → Modbus timeouts. Header fixed to the S105 medium-density map; wait loop also aborts if CNTR freezes.

**FW 409:** Modbus why-event ring **46930–46939** (always). Optional text on **PB7 / package pin 14** when **28504=2** (USB–TTL clip — ST-LINK has no printf on SWIM). Built on FW 408.

**FW 410:** When **28301=0** (Power off), main-screen digits and panel LEDs go blank (menu screens still light for settings). Buttons are debounced (~30 ms) so a single Power press cannot bounce ON→OFF→ON.

**FW 411:** E0 (fan tach fault, **46808**) clears whenever **PE2 / pin 34** shows a valid tach period again — not only on reboot or Power. Fan start also waits **3 s** before E0 can latch, so Power-on does not instant-trip on a stale silent window while the motor/tach is already running or spinning up.

**FW 412:** Main-screen **Cool LED7 / Heat LED9** follow mode (cool/heat steady; auto alternate 500 ms; fan both off; dehum Cool on 2 s / off 1 s). Trailing mux blank after each frame and after EEPROM save removed (button-press flicker).

**FW 413:** Main-screen fan speed LEDs follow **28303** / **46803**: **LED6** Low, **LED5** Med, **LED4** High (steady); Auto chases High→Med→Low every 500 ms; ultra-low has no dedicated LED.

**FW 414:** DHT22 host start pulse shortened from ~18 ms to **8 ms** (`DHT_START_MS`).

**FW 415:** Main-screen **Up (PC2 / pin 25)** / **Down (PC3 / pin 26)** show then adjust the active setpoint: Cool edits **28310**, Heat edits **28311**, ±1 °F within **28308/28309** limits. First press shows SP on the digits; further presses change it; idle **8 s** returns to room temp. Ignored in Auto / Fan / Dehum and while Power off (matches CXI manual).

**FW 416:** Cool / Heat / Auto (effective heat/cool) fan runs only while there is climate **SP demand** (same open/close hysteresis as the valve). When the setpoint is achieved, fan target **0** — the old Cool “valve closed → min rpm” path is removed. Fan-only unchanged; dehumidify still uses RH/dew gates only. Coil usefulness / freeze / faults / E0 still apply. `46921` code **8** = `OFF_SP` (was `RUN_COOL_MIN`).

**FW 417:** Mode / Up-Down flicker: drop trailing mux blank after Modbus TX (same class as FW 412), keep mux during EEPROM page bytes, and defer EEPROM while the 8 s setpoint preview is up so rapid bumps save once when preview ends.

**FW 418–427:** IR remote on **PE0 / package pin 36** (display REC1). NEC demod via TIM2; learn/late-join hardened through FW 426. Defaults: Power **188**, Mode **24**, Fan **0**, Up **48**, Down **255**. Learn: **28505** = 1..5 then press, or write **28510–28514**.

**FW 419:** Tougher IR capture after FW418 Power-press → status BAD. Raw half-period dump (**46946–46956**), require a real leader before NEC, keep LEARN armed on soft fails, looser bit windows.

**FW 420:** Late-join fix — bench Power showed **npulses=55** but fail SHORT (joined end of leader, lead_hi≈2.4 ms). When npulses≥50 accept shortened leader space and decode; while **28505** learn is armed, store cmd even if inverse check is incomplete.

**FW 421:** Mode learn — writing **28505** clears NEC `have_last` / frame count; learn stores on NEC repeats; learn + npulses≥50 with repeat-looking leader falls through to full-frame decode (late-join Mode was misclassified as Power repeat).

**FW 422:** Learn + npulses≥50 always attempts bit decode (Fan late-join had lead_hi≈684 / fail SHORT under the old 1400 floor).

**FW 423:** Learn refuses a NEC cmd already mapped to another key (stay armed). Bench Fan/Up/Down all decoded to **0** — Up/Down collide with Fan until re-learned.

**FW 424:** Learn bit-alignment search (`raw>>0..7`) requiring addr+cmd both ⊕0xFF (Down press was misread as Up **48**). Defaults: Power **188**, Mode **24**, Fan **0**, Up **48**.

**FW 425:** Learn pulse-start search — deep late-join leaves a NEC data bit in pulses[0]/[1]; try start idx 0,2,4,… plus bit shifts; skip clashing cmds.

**FW 426:** Sliding 32-bit window over all captured data bits (prefer full addr+cmd ⊕0xFF; learn also accepts trailing cmd+inv). Fixes Down presses that only recovered Fan's **0**.

**FW 427:** Ship defaults — Power **188**, Mode **24**, Fan **0**, Up **48**, Down **255** (unmapped). Down needs fuller pulse dump / external capture.

**FW 428:** `28301` / IR Power / panel Power clamp **on_off** to **0/1** only (never store NEC cmd). Logs of `28301=188` were bus-desync with dual Modbus masters; get/load still sanitize.

**FW 429:** Runtime late-join decode — FW422's npulses≥50 bit attempt was learn-only; Power/Mode/Fan only flickered (capture) with BAD/frames=0. Truncated leaders now decode at runtime; sliding window prefers mapped cmds.

**FW 430:** Deep late-join left only a cmd⊕inv tail; runtime required take≥24 with cmd at >>16 so frames incremented but `last_key=NONE`. Now hunt mapped cmd⊕inv at any 16-bit alignment (≥34 pulses, multi pstart).

**FW 431:** Mode press had np=41 / head bits 0xE8 (Mode=24 in tail). Stop mux `tick_service` during IR waits; midpoint 0/1 classify; prefer tail windows; pulse dump **46949–46972** (48 half-periods).

**FW 432:** Fan press aborted at **npulses=1** (AGC/glitch then GAP_IDLE). If np&lt;34, wait for the next falling edge and recapture before decode.

**FW 433:** PE1 mux RMW can glitch PE0 into a dead np=1 capture. Qualify start: PE0 must stay low ~500 µs after the falling edge; reject tiny first marks (~&lt;290 µs); enable PE0 internal pull-up.

**FW 434:** Fan still hit np=1 with ~800 µs dips (cleared FW433 gates) then a 14.5 ms GAP_IDLE commit. Non-leader first mark waits only ~2.6 ms for the next edge; abandon **IDLE** (not BAD) and bump false-start counter **46973**.

**FW 435:** FW434’s early return skipped post-AGC recapture. After a non-leader false start, hunt ~150–200 ms for the next falling edge and retry capture (optical AGC/preamble before real NEC).

**FW 436:** Restore learn-era capture (np=55 Power path): immediate falling→capture, GAP_IDLE collect, `tick_service` in waits, no PE0 internal pull-up. Drop qualify/abandon/hunt from 433–435.

**FW 437:** Scope showed full NEC at CN8 while FW stayed np=1 — `tick_service`/mux during IR wait glitched PE0 mid-leader. Quiet waits again; no `ir_poll` mid-mux; retry after short bursts.

**FW 438:** Power press hit np=72 (MAX) with BAD/BITS — buffer kept the late-join *head*; cmd⊕inv is in the tail. Keep-tail slide (drop oldest 24 when full); Modbus dump shows last 48 half-periods; late-join skips long gaps / junk marks; more pstart tries.

**FW 439:** Power np=57 still BITS. Dump first 48 again; late-join skips only one half-period on bad mark (resync); try odd + even pstarts.

**FW 440:** Power np=57 head `[215,0xE8,144]` (same late-join head as Mode); extract from last 32–40 half-periods first; Modbus dump last 48; **46973** lo=bit count.

**FW 441:** Gree-like HVAC — raise GAP_IDLE to ~32 ms (was 14.5 ms, truncated at ~20 ms mid-gap); **IR_PULSE_MAX=140**; **28506** dump base; **46973** hi = max space u100. Prove np≥100 + ~20 ms gap.

**FW 442:** Gree state decode (block1 + `010` footer, byte3 `0x50`); apply Power/Mode/Fan from fields; state at **46974–46977**.

**FW 443:** IR Up/Down no longer snap absolute Gree °C→°F (~1.8 °F jumps). Each Up/Down is **±1 °F** on cool/heat SP (same as panel; **28310/28311** = °F×10). True 0.1 °F storage would need control/settings migration — not done.

**FW 444:** Apply only Gree fields that **changed vs last frame**. First frame **adopts** Power/Mode/Fan once (no SP bump); later Up/Down stay ±1 °F.

**FW 445:** Design lock — first IR frame is **baseline only** (no Power/Mode/Fan adopt; keep EEPROM state). Later frames still delta-only with **±1 °F** Up/Down. **IR remote lockout** (not panel): menu **param 15**, Modbus **28322** (0=remote OK, 1=ignore IR apply); EEPROM bit in settings byte 29; panel buttons always work.

**FW 446:** Cut display flicker during IR — `mux_poll` during long spaces only (Gree ~20 ms mid-gap / end idle; never while waiting for mark rise). Debounce long-gap falls. Non-leader first marks early-abort (~2.6 ms) instead of sitting quiet for 32 ms.

**FW 447:** Mid-IR `mux_poll` looked like slow digit scan — blank (`selects_off`) for the whole quiet capture, then `refresh_display`. Keep early-abort. **IR SP preview = 25 s** (panel stays 8 s); baseline frame opens preview so the next Up/Down within the window bumps.

**FW 448:** Double-click cause = show-only gate on first temp delta. With baseline, remote °C rise/fall **always** ±1 °F (preview opens as feedback; no second press). If remote nibble stuck at °C min/max (identical frame), re-apply last Up/Down dir. Never snap to absolute remote °C; unit EEPROM limits still clamp.

**FW 449:** Remaining double-tap = cold-start gate (first IR press only wrote Gree prev). Seed prev from unit on/mode/fan/°F→°C nibble at settings load so the first Up is a real temp delta and bumps immediately.

**FW 450:** Remote UI is °F; IR carries `round((F−32)×5/9)` whole °C (two °F often share one IR °C). Infer whole °F from press history (nibble change → enter bin; same nibble + last dir → second °F in bin). Apply that °F as **absolute** active SP (not ±1 bumps). Persist `ir_remote_f` in settings **v4** EEPROM (still loads v3).

**FW 451:** Holding **28323** = `ir_remote_f` (°F, 0=unknown). Write reseeds Gree baseline from that °F so bench can match remote UI before Ups/Downs.

**FW 452:** With known `ir_remote_f`, each Up/Down is exactly **±1 °F** (no while-loop catch-up to new IR °C, no `bin_lo`/`bin_hi` snap). Those snaps skipped 78/75 on Downs. Bin edges only when shadow is unknown (0). Same-nibble with no dir: if shadow is at bin hi → Down, at bin lo → Up.

**FW 453:** Drop same-C bin-edge Up/Down invent (false-Down 74→73). Same-C with unknown dir → ignore until a nibble change sets dir; then same-C steps ±1 with that dir.

**FW 454:** Clock / Clock ON / Clock OFF / schedule-timer bits never change the board. Frames whose only deltas are b1[4:7] + b2[0:3] are ignored (baseline refreshed only). Timer bits are never applied.

**FW 455:** Swing + fixed grille never change the board. Frames whose only deltas are swing (b0.6 and/or b4), alone or with timer bits, are ignored.

**FW 456:** Any frame that leaves power/mode/fan/temp unchanged but changes other bits (Sleep/Light/checksum/unknown grille, not only timer+swing) is ignored. Stops those presses from falling into the same-C temp path / SP preview flicker. Identical frames still allow same-C Up/Down.

**FW 457:** Remote **C/F** drives panel display units (param **12** / **28319**). Decode accepts Gree b3 with UseFahrenheit (bit3) / TempExtra (bit2); high nibble still `0x5`. UseF edge vs last IR frame sets `units_f`; digits show °C when `units_f=0` (room + SP preview). Sleep is non-actionable. C/F with temp re-encode skips the SP path.

**FW 458:** C/F both ways. Seed no longer bakes UseF from `units_f` (that fake 1→0 edge stuck the panel in °C). UseF edges only count against a real RX baseline. Remotes that never set UseF (`b3` always `0x50`, this bench remote): toggle `units_f` on identical re-sends (400 ms debounce) once a real IR baseline exists.

**FW 459:** Mid-range identical C/F frames no longer fall into same-C Down when `temp_dir` is set (bench: 4× C/F → heat 72→68, units stuck). Toggle units on those frames; same-C at nibble min/max only.

**FW 460:** Raw IR dump arm **28507=1**: no keep-tail (freeze first 140 from start), `dump_base=0`, **46949–46972** = TIM2 ticks (one half-period each; page via **28506**), UART RX IRQ masked during edge waits. ~200 ms accumulate window; still spans Gree ~20 ms mid-gap (idle end ~32 ms).

**FW 461:** Gree/YAP both-half decode — LSB-first **32 + `010` + block2** often continuous before the ~20 ms gap (final gap). Pack rem bits into bytes 4–7 (≥16); prefer Kelvinator checksum; still accept b3 high nibble `0x5` (UseF/TempExtra in low). Clears pulse buffer on capture start so raw dumps aren’t padded with stale zeros.

**FW 462:** IR capture reliability — **IR_PULSE_MAX 200** (was 140; Gree needs ≥140 edges), raw window **~300 ms**, Modbus reads a **frozen publish snapshot** of pulses + Gree (no torn/stale re-reads while the next press captures), **46942** increments on every real burst (`np≥34`) not only decode-OK, raw_arm polls **PE0** during Modbus TX so dump traffic cannot drop the next press, block2 prefers head-aligned continuous rem (static bitbufs; no post-gap replace when rem≥16).

**FW 463:** Raw-arm (**28507=1**) PE0 edge dump — any falling edge opens a **~1 s** tick log with **no** start/leader / short-glitch abandon; idle does not end the window early. Publish + bump **46942** for any `np≥1` so C/F / non-Gree / short bursts still get a unique dump. Non-raw path unchanged (`np≥34`, ~300 ms).

**FW 464:** Absolute remote °F from Gree **b4** when bit7 set: `°F = (b4 & 0x3F) + 60`, reject unless `16+(b1&0xF) == trunc((°F-32)*5/9)`. Ignore **b6/b7** for setpoint. **b4 bit6** rising edge = C/F (toggle **28319**, SP unchanged). History `ir_infer_remote_f` only when bit7 clear.

**FW 465:** LCD ground-truth units/SP. SP always `(b4&0x3F)+60` on valid frames — **no** °C-bin / Up-Down inference. Units: bit6 set → °C (SP unchanged); bit6 clear + same SP + board °C → °F; SP change → apply SP leave units; else leave. Same-SP repeats ignored ~1.5 s.

**FW 466:** °C Up/Down keep bit6 set — fix SP. **bit6 + F changed** → apply SP, leave °C; **bit6 + F unchanged** → °C, SP hold; bit6 clear + same F + board °C → °F; bit6 clear + F changed → apply SP leave units.

**FW 467:** Stateless every valid frame: **SP = (b4&0x3F)+60** (unchanged no-op); **units_f = !bit6** (bit6 1=°C, 0=°F); reject if b1 nibble ≠ trunc((°F−32)×5/9). No edge-toggle / hold-on-bit6 / °C-bin inference.

## IR remote Modbus

| Reg | R/W | Meaning |
|-----|-----|---------|
| **28322** | R/W | IR remote lockout (param **15**): 0=apply OK, 1=ignore IR; panel never locked |
| **46940** | R | Last NEC address (lo) + inv (hi) |
| **46941** | R | Lo = last command; hi = status (0 idle, 1 ok, 2 bad, 3 repeat, 4 learn-armed) |
| **46942** | R | IR frame count |
| **46943** | R | Live **PE0** level (idle should be **1**) |
| **46944** | R | Lo = map saved; hi = learn slot |
| **46945** | R | Last matched key (0 Power … 4 Down, or 255) |
| **46946** | R | Lo = pulse count; hi = fail reason (0 none, 1 short, 2 lead-hi, 3 bits, 4 check, 5 timeout) |
| **46947** | R | Leader-low TIM2 ticks |
| **46948** | R | Leader-high TIM2 ticks |
| **46949–46972** | R | Pulse dump pairs in ~100 µs units from **28506** base |
| **46973** | R | lo=bit count; hi=max half-period u100 (Gree gap prove) |
| **46974–46977** | R | Gree state bytes 0–1 … 6–7 (FW442) |
| **28505** | R/W | Learn next command: 0 off, 1 Power, 2 Mode, 3 Fan, 4 Up, 5 Down |
| **28506** | R/W | Pulse dump start index (0..139) |
| **28510** | R/W | Mapped NEC cmd — Power |
| **28511** | R/W | Mapped NEC cmd — Mode |
| **28512** | R/W | Mapped NEC cmd — Fan |
| **28513** | R/W | Mapped NEC cmd — Up |
| **28514** | R/W | Mapped NEC cmd — Down |

Learn one key (example Power), then confirm **28301** toggles:

```
mbpoll -a 15 -b 9600 -t 4 -r 28505 /dev/ttyUSB0 1
# point remote at display, press Power once
mbpoll -a 15 -b 9600 -t 3 -r 46941 -c 1 /dev/ttyUSB0
mbpoll -a 15 -b 9600 -t 3 -r 28301 -c 1 /dev/ttyUSB0
```

## DHT22 / humidity Modbus (Poll these)

| Reg | R/W | Meaning |
|-----|-----|---------|
| **46811** | R | Humidity, tenths % RH (552 = 55.2 %) |
| **46812** | R | DHT22 temperature, tenths °F (always DHT22; 32767 if invalid) |
| **46813** | R | DHT22 fault (1 = fault; also locks out dehumidify) |
| **46816** | R | Room dew point, tenths °F |
| **46914** | R | DHT22 failed-reading count (all reasons) |
| **46919** | R | Lo = EEPROM load flag; **hi = DHT bits captured last try** (40 = full frame) |
| **46978** | R | DHT good-read count |
| **46979** | R | DHT fails: no response / no presence |
| **46980** | R | DHT fails: bad checksum / range |
| **46981** | R | DHT fails: bad / incomplete bit count |
| **46982** | R | DHT EXTI edge count (debug) |
| **46983** | R | DHT pin mirror (0=PB0, 1=PD1) |
| **46984** | R | SWIM state: bit0=SWD applied, bit1=Power-hold skip |
| **28508** | R/W | DHT pin select: **0 = CN6/PB0**, **1 = PROG1 SWIM/PD1** |
| **28328** | R/W | Room temp source: 0 thermistor, 1 DHT22. A healthy DHT22 used as the room source does not raise P4 when the room thermistor is missing. If the DHT22 fails, control falls back to a good thermistor and this setting stays 1. |
| **28329** | R/W | Humidity target % RH (default 50) |
| **28413** | R/W | Humidity band % RH (default 3) |
| **28414** | R/W | Dehumidify temp floor, whole °F (default 68) |
| **28415** | R/W | Gain scheduling reference ΔT °F (0 = off; scale Kp by ref÷(coil−room), clamp 0.5×–2.0× while valve open) |
| **28418** | R/W | Dew-point margin, tenths °F (default 20 = 2.0 °F) |
| **28302** | R/W | Mode; **2 = dehumidify** — write rejected (exc 03) if DHT fault |
| **46901** | R | Firmware version (**491**) |
| **46930** | R | Why-event sequence (bumps when valve/fan why changes) |
| **46931** | R | Next ring write index (0–7) |
| **46932–46939** | R | Ring: **lo = valve_why**, **hi = fan_why** |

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
| 13 | Run — bench override forced rpm (**28503**, FW470+) |

## Override + verbosity

**28501** override enable (30 min auto-clear). **28502** forced valve. **28503** forced fan rpm while override is on (`0` = force fan off; FW470+).

**28504** verbosity:

- **0** — compact (live why-codes + event ring still work)
- **1** — also fill **46924–46929**
- **2** — same as 1, plus soft-UART TX on **PB7 / package pin 14**

Freeze/faults still win.

## Control performance checks (recommended)

**ST-LINK V2 does not carry console text.** PROG1 is RST / GND / SWIM / +5 V only.

**Primary (no new clip):** use the USB–RS-485 adapter you already have.

1. Confirm spare board and DHT22 on **PROG1** (SWIM → **PD1 / pin 38**, GND, +5 V). ST-LINK unplugged while running.
2. After Nate OK to flash the tip image, expect **46901 = 491**. With **28301=0**, the digits and lamps should be dark. Mode lamps must match **28302**. Speed lamps must match **28303**. Ultra-low lights all three speed lamps at about one quarter brightness. Fan-only lights the Cool and Heat lamps at about one quarter brightness.
3. Watch live why-codes:
   `mbpoll -a 15 -b 9600 -t 3 -r 46920 -c 2 /dev/ttyUSB0`
4. Watch the event ring (poll when **46930** changes):
   `mbpoll -a 15 -b 9600 -t 3 -r 46930 -c 10 /dev/ttyUSB0`
5. Optional extras: write **28504 = 1**, then read **46924–46929**.

**Optional text console (clip, no solder):**

1. Write **28504 = 2**.
2. Clip USB–TTL **RX** to **PB7 / package pin 14** (IC hook on the LQFP pin on the back of the board).
3. Clip USB–TTL **GND** to **PROG1 GND**.
4. Do **not** connect USB–TTL 5 V to the board while Korad is on.
5. Open a terminal at **9600 8N1** (e.g. `picocom -b 9600 /dev/ttyUSB1`).
6. On each why-code change you should see a line like `V0C F07` (hex valve_why / fan_why).
7. Keep ST-LINK on **SWIM / GND / RST** for flash only — it is not the console path.

## PC harness first

```
cd tools/control-harness && make run
```

## Nate bench (after OK to flash)

1. Confirm **spare** board. DHT22 on **PROG1**: data on **SWIM** (**PD1 / pin 38**), **GND**, **+5 V** (FW471+). Unplug ST-LINK before running the sensor.
2. Korad: **12 V / 0.3 A** on **EC6+** (or as Nate specifies with PROG1 +5 V for the sensor).
3. ST-LINK: **SWIM / GND / RST** only when flashing (sensor disconnected from SWIM).
4. `cd firmware/spare-control-logic && make && make flash`
5. Expect **46901 = 491** (current tip). Older flash notes below may say 414. Trust the version in the header of this file.

### Retest after flash

```
mbpoll -a 15 -b 9600 -t 3 -r 46901 -c 1 /dev/ttyUSB0   # expect 491
mbpoll -a 15 -b 9600 -t 3 -r 46811 -c 6 /dev/ttyUSB0
mbpoll -a 15 -b 9600 -t 3 -r 46914 -c 1 /dev/ttyUSB0
mbpoll -a 15 -b 9600 -t 3 -r 46919 -c 1 /dev/ttyUSB0   # hi byte → bits (want 40 = 0x28xx)
mbpoll -a 15 -b 9600 -t 3 -r 46930 -c 10 /dev/ttyUSB0  # why-event ring
mbpoll -a 15 -b 9600 -t 3 -r 28302 -c 1 /dev/ttyUSB0   # mode; Cool/Heat LEDs must match
mbpoll -a 15 -b 9600 -t 3 -r 28303 -c 1 /dev/ttyUSB0   # fan; LED6/5/4 = Low/Med/High; Auto chase; ultra-low = all three dim
```

Expect: **46919 hi = 40**, **46813=0**, plausible **46811/46812**.  
If **46901** is far below tip: old image. If hi=40 but 46813=1: checksum — paste regs.

Optional dehum: `mbpoll -a 15 -b 9600 -t 4 -r 28302 /dev/ttyUSB0 2` then watch **46920/46921/46805**.

## Build

```
make          # needs SDCC
make flash    # only with Nate OK — write, verify, -R
```

Artifact: `build/main.ihx`
