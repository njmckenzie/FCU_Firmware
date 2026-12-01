# FW461 — both-half Gree decode + ARMED 72→73→74→C/F

## Decode findings (from FW460 raw dumps)

- **LSB-first** is correct (`3C 00 00 50` etc.; MSB yields nonsense `0A`).
- **b3 = 0x50 on the wire** for clean captures — UseF bit27 space ≈900 µs (0-bit), not stuck by mis-pack of high nibble alone.
- YAP framing: **32 + `010` + block2 continuous**, then ~20 ms **final** gap (often only 1 trailing mark after). Rem after footer ≈ **28 bits** (short block2; known YAP drop).
- Old decode required 32 rem bits then fell through to empty post-gap → **b4–b7 always `00`**. Offline pack of rem gives e.g. Up `3C 00 00 50 81 E8 40 03` with Kelvinator OK.
- Prior `61_up` vs `61_cf_to_C` dumps were **pulse-identical** (same `frames=17` fingerprint) — duplicate save, not proof C/F≡Up.

## FW461 changes

- Pack rem (≥16) into `st[4..7]`; prefer Kelvinator when rem≥28.
- Still accept b3 high nibble `0x5` (UseF/TempExtra in low).
- Clear `g_ir_pulses[]` on capture start (no stale zero padding in raw dumps).
- **46901 = 461** flashed; commit on `cursor/ir-remote-pe0-5c8e`.

## ARMED (waiting on Nate)

Dump dir: `internal/ir-raw-72/`

1. FAN @ **72°F**
2. UP → **73**
3. UP → **74**
4. **C/F**

Watcher: `screen ir-raw-72` / `/tmp/ir_raw_72.log`. Each frame must differ (raw + FW + offline YAP 8-byte).
