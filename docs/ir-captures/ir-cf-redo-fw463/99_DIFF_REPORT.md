# C/F redo FW463 — uniqueness analysis

Arm fr0=63. All 5 steps got **distinct pulse fps**.

| # | label | fr | Δ | np | identical | UseF | units | gree_fw | fp |
|--:|-------|---:|--:|---:|----------|-----:|------:|---------|----|
| 1 | 74F_up_ref | 69 | 6 | 144 | False | 0 | 1 | `00 00 00 00 00 00 00 00` | `c6e428289617` |
| 2 | cf_to_C | 70 | 1 | 131 | False | 0 | 1 | `3C 08 00 50 D0 E8 10 03` | `f7b9311f6cc7` |
| 3 | up_after_cf_C | 71 | 1 | 131 | False | 0 | 1 | `3C 08 00 50 90 E8 D0 02` | `8d5a84c5166a` |
| 4 | cf_to_F | 72 | 1 | 131 | False | 0 | 1 | `3C 09 00 50 91 E8 E0 03` | `b62aaf2ab8dc` |
| 5 | up_after_cf_F | 76 | 4 | 19 | False | 0 | 1 | `00 00 00 00 00 00 00 00` | `a83dfb2870e0` |

## Verdict

- **≥4 s gaps worked** for mid sequence: C/F→°C and **Up after →°C are unique** (fps differ; block2 `D0…10 03` vs `90…D0 02`).
- C/F→°F unique (`91 E8 E0 03`).
- UseF still **0** on all; `28319` stayed °F — units flag not in b3 UseF on these frames.
- Up ref / Up after →°F: **zero Gree / short np** (ref np=144 but empty pub; last Up np=19) — weak decode, not usable for block2 compare on °F side.
- Post-C/F Up (→°C) vs C/F itself: **DIFFERS** — supports “next frame carries more state” even without UseF bit.

### Block2 compare (usable)
- C/F →°C: `3C 08 00 50 D0 E8 10 03`
- Up after →°C: `3C 08 00 50 90 E8 D0 02`
- C/F →°F: `3C 09 00 50 91 E8 E0 03`

