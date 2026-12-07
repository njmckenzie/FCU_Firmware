# W13 watch plan — Coldest day, full output

**Board:** spare STM8 · **46901 = 473** · **no flash**  
**Mode:** Heat / Auto · SP 68/78 · **28314 = 0**  
**Pots:** room **~64 °F**, coil **~115 °F**

## Preconditions

| Check | Target |
|-------|--------|
| Room **46801** | **~640** (64 °F) — ~4 °F below Heat SP |
| Coil **46802** | **~1150** (115 °F) — useful / hot |
| Fan | Auto (**28303 = 6**) |
| Comfort floor | **28314 = 0** |

## Registers (~2–5 s)

| Reg | Meaning |
|-----|---------|
| **46805** | Valve — expect **1** |
| **46815** | Fan target rpm — expect **rising** / ~588+ band |
| **46814** | PID output % — expect climbing with error |
| **46908 / 46909** | P / I parts (optional context) |
| **46921** | Fan why — expect RUN_PI while ramping |
| **46801 / 46802** | Room / coil |

## Pass / Fail

**Pass when:**

1. Valve **46805 = 1** with room ~64 and coil ~115, and
2. **46815** shows a clear upward trend / sustained elevated target for the ~4 °F error (Option C ≈ **588 rpm** with Ti off is enough; do **not** Fail solely for missing 1600 in one minute).

**Fail if:**

- Valve stays **0** despite demand and useful coil (after min-off if any), or
- Fan target stays **0** / does not rise with large heat error and Auto fan.

## Sequence

1. Snapshot baseline after Nate **W13 ready**.
2. Log **46805 / 46815 / 46814** for a few minutes while pots held.
3. Score Pass/Fail; write `docs/w13-watch.json` / final; mark matrix; push PR.

**Do not start timed scoring until Nate confirms pots (room ~64, coil ~115).**
