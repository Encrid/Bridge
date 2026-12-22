# src/storage/storage_merge_space.c

This file joins the section 8 of a delta with the section 8 of the base: `docs/intern/storage/storage_merge.c.md`.

## The join

The gaps of each region, the counts of the heap and the heads of the shares come whole from the delta.
The blocks of the heap come whole, or join by entries: `docs/intern/storage/storage_merge_heap.c.md`.
The shares come whole, or join by runs: `docs/intern/storage/storage_merge_shares.c.md`.
The join refuses a flag of the blocks or of the shares that is not 0 or 1, or not followed by a zero.

## Functions

| Function | Result |
| --- | --- |
| `merge_region` | Copies the gaps of a region from the delta, and passes them in the base. |
| `read_flag` | Reads `parted` and its zero. |
| `merge_heap` | Joins the heap. |
| `storage_merge_space` | Joins the section 8. |
