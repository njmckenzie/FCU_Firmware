# IR / C/F bit6 upload pack (FW464)

Companion archive: `ir-captures-raw.tar.gz` (full JSON/TXT; no data loss).

## Decode (shipped in FW464)

- Absolute °F when b4 bit7 set: `°F = (b4 & 0x3F) + 60`
- Reject unless `16+(b1&0xF) == trunc((°F-32)*5/9)`
- Ignore b6/b7 for setpoint
- **b4 bit6 rising** = C/F lead (toggle display units; SP unchanged)

## Redo bench @76°F — **9/9** (authoritative)

| # | label | fr | b4 | F | bit6 | units | ir_f | gree | class |
|--:|-------|---:|----|---:|------|------:|-----:|------|-------|
| 1 | cf1 | 12 | `91` | 77 | False | 1 | 77 | `3C 09 00 50 91 E8 E0 03` | Up-like (start not clean 76) |
| 2 | cf2 | 13 | `D0` | 76 | True | 1 | 77 | `3C 08 00 50 D0 E8 10 03` | C/F lead |
| 3 | cf3 | 14 | `90` | 76 | False | 1 | 77 | `3C 08 00 50 90 E8 D0 02` | bit6-clear, same F |
| 4 | cf4 | 15 | `D0` | 76 | True | 0 | 77 | `3C 08 00 50 D0 E8 10 03` | C/F lead + units 1→0 |
| 5 | up1 | 16 | `90` | 76 | False | 0 | 77 | `3C 08 00 50 90 E8 D0 02` | after →°C: clear, F unchanged |
| 6 | up2 | 17 | `91` | 77 | False | 0 | 77 | `3C 09 00 50 91 E8 E0 03` | Up 76→77 |
| 7 | up3 | 19 | `95` | 81 | False | 0 | 81 | `3C 0B 00 50 95 E8 00 08` | Up (fr skip) |
| 8 | cf5 | 20 | `D5` | 81 | True | 1 | 81 | `3C 0B 00 50 D5 E8 40 08` | C/F lead + units 0→1 |
| 9 | cf6 | 21 | `95` | 81 | False | 1 | 81 | `3C 0B 00 50 95 E8 00 08` | bit6-clear, same F |

UseF (b3 bit3) = **0 on every frame**.

### Conclusions

1. **C/F vs Up:** Ups never set bit6. C/F lead frames set bit6; `°F=(b4&0x3F)+60` stays on current setpoint.
2. **Toggle vs sticky °C-mode:** bit6 is a C/F **lead/event**, not sticky °C mode (clears on next same-F frame; no UseF). Board units toggle on bit6 rising when F is stable.

## Pass 1 — incomplete / ambiguous (6/9, kept for audit)

| # | label | fr | b4 | F | bit6 | units | notes |
|--:|-------|---:|----|---:|------|------:|-------|
| 1 | cf1 | 2 | `90` | 76 | False | 1 | C/F label but bit6=0; extra bump |
| 2 | cf2 | 4 | `90` | 76 | False | 0 | units flip; bit6 still 0 |
| 3 | cf3 | 5 | `D1` | 77 | True | 0 | bit6=1 but F left 76 |
| 4 | cf4 | 6 | `D3` | 79 | True | 0 | F still climbing |
| 5 | up1 | 8 | `95` | 81 | False | 0 |  |
| 6 | up2 | 9 | `D5` | 81 | True | 1 | Up label looks like C/F |

Do **not** conclude bit6↔C/F from pass 1 (remote drifted; short-waits).

## Files in this pack

| File | What |
|------|------|
| `00_IR_REPORT.md` | This report |
| `01_frames.csv` | One row per capture (pass1 + redo) |
| `ir-captures-raw.tar.gz` | Full dumps for both runs |
| `README.md` | Index |

