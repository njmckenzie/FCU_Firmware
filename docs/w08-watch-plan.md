# W08 watch plan — Valve minimum off time

**Board:** spare STM8 · **46901 = 472** · **no flash**  
**Mode:** Heat / Auto · SP 68/78  
**Holdings:** **28412 = 300** (min off s) required for this test (bench default 0 disables lock)

## Preconditions

| Check | Target |
|-------|--------|
| Coil **46802** | ~**700** (~70 °F) |
| Fresh valve **close** | **46805 → 0** (start of min-off) |
| Then room | **~660** (66 °F) immediately — open demand |
| **46910** | begins counting ~**300 → 0** (valve_lock_s / min-off) |

## Registers (~2–5 s)

| Reg | Meaning |
|-----|---------|
| **46801** | Room |
| **46802** | Coil |
| **46805** | Valve 0/1 |
| **46910** | Lock / min-off remaining (s) |
| **46920** | Valve why — expect **10 = MIN_OFF** while locked closed with demand |
| **46921** | Fan why (optional) |

## Pass / Fail

**Pass when:**

1. After close + room dropped to 66: **46805 = 0** for ~**5 min** while **46910** counts down (or why=MIN_OFF).
2. Then **46805 → 1** when lock expires (with demand still present).

**Fail if:**

- Valve opens **immediately** after close while **28412=300** and demand is present, or
- Valve never opens after ≥ **~6–7 min** with room at 66 and coil OK, or
- **28412** left at 0 (test invalid — min-off disabled).

## Sequence

1. Confirm/write **28412=300**; snapshot baseline.
2. Cycle: open valve (room~66) → close (room~68.3) → **immediately** room~66.
3. Log **46805** / **46910** until open or timeout.
4. Write `docs/w08-watch.json` / final; mark matrix; push PR.

**Do not start the timed min-off watch until Nate has pots set and 28412=300.**
