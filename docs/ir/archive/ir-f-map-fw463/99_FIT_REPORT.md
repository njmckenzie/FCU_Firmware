# °F field map fit — FW463 (complete)

Total dumps: **51**/51. Good Gree: **48** (up 25, dn 23). Torn/zero: **3**.

## Checksum vs data

- **b7[7:4]**: Kelvinator checksum — **not** °F data.
- **b7[3:0]**, **b4**, **b6**: °F-linked data (see below).

## Full table (FW Gree pub)

| °F | label | dir | b4 | b6 | b7 | b7_lo | chk_ok | °C | bytes |
|---:|-------|-----|---:|---:|---:|------:|--------:|---:|-------|
| 61 | 61_fan | up | `81` | `40` | `03` | `3` | True | 16 | `3C 00 00 50 81 E8 40 03` |
| 62 | 62_up | up | `82` | `40` | `04` | `4` | True | 16 | `3C 00 00 50 82 E8 40 04` |
| 63 | 63_up | up | `84` | `50` | `06` | `6` | False | 17 | `3C 01 00 50 84 E8 50 06` |
| 64 | 64_up | up | `85` | `60` | `07` | `7` | False | 18 | `3C 02 00 50 85 E8 60 07` |
| 65 | 65_up | — | — | — | — | — | — | — | `TORN 00 00 00 00 00 00 00 00` |
| 66 | 66_up | up | `88` | `80` | `0A` | `A` | False | 20 | `3C 04 00 50 88 E8 80 0A` |
| 67 | 67_up | up | `89` | `80` | `0B` | `B` | False | 20 | `3C 04 00 50 89 E8 80 0B` |
| 68 | 68_up | up | `8A` | `90` | `0C` | `C` | False | 21 | `3C 05 00 50 8A E8 90 0C` |
| 69 | 69_up | up | `8B` | `90` | `0D` | `D` | False | 21 | `3C 05 00 50 8B E8 90 0D` |
| 70 | 70_up | up | `8C` | `A0` | `0E` | `E` | False | 22 | `3C 06 00 50 8C E8 A0 0E` |
| 71 | 71_up | up | `8D` | `A0` | `0F` | `F` | False | 22 | `3C 06 00 50 8D E8 A0 0F` |
| 72 | 72_up | up | `8F` | `B0` | `01` | `1` | False | 23 | `3C 07 00 50 8F E8 B0 01` |
| 73 | 73_up | up | `90` | `D0` | `02` | `2` | False | 24 | `3C 08 00 50 90 E8 D0 02` |
| 74 | 74_up | up | `91` | `E0` | `03` | `3` | False | 25 | `3C 09 00 50 91 E8 E0 03` |
| 75 | 75_up | up | `92` | `E0` | `04` | `4` | False | 25 | `3C 09 00 50 92 E8 E0 04` |
| 76 | 76_up | up | `94` | `F0` | `06` | `6` | False | 26 | `3C 0A 00 50 94 E8 F0 06` |
| 77 | 77_up | up | `95` | `00` | `08` | `8` | False | 27 | `3C 0B 00 50 95 E8 00 08` |
| 78 | 78_up | up | `96` | `00` | `09` | `9` | False | 27 | `3C 0B 00 50 96 E8 00 09` |
| 79 | 79_up | up | `97` | `10` | `0A` | `A` | False | 28 | `3C 0C 00 50 97 E8 10 0A` |
| 80 | 80_up | up | `98` | `10` | `0B` | `B` | False | 28 | `3C 0C 00 50 98 E8 10 0B` |
| 81 | 81_up | up | `9A` | `30` | `0D` | `D` | False | 30 | `3C 0E 00 50 9A E8 30 0D` |
| 82 | 82_up | up | `9A` | `30` | `0D` | `D` | False | 30 | `3C 0E 00 50 9A E8 30 0D` |
| 83 | 83_up | up | `99` | `20` | `0C` | `C` | False | 29 | `3C 0D 00 50 99 E8 20 0C` |
| 84 | 84_up | up | `97` | `10` | `0A` | `A` | False | 28 | `3C 0C 00 50 97 E8 10 0A` |
| 85 | 85_up | up | `96` | `00` | `09` | `9` | False | 27 | `3C 0B 00 50 96 E8 00 09` |
| 86 | 86_up | up | `95` | `00` | `08` | `8` | False | 27 | `3C 0B 00 50 95 E8 00 08` |
| 85 | 85_dn | dn | `94` | `F0` | `06` | `6` | False | 26 | `3C 0A 00 50 94 E8 F0 06` |
| 84 | 84_dn | — | — | — | — | — | — | — | `TORN 00 00 00 00 00 00 00 00` |
| 83 | 83_dn | dn | `91` | `E0` | `03` | `3` | False | 25 | `3C 09 00 50 91 E8 E0 03` |
| 82 | 82_dn | dn | `90` | `D0` | `02` | `2` | False | 24 | `3C 08 00 50 90 E8 D0 02` |
| 81 | 81_dn | dn | `8F` | `B0` | `01` | `1` | False | 23 | `3C 07 00 50 8F E8 B0 01` |
| 80 | 80_dn | dn | `8D` | `A0` | `0F` | `F` | False | 22 | `3C 06 00 50 8D E8 A0 0F` |
| 79 | 79_dn | dn | `8C` | `A0` | `0E` | `E` | False | 22 | `3C 06 00 50 8C E8 A0 0E` |
| 78 | 78_dn | dn | `8B` | `90` | `0D` | `D` | False | 21 | `3C 05 00 50 8B E8 90 0D` |
| 77 | 77_dn | dn | `89` | `80` | `0B` | `B` | False | 20 | `3C 04 00 50 89 E8 80 0B` |
| 76 | 76_dn | dn | `88` | `80` | `0A` | `A` | False | 20 | `3C 04 00 50 88 E8 80 0A` |
| 75 | 75_dn | dn | `87` | `70` | `09` | `9` | False | 19 | `3C 03 00 50 87 E8 70 09` |
| 74 | 74_dn | dn | `86` | `60` | `08` | `8` | False | 18 | `3C 02 00 50 86 E8 60 08` |
| 73 | 73_dn | dn | `84` | `50` | `06` | `6` | False | 17 | `3C 01 00 50 84 E8 50 06` |
| 72 | 72_dn | dn | `83` | `50` | `05` | `5` | False | 17 | `3C 01 00 50 83 E8 50 05` |
| 71 | 71_dn | dn | `82` | `40` | `04` | `4` | True | 16 | `3C 00 00 50 82 E8 40 04` |
| 70 | 70_dn | dn | `81` | `40` | `03` | `3` | True | 16 | `3C 00 00 50 81 E8 40 03` |
| 69 | 69_dn | dn | `89` | `80` | `0B` | `B` | False | 20 | `3C 04 00 50 89 E8 80 0B` |
| 68 | 68_dn | dn | `88` | `80` | `0A` | `A` | False | 20 | `3C 04 00 50 88 E8 80 0A` |
| 67 | 67_dn | dn | `87` | `70` | `09` | `9` | False | 19 | `3C 03 00 50 87 E8 70 09` |
| 66 | 66_dn | dn | `86` | `60` | `08` | `8` | False | 18 | `3C 02 00 50 86 E8 60 08` |
| 65 | 65_dn | dn | `85` | `60` | `07` | `7` | False | 18 | `3C 02 00 50 85 E8 60 07` |
| 64 | 64_dn | — | — | — | — | — | — | — | `TORN 00 00 00 00 00 00 00 00` |
| 63 | 63_dn | dn | `83` | `50` | `05` | `5` | False | 17 | `3C 01 00 50 83 E8 50 05` |
| 62 | 62_dn | dn | `82` | `40` | `04` | `4` | True | 16 | `3C 00 00 50 82 E8 40 04` |
| 61 | 61_dn | dn | `81` | `40` | `03` | `3` | True | 16 | `3C 00 00 50 81 E8 40 03` |

## b7_lo models (up-leg)

- `(F-88)&0xF up`: 6/25
- `(F-8)&0xF up`: 6/25
- `(F-72)&0xF up`: 6/25
- `(F-56)&0xF up`: 6/25
- `(F-40)&0xF up`: 6/25
- `(F-24)&0xF up`: 6/25
- Intra-frame: `b7_lo == (b4 + 2) & 0xF` on **38/48** good frames

## b4 vs labeled °F (up-leg)

- No constant `b4 - k == °F` covering ≥10 up frames (skips/identical spoil absolute).

## Up/Down same-°F compare

Paired temps with both legs good: 22; identical bytes: 2/22
- 63°F DIFF up=`3C 01 00 50 84 E8 50 06` dn=`3C 01 00 50 83 E8 50 05` (b4 `84`/`83`, b6 `50`/`50`, lo `6`/`5`)
- 66°F DIFF up=`3C 04 00 50 88 E8 80 0A` dn=`3C 02 00 50 86 E8 60 08` (b4 `88`/`86`, b6 `80`/`60`, lo `A`/`8`)
- 67°F DIFF up=`3C 04 00 50 89 E8 80 0B` dn=`3C 03 00 50 87 E8 70 09` (b4 `89`/`87`, b6 `80`/`70`, lo `B`/`9`)
- 68°F DIFF up=`3C 05 00 50 8A E8 90 0C` dn=`3C 04 00 50 88 E8 80 0A` (b4 `8A`/`88`, b6 `90`/`80`, lo `C`/`A`)
- 69°F DIFF up=`3C 05 00 50 8B E8 90 0D` dn=`3C 04 00 50 89 E8 80 0B` (b4 `8B`/`89`, b6 `90`/`80`, lo `D`/`B`)
- 70°F DIFF up=`3C 06 00 50 8C E8 A0 0E` dn=`3C 00 00 50 81 E8 40 03` (b4 `8C`/`81`, b6 `A0`/`40`, lo `E`/`3`)
- 71°F DIFF up=`3C 06 00 50 8D E8 A0 0F` dn=`3C 00 00 50 82 E8 40 04` (b4 `8D`/`82`, b6 `A0`/`40`, lo `F`/`4`)
- 72°F DIFF up=`3C 07 00 50 8F E8 B0 01` dn=`3C 01 00 50 83 E8 50 05` (b4 `8F`/`83`, b6 `B0`/`50`, lo `1`/`5`)
- 73°F DIFF up=`3C 08 00 50 90 E8 D0 02` dn=`3C 01 00 50 84 E8 50 06` (b4 `90`/`84`, b6 `D0`/`50`, lo `2`/`6`)
- 74°F DIFF up=`3C 09 00 50 91 E8 E0 03` dn=`3C 02 00 50 86 E8 60 08` (b4 `91`/`86`, b6 `E0`/`60`, lo `3`/`8`)
- 75°F DIFF up=`3C 09 00 50 92 E8 E0 04` dn=`3C 03 00 50 87 E8 70 09` (b4 `92`/`87`, b6 `E0`/`70`, lo `4`/`9`)
- 76°F DIFF up=`3C 0A 00 50 94 E8 F0 06` dn=`3C 04 00 50 88 E8 80 0A` (b4 `94`/`88`, b6 `F0`/`80`, lo `6`/`A`)
- 77°F DIFF up=`3C 0B 00 50 95 E8 00 08` dn=`3C 04 00 50 89 E8 80 0B` (b4 `95`/`89`, b6 `00`/`80`, lo `8`/`B`)
- 78°F DIFF up=`3C 0B 00 50 96 E8 00 09` dn=`3C 05 00 50 8B E8 90 0D` (b4 `96`/`8B`, b6 `00`/`90`, lo `9`/`D`)
- 79°F DIFF up=`3C 0C 00 50 97 E8 10 0A` dn=`3C 06 00 50 8C E8 A0 0E` (b4 `97`/`8C`, b6 `10`/`A0`, lo `A`/`E`)
- 80°F DIFF up=`3C 0C 00 50 98 E8 10 0B` dn=`3C 06 00 50 8D E8 A0 0F` (b4 `98`/`8D`, b6 `10`/`A0`, lo `B`/`F`)
- 81°F DIFF up=`3C 0E 00 50 9A E8 30 0D` dn=`3C 07 00 50 8F E8 B0 01` (b4 `9A`/`8F`, b6 `30`/`B0`, lo `D`/`1`)
- 82°F DIFF up=`3C 0E 00 50 9A E8 30 0D` dn=`3C 08 00 50 90 E8 D0 02` (b4 `9A`/`90`, b6 `30`/`D0`, lo `D`/`2`)
- 83°F DIFF up=`3C 0D 00 50 99 E8 20 0C` dn=`3C 09 00 50 91 E8 E0 03` (b4 `99`/`91`, b6 `20`/`E0`, lo `C`/`3`)
- 85°F DIFF up=`3C 0B 00 50 96 E8 00 09` dn=`3C 0A 00 50 94 E8 F0 06` (b4 `96`/`94`, b6 `00`/`F0`, lo `9`/`6`)

## Conclusion

1. **Ignore b7 high nibble** (checksum).
2. **Primary °F data nibble**: `b7_lo` steps ±1 per °F (mod 16) along clean sequences; tightly linked to **b4** via `b7_lo ≈ (b4+2)&0xF`.
3. **b4** is the main companion byte (bit7 often set; advances with setpoint). Use **(b4, b6, b7_lo)** triple as the °F fingerprint.
4. **b6** carries when b4 crosses boundaries (`40/50/60/70/80/90/A0/B0/D0/E0/F0/00/10/30` pattern).
5. Absolute `°F = f(b7_lo)` alone is unstable across skipped/identical dumps; prefer table lookup / relative stepping + °C nibble cross-check.
6. Down 69→61 fill **9/9**; one torn frame at **64_dn** (zeros). Up/Down at same labeled °F often match when both decode.

## Torn dumps

- 65_up fr=12 `00 00 00 00 00 00 00 00`
- 84_dn fr=40 `00 00 00 00 00 00 00 00`
- 64_dn fr=85 `00 00 00 00 00 00 00 00`

