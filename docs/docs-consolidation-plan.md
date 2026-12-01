# Documentation consolidation plan

Inventory and recommendations for the FCU Firmware docs set.  
This PR does **not** delete large IR capture trees. Prefer archive layout and indexes first; move only low-risk navigation fixes (such as adding `docs/README.md` and the `docs/bring-up/` folder).

Audience split used below:

- **Operator:** installer / building operator / Home Assistant integrator
- **Hardware:** board reverse-engineering and bring-up
- **Firmware design:** replacement firmware requirements
- **Verification:** bench / unit test execution
- **IR archaeology:** pulse dumps and decode experiments (developer only)

---

## 1. Inventory

### `docs/` top level (keep visible)

| Path | Role today | Audience |
| --- | --- | --- |
| `user-manual.md` | Operator-facing first draft | Operator |
| `docs-consolidation-plan.md` | This plan | Maintainers |
| `README.md` | Index of top-level docs | Everyone |
| `MXLK08 Fan Coil Firmware Spec.md` | Full replacement-firmware requirements, Modbus map, control logic | Firmware design |
| `Appliance Control Board (MXLK08-P10) — Plain-English Guide.md` | Hardware description, connectors, isolation, display pin map | Hardware |
| `FCU Controller Test Plan.md` | How to run the matrix; seasons; firmware caveats | Verification |
| `FCU Controller Test Matrix.xlsx` | Executable Pass/Fail rows (source of truth for campaign results) | Verification |
| `IR-UPLOAD-PACK.md` | Pointer into `ir-upload-fw463/` | IR archaeology |
| `IR-UPLOAD-PACK-FW464-BIT6.md` | Pointer into `ir-upload-fw464-bit6/` | IR archaeology |

### `docs/bring-up/` (developmental / early board work)

| Path | Role | Audience |
| --- | --- | --- |
| `bring-up/MXLK08-P10 Board Test Checklist.md` | Unpowered / early powered hardware checklist; original P4/P5 notes | Hardware / early bench |
| `bring-up/Thermistor Table.xlsx` | NTC resistance chart source data | Firmware / calibration |

Not OEM reference material. Do **not** put these under `reference/`.

### `docs/ir-upload-*` (curated packs)

| Path | Role |
| --- | --- |
| `ir-upload-fw463/` | Curated report + CSV + `ir-captures-raw.tar.gz` for FW463 |
| `ir-upload-fw464-bit6/` | Same pattern for FW464 bit6 C/F work |

These are the preferred long-term home for “shareable IR evidence.”

### `docs/ir-captures/` (working trees)

| Path | Role |
| --- | --- |
| `README.md` | Partial index (older FW460–462 reports) |
| `ir-raw-*`, `ir-cf-*`, `ir-f-map-*`, `ir-cf-up-fw467`, … | Sequence notes, raw `.txt` dumps, diff/fit reports across FW builds |
| `fw461-both-half-armed.md` | Decode fix note |

Many folders overlap the upload packs (same campaigns, less curated). Treat as **working scratch** until archived.

### Repo root / `reference/` / firmware READMEs (closely related)

| Path | Role | Audience |
| --- | --- | --- |
| `AGENT_CONTEXT.md` | Agent handoff: goals, pin map, decisions, status | Maintainers / coding agents |
| `reference/Chiltrix-Modbus-protocol.md` | Vendor Modbus table (source for original addresses) | Operator + firmware |
| `reference/Chiltrix-CXI-manual.pdf` | OEM install / operation PDF | Operator / install |
| `firmware/spare-control-logic/README.md` | Living changelog for the main image; bench hookups; ST-LINK / soft-UART console | Firmware |
| `firmware/spare-*/README.md` | Per build-step programs (display, sensors, Modbus, fan, valve, …) | Firmware |
| `firmware/SENSOR_ADC_DISPLAY_TEST.md` | Early sensor/display test notes | Firmware |
| `tools/control-harness/README.md` | PC simulation harness | Firmware / verification |
| `firmware/spare-display-walk/SEGMENT_MAP.md` | Segment/LED map | Firmware |

**Removed:** `docs/stlink-debug-console.md` (content already covered in `firmware/spare-control-logic/README.md`).

---

## 2. Overlap map

| Topic | Documents that cover it | Conflict / duplication |
| --- | --- | --- |
| What the board does | Plain-English Guide, Firmware Spec, AGENT_CONTEXT, **User Manual** | Spec + AGENT_CONTEXT duplicate design intent; User Manual should be the short operator view |
| Connectors / pins / isolation | Plain-English Guide, Firmware Spec modules table, AGENT_CONTEXT pin map, spare READMEs | Three pin maps; Guide should remain the hardware home |
| Front panel / modes / menu | Firmware Spec, OEM PDF, User Manual, bring-up checklist (faults) | Spec is authoritative for intended behavior; User Manual summarizes |
| Modbus registers | `reference/Chiltrix-Modbus-protocol.md`, Firmware Spec “Modbus register map”, spare-control-logic README, User Manual | Vendor file = original; Spec = replacement; README = deltas; User Manual = HA subset |
| Faults P4 / P5 / E0 | Bring-up checklist (discovery), Spec, User Manual, matrix rows | Align wording; User Manual cites codes; checklist keeps bench history |
| Test execution | Test Plan + Matrix + bring-up checklist | Plan = narrative; Matrix = rows; Checklist = hardware bring-up (different phase) |
| IR remote behavior | spare-control-logic README (FW418–467 narrative), ir-captures trees, ir-upload packs, User Manual (short) | Heavy duplication of decode history; operators only need User Manual + Spec pointers |
| Thermistor data | `bring-up/Thermistor Table.xlsx`, Guide TEMP1 section, tools/therm.py (code) | Keep spreadsheet as data source under bring-up |
| Debug console | spare-control-logic README (sole home after stlink doc delete) | Done for this PR |

---

## 3. Recommendations

### Keep and clarify roles (started by User Manual + README + bring-up)

1. **Operator entry:** `docs/user-manual.md` → short how-to; links out for depth.
2. **Firmware requirements:** keep `MXLK08 Fan Coil Firmware Spec.md` as the long design/spec (do not paste it into the User Manual).
3. **Hardware reference:** keep the Plain-English Guide as the board tour; eventually rename to a kebab-case filename when a dedicated rename PR is worth the link churn.
4. **Vendor originals:** keep `reference/` for OEM PDF + original Modbus markdown (immutable sources).
5. **Verification:** keep Test Plan + Matrix at `docs/` top level; early board checklist lives under `docs/bring-up/`.

### Merges / cleanups

6. **Test Plan vs Matrix vs Checklist**
   - Keep all three files.
   - Checklist is developmental bring-up, not the campaign Pass/Fail sheet.
   - Add a one-paragraph “which doc when” blurb later if needed (Plan already points at the Matrix).
7. **Plain-English Guide vs Firmware Spec vs User Manual**
   - User Manual owns operator workflows.
   - Spec owns intended firmware behavior and full register list.
   - Guide owns physical board description.
   - Remove overlapping “how the unit works” aspirational control text from the Guide only if it drifts from the Spec (Guide should describe hardware, not PID policy).
8. **ST-LINK / console docs**
   - **Done:** deleted `docs/stlink-debug-console.md`. Use `firmware/spare-control-logic/README.md` (and AGENT_CONTEXT) for console steps. No separate developer-debug doc needed unless the console story grows again.

### IR capture trees vs upload packs

9. **Prefer upload packs as canonical evidence.**
   - `docs/ir-upload-fw463/` and `docs/ir-upload-fw464-bit6/` already hold report + CSV + tarball.
   - Working folders under `docs/ir-captures/` should eventually move to something like `docs/archive/ir-captures/` **or** be replaced by tarballs inside upload packs, then removed in a dedicated cleanup PR.
10. **Do not delete capture trees in this PR.** Several folders are not clearly duplicate of an upload pack (for example `ir-cf-up-fw467`, `ir-f-map-fw463`). Inventory each folder against a pack before any delete.
11. **Collapse the two top-level `IR-UPLOAD-PACK*.md` stubs** into sections of `docs/ir-captures/README.md` or a single `docs/ir/README.md` once an `ir/` subtree exists.
12. **Expand `docs/ir-captures/README.md`** to list every campaign folder and whether it is superseded by an upload pack (low-risk edit; good follow-up).

### Moves / renames (remaining)

13. Add kebab-case aliases or renames for long spaced filenames only with a redirect note in `docs/README.md` (GitHub wiki-style links break easily).
14. Consider `docs/hardware/`, `docs/firmware/`, `docs/verification/`, `docs/ir/` once the count of top-level markdown files grows again. **`docs/bring-up/` is already in place** for developmental materials.
15. Keep `AGENT_CONTEXT.md` at repo root for agents, but link it from `docs/README.md` as “maintainer handoff, not operator docs.” Optionally trim AGENT_CONTEXT over time so it points at Spec + User Manual instead of restating both.

### Explicit non-goals for the near term

- Do not rewrite the OEM PDF into markdown.
- Do not duplicate the full Modbus map inside the User Manual.
- Do not fold spare-step READMEs into one mega-README; they document distinct flash images.
- Do not move bring-up materials into `reference/`.

---

## 4. Proposed target tree

```text
docs/
  README.md                          # index
  user-manual.md                     # operator entry
  docs-consolidation-plan.md         # this plan

  firmware-spec.md                   # rename later from MXLK08 Fan Coil Firmware Spec.md
  hardware-guide.md                  # rename later from Plain-English Guide.md

  bring-up/                          # developmental / early board work (done this PR)
    MXLK08-P10 Board Test Checklist.md
    Thermistor Table.xlsx

  verification/                      # optional later fold for campaign docs
    test-plan.md                     # from FCU Controller Test Plan.md
    test-matrix.xlsx                 # from FCU Controller Test Matrix.xlsx

  ir/
    README.md                        # campaign index + links to packs
    upload-fw463/                    # from ir-upload-fw463/
    upload-fw464-bit6/               # from ir-upload-fw464-bit6/
    archive/                         # optional: former ir-captures/* after audit

reference/                           # unchanged: OEM sources only
  Chiltrix-Modbus-protocol.md
  Chiltrix-CXI-manual.pdf

firmware/spare-*/README.md           # per-image developer notes (console lives here)
AGENT_CONTEXT.md                     # agent handoff at repo root
```

Until further renames happen, physical names can stay as they are if `docs/README.md` labels each file’s role.

---

## 5. Suggested follow-up PR sequence

1. **This PR:** User Manual + consolidation plan + docs index; delete stlink doc; add `docs/bring-up/` for checklist + thermistor table (no IR capture deletes).
2. **IR index PR:** Expand `ir-captures/README.md`; mark which folders are covered by upload packs.
3. **Archive PR:** Move superseded capture folders under `docs/ir/archive/` (or tarball + delete) only after a folder-by-folder checklist.
4. **Rename / folder PR:** kebab-case + optional `verification/` / `ir/` directories with README link updates.

---

## 6. Decision log

| Question | Decision | Status |
| --- | --- | --- |
| Delete raw `ir-captures` now? | No; recommend first | Open until audit |
| Where should HA live long-term? | User Manual + short HA snippet in Spec appendix if needed | User Manual started |
| Rename spaced filenames? | Yes, in a dedicated PR with link sweep | Not in this PR |
| Keep AGENT_CONTEXT at root? | Yes | Agreed for now |
| Delete `docs/stlink-debug-console.md`? | **Yes.** Console steps already in spare-control-logic README; no merge needed | **Done (Nate, PR #51)** |
| Where do thermistor table + board checklist live? | **`docs/bring-up/`** (developmental), not `reference/` | **Done (Nate, PR #51)** |

---

## 7. Freshness audit vs FW469 (PR #51)

Compared operator docs and related sources to `firmware/spare-control-logic` (FW **469**), matrix B12–B21, and preferences (climate fan SP gate).

| Document | Verdict | Top gaps |
| --- | --- | --- |
| `docs/user-manual.md` | **Current** (patched this PR) | Was missing explicit SP gate, tight IR b4/bit6/b1 wording, and B18/B19 valve+fan-off fault detail; those are in now. DHT room-source (B20) still marked deferred. |
| `docs/README.md` | **Current** | Reflects bring-up move and stlink delete. |
| `docs/docs-consolidation-plan.md` | **Current** for structure | This audit section added. |
| `docs/bring-up/MXLK08-P10 Board Test Checklist.md` | **Partially stale** (intentional history) | Early original-firmware discovery notes; keep as bring-up log, not live operator truth. P4/P5 pin assignment still valid. |
| `docs/bring-up/Thermistor Table.xlsx` | **Current** as data | Path moved; content unchanged. |
| `MXLK08 Fan Coil Firmware Spec.md` | **Partially stale / outdated on control** | Still says cooling fan keeps running at min when valve closes; FW416 + preference use SP demand gate (fan off when satisfied). IR section still “needs a capture.” Status narrative lags FW467–469. |
| Plain-English Guide | **Mostly current** for hardware | Open questions remain; not a firmware-behavior source. |
| `FCU Controller Test Plan.md` | **Partially stale** | Still centered on FW408 caveats; matrix Results through B19 are ahead of the Plan prose. Note B20 deferred; B21 expect for **46903** may be wrong (spare image uses **46903** as HSE/clock flag, not reset cause). |
| `firmware/spare-control-logic/README.md` | **Partially stale header** | Banner still says `46901 = 467`; code is FW **469**. Body still best live changelog. |
| `AGENT_CONTEXT.md` | **Partially stale** | Status still quotes FW437; **46903** described as reset cause; Cool “valve closed → min fan” design text may lag SP gate preference. Thermistor path should be `docs/bring-up/…`. |

**Follow-ups (not all in this PR):** refresh Spec control-logic paragraph to SP gate; bump spare README version line; fix AGENT_CONTEXT status + **46903**; annotate Test Plan B20/B21.
