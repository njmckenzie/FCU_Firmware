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

