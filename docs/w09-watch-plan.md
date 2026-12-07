# W09 watch plan — Valve minimum on time

**Board:** spare STM8 · **46901 = 472** · **no flash**  
**Mode:** Heat / Auto · SP 68/78  
**Holdings:** **28411 = 300** (min on s) required for this test (bench default 0 disables lock). **28412** may remain **300** from W08.

## Preconditions

| Check | Target |
|-------|--------|
| Coil **46802** | ~**1000** (~100 °F / 3.11 kΩ) |
| **28411** | **300** (written after Nate OK) |
| Fresh valve **open** | **46805 → 1** (start of min-on) |
| Within **30 s** of open | room → **~700** (70 °F) — close demand |
| **46910** | begins counting ~**300 → 0** (valve_lock_s / min-on) |

## Registers (~2–5 s)

| Reg | Meaning |
|-----|---------|
| **46801** | Room |
| **46802** | Coil |
| **46805** | Valve 0/1 |
| **46910** | Lock / min-on remaining (s) |
| **46920** | Valve why — expect **11 = MIN_ON** while locked open with close demand |
| **46921** | Fan why (optional) |
| **28411** | Holding min-on s (confirm stays 300) |

## Pass / Fail

**Pass when:**

1. After fresh open + room raised to 70 within 30 s: **46805 = 1** for ≥ **~5 min** while **46910** counts down (or why=MIN_ON).
2. Then **46805 → 0** when lock expires and close conditions are met (close-delay **28410** may add time after min-on — still Pass if close eventually happens with demand gone).

**Fail if:**

- Valve closes **immediately** after raise-to-70 while **28411=300**, or
- Valve never closes after ≥ **~10–12 min** with room at 70 and coil OK (allowing min-on + close-delay), or
- **28411** left at 0 (test invalid — min-on disabled), or
- No fresh open after writing 28411 (lock never arms).

## Sequence

1. Confirm/write **28411=300**; snapshot baseline (USB1 status JSON).
2. Coil ~100; cycle for **fresh open** at room~66 if needed (close first if already open).
3. Within 30 s of open: room~70; leave pots.
4. Log **46805** / **46910** / **46920** until close or timeout.
5. Write `docs/w09-watch.json` / final; mark matrix; push PR.

**Do not start the timed min-on watch until Nate has pots set and 28411=300 with a fresh open.**
