# IR capture reports (spare PE0 / Gree)

Bench dumps from FW460–462 IR work (PR #42 / #43).

| Path | What |
|------|------|
| `fw461-both-half-armed.md` | FW461 both-half decode fix notes |
| `ir-raw-cf/99_DIFF_REPORT.md` | Raw C/F vs Up/Fan at 61°F & 73°F |
| `ir-raw-74/99_DIFF_REPORT.md` | Fan@74 → Up → Up → C/F bit diffs |
| `ir-raw-74/frames-summary.json` | Compact 8-byte states for that sequence |
| `ir-raw-74-fw462/99_DIFF_REPORT.md` | FW462 Fan@74 → Up×3 → C/F (C/F no frame) |
| `ir-raw-74-fw462/frames-summary.json` | Compact states for FW462 sequence |

Full pulse JSON/txt stay in the agent store; reports here are the review artifacts.
