# src/storage/storage_image_space.c

This file writes the section 8 of an image, with the gaps of each region: `docs/intern/storage/storage_image.h.md`.
In a delta too, each region puts all its gaps. Their number depends on how the region is laid out, and not on how many entities the world has.

## The section

| Part | Content |
| --- | --- |
| Column region | `count`, `used`, then each gap of `column_space`. |
| Arena region | `count`, `used`, then each gap of `arena_space`. Then `arena_ranges`. |
| Heap | The gaps of its region, `count`, `dying`, then each block with its bytes. A doomed block keeps `HEAP_DYING` in its type. In a delta, the blocks can go as entries: `docs/intern/storage/storage_image_heap_part.c.md`. |
| Shares | In a delta, the shares start with a flag of the runs: `docs/intern/storage/storage_image_share_part.c.md`. For each module in order: `own_count`, `own_next`, `arena_at`, `arena_left`, then each owned range. |

A block of the heap puts its place, its length, its owner and its type, then the bytes of the block.
The length of a block is a whole count of `HEAP_STEP`, 16 bytes, so its bytes need no pad to 8. An apply refuses another length.

An owned range puts its place and its length, then the bytes in use. The ranges before the current one are full.
The current range is in use up to `arena_at`, and a later range holds no byte yet. `alloc` rounds each block to 8, so the bytes in use need no pad.
So a later block takes the same place in both worlds, and the bytes past the use never reach an image.

## Functions

| Function | Result |
| --- | --- |
| `put_region` | Puts the gaps of a region. |
| `put_heap` | Puts the heap with the bytes of each block. |
| `put_share` | Puts the share of one module with the bytes in use. |
| `storage_image_space` | Puts the section 8. |
