# °F field map fit — FW463

Captures: **42**/51 JSON dumps (40 with non-zero Gree; 2 zero/torn).
Up-leg: 25; Down-leg: 15 (expected Down 85→61 = 25; missing labels: 69→61 if incomplete).

## Checksum vs data

- **b7 high nibble**: Kelvinator checksum — **not** °F data.
- **b7 low nibble**: °F fine counter (wraps mod 16).
- **b4 / b6**: auxiliary / carry bits (see transitions).

## Table (FW Gree pub)

| °F* | label | dir | b4 | b6 | b7 | b7_lo | chk_ok | °C | bytes |
|----:|-------|-----|---:|---:|---:|------:|--------:|---:|-------|
| 61 | 61_fan | up | `81` | `40` | `03` | `3` | True | 16 | `3C 00 00 50 81 E8 40 03` |
| 62 | 62_up | up | `82` | `40` | `04` | `4` | True | 16 | `3C 00 00 50 82 E8 40 04` |
| 63 | 63_up | up | `84` | `50` | `06` | `6` | False | 17 | `3C 01 00 50 84 E8 50 06` |
| 64 | 64_up | up | `85` | `60` | `07` | `7` | False | 18 | `3C 02 00 50 85 E8 60 07` |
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

\*label expected setpoint from press sequence; verify against bytes if frames skipped.

## b7_lo fit

Best simple model on labeled up-leg: **`b7_lo = (F-88)&0xF`** matches 6/25.
- `(F-88)&0xF`: 6/25
- `(F-8)&0xF`: 6/25
- `(F-72)&0xF`: 6/25
- `(F-56)&0xF`: 6/25
- `(F-40)&0xF`: 6/25

Mismatches for `(F-88)&0xF`: 19
- 61_fan: labeled 61°F → b7_lo `3` (model `5`)
- 62_up: labeled 62°F → b7_lo `4` (model `6`)
- 63_up: labeled 63°F → b7_lo `6` (model `7`)
- 64_up: labeled 64°F → b7_lo `7` (model `8`)
- 72_up: labeled 72°F → b7_lo `1` (model `0`)
- 73_up: labeled 73°F → b7_lo `2` (model `1`)
- 74_up: labeled 74°F → b7_lo `3` (model `2`)
- 75_up: labeled 75°F → b7_lo `4` (model `3`)
- 76_up: labeled 76°F → b7_lo `6` (model `4`)
- 77_up: labeled 77°F → b7_lo `8` (model `5`)
- 78_up: labeled 78°F → b7_lo `9` (model `6`)
- 79_up: labeled 79°F → b7_lo `A` (model `7`)

## b4/b6 transitions (up leg, consecutive dumps)

- 61→62: b4 `81`→`82` xor `03` [b0,b1]; b6 `40`→`40` xor `00` [—]; b7_lo `3`→`4`
- 62→63: b4 `82`→`84` xor `06` [b1,b2]; b6 `40`→`50` xor `10` [b4]; b7_lo `4`→`6`
- 63→64: b4 `84`→`85` xor `01` [b0]; b6 `50`→`60` xor `30` [b4,b5]; b7_lo `6`→`7`
- 64→66: b4 `85`→`88` xor `0D` [b0,b2,b3]; b6 `60`→`80` xor `E0` [b5,b6,b7]; b7_lo `7`→`A`
- 66→67: b4 `88`→`89` xor `01` [b0]; b6 `80`→`80` xor `00` [—]; b7_lo `A`→`B`
- 67→68: b4 `89`→`8A` xor `03` [b0,b1]; b6 `80`→`90` xor `10` [b4]; b7_lo `B`→`C`
- 68→69: b4 `8A`→`8B` xor `01` [b0]; b6 `90`→`90` xor `00` [—]; b7_lo `C`→`D`
- 69→70: b4 `8B`→`8C` xor `07` [b0,b1,b2]; b6 `90`→`A0` xor `30` [b4,b5]; b7_lo `D`→`E`
- 70→71: b4 `8C`→`8D` xor `01` [b0]; b6 `A0`→`A0` xor `00` [—]; b7_lo `E`→`F`
- 71→72: b4 `8D`→`8F` xor `02` [b1]; b6 `A0`→`B0` xor `10` [b4]; b7_lo `F`→`1`
- 72→73: b4 `8F`→`90` xor `1F` [b0,b1,b2,b3,b4]; b6 `B0`→`D0` xor `60` [b5,b6]; b7_lo `1`→`2`
- 73→74: b4 `90`→`91` xor `01` [b0]; b6 `D0`→`E0` xor `30` [b4,b5]; b7_lo `2`→`3`
- 74→75: b4 `91`→`92` xor `03` [b0,b1]; b6 `E0`→`E0` xor `00` [—]; b7_lo `3`→`4`
- 75→76: b4 `92`→`94` xor `06` [b1,b2]; b6 `E0`→`F0` xor `10` [b4]; b7_lo `4`→`6`
- 76→77: b4 `94`→`95` xor `01` [b0]; b6 `F0`→`00` xor `F0` [b4,b5,b6,b7]; b7_lo `6`→`8`
- 77→78: b4 `95`→`96` xor `03` [b0,b1]; b6 `00`→`00` xor `00` [—]; b7_lo `8`→`9`
- 78→79: b4 `96`→`97` xor `01` [b0]; b6 `00`→`10` xor `10` [b4]; b7_lo `9`→`A`
- 79→80: b4 `97`→`98` xor `0F` [b0,b1,b2,b3]; b6 `10`→`10` xor `00` [—]; b7_lo `A`→`B`
- 80→81: b4 `98`→`9A` xor `02` [b1]; b6 `10`→`30` xor `20` [b5]; b7_lo `B`→`D`
- 81→82: **IDENTICAL frame** `3C 0E 00 50 9A E8 30 0D`
- 82→83: b4 `9A`→`99` xor `03` [b0,b1]; b6 `30`→`20` xor `10` [b4]; b7_lo `D`→`C`
- 83→84: b4 `99`→`97` xor `0E` [b1,b2,b3]; b6 `20`→`10` xor `30` [b4,b5]; b7_lo `C`→`A`
- 84→85: b4 `97`→`96` xor `01` [b0]; b6 `10`→`00` xor `10` [b4]; b7_lo `A`→`9`
- 85→86: b4 `96`→`95` xor `03` [b0,b1]; b6 `00`→`00` xor `00` [—]; b7_lo `9`→`8`

## Synthesis

Unique (b7_lo, b4, b6) on up-leg:
- lo=`1` b4=`8F` b6=`B0` ×1 at labeled °F [72]
- lo=`2` b4=`90` b6=`D0` ×1 at labeled °F [73]
- lo=`3` b4=`81` b6=`40` ×1 at labeled °F [61]
- lo=`3` b4=`91` b6=`E0` ×1 at labeled °F [74]
- lo=`4` b4=`82` b6=`40` ×1 at labeled °F [62]
- lo=`4` b4=`92` b6=`E0` ×1 at labeled °F [75]
- lo=`6` b4=`84` b6=`50` ×1 at labeled °F [63]
- lo=`6` b4=`94` b6=`F0` ×1 at labeled °F [76]
- lo=`7` b4=`85` b6=`60` ×1 at labeled °F [64]
- lo=`8` b4=`95` b6=`00` ×2 at labeled °F [77, 86]
- lo=`9` b4=`96` b6=`00` ×2 at labeled °F [78, 85]
- lo=`A` b4=`88` b6=`80` ×1 at labeled °F [66]
- lo=`A` b4=`97` b6=`10` ×2 at labeled °F [79, 84]
- lo=`B` b4=`89` b6=`80` ×1 at labeled °F [67]
- lo=`B` b4=`98` b6=`10` ×1 at labeled °F [80]
- lo=`C` b4=`8A` b6=`90` ×1 at labeled °F [68]
- lo=`C` b4=`99` b6=`20` ×1 at labeled °F [83]
- lo=`D` b4=`8B` b6=`90` ×1 at labeled °F [69]
- lo=`D` b4=`9A` b6=`30` ×2 at labeled °F [81, 82]
- lo=`E` b4=`8C` b6=`A0` ×1 at labeled °F [70]
- lo=`F` b4=`8D` b6=`A0` ×1 at labeled °F [71]

b7_lo step sizes between unique up frames: [1, 2, 1, 3, 1, 1, 1, 1, 1, 2, 1, 1, 1, 2, 2, 1, 1, 1, 2, 15, 14, 15, 15]
Steps of +1 (mod 16): 13/23

## Carry at b7_lo wrap


## Absolute °F bit packing (search)

- No clean absolute pack °F = const + b7_lo[+b4/b6 slices] within 3 misses on up-leg labels.


## Conclusion (this sweep)

- Captures: **42/51** (Up 61→86 complete; Down stopped ~70 — missing **69→61**).
- **b7[7:4]**: Kelvinator checksum (non-data). Often `0` here; do not use for °F.
- **b7[3:0]**: steps with temperature; in this set **`b7_lo == (b4 + 2) & 0xF`** for **15/25** up-leg frames.
- **b4**: primary °F-linked data byte (bit7 often set; low bits advance as setpoint rises). Not a perfect `b4 - const = °F` across the whole 61–86 range once frames skip/identical.
- **b6**: carry / companion bits (moves when b4 crosses nibble boundaries; e.g. `40→50→60→80→90→A0→B0→D0→E0→F0→00→10→30`).
- **Practical decode**: use the capture table as ground truth; map °F from **(b4,b6,b7_lo)** triple; ignore b7_hi. Relative Up/Down: expect b7_lo +1/−1 mod 16 with b4/b6 carry as in the transition list.
- Torn zeros: 65_up (and one more); 81/82 identical — press timing/skips.

Prior FW462 note `b7_lo=(°F+5)&0xF` does **not** hold on this full sweep’s labels (only ~6/25); the stable intra-frame link is **b7_lo↔b4**, not labeled wall °F alone when dumps skip.
