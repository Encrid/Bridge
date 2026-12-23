# src/storage/storage_delta.c

This file applies an image of either kind: `storage_apply_any`, which `docs/intern/bridge/bridge_apply.c.md` calls.
A full image goes to `storage_apply_image`: `docs/intern/storage/storage_restore.c.md`.

## A delta

A delta has a header of 56 bytes: `docs/intern/storage/storage_image.h.md`, *A delta*.
The apply checks the header first, then takes an image of the world: the base.
Then it checks that the delta follows the base: `docs/intern/storage/storage_delta_check.c.md`.

Then the join counts the whole image, allocates it, and writes it: `docs/intern/storage/storage_merge.c.md`.
The header of the whole image is the header of the delta, with the kind `IMAGE_FULL` and its own length.
The hash of the whole image must equal the checksum that the delta states. Then the apply frees the base, and applies the whole image with each check of a full image.
After the apply, the world keeps that checksum as `follows_sum`, so the follow does not hash the world again.

## The cost

An apply of a delta walks the world 2 times, to count and to write the base.
It reads the base and the delta 2 times, to count and to write the join. It hashes the base once and the join once.
Then it checks and writes the join in the 2 passes of a full apply.

## A refusal

Before the join, the apply reads the modules of the delta. So the refusal of a delta of another world names the mismatch of the modules, not the fault of a section.
The join writes only into its own memory, so a refusal before the last apply changes nothing in the world.
The last apply refuses as a full apply does, so the world keeps its state then too.
Each refusal of the join gives one line in `why`, which holds 256 bytes.

## The cut

| Constant | Value |
| --- | --- |
| `FIRST` | True. The test build `bridge-cut-delta-modules-late` sets `BRIDGE_CUT_DELTA_MODULES_LATE`, which makes it false. The program `seam-cut-delta-modules-late` links it. Then `apply_delta` checks the modules after the merge of the sections, as it did before the check came first. |

This file has its own guard, with the same text as the guard of `docs/intern/storage/storage_write.h.md`, *The cut*.

## Functions

| Function | Result |
| --- | --- |
| `merge` | Writes the header and joins the sections, or only counts them with a null `full`. Gives the length. |
| `check_modules` | Reads the modules of the delta from its first section, and refuses it when they differ from the modules of the world. It runs before any join, so the refusal names a world mismatch, not a section. |
| `take_merged` | Takes the base, checks it, and gives the whole image in memory of its own. Null after a refusal. |
| `apply_delta` | Checks the header and the modules, joins, checks the hash of the join, and applies it. Gives 0 or 1. Notes whether the world keeps the checksum of the delta. |
| `storage_apply_any` | Applies a delta or a full image by the kind in its header, and drops the marks of the rows after an apply: `docs/intern/storage/storage_marks.c.md`. Gives 0 or 1. |
