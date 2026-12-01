# FW467 C/F×4 + Up×3 each mode — PASS vs Nate LCD

| # | label | Nate remote | Nate FCU | Δ | b4 | bit6 | F | units | ir_f | heat | F→°C |
|--:|-------|-------------|----------|--:|----|------|---:|------:|-----:|-----:|-----:|
| 1 | cf1 | 24C | 22 room | 1 | `D0` | 1 | 76 | 0 | 76 | 760 | 24 |
| 2 | cf2 | 76F | 71 room | 1 | `90` | 0 | 76 | 1 | 76 | 760 | 24 |
| 3 | cf3 | 24C | 22 room | 1 | `D0` | 1 | 76 | 0 | 76 | 760 | 24 |
| 4 | cf4 | 76F | 71 room | 1 | `90` | 0 | 76 | 1 | 76 | 760 | 24 |
| 5 | f_up1 | 77F | 77 | 1 | `91` | 0 | 77 | 1 | 77 | 770 | 25 |
| 6 | f_up2 | 78F | 78 | 1 | `92` | 0 | 78 | 1 | 78 | 780 | 25 |
| 7 | f_up3 | 79F | 79 | 1 | `93` | 0 | 79 | 1 | 79 | 790 | 26 |
| 8 | to_C | 26C | 26 | 1 | `D3` | 1 | 79 | 0 | 79 | 790 | 26 |
| 9 | c_up1 | 27C | 27 | 1 | `D5` | 1 | 81 | 0 | 81 | 810 | 27 |
| 10 | c_up2 | 28C | 28 | 1 | `D7` | 1 | 83 | 0 | 83 | 830 | 28 |
| 11 | c_up3 | 29C | 29 | 1 | `D9` | 1 | 85 | 0 | 85 | 850 | 29 |

**PASS.** Stateless SP+units match LCD. C/F with unchanged F shows room (SP no-op, no preview) — units still correct. °C Ups: FCU °C = trunc((F−32)×5/9) tracks remote.
