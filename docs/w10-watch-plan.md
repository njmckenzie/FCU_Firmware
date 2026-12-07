# W10 watch plan — Integral held while valve closed

**Board:** spare STM8 · **46901 = 472** · **no flash**  
**Mode:** Heat / Auto · SP 68/78  
**Pots:** room **~69 °F**, coil **~70 °F** · valve must stay **closed**

## Preconditions

| Check | Target |
|-------|--------|
| **46805** | **0** (closed) |
| Room **46801** | **~690** (69 °F) — close side / no open demand |
| Coil **46802** | **~700** (70 °F) |
| **46909** | note baseline (non-zero preferred; flat including 0 still scores) |

## Registers (~2–5 s)

| Reg | Meaning |
|-----|---------|
| **46805** | Valve 0/1 — must stay 0 |
| **46909** | PID integral (tenths of %) — must not change |
| **46908** | PID P (context; expect ~0 with SP satisfied) |
| **46801 / 46802** | Room / coil pots |
| **46920** | Valve why (close-side / no demand OK) |

## Pass / Fail

**Pass when:**

1. **46805 = 0** continuously for ≥ **5 minutes**, and
2. **46909** is unchanged over that window (same value every sample).

**Fail if:**

- **46909** increases or decreases while valve is closed, or
- **46805 → 1** during the hold (room too low / open demand), or
- Hold shorter than ~5 min with incomplete data.

## Sequence

1. Snapshot baseline **46909** + pots after Nate **W10 ready**.
2. Log **46909** / **46805** for ≥ **5 min** (status JSON).
3. Score Pass/Fail; write `docs/w10-watch.json` / final; mark matrix; push PR.

**Do not start the timed hold until Nate has pots at ~69 / ~70 and valve is closed.**
