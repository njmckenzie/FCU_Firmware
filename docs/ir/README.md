# IR capture evidence (developers)

Spare-board IR archaeology for the Gree-style remote on PE0. Operators only need the short IR notes in the [user manual](../user-manual.md); this tree is for decode history and bench dumps.

## Canonical evidence (start here)

Prefer the upload packs. Each pack has a curated report, a one-row-per-capture CSV, and a tarball of the full JSON/TXT dumps. Do not dig in the archive unless you need a working-tree path that already matches the tarball.

| Pack | Firmware / topic | Report | CSV | Full dumps |
| --- | --- | --- | --- | --- |
| [../ir-upload-fw463/](../ir-upload-fw463/) | FW463 °F map + C/F raw/redo | [00_IR_REPORT.md](../ir-upload-fw463/00_IR_REPORT.md) | [01_frames.csv](../ir-upload-fw463/01_frames.csv) | [ir-captures-raw.tar.gz](../ir-upload-fw463/ir-captures-raw.tar.gz) (~104 KB) |
| [../ir-upload-fw464-bit6/](../ir-upload-fw464-bit6/) | FW464 C/F bit6 (pass1 + redo) | [00_IR_REPORT.md](../ir-upload-fw464-bit6/00_IR_REPORT.md) | [01_frames.csv](../ir-upload-fw464-bit6/01_frames.csv) | [ir-captures-raw.tar.gz](../ir-upload-fw464-bit6/ir-captures-raw.tar.gz) (~36 KB) |

Pack folders also have a short [fw463 README](../ir-upload-fw463/README.md) and [fw464 README](../ir-upload-fw464-bit6/README.md).

The old top-level stubs `docs/IR-UPLOAD-PACK.md` and `docs/IR-UPLOAD-PACK-FW464-BIT6.md` pointed at these same folders; use this index instead.

## Unique campaigns (not in a pack)

These are still live working trees. They are **not** duplicated inside either upload-pack tarball.

| Path | What | Covered by pack? |
| --- | --- | --- |
| [campaigns/ir-cf-up-fw467/](campaigns/ir-cf-up-fw467/) | FW467 C/F + Up bench vs Nate LCD (PR #47) | **No** — keep here |

## Campaign checklist (folder-by-folder audit)

Audit date: 2026-12-01. “Byte-identical” means every file under the former `docs/ir-captures/<name>/` matched the same relative path inside the named pack’s `ir-captures-raw.tar.gz` (`cmp` clean).

| Former / current path | Role | Pack coverage | Disposition |
| --- | --- | --- | --- |
| `ir-f-map-fw463/` | FW463 full °F up/down map (51 dumps) | **Yes** — `ir-upload-fw463` tarball + CSV | Archived → [archive/ir-f-map-fw463/](archive/ir-f-map-fw463/) |
| `ir-cf-raw-fw463/` | FW463 C/F raw sequence | **Yes** — `ir-upload-fw463` | Archived → [archive/ir-cf-raw-fw463/](archive/ir-cf-raw-fw463/) |
| `ir-cf-redo-fw463/` | FW463 C/F redo sequence | **Yes** — `ir-upload-fw463` | Archived → [archive/ir-cf-redo-fw463/](archive/ir-cf-redo-fw463/) |
| `ir-raw-74/` | FW460–461 Fan@74 → Up → C/F reports | **Yes** — `ir-upload-fw463` | Archived → [archive/ir-raw-74/](archive/ir-raw-74/) |
| `ir-raw-74-fw462/` | FW462 Fan@74 sequence reports | **Yes** — `ir-upload-fw463` | Archived → [archive/ir-raw-74-fw462/](archive/ir-raw-74-fw462/) |
| `ir-raw-cf/` | Early raw C/F vs Up/Fan diff report | **Yes** — `ir-upload-fw463` | Archived → [archive/ir-raw-cf/](archive/ir-raw-cf/) |
| `fw461-both-half-armed.md` | FW461 both-half decode fix note | **Yes** — `ir-upload-fw463` | Archived → [archive/fw461-both-half-armed.md](archive/fw461-both-half-armed.md) |
| `ir-cf-bit6-fw464/` | FW464 C/F bit6 pass 1 | **Yes** — `ir-upload-fw464-bit6` | Archived → [archive/ir-cf-bit6-fw464/](archive/ir-cf-bit6-fw464/) |
| `ir-cf-bit6-fw464-redo/` | FW464 C/F bit6 redo (authoritative) | **Yes** — `ir-upload-fw464-bit6` | Archived → [archive/ir-cf-bit6-fw464-redo/](archive/ir-cf-bit6-fw464-redo/) |
| `ir-cf-up-fw467/` | FW467 C/F + Up vs LCD | **No** | Kept → [campaigns/ir-cf-up-fw467/](campaigns/ir-cf-up-fw467/) |

Nothing was deleted. Archived trees are git moves for navigation only; the pack tarballs remain the shareable copies.

## Layout

```text
docs/ir/
  README.md                 # this index
  campaigns/                # unique / still-active capture trees
    ir-cf-up-fw467/
  archive/                  # superseded working trees (byte-identical to a pack tarball)
    README.md
    …

docs/ir-upload-fw463/       # canonical FW463 pack (unchanged path)
docs/ir-upload-fw464-bit6/  # canonical FW464 bit6 pack (unchanged path)
docs/ir-captures/README.md  # redirect stub to this file
```

## Related firmware notes

Decode narrative and changelog live in [`firmware/spare-control-logic/README.md`](../../firmware/spare-control-logic/README.md) (IR b4 absolute °F, sticky bit6 units, b1 parity).
