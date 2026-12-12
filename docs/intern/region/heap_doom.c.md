# src/region/heap_doom.c

This file frees the blocks of the heap, at a barrier: `docs/intern/region/heap.h.md`.

## Two steps

A change marks the old block of a list as dying, and the block keeps its bytes.
The next barrier frees each dying block before it applies its changes.
Thus a reader of the phase, an observer of the barrier and a read of the host never meet a freed block.

## Functions

| Function | Result |
| --- | --- |
| `heap_room` | How long the block of `who` at `at` is, or 0 for no such block. |
| `heap_doom` | Marks the block at `at` as dying, when `who` owns it. |
| `heap_settle` | Gives each dying block back to the region, and drops it from the record. |
| `heap_doom_type` | Marks each block of a type as dying: the type goes. |
| `heap_rekey` | Gives each block of one type to another: a reload moved the rows. |
