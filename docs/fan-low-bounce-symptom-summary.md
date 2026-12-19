# Real-unit Low-fan bounce — symptom summary

- **When:** 2026-12-18, America/New_York
- **Board:** real FCU, Modbus slave **15**, `/dev/ttyUSB0`, 9600 8N1
- **Source:** live logger `/tmp/modbus-logger.out`
- **Logger cadence:** about **1.4 s** per full poll. The inner fan loop runs every **100 ms**, so this log undersamples the control loop.
- **Nate’s report:** after the fan came on in Heat / Low, the bounce was not OK.

## What stayed constant

During both fan-run windows the climate command did not wander.

| Item | FW 479 window | FW 480 window |
|---|---|---|
| Firmware **46901** | **479** | **480** |
| Unit **28301** | On | On |
| Mode **28302** | **4** Heat | **4** Heat |
| Fan **28303** | **2** Low | **2** Low |
| Target **46815** | **1000 rpm** every sample | **1000 rpm** every sample |
| Fan why **46921** | **6** fixed-speed run | **6** fixed-speed run |
| Valve **46805** | Open | Open |
| Valve why **46920** | **12** climate open | **12** climate open |
| Tach fault **46808** | **0** | **0** |
| Room source **28328** | Thermistor | Thermistor |

The target held at Low. The bounce is in measured speed and PWM duty, not in a moving climate target.

## Test windows

| Firmware | Start | End | Samples | Duration |
|---|---|---|---|---|
| **479** | 8:23:57 PM ET | 8:29:07 PM ET | **222** | **310 s** |
| **480** | 9:10:40 PM ET | 9:12:50 PM ET | **94** | **131 s** |

FW 479 started when the fan first took the Low target after hot water reached the coil. Nate turned the unit off at **8:29:13 PM ET**.

FW 480 started after the flash, ST-LINK unplug, and power restore. Nate turned the unit off at **9:12:52 PM ET**.

At **9:14 PM ET** the unit was off, still on FW **480**. Room **68.8 °F**, coil **78.3 °F**.

## Temperatures during the runs

| Firmware | Room | Coil | Coil − room at start |
|---|---|---|---|
| **479** | **71.2–72.3 °F** | **77.9–105.6 °F** | Coil rose from **77.9 °F** while room stayed near **72.3 °F** |
| **480** | **68.8–72.3 °F** | **77.4–82.6 °F** | About **10 °F** at the start of the watch |

Heat Low fan was allowed. Coil was above room by more than the usual prove band for most of both windows.

## Measured speed and duty

Duty **46912** is tenths of a percent. **100** means **10.0%**. **1000** means **100.0%**.

| Quantity | FW 479 | FW 480 |
|---|---|---|
| Measured rpm **46804** min / max | **625 / 1666** | **677 / 1333** |
| Measured rpm mean / median / std | **1051 / 1000 / 198** | **1019 / 1038 / 159** |
| Samples within 50 rpm of 1000 | **88 / 222 (40%)** | **12 / 94 (13%)** |
| Samples within 100 rpm of 1000 | **88 / 222 (40%)** | **28 / 94 (30%)** |
| Samples within 200 rpm of 1000 | **134 / 222 (60%)** | **71 / 94 (76%)** |
| Mean / max sample-to-sample rpm step | **208 / 952** | **251 / 632** |
| Duty min / max | **100 / 758** (10.0–75.8%) | **100 / 675** (10.0–67.5%) |
| Duty mean / median / std | **377 / 447 / 188** | **392 / 406 / 134** |
| Mean / max sample-to-sample duty step | **202 / 637** | **205 / 575** |

On FW 479, **40%** of samples sat exactly on **1000 rpm**, because the tach reading could only land on a few 1 ms bins. On FW 480 the reading moved onto many intermediate values, and only **13%** of samples were within **50 rpm** of the target.

## FW 479: measured rpm lived on 1 ms tach bins

Tach period is counted in whole milliseconds. Firmware **479** published `rpm = 5000 / period_ms`.

| Measured rpm | Period | Count | Share of 222 |
|---|---|---|---|
| **1666** | 3 ms | 6 | 3% |
| **1250** | 4 ms | 72 | 32% |
| **1000** | 5 ms | 88 | 40% |
| **833** | 6 ms | 46 | 21% |
| **714** | 7 ms | 9 | 4% |
| **625** | 8 ms | 1 | 0.5% |

Those six values are the whole FW 479 histogram. A 1 ms slip at Low speed jumps the published rpm by about **167–250 rpm**.

First 15 samples after the fan started, 8:23:57 PM ET:

| Time ET | rpm | Duty | Room °F | Coil °F |
|---|---|---|---|---|
| 8:23:57 | 1250 | 628 | 72.3 | 77.9 |
| 8:23:58 | 833 | 613 | 72.3 | 79.2 |
| 8:24:00 | 833 | 100 | 72.3 | 80.0 |
| 8:24:01 | 1250 | 175 | 72.3 | 81.0 |
| 8:24:03 | 1000 | 181 | 72.3 | 81.9 |
| 8:24:04 | 1000 | 190 | 72.3 | 82.8 |
| 8:24:05 | 1000 | 192 | 72.3 | 83.8 |
| 8:24:07 | 833 | 612 | 72.3 | 84.8 |
| 8:24:08 | 1250 | 453 | 72.1 | 85.6 |
| 8:24:10 | 1250 | 206 | 72.3 | 86.4 |
| 8:24:11 | 1250 | 464 | 72.3 | 87.4 |
| 8:24:13 | 714 | 754 | 72.3 | 88.2 |
| 8:24:14 | 1666 | 449 | 72.3 | 89.0 |
| 8:24:15 | 1000 | 451 | 72.1 | 89.8 |
| 8:24:17 | 714 | 449 | 72.1 | 90.3 |

Duty hit the **10%** floor at 8:24:00 and later samples. The inner loop kept rewriting duty while the target stayed **1000**.

## FW 480: averaging is visible, bounce remains

Firmware **480** averages **8** tach periods and publishes `rpm = 40000 / sum_ms`. Every measured rpm in the 9:10–9:12 PM ET window matches that formula.

| Measured rpm | Implied 8-period sum | Count |
|---|---|---|
| 677 | 59 ms | 1 |
| 701 | 57 ms | 1 |
| 727 | 55 ms | 2 |
| 740 | 54 ms | 1 |
| 754 | 53 ms | 3 |
| 784 | 51 ms | 1 |
| 816 | 49 ms | 1 |
| 851 | 47 ms | 7 |
| 869 | 46 ms | 2 |
| 888 | 45 ms | 11 |
| 909 | 44 ms | 2 |
| 930 | 43 ms | 3 |
| 952 | 42 ms | 3 |
| 975 | 41 ms | 1 |
| 1000 | 40 ms | 2 |
| 1025 | 39 ms | 6 |
| 1052 | 38 ms | 4 |
| 1081 | 37 ms | 7 |
| 1111 | 36 ms | 7 |
| 1142 | 35 ms | 9 |
| 1176 | 34 ms | 6 |
| 1212 | 33 ms | 7 |
| 1250 | 32 ms | 4 |
| 1290 | 31 ms | 1 |
| 1333 | 30 ms | 2 |

A true **1000 rpm** run would keep the 8-period sum near **40 ms**. The logged sums ran from **30 ms** to **59 ms**. That is a real speed swing, not only a 1 ms display artifact.

First 15 samples after power restore, 9:10:40 PM ET:

| Time ET | rpm | Duty | Room °F | Coil °F |
|---|---|---|---|---|
| 9:10:40 | 909 | 454 | 72.3 | 82.6 |
| 9:10:41 | 1142 | 355 | 72.3 | 82.6 |
| 9:10:43 | 952 | 349 | 72.3 | 82.6 |
| 9:10:44 | 1025 | 375 | 72.3 | 82.6 |
| 9:10:45 | 1052 | 394 | 72.3 | 82.6 |
| 9:10:47 | 1081 | 358 | 72.3 | 82.6 |
| 9:10:48 | 930 | 504 | 72.3 | 82.6 |
| 9:10:50 | 1142 | 285 | 72.3 | 82.6 |
| 9:10:51 | 1025 | 378 | 72.3 | 82.6 |
| 9:10:52 | 1081 | 457 | 72.3 | 82.4 |
| 9:10:54 | 1111 | 320 | 72.3 | 82.4 |
| 9:10:55 | 1025 | 560 | 72.1 | 82.4 |
| 9:10:57 | 1176 | 206 | 72.1 | 82.4 |
| 9:10:58 | 930 | 587 | 72.1 | 82.2 |
| 9:10:59 | 1176 | 203 | 72.1 | 82.2 |

Last 8 samples before the unit went off:

| Time ET | rpm | Duty |
|---|---|---|
| 9:12:41 | 851 | 249 |
| 9:12:42 | 1111 | 554 |
| 9:12:44 | 1142 | 100 |
| 9:12:45 | 1142 | 141 |
| 9:12:46 | 888 | 576 |
| 9:12:47 | 1212 | 273 |
| 9:12:49 | 727 | 556 |
| 9:12:50 | 1142 | 473 |

Duty still hits the **10%** floor and then jumps by hundreds of tenths on the next logged sample.

## What the data shows

1. Low fan holds a **1000 rpm** target on Heat. The bounce is not Auto retargeting.
2. On FW **479**, published rpm could only be **625 / 714 / 833 / 1000 / 1250 / 1666**. Duty swung **10.0–75.8%**.
3. On FW **480**, the 8-period average is running. Published rpm now takes intermediate values. Speed still swung **677–1333 rpm**, and duty still swung **10.0–67.5%**.
4. E0 stayed clear. Tach was present the whole time.
5. The Modbus log is about **1.4 s** per sample. It records the bounce. It does not resolve every **100 ms** duty update.

## Inner-loop settings on both images

These are the live firmware constants that rewrite duty from measured rpm:

- Inner loop every **100 ms**
- `FAN_KP = 1` tenth-percent per rpm of error
- Integral divisor **64**
- Deadband **25 rpm**
- Duty floor **100** (10%) while running
- Feedforward seed from the target, then P and I added every loop

FW **480** changed only the tach average. The 100 ms PI still writes a new duty from the latest measured rpm.
