# src/storage/storage_restore_refs.c

This file reads section 7 of an image, which holds the references: `docs/intern/storage/storage_image_refs.c.md`.

## The checks

A world with no reference must have four zeros.
Else `ref_high` must be at most `[budget] references` plus 1, and the free head and each link must be below it.
The holder and the target of each entry must be below `entities`. Its type must exist, or be `REF_FREE` for a free entry.
The lists are checked after the write: `docs/intern/storage/storage_check_refs.c.md`.
The head of each list must be below `ref_high`.

## Functions

| Function | Result |
| --- | --- |
| `read_ref` | Reads one entry of the pool. |
| `read_heads` | Reads `by_target` and `by_holder` up to `high`. |
| `clear_past` | Sets the heads past the image to zero. An entry of the pool past it is written whole before it is read. |
| `storage_restore_refs` | Reads the section 7. |
