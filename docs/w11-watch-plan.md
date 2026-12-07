# W11 watch plan — Fixed fan speed in heating

**Board:** spare STM8 · **46901 = 472** · **no flash**  
**Mode:** Heat · **Fan Medium (28303 = 3)** · SP 68/78  
**Pots:** coil **~110 °F**; room **67 °F** then **69 °F**

## Preconditions

| Check | Target |
|-------|--------|
| **28303** | **3** (Medium) |
| Coil **46802** | **~1100** (~110 °F) — useful vs room 67 |
| Step A room | **~670** (67 °F) — heat demand |
| Step B room | **~690** (69 °F) — close side / SP satisfied |

## Registers (~2–5 s)

| Reg | Meaning |
|-----|---------|
| **46805** | Valve 0/1 |
| **46815** | Fan target rpm — expect **1300** @67, **0** @69 |
| **46921** | Fan why — **6 RUN_FIXED** @67, **8 OFF_SP** @69 |
| **46801 / 46802** | Room / coil |
| **46910** | Valve lock (min on/off may delay valve edges) |
| **46920** | Valve why (optional) |

## Pass / Fail

**Pass when both:**

1. **Room ~67**, coil useful, Medium: **46815** holds about **1300** and **46921 = 6** (RUN_FIXED). Valve open when demand + min-off allow.
2. **Room ~69**: **46815 → 0** and **46921 = 8** (OFF_SP) even if coil still useful. Valve closes on close side (min-on may delay).

**Fail if:**

- At room 67 with useful coil, target never near 1300 / not RUN_FIXED, or
- At room 69, fan keeps a non-zero target (fixed speed ignoring SP), or
- Fan left on Auto (**28303 ≠ 3**).

## Sequence

1. Confirm/write **28303=3**; snapshot baseline.
2. Coil ~110; room ~67 — log **46815 / 46921 / 46805** until stable Pass on step A.
3. Room ~69 — log until fan off / OFF_SP (and note valve).
4. Write `docs/w11-watch.json` / final; mark matrix; push PR.
5. Optional restore: **28303 = 6** (Auto) after Pass if Nate wants.

**Do not score until Medium is written and coil is useful at room 67.**
