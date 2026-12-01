# Archived IR capture working trees

These folders (and one markdown note) used to live under `docs/ir-captures/`.

They were moved here after a folder-by-folder audit on 2026-12-01 showed each tree is **byte-identical** to the matching paths inside a canonical upload-pack tarball:

- Most FW460–463 trees → [`docs/ir-upload-fw463/ir-captures-raw.tar.gz`](../../ir-upload-fw463/ir-captures-raw.tar.gz)
- FW464 bit6 pass1 + redo → [`docs/ir-upload-fw464-bit6/ir-captures-raw.tar.gz`](../../ir-upload-fw464-bit6/ir-captures-raw.tar.gz)

Prefer the pack report + CSV + tarball for sharing. Keep these archives for convenience and git history; do not treat them as a second source of truth.

See the campaign checklist in [`../README.md`](../README.md).
