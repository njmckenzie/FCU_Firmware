# IR capture notes (developers)

Spare-board IR archaeology for the Gree-style remote on PE0. Operators only need the short IR notes in the [user manual](../user-manual.md).

The raw pulse dumps, frame CSV files, and capture tarballs were removed on 2026-12-19. What remains is the written decode history.

All IR docs live under **`docs/ir/`**.

## Written reports

| Path | What it records |
| --- | --- |
| [upload-fw463/00_IR_REPORT.md](upload-fw463/00_IR_REPORT.md) | FW463 °F map and C/F findings |
| [upload-fw464-bit6/00_IR_REPORT.md](upload-fw464-bit6/00_IR_REPORT.md) | FW464 C/F bit6 findings |
| [campaigns/ir-cf-up-fw467/99_REPORT.md](campaigns/ir-cf-up-fw467/99_REPORT.md) | FW467 C/F and Up bench vs the LCD |
| [archive/](archive/) | Earlier sequence notes and diff reports |

## Layout

```text
docs/ir/
  README.md
  upload-fw463/
  upload-fw464-bit6/
  campaigns/ir-cf-up-fw467/
  archive/
```

## Related firmware notes

Decode narrative and changelog live in [`firmware/spare-control-logic/README.md`](../../firmware/spare-control-logic/README.md).
