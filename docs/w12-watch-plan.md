# W12 watch plan — Comfort floor (parameter 07)

**Board:** spare STM8 · **46901 = 472** · **no flash**  
**Mode:** Heat / **Auto (28303 = 6)** · SP 68/78  
**Holdings:** **28314 = 95** (°F comfort floor) during test; restore **0** after  
**Pots:** room **~67 °F**; coil **~90 °F** then **~100 °F**

## Preconditions

| Check | Target |
|-------|--------|
| **28303** | **6** Auto |
| **28314** | **95** |
| Room **46801** | **~670** (67 °F) — demand |
| Coil step A | **~900** (90 °F) — useful by ΔT, **below** floor |
| Coil step B | **~1000** (100 °F) — **above** floor |

## Registers (~2–5 s)

| Reg | Meaning |
|-----|---------|
| **46815** | Fan target — expect **0** @ coil 90; **>0** @ coil 100 |
| **46911** | Fan blocked bits — expect non-zero block @ 90 if enforced |
| **46921** | Fan why (context) |
| **46805** | Valve (should be open with demand once timers allow) |
| **46801 / 46802** | Room / coil |
| **28314** | Confirm stays 95 during test |

## Pass / Fail

**Pass when both:**

1. Coil **~90**, room **~67**, floor **95**: **46815 = 0** (comfort floor blocks fan despite useful ΔT).
2. Coil **~100**: **46815 > 0** (fan runs). Then restore **28314 = 0**.

**Fail if:**

- Fan runs at coil **90** with **28314=95** (floor not enforced — known possible FW gap), or
- Fan never runs at coil **100** with demand + open valve + useful coil, or
- Floor left at 0 (test invalid).

## Sequence

1. Write **28303=6**, **28314=95**; snapshot.
2. Room ~67; coil ~90 — log **46815 / 46911** until stable step A.
3. Coil ~100 — log until fan runs (step B).
4. Restore **28314=0**; write final; mark matrix; push PR.

**Do not score until Auto + 28314=95 are written and room is on demand.**
