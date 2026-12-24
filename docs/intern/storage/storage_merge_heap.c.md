# src/storage/storage_merge_heap.c

This file joins the list of blocks of the heap, from the entries of a delta and the blocks of the base: `docs/intern/storage/storage_merge_space.c.md`.

## The join

Both lists are in the order of their places. For each entry, the join keeps each block of the base up to `prev`.
Then it drops each block of the base before `at`. A tail entry drops each block left.

Else the entry puts its block: its bytes come from the delta, or from the block of the base with the same place and length.
After the last entry, the join keeps each block of the base left. The count of blocks must then be the count that the delta states.

The join refuses an entry out of its order, and a flag that is not 0 or 1. It refuses a length that is not a whole count of `HEAP_STEP`.
It refuses an entry with no bytes whose block the base does not hold.

## Functions

| Function | Result |
| --- | --- |
| `storage_pass_blocks` | Copies `n` whole blocks to the output, or passes them when the output is null. Gives the count passed. |
| `pass_base` | Keeps or drops each block of the base before a place. |
| `put_block` | Puts the block of an entry, with its bytes. |
| `merge_entry` | Reads and checks one entry, then joins it. |
| `storage_merge_heap_part` | Joins the entries of the delta with the blocks of the base. |
