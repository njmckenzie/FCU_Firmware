# Spare-board fan PWM + tach closed-loop (build step 5 / FF-21)

Extends settings + Modbus writes with:

- **TIM3 CH1 PWM** on **PD2 (package pin 39)** (active low) → IC3 → fan Vsp (~2.5 kHz)
- **PE2 (package pin 34)** tach via IC4 — **poll-only** (no Port-E EXTI; that starved UART RX)
- Fast samples inside mux; **any-edge** half-periods paired into a full period (g_ms)
- **PI duty loop** every 100 ms; no tach edges for 3 s → **E0**, PWM off
- Fan button (PC1) cycles ultra-low → low → medium → high → auto
- Power button (PE5) toggles on/off on the main screen

FW **46901 = 310**. Bench: 3 V square → 470 Ω–1 kΩ → IC4 pin 1, gen GND on CN2 blue; Korad 12 V on EC6+.

**46912** = commanded **PD2 / pin 39** active-low on-time in **tenths of percent** (0–1000). Example: 500 = 50% low (drive), 50 = 5% low (narrow lows on a scope).

## Contiguous input/holding poll windows (FC04 and FC03)

Every address in **46801–46919** is readable (defined value or **0 stub**). A mid-block poll never returns illegal-address exception 2.

| Window | Start | End | Count | Notes |
|--------|-------|-----|-------|-------|
| Status | **46801** | **46816** | 16 | Live / stub status (see table) |
| Bridge stubs | 46817 | 46900 | — | All **0** (keeps long blocks legal) |
| Debug | **46901** | **46919** | 19 | Version, ADC, tach, Modbus/EEPROM counters |

One RTU reply holds at most **29** registers (TX buffer). Examples:

```
# Full status block
mbpoll -a 15 -b 9600 -t 3 -r 46801 -c 16 /dev/ttyUSB0

# Full debug block
mbpoll -a 15 -b 9600 -t 3 -r 46901 -c 19 /dev/ttyUSB0

# Holdings mirror the same 46801–46919 window (-t 4)
mbpoll -a 15 -b 9600 -t 4 -r 46801 -c 16 /dev/ttyUSB0
```

## Key registers

| Reg | Meaning |
|-----|---------|
| 28301 | On/off (holding R/W) |
| 28303 | Fan speed 1/2/3/4/6/7 (holding R/W) |
| 46801–46802 | Room / coil °F×10 (32767 = fault) |
| 46803 | Fan speed code (0 if off) |
| 46804 | Measured rpm (= Hz × 5) |
| 46808 | E0 fan feedback fault |
| 46815 | Target rpm |
| 46901 | Firmware version (**310**) |
| 46911 | Live PE2 / pin 34 level (0/1) |
| 46912 | PD2 / pin 39 active-low on-time, tenths % (0–1000) |
| 46913 | Tach Hz × 10 (~2000 at 200 Hz) |
| 46914 | PE2 transitions seen (capped ≤65534) |
| 46915 | Modbus OK count |

## Build / flash

```
make
make flash   # only with Nate OK — write, verify, -R (no unlock)
```

Artifact: `build/main.ihx`
