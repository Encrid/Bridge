# src/region/heap_doom.c

This file frees the blocks of the heap, at a barrier: `docs/intern/region/heap.h.md`.

## Two steps

A change marks the old block of a list as dying, and the block keeps its bytes.
The next barrier frees each dying block before it applies its changes.
Thus a reader of the phase, an observer of the barrier and a read of the host never meet a freed block.

Each `at` that `heap_room` and `heap_doom` get starts a live block: it comes from a cell, and only a barrier writes a cell.
The barrier writes the offset of a block it took, and drops it when it marks the block: `docs/decisions/list_fields.md`, *The place of the cell*.

## Functions

| Function | Result |
| --- | --- |
| `heap_room` | How long the block at `at` is. |
| `heap_doom` | Marks the block at `at` as dying, and counts an edit. |
| `heap_settle` | Gives each dying block back to the region, and drops it from the record. Counts an edit when one was dying. |
| `heap_doom_type` | Marks each block of a type as dying: the type goes. Counts an edit. |
| `heap_rekey` | Gives each block of one type to another: a reload moved the rows. Counts an edit. |
