# Documentation consolidation plan

Inventory and recommendations for the FCU Firmware docs set.  
PR #51 added the user manual, docs index, and `docs/bring-up/` without touching IR trees.  
PR #52 added `docs/ir/`, archived byte-identical capture trees, and collapsed `IR-UPLOAD-PACK*.md` stubs.  
This follow-up (FF-67) nests the upload packs under `docs/ir/upload-*` and removes the leftover top-level `docs/ir-captures/` and `docs/ir-upload-*` folders so GitHub `docs/` shows a single IR entry.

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
| `ir/README.md` | IR campaign index (packs + unique + archive) | IR archaeology |

### `docs/bring-up/` (developmental / early board work)

| Path | Role | Audience |
| --- | --- | --- |
| `bring-up/MXLK08-P10 Board Test Checklist.md` | Unpowered / early powered hardware checklist; original P4/P5 notes | Hardware / early bench |
| `bring-up/Thermistor Table.xlsx` | NTC resistance chart source data | Firmware / calibration |

Not OEM reference material. Do **not** put these under `reference/`.

### `docs/ir/` (sole IR tree)

| Path | Role |
| --- | --- |
| `ir/README.md` | Full campaign checklist; links to packs; marks pack coverage |
| `ir/upload-fw463/` | Canonical FW463 pack (report + CSV + tarball) |
| `ir/upload-fw464-bit6/` | Canonical FW464 bit6 pack (report + CSV + tarball) |
| `ir/campaigns/ir-cf-up-fw467/` | Unique FW467 campaign (**not** in either pack tarball) |
| `ir/archive/*` | Former `ir-captures/*` trees that matched a pack tarball byte-for-byte |

Top-level `docs/ir-upload-*`, `docs/ir-captures/`, and `IR-UPLOAD-PACK*.md` are gone; everything IR lives under `docs/ir/`.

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
| IR remote behavior | spare-control-logic README (FW418–467 narrative), `docs/ir/` index + packs + archive, User Manual (short) | Packs are canonical; archive holds byte-identical working trees; operators only need User Manual + Spec pointers |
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

9. **Prefer upload packs as canonical evidence.** **Done.** Packs live at `docs/ir/upload-fw463/` and `docs/ir/upload-fw464-bit6/`.
10. **Archive only after folder-by-folder audit.** **Done (PR #52).** Byte-identical trees under `docs/ir/archive/`; unique `ir-cf-up-fw467` under `docs/ir/campaigns/`.
11. **Collapse the two top-level `IR-UPLOAD-PACK*.md` stubs** into `docs/ir/README.md`. **Done (PR #52).**
12. **One top-level IR folder.** **Done (FF-67 / this PR).** Nested packs under `docs/ir/upload-*`; removed stub `docs/ir-captures/` and top-level `docs/ir-upload-*`.

### Moves / renames (remaining)

13. Add kebab-case aliases or renames for long spaced filenames only with a redirect note in `docs/README.md` (GitHub wiki-style links break easily).
14. Consider `docs/hardware/`, `docs/firmware/`, `docs/verification/` once the count of top-level markdown files grows again. **`docs/bring-up/`** and **`docs/ir/`** are already in place.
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

  ir/                                # sole top-level IR folder (done)
    README.md                        # campaign index + links to packs
    upload-fw463/                    # from docs/ir-upload-fw463/
    upload-fw464-bit6/               # from docs/ir-upload-fw464-bit6/
    campaigns/                       # unique trees not in a pack (ir-cf-up-fw467)
    archive/                         # former ir-captures/* after audit

reference/                           # unchanged: OEM sources only
  Chiltrix-Modbus-protocol.md
  Chiltrix-CXI-manual.pdf

firmware/spare-*/README.md           # per-image developer notes (console lives here)
AGENT_CONTEXT.md                     # agent handoff at repo root
```

Until further renames happen, physical names can stay as they are if `docs/README.md` labels each file’s role.

---

## 5. Suggested follow-up PR sequence

1. **PR #51:** User Manual + consolidation plan + docs index; delete stlink doc; add `docs/bring-up/` for checklist + thermistor table (no IR capture deletes). **Done.**
2. **PR #52:** `docs/ir/README.md` index; collapse `IR-UPLOAD-PACK*.md` stubs; archive byte-identical capture trees under `docs/ir/archive/`; keep `ir-cf-up-fw467` under `docs/ir/campaigns/`. **Done.**
3. **FF-67 / this PR:** Nest packs under `docs/ir/upload-*`; remove top-level `docs/ir-upload-*` and stub `docs/ir-captures/`. **Done.**
4. **Optional later:** kebab-case spaced filenames; optional `verification/` folder.

---

## 6. Decision log

| Question | Decision | Status |
| --- | --- | --- |
| Delete raw `ir-captures` now? | **No deletes.** Archive byte-identical trees under `docs/ir/archive/`; keep unique campaigns | **Done (IR consolidation PR)** |
| Where should HA live long-term? | User Manual + short HA snippet in Spec appendix if needed | User Manual started |
| Rename spaced filenames? | Yes, in a dedicated PR with link sweep | Not in this PR |
| Keep AGENT_CONTEXT at root? | Yes | Agreed for now |
| Delete `docs/stlink-debug-console.md`? | **Yes.** Console steps already in spare-control-logic README; no merge needed | **Done (Nate, PR #51)** |
| Where do thermistor table + board checklist live? | **`docs/bring-up/`** (developmental), not `reference/` | **Done (Nate, PR #51)** |
| Collapse `IR-UPLOAD-PACK*.md` stubs? | **Yes** into `docs/ir/README.md` | **Done (IR consolidation PR)** |
| Move packs under `docs/ir/upload-*`? | **Yes.** Nest packs; drop top-level `ir-upload-*` and stub `ir-captures/` | **Done (FF-67)** |
| Is `ir-f-map-fw463` unique? | **No** — fully present in FW463 pack tarball | Archived |

---

## 7. Freshness audit vs FW469 (PR #51)

Compared operator docs and related sources to `firmware/spare-control-logic` (FW **469**), matrix B12–B21, and preferences (climate fan SP gate).

| Document | Verdict | Top gaps |
| --- | --- | --- |
| `docs/user-manual.md` | **Current** | SP gate, IR b4/bit6/b1, P4/P5, gap reads, B14–B16; B20 marked deferred. |
| `docs/README.md` | **Current** | Reflects bring-up move and stlink delete. |
| `docs/docs-consolidation-plan.md` | **Current** for structure | Audit section kept; refresh pass recorded. |
| `docs/bring-up/MXLK08-P10 Board Test Checklist.md` | **Partially stale** (intentional history) | Early original-firmware discovery notes; keep as bring-up log. |
| `docs/bring-up/Thermistor Table.xlsx` | **Current** as data | Path under bring-up. |
| `MXLK08 Fan Coil Firmware Spec.md` | **Current** after refresh | SP gate, IR decode, P5/FW469, gap reads, 28420/28319, 46903 HSE note. |
| Plain-English Guide | **Mostly current** for hardware | Left alone (no contradictory behavior text). |
| `FCU Controller Test Plan.md` | **Current** after refresh | B01–B19 Passed; B20 deferred; B21/46903 HSE; caveats off FW408-only framing. |
| `firmware/spare-control-logic/README.md` | **Current enough** | Header + bench expect version aligned to **469**; changelog body kept. |
| `AGENT_CONTEXT.md` | **Current** after refresh | Status FW469; SP gate; IR; P4/P5; 46903 HSE; bring-up paths. |

**Refresh pass (this PR):** Spec, Test Plan, AGENT_CONTEXT, spare README quick wins completed Dec 1, 2026.
