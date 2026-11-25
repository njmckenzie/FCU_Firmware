# Spare-board fan PWM + tach closed-loop (build step 5 / FF-21)

Extends settings + Modbus writes (FW 205) with:

- **TIM3 CH1 PWM** on **PD2** (active low) → IC3 → fan Vsp (~2.5 kHz)
- **PE2 tach** via IC4 (Port E EXTI; PE1 display edges ignored)
- **TIM2** free-run period capture; **rpm = tach_Hz × 5**
- **PI duty loop** every 100 ms; no tach for 3 s → **E0**, PWM off
- Fan button (PC1) cycles ultra-low → low → medium → high → auto
- Power button (PE5) toggles on/off on the main screen

FW **46901 = 303** — tach is **poll-only** (no Port-E EXTI; 301–302 EXTI starved Modbus RX / mux). Bench tach: 3 V square → 470 Ω–1 kΩ → IC4 pin 1, gen GND on CN2 blue; Korad 12 V on EC6+ only.

## Modbus (fan)

Slave = parameter 14 (default **15**), 9600 8N1.

| Reg | Meaning |
|-----|---------|
| 28301 | On/off |
| 28303 | Fan speed (1 ultra-low, 2 low, 3 med, 4 high, 6 auto, 7 custom) |
| 28407 | Custom rpm (when 28303=7) |
| 46803 | Current fan speed code (0 if off) |
| 46804 | Measured rpm |
| 46808 | E0 fan feedback fault |
| 46815 | Target rpm |
| 46912 | PWM duty tenths % |
| 46913 | Tach Hz × 10 |
| 46914 | Accepted tach falling-edge count |
| 46901 | Firmware version (303) |

```
mbpoll -a 15 -b 9600 -t 4:int -r 28301 /dev/ttyUSB0 1
mbpoll -a 15 -b 9600 -t 4:int -r 28303 /dev/ttyUSB0 2
mbpoll -a 15 -b 9600 -t 3 -r 46804 -c 1 /dev/ttyUSB0
mbpoll -a 15 -b 9600 -t 3 -r 46912 -c 2 /dev/ttyUSB0
```

## Build / flash

```
make
make flash   # only with Nate OK — write, verify, -R (no unlock)
```

Artifact: `build/main.ihx`
