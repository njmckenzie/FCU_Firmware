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
