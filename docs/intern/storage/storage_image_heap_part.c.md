# src/storage/storage_image_heap_part.c

This file writes the blocks of the heap in a delta: `docs/intern/storage/storage_image_space.c.md`.

## The form

In a delta, the blocks of the heap start with `parted` and a zero. `parted` is 0 when the mark of the heap is new for `since`. The blocks then follow whole.
`parted` is also 0 when the part would not be smaller than the whole blocks.
Else the delta holds a count of entries and a zero, then each entry. Each entry holds `prev`, `at`, `len`, `type`, `owner`, `bytes` and a zero.

An entry is a block with a tick at or after `since`, or one of its gap. The last entry can be the tail, with `at` at `HEAP_TAIL`.
Thus a changed block gives 1 entry, and so does a block that follows a changed gap. The entries grow with the changes, not with the world.

`prev` is the place of the block before it in the heap, or 0. No block of the heap lies between `prev` and `at`.
So an apply drops each block of its image between them.

When `bytes` is 1, the bytes of the block follow. Else the image holds them.

## Functions

| Function | Result |
| --- | --- |
| `is_heap_parted` | Whether the mark of the heap is older than `since`, and the part is smaller than the whole blocks. Counts the entries. |
| `is_listed` | Whether a block, or the tail, is an entry of the delta. |
| `put_entry` | Puts one entry, and the bytes of its block when they changed. |
| `storage_image_heap_part` | Puts the head of the blocks in a delta, and each entry for a part. True when it put a part. |
