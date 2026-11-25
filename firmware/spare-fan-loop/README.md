# Spare-board fan PWM + tach closed-loop (build step 5 / FF-21)

Extends settings + Modbus writes with:

- **TIM3 CH1 PWM** on **PD2 (package pin 39)** (active low) → IC3 → fan Vsp (~2.5 kHz)
- **PE2 (package pin 34)** tach via IC4 — **poll-only** (no Port-E EXTI; that starved UART RX)
- Fast samples inside mux bit-bang; **any-edge** half-periods paired into a full period
- **PI duty loop** every 100 ms; no tach edges for 3 s → **E0**, PWM off
- Fan button (PC1) cycles ultra-low → low → medium → high → auto
- Power button (PE5) toggles on/off on the main screen

FW **46901 = 306** (305 tach OK on bench; 306 fixes 46914 saturating into the illegal-address sentinel). **46911** = live PE2. Bench: 3 V square → 470 Ω–1 kΩ → IC4 pin 1, gen GND on CN2 blue.

## Modbus — tach / E0 / rpm (FC03 **or** FC04)

Slave = parameter 14 (default **15**), 9600 8N1.  
Debug regs are implemented as **input** registers and also mirrored on **holding** reads (so either function code works).

| Reg | Meaning |
|-----|---------|
| 28301 | On/off (holding R/W) |
| 28303 | Fan speed 1/2/3/4/6/7 (holding R/W) |
| 46803 | Current fan speed code (0 if off) |
| 46804 | Measured rpm (= Hz × 5) |
| 46808 | E0 fan feedback fault |
| 46815 | Target rpm |
| 46901 | Firmware version (**306**) |
| 46911 | Live PE2 (pin 34) level (0/1) |
| 46912 | PWM duty tenths % |
| 46913 | Tach Hz × 10 (199 Hz → ~2000) |
| 46914 | PE2 transitions seen (FC03+FC04; capped at 65534) |
| 46915 | Modbus OK count |
| 46903 | 1 = HSE clock |

```
# Prefer input regs (-t 3). Holdings (-t 4) also work for 468xx/469xx on FW304+.
mbpoll -a 15 -b 9600 -t 3 -r 46901 -c 1 /dev/ttyUSB0
mbpoll -a 15 -b 9600 -t 3 -r 46804 -c 1 /dev/ttyUSB0
mbpoll -a 15 -b 9600 -t 3 -r 46808 -c 1 /dev/ttyUSB0
mbpoll -a 15 -b 9600 -t 3 -r 46913 -c 2 /dev/ttyUSB0
```

## Build / flash

```
make
make flash   # only with Nate OK — write, verify, -R (no unlock)
```

Artifact: `build/main.ihx`
