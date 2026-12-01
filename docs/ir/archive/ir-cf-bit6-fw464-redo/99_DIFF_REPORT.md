# C/F bit6 REDO FW464 @76°F — 9/9

| # | label | fr | np | b4 | F | bit6 | units | ir_f | gree | class |
|--:|-------|---:|---:|----|---:|------|------:|-----:|------|-------|
| 1 | cf1 | 12 | 200 | `91` | 77 | False | 1 | 77 | `3C 09 00 50 91 E8 E0 03` | Up-like (start not 76) |
| 2 | cf2 | 13 | 131 | `D0` | 76 | True | 1 | 77 | `3C 08 00 50 D0 E8 10 03` | C/F lead |
| 3 | cf3 | 14 | 131 | `90` | 76 | False | 1 | 77 | `3C 08 00 50 90 E8 D0 02` | bit6-clear, same F |
| 4 | cf4 | 15 | 131 | `D0` | 76 | True | 0 | 77 | `3C 08 00 50 D0 E8 10 03` | C/F lead + units 1→0 |
| 5 | up1 | 16 | 131 | `90` | 76 | False | 0 | 77 | `3C 08 00 50 90 E8 D0 02` | after →°C: clear, F unchanged |
| 6 | up2 | 17 | 131 | `91` | 77 | False | 0 | 77 | `3C 09 00 50 91 E8 E0 03` | Up 76→77 |
| 7 | up3 | 19 | 131 | `95` | 81 | False | 0 | 81 | `3C 0B 00 50 95 E8 00 08` | Up (fr skip) |
| 8 | cf5 | 20 | 131 | `D5` | 81 | True | 1 | 81 | `3C 0B 00 50 D5 E8 40 08` | C/F lead + units 0→1 |
| 9 | cf6 | 21 | 131 | `95` | 81 | False | 1 | 81 | `3C 0B 00 50 95 E8 00 08` | bit6-clear, same F |

## Conclusions

- **C/F vs Up:** Ups never have bit6. C/F lead = bit6 set, F from b4 unchanged.
- **Toggle vs °C-mode:** bit6 is a C/F **lead/event**, not sticky °C mode (UseF always 0; bit6 clears on next same-F frame). Units toggle on bit6 rising when F stable.
