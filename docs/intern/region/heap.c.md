# src/region/heap.c

This file makes the heap, takes its blocks and finds them: `docs/intern/region/heap.h.md`.

## The room

Each block takes 16 bytes at least, so the record never holds more than `len` divided by 16 blocks.
`heap_make` takes that room at once, with the gaps of the region. A barrier then takes no memory.
A heap of no bytes takes no record, and each request of it fails.

## Functions

| Function | Result |
| --- | --- |
| `heap_make` | Makes the heap at `base`, of `len` bytes. False when the record finds no memory. |
| `heap_free` | Frees the record and the gaps, and empties the heap. |
| `find_place` | The place in the record of the first block at `at` or past it: a binary search. |
| `heap_take` | Takes a block of `len` bytes, rounded up to 16, for `who`. It gives the offset in the shared memory, or 0 when no gap fits. Each caller asks for 1 byte at least. A change or the heap bounds `len` below 4 GiB less 16, so the rounding never wraps. |
| `heap_find` | The place of the block at `at` when `who` owns it, else `count`. A dying block has no owner. |
