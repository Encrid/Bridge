# src/storage/storage_heap_marks.c

This file refreshes the mark of the heap, and drops the marks of the section 8: `docs/intern/storage/storage_space_marks.h.md`.

## The refresh

`storage_mark_rows` calls it at each take: `docs/intern/storage/storage_marks.c.md`.
The heap counts in `edits` each take, doom and settle of its blocks, and each rekey of a type.
When the count differs from the mark, the refresh makes a new list. It walks the old list and the heap together, in the order of their places.

A block with the same place, length, owner and type keeps its ticks. Another block takes the new tick, and its bytes go to the copy.
A block whose old neighbor went away takes the new tick in `gaps`. So does `tail` when a block after the last one went away.
The walk costs each block of the heap, as the move of the list in `heap_take` does.
So each block keeps its own tick, and a delta holds only the blocks of the heap that changed.

Only a write term lets a system write items. Such a term on a type with lists stamps the type in `item_stamps`.
When a type has such a stamp since the last refresh, the refresh compares each of its blocks with the copy. A block that differs takes the new tick.
When no type has such a stamp, the refresh reads no block.

After each refresh, a test build claims that the list of the mark is the list of the heap. So no change of a block can miss `edits`.
`heap_give_back` counts none, as the take of that block counted in the same call. `heap_doom_type` counts none, as the barrier that follows it counts 1 for each settle.

## Functions

| Function | Result |
| --- | --- |
| `make_heap_mark` | Allocates the mark of `count` blocks. Null when the allocation fails. |
| `walk_blocks` | Fills the new list from the heap and the old list, with its ticks and its copies. |
| `compare_items` | Compares each block of a stamped type with its copy. |
| `storage_drop_space_marks` | Frees the marks of the section 8. |
| `storage_mark_heap` | Refreshes the mark of the heap. False when an allocation fails. |
