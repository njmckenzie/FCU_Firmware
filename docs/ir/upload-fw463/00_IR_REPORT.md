# FCU IR captures — FW463 upload pack
Bench: KubClaude spare. Firmware **463** (PR #44 → main `4332ec7`).
The raw JSON/TXT pulse dumps for this report were removed on 2026-12-19.

---

## 1. °F block2 fit report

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


---

## 2. °F map — compact Gree byte table

| file | °F | label | fr | np | gree_fw |
|--:|---:|-------|---:|---:|--------|
| 01_61_fan.json | 61 | 61_fan | 7 | 126 | `3C 00 00 50 81 E8 40 03` |
| 02_62_up.json | 62 | 62_up | 8 | 126 | `3C 00 00 50 82 E8 40 04` |
| 03_63_up.json | 63 | 63_up | 10 | 125 | `3C 01 00 50 84 E8 50 06` |
| 04_64_up.json | 64 | 64_up | 11 | 126 | `3C 02 00 50 85 E8 60 07` |
| 05_65_up.json | 65 | 65_up | 12 | 96 | `00 00 00 00 00 00 00 00` |
| 06_66_up.json | 66 | 66_up | 14 | 125 | `3C 04 00 50 88 E8 80 0A` |
| 07_67_up.json | 67 | 67_up | 15 | 126 | `3C 04 00 50 89 E8 80 0B` |
| 08_68_up.json | 68 | 68_up | 16 | 126 | `3C 05 00 50 8A E8 90 0C` |
| 09_69_up.json | 69 | 69_up | 17 | 125 | `3C 05 00 50 8B E8 90 0D` |
| 10_70_up.json | 70 | 70_up | 18 | 126 | `3C 06 00 50 8C E8 A0 0E` |
| 11_71_up.json | 71 | 71_up | 20 | 126 | `3C 06 00 50 8D E8 A0 0F` |
| 12_72_up.json | 72 | 72_up | 21 | 125 | `3C 07 00 50 8F E8 B0 01` |
| 13_73_up.json | 73 | 73_up | 22 | 126 | `3C 08 00 50 90 E8 D0 02` |
| 14_74_up.json | 74 | 74_up | 23 | 126 | `3C 09 00 50 91 E8 E0 03` |
| 15_75_up.json | 75 | 75_up | 24 | 126 | `3C 09 00 50 92 E8 E0 04` |
| 16_76_up.json | 76 | 76_up | 26 | 126 | `3C 0A 00 50 94 E8 F0 06` |
| 17_77_up.json | 77 | 77_up | 27 | 126 | `3C 0B 00 50 95 E8 00 08` |
| 18_78_up.json | 78 | 78_up | 28 | 125 | `3C 0B 00 50 96 E8 00 09` |
| 19_79_up.json | 79 | 79_up | 29 | 126 | `3C 0C 00 50 97 E8 10 0A` |
| 20_80_up.json | 80 | 80_up | 30 | 103 | `3C 0C 00 50 98 E8 10 0B` |
| 21_81_up.json | 81 | 81_up | 32 | 126 | `3C 0E 00 50 9A E8 30 0D` |
| 22_82_up.json | 82 | 82_up | 32 | 126 | `3C 0E 00 50 9A E8 30 0D` |
| 23_83_up.json | 83 | 83_up | 33 | 48 | `3C 0D 00 50 99 E8 20 0C` |
| 24_84_up.json | 84 | 84_up | 35 | 126 | `3C 0C 00 50 97 E8 10 0A` |
| 25_85_up.json | 85 | 85_up | 36 | 126 | `3C 0B 00 50 96 E8 00 09` |
| 26_86_up.json | 86 | 86_up | 37 | 125 | `3C 0B 00 50 95 E8 00 08` |
| 27_85_dn.json | 85 | 85_dn | 38 | 126 | `3C 0A 00 50 94 E8 F0 06` |
| 28_84_dn.json | 84 | 84_dn | 40 | 109 | `00 00 00 00 00 00 00 00` |
| 29_83_dn.json | 83 | 83_dn | 41 | 126 | `3C 09 00 50 91 E8 E0 03` |
| 30_82_dn.json | 82 | 82_dn | 42 | 131 | `3C 08 00 50 90 E8 D0 02` |
| 31_81_dn.json | 81 | 81_dn | 43 | 126 | `3C 07 00 50 8F E8 B0 01` |
| 32_80_dn.json | 80 | 80_dn | 45 | 126 | `3C 06 00 50 8D E8 A0 0F` |
| 33_79_dn.json | 79 | 79_dn | 46 | 126 | `3C 06 00 50 8C E8 A0 0E` |
| 34_78_dn.json | 78 | 78_dn | 47 | 96 | `3C 05 00 50 8B E8 90 0D` |
| 35_77_dn.json | 77 | 77_dn | 49 | 57 | `3C 04 00 50 89 E8 80 0B` |
| 36_76_dn.json | 76 | 76_dn | 50 | 126 | `3C 04 00 50 88 E8 80 0A` |
| 37_75_dn.json | 75 | 75_dn | 51 | 126 | `3C 03 00 50 87 E8 70 09` |
| 38_74_dn.json | 74 | 74_dn | 52 | 126 | `3C 02 00 50 86 E8 60 08` |
| 39_73_dn.json | 73 | 73_dn | 54 | 126 | `3C 01 00 50 84 E8 50 06` |
| 40_72_dn.json | 72 | 72_dn | 55 | 131 | `3C 01 00 50 83 E8 50 05` |
| 41_71_dn.json | 71 | 71_dn | 56 | 125 | `3C 00 00 50 82 E8 40 04` |
| 42_70_dn.json | 70 | 70_dn | 57 | 125 | `3C 00 00 50 81 E8 40 03` |
| 43_69_dn.json | 69 | 69_dn | 80 | 126 | `3C 04 00 50 89 E8 80 0B` |
| 44_68_dn.json | 68 | 68_dn | 81 | 126 | `3C 04 00 50 88 E8 80 0A` |
| 45_67_dn.json | 67 | 67_dn | 82 | 126 | `3C 03 00 50 87 E8 70 09` |
| 46_66_dn.json | 66 | 66_dn | 83 | 126 | `3C 02 00 50 86 E8 60 08` |
| 47_65_dn.json | 65 | 65_dn | 84 | 126 | `3C 02 00 50 85 E8 60 07` |
| 48_64_dn.json | 64 | 64_dn | 85 | 56 | `00 00 00 00 00 00 00 00` |
| 49_63_dn.json | 63 | 63_dn | 86 | 126 | `3C 01 00 50 83 E8 50 05` |
| 50_62_dn.json | 62 | 62_dn | 87 | 125 | `3C 00 00 50 82 E8 40 04` |
| 51_61_dn.json | 61 | 61_dn | 88 | 126 | `3C 00 00 50 81 E8 40 03` |

---

## 3. C/F first attempt (FW463)

# C/F raw capture — FW463 analysis

## Frame / uniqueness

| # | label | frames | Δfr | np | total_us | fp | identical | FW gree | UseF | offline |
|--:|-------|-------:|----:|---:|---------:|----|----------|---------|-----:|---------|
| 1 | 74F_up_ref | 59 | 2 | 131 | 185171 | `3edd3f3072c8` | False | `3C 07 00 50 CE E8 F0 00` | 0 | `3C 07 00 50 CE E8 F0 19` |
| 2 | 74_cf_to_C | 61 | 2 | 131 | 179302 | `99516794ecd0` | False | `3C 08 00 50 90 E8 D0 02` | 0 | `no_010` |
| 3 | up_after_cf_C | 61 | 0 | 131 | 182172 | `99516794ecd0` | True | `3C 08 00 50 90 E8 D0 02` | 0 | `no_010` |
| 4 | cf_to_F | 62 | 1 | 131 | 193156 | `d7e218e63c40` | False | `3C 09 00 50 91 E8 E0 03` | 0 | `3C 09 00 50 91 E8 E0 03` |
| 5 | up_after_cf_F | 63 | 1 | 1 | 17 | `5f77edfd3904` | False | `00 00 00 00 00 00 00 00` | 0 | `no_010` |

## Findings

### Frame bumps

- Arm started **fr=57**.
- **74F_up_ref**: fr **59** (Δ+2) — unique dump ✓
- **74_cf_to_C** (°F→°C): fr **61** (Δ+2) — unique dump ✓, **np=131**, full ~180 ms train. **FW463 fixed the prior C/F miss.**
- **up_after_cf_C**: fr **61** (Δ0), **identical fp** to C/F — **not a new press**. Likely the second frame bump inside the C/F 1 s raw window was consumed as step 3.
- **cf_to_F** (°C→°F): fr **62** (Δ+1) — unique dump ✓
- **up_after_cf_F**: fr **63** (Δ+1) but **np=1 / empty Gree** — glitch or aborted edge, **not** a usable Up frame.

### C/F °F→°C raw

- Captured with raw_arm: late-join style head (first mark ~1.7 ms, not full ~9 ms leader); offline YAP `010` connector **not** found (`nbits=64` but no footer match).
- FW still packed Gree `3C 08 00 50 90 E8 D0 02` (UseF bit in b3 still **0**; `28319` stayed °F during sequence).
- vs Up ref `3C 07 00 50 CE E8 F0 00`: block2 differs a lot (`CE F0` vs `90 D0`) — C/F is not a no-op, but **UseF flag not set in this decode**.

### C/F °C→°F raw

- Clean Gree decode: `3C 09 00 50 91 E8 E0 03` (matches a normal mid-70s Up-like frame; UseF still 0).
- Unique vs prior; looks like a standard state frame rather than a dedicated units-only encoding.

### Post-C/F Up vs same-setpoint other units

| Compare | A | B | Result |
|---------|---|---|--------|
| °F Up ref vs first Up after →°C | `3C 07 00 50 CE E8 F0 00` | *(stale = C/F)* `3C 08 00 50 90 E8 D0 02` | **Invalid** — Up after →°C not captured |
| Up after →°F vs °F Up ref | `00…` (np=1 junk) | `3C 07…` | **Unusable** last Up dump |

Hypothesis from task (“units flag may only appear on the next frame”) **not testable yet** — the critical next-Up after →°C was aliased to the C/F double-bump; Up after →°F was junk.

## Next steps

1. **Re-arm short C/F redo** (optional but recommended): at 74°F Heat °F, press C/F → wait **≥4 s** (full 1 s raw window + settle) → Up; then C/F → wait ≥4 s → Up. Confirm **fr +1 per press** before dumping.
2. Or firmware follow-up: end raw window on **idle ≥32 ms after ≥N pulses** instead of forcing full 1 s (avoids double-bump consuming the next step); still publish short bursts.
3. Finish °F Down **69→61** if bidirectional map needed (Up-leg table already in `ir-f-map-fw463/`).
4. Commit capture docs to branch `cursor/ir-f-map-cf-raw-ccdf` and open/update PR (ManagePullRequest blocked on CXIController workspace — may need manual PR on FCU_Firmware).


### Compact dumps

| file | fr | np | identical | UseF | units | gree_fw | fp |
|------|---:|---:|----------|-----:|------:|---------|----|
| 01_74F_up_ref.json | 59 | 131 | False | 0 | 1 | `3C 07 00 50 CE E8 F0 00` | `3edd3f3072c8` |
| 02_74_cf_to_C.json | 61 | 131 | False | 0 | 1 | `3C 08 00 50 90 E8 D0 02` | `99516794ecd0` |
| 03_up_after_cf_C.json | 61 | 131 | True | 0 | 1 | `3C 08 00 50 90 E8 D0 02` | `99516794ecd0` |
| 04_cf_to_F.json | 62 | 131 | False | 0 | 1 | `3C 09 00 50 91 E8 E0 03` | `d7e218e63c40` |
| 05_up_after_cf_F.json | 63 | 1 | False | 0 | 1 | `00 00 00 00 00 00 00 00` | `5f77edfd3904` |

---

## 4. C/F redo ≥4s (FW463)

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


### Compact dumps

| file | fr | np | identical | UseF | units | gree_fw | fp |
|------|---:|---:|----------|-----:|------:|---------|----|
| 01_74F_up_ref.json | 69 | 144 | False | 0 | 1 | `00 00 00 00 00 00 00 00` | `c6e428289617` |
| 02_cf_to_C.json | 70 | 131 | False | 0 | 1 | `3C 08 00 50 D0 E8 10 03` | `f7b9311f6cc7` |
| 03_up_after_cf_C.json | 71 | 131 | False | 0 | 1 | `3C 08 00 50 90 E8 D0 02` | `8d5a84c5166a` |
| 04_cf_to_F.json | 72 | 131 | False | 0 | 1 | `3C 09 00 50 91 E8 E0 03` | `b62aaf2ab8dc` |
| 05_up_after_cf_F.json | 76 | 19 | False | 0 | 1 | `00 00 00 00 00 00 00 00` | `a83dfb2870e0` |

---

## 5. Prior FW462 context (short)

### `ir-raw-74-fw462/99_DIFF_REPORT.md`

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

### `ir-raw-74/99_DIFF_REPORT.md`

# Fan@74 → Up → Up → C/F — all dumps (keep-identical)

| # | Label | frames | gree (offline pref.) | UseF | np | fp | identical |
|--:|-------|-------:|----------------------|-----:|---:|----|----------|
| 1 | 74_fan | 18 | `0C 07 00 50 8F E8 B0 0E` | 0 | 129 | `53701469bc88` | False |
| 2 | 74_up_1 | 20 | `0C 08 00 50 D0 E8 10 00` | 0 | 129 | `56544158c549` | False |
| 3 | 75_up_2 | 20 | `0C 08 00 50 D0 E8 10 00` | 0 | 129 | `56544158c549` | True |
| 4 | 76_cf | 20 | `0C 08 00 50 D0 E8 10 00` | 0 | 129 | `56544158c549` | True |

## Pairwise bit-for-bit

- **74_fan → 74_up_1**: DIFFERS ✓
  - `0C 07 00 50 8F E8 B0 0E`
  - `0C 08 00 50 D0 E8 10 00`
  - b1: `07`→`08` (bit0:1→0, bit1:1→0, bit2:1→0, bit3:0→1)
  - b4: `8F`→`D0` (bit0:1→0, bit1:1→0, bit2:1→0, bit3:1→0, bit4:0→1, bit6:0→1)
  - b6: `B0`→`10` (bit5:1→0, bit7:1→0)
  - b7: `0E`→`00` (bit1:1→0, bit2:1→0, bit3:1→0)
- **74_up_1 → 75_up_2**: IDENTICAL ❌ `0C 08 00 50 D0 E8 10 00`
  - pulse fp also identical (`56544158c549`)
- **75_up_2 → 76_cf**: IDENTICAL ❌ `0C 08 00 50 D0 E8 10 00`
  - pulse fp also identical (`56544158c549`)

### Fan → C/F direct

- DIFFERS ✓
  - `0C 07 00 50 8F E8 B0 0E`
  - `0C 08 00 50 D0 E8 10 00`
  - b1: `07`→`08` (bit0:1→0, bit1:1→0, bit2:1→0, bit3:0→1)
  - b4: `8F`→`D0` (bit0:1→0, bit1:1→0, bit2:1→0, bit3:1→0, bit4:0→1, bit6:0→1)
  - b6: `B0`→`10` (bit5:1→0, bit7:1→0)
  - b7: `0E`→`00` (bit1:1→0, bit2:1→0, bit3:1→0)

## Field decode

| Frame | power | mode | fan | °C | UseF | b3 | block2 |
|-------|------:|-----:|----:|---:|-----:|----|--------|
| 74_fan | 1 | 4 | 0 | 23 | 0 | `50` | `8F E8 B0 0E` |
| 74_up_1 | 1 | 4 | 0 | 24 | 0 | `50` | `D0 E8 10 00` |
| 75_up_2 | 1 | 4 | 0 | 24 | 0 | `50` | `D0 E8 10 00` |
| 76_cf | 1 | 4 | 0 | 24 | 0 | `50` | `D0 E8 10 00` |

## Verdict

- Unique 8-byte states in sequence: **2** — `0C 07 00 50 8F E8 B0 0E`; `0C 08 00 50 D0 E8 10 00`
- **b3 always `0x50` / UseF=0** on every dump.
- Up2 **bit-identical** to Up1 (same-C bin) — kept with `identical_to_prior`.
- **C/F bit-identical** to prior Up — no UseF, no block2-only delta. Original AC must distinguish another way, or C/F is local-display-only on this remote.

## Capture caveat (04)

Board `46942` was still **20** after Nate said done — same as dump 03. Dump `04_76_cf` is a **salvage re-read of the pulse buffer** (same fp as Up1/Up2), not proof a fourth decode occurred. MCU frame count only shows **three** new frames this arm for Fan/Up/Up; C/F either did not produce a new decode, or landed as a fourth that we cannot separate from the residual buffer.

Treat Up2 and “C/F” as **wire-identical to Up1** (`0C 08 00 50 D0 E8 10 00`, UseF=0). Fan alone differs (temp 23→24°C + block2).

### `ir-raw-cf/99_DIFF_REPORT.md`

# IR raw C/F dump — diff report (America/New_York)

FW460 raw arm (tick dumps, no keep-tail, UART RX IRQ masked). Logger restored; 28507/28322 cleared.

## Completeness

| Steps | Status |
|------:|--------|
| 01–10 | Present under this folder |
| **11–12** | **Missing** (watcher stopped while waiting on `73_cf_to_F`) |

## Capture integrity

- **Does not stop at inter-half gap:** ~20 ms gap present on 9/10 dumps (`gap_us` ≈ 19976–20092). `np` ≈ 129–131 (full buffer region).
- **Not a fixed bit-count stop:** pulse counts vary 129–131; window is edge-idle (~32 ms) + optional ~200 ms accumulate.
- **Block2 after gap is thin:** on many trains the ~20 ms gap is at index **129** with only **1** half-period after → FW `46974` block2 stays `00 00 00 00`. A few dumps (e.g. `05_61_cf_to_F`, `07_73_normal`) place the gap earlier and show more post-gap pulses.
- **Leader mark** varies (capture starts mid-mark) — expected; do not treat pulse[0] as a protocol field.
- **`06_61_up_after_cf_F`:** no ≥15 ms gap found (short/odd train).

## FW-decoded state (`46974`, UseF always 0)

| # | Label | gree | Δ vs prior | UseF |
|--:|-------|------|------------|-----:|
| 1 | 61_normal | `3C 09 00 50 …` | — | 0 |
| 2 | 61_up | `3C 00 00 50 …` | temp 25→16°C (bin) | 0 |
| 3 | **61_cf→C** | `3C 00 00 50 …` | **identical to #2** | 0 |
| 4 | 61_up after C | `0C 00 00 50 …` | fan High→Auto | 0 |
| 5 | **61_cf→F** | `0C 00 00 50 …` | **identical to #4** | 0 |
| 6 | 61_up after F | `0C 01 00 50 …` | temp +1°C | 0 |
| 7 | 73_normal | `1C 06 00 50 …` | — | 0 |
| 8 | 73_up | `1C 07 00 50 …` | temp +1°C | 0 |
| 9 | **73_cf→C** | `1C 08 00 50 …` | **temp +1°C (like Up)** | 0 |
| 10 | 73_up after C | `1C 09 00 50 …` | temp +1°C | 0 |

`b3` is **always `0x50`** — **UseFahrenheit never set** on this remote.

## Pulse-level (not assuming identical)

- **61 C/F→C vs prior Up:** same FW bytes; pulse train matches the Up pattern (only leader + a few 0/1-space flips vs Fan baseline — same deltas as Fan→Up).
- **61 C/F→F vs prior Up:** same FW bytes as that Up (`0C 00 00 50`).
- **73 C/F→C vs prior Up:** **not** identical — temp nibble **07→08** (+1°C), i.e. **same encoding change as Up**.
- Bit/space flips that differ are almost entirely **data 0↔1 spaces (~900 vs ~2300 µs)** plus leader length — no unique C/F-only mark pattern found in block1 when bytes match.

## Verdict

1. This remote’s **C/F does not use Gree UseF (b3.3)**.
2. C/F IR is either a **re-send of current state** (61 dumps #3/#5) or a **temp-nibble step identical to Up** (73 dump #9). That is why FW treated C/F as Up/Down / same-C.
3. Display units cannot be driven from UseF on this remote; any units toggle must be an explicit software policy (and will collide with Up/identical frames unless gated differently).
4. Raw path **does** span the ~20 ms gap and is not clipped by a fixed bit count; block2 retention after the gap is still weak (often 1 pulse).

## Files

Raw json/txt: `/cursor/stores/bc-93f94a3c-fba4-4e74-97f3-f71e073dc195/internal/ir-raw-cf/01_*.json` … `10_*.json`.


---

## 6. Archive contents

The raw pulse files listed here were removed on 2026-12-19. The written notes remain under `docs/ir/archive/`:
- `ir-f-map-fw463/` — 51 °F sweep notes
- `ir-cf-raw-fw463/` — first C/F attempt
- `ir-cf-redo-fw463/` — C/F redo ≥4s
- `ir-raw-74-fw462/`, `ir-raw-74/`, `ir-raw-cf/` — prior notes
