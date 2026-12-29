# src/storage/storage_range.c

This file keeps the ranges of ids that the deployment states.

## Two bit arrays

`ranged` has a bit for each index of a range, and `spare` a bit for each free index of a range.
Both are null when the deployment states no range, so a destroy tests one pointer.
The free list of the common space never holds an index of a range.

## The start

`storage_make_ranges` marks as free, at the generation 1, each index under the end of the last range.
It links the free indices of the common space into the free list, the lowest at its head.
Thus the common space hands out 1, 2, 3 and on, as with no range, and skips each range.
The next index never used is then the end of the last range.

## The pick

Each range keeps `low`, the first word of `spare` that can hold one of its free bits.
`storage_take_ranged` scans from `low`, and masks the bits of the words that the range shares with another.
It takes the lowest free index, so two peers that spawn in the same order get the same ids.
`storage_free_ranged` finds the range of an index by a binary search, sets its bit, and moves `low` back to it.

## Functions

| Function | Result |
| --- | --- |
| `link_common` | Writes each index below `top` as free, and links those of the common space into the free list. |
| `storage_make_ranges` | Makes the bit arrays of the ranges, and starts the index. False when the memory runs out. |
| `storage_take_ranged` | Takes the lowest free index of a range, or 0 when the range has none. |
| `storage_free_ranged` | Gives an index back to its range. |
| `storage_drop_ranges` | Frees the bit arrays. |

A take and a free of a ranged index stamp nothing. The caller writes the entry of that index in the same call, and stamps its page.
