# Fan@74 → Up×3 → C/F — FW462 bench (keep-identical)

Flashed `f4d5110` / **46901=462**. Lockout on, raw arm on. Seed ir_f=74 / heat=740.

| # | Label | frames | gree (FW=offline) | np | fp | notes |
|--:|-------|-------:|-------------------|---:|----|-------|
| 1 | 74_fan | 2 | `1C 07 00 50 8F E8 B0 0F` | 131 | `aec20ac8e0f1` | FW↔offline ✓ |
| 2 | 74_up_1 | 3 | `1C 08 00 50 90 E8 D0 00` | 131 | `8011d25f4fb2` | FW↔offline ✓ |
| 3 | 75_up_2 | 4 | `1C 09 00 50 91 E8 E0 01` | 131 | `041604f48320` | FW↔offline ✓ |
| 4 | 76_up_3 | 5 | `1C 09 00 50 D1 E8 20 02` | 129 | `e55ed52e2fff` | FW↔offline ✓ |

## Pairwise

- **74_fan → 74_up_1**: DIFFERS ✓ (`1C 07 00 50 8F E8 B0 0F` → `1C 08 00 50 90 E8 D0 00`)
- **74_up_1 → 75_up_2**: DIFFERS ✓ (`1C 08 00 50 90 E8 D0 00` → `1C 09 00 50 91 E8 E0 01`)
- **75_up_2 → 76_up_3**: DIFFERS ✓ (`1C 09 00 50 91 E8 E0 01` → `1C 09 00 50 D1 E8 20 02`)

## C/F

Board after sequence: **frames=5** (same as Up3). `C/F dump missing; board frames did not advance past Up3`

Fan + three Ups each bumped `46942` with unique pulse fingerprints and **FW Gree matched offline** (block2 publish fix holding). **C/F produced no new frame** — capture never published (not a stale re-read of Up3). Follow-up: why C/F does not start/complete a real burst on PE0.

## Verdict

- Capture/publish path for Fan/Up: **pass**
- Block2 FW↔offline: **pass** on these four dumps
- C/F: **still open** (no `46942` increment)
