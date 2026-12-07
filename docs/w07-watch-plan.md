# W07 watch plan — Valve closes at setpoint

**Board:** spare STM8 · expect **46901 = 472** · **no flash**  
**Mode:** Heat (**28302 = 4**) · Fan Auto (**28303 = 6**) · Heat SP 68 / Cool SP 78 (**28311 / 28310**)  
**Ti:** leave alone (not under test)

## Preconditions (before timed hold)

| Check | Target |
|-------|--------|
| Coil **46802** | ~**1100** (~110 °F), useful / hot |
| Room **46801** | start ~**680**, then hold **684** (68.4 °F) |
| Valve **46805** | likely **1** while still in demand / delay |
| Nate | says **W07 ready** |

Close threshold default **28409 = 3** (0.3 °F) → heat close side ≈ **68.3 °F** with SP 68. Close delay default **28410 = 300 s** (5 min) after fan at min / OFF_SP path.

## Registers to poll (~2–5 s)

| Reg | Meaning |
|-----|---------|
| **46801** | Room °F ×10 |
| **46802** | Coil °F ×10 |
| **46805** | Valve (0/1) |
| **46814** | PID output % |
| **46815** | Fan target rpm |
| **46910** | Valve timer / lock remaining (min on/off or close-delay related) |
| **46921** | Fan why — expect **8 = OFF_SP** when fan stops for SP |
| **46922** | Status bits (optional; valve/fan) |

## Pass / Fail

**Pass when all of:**

1. With room at / past close side (~**684**): **46815 → 0** and **46921 = 8 (OFF_SP)** (fan off for setpoint).
2. **46805** eventually goes **0** within about **5 min (+ margin)** after fan is at min / OFF_SP (close-delay **28410**).
3. Fan **stays off** at SP while waiting for valve (do **not** Fail if fan stops before valve closes).

**Fail if:**

- Fan never reaches OFF_SP / 0 with room held at 68.4 °F, or
- Valve never closes after ≥ **~6–7 min** at OFF_SP / min with room still on close side, or
- Fan restarts while still at SP without a clear demand change.

## Sequence once Nate says ready

1. Snapshot baseline (all watch regs + SPs + FW).
2. Confirm room **≈ 684**, coil hot, Heat/Auto.
3. Log until **46921 = 8** and **46815 = 0** (timestamp T_fan_off).
4. Continue ≥ **300 s** from at-min / OFF_SP; watch **46805** → 0 and **46910**.
5. Hold ~30–60 s after valve close; confirm fan still off.
6. Write `docs/w07-watch.json` / final; mark matrix Pass or Fail; push PR.

**Do not start step 3 until Nate confirms pots / W07 ready.**
