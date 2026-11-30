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
