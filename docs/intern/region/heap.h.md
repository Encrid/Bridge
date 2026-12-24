# src/region/heap.h

This header gives the heap: the region of the shared memory that holds the items of lists and the bytes of strings.

## The record

The heap hands out its bytes as a region does: `docs/intern/region/region.h.md`.
Beside the gaps, it keeps a record of each block that it handed out, sorted by offset.
Each block names its owner: the entity and the type whose field holds it.

Storage reaches a block only through a cell of a list, which only a barrier writes, so a head that a module forged reaches nothing.
The type of the owner lets a type mark each of its blocks at once. A reload gives them to the type that replaces it.
The record lies outside the shared memory, where no module writes.

## Types

| Type | Content |
| --- | --- |
| `heap_owner_t` | The owner of a block: `owner`, the entity id, 0 for a singleton, and `type`, the id of the type in storage. |
| `heap_block_t` | A block: `at`, its offset in the shared memory, `len`, its bytes, `owner`, `type` and `pad`. |
| `heap_t` | The heap: `space`, its region, `blocks`, `count` and `room` of them, `dying`, `base`, where it starts, and `edits`. `edits` counts the edits of its list of blocks. |

`HEAP_STEP` is 16: each block is a multiple of it. `HEAP_DYING` is the bit of `type` that marks a block to free at the next barrier.
A dying block keeps its bytes, so no reader of the phase meets a freed one.

## Functions

| Function | Source | Result |
| --- | --- | --- |
| `heap_make` | `src/region/heap.c` | Makes the heap and its record: `docs/intern/region/heap.c.md`, *Functions*. |
| `heap_free` | `src/region/heap.c` | Frees the record: `docs/intern/region/heap.c.md`, *Functions*. |
| `heap_take` | `src/region/heap.c` | Takes a block for an owner: `docs/intern/region/heap.c.md`, *Functions*. |
| `heap_give_back` | `src/region/heap.c` | Takes back the blocks of a refused load: `docs/intern/region/heap.c.md`, *Functions*. |
| `heap_find` | `src/region/heap.c` | Finds the place of a block: `docs/intern/region/heap.c.md`, *Functions*. |
| `heap_room` | `src/region/heap_doom.c` | Tells how many bytes a block has: `docs/intern/region/heap_doom.c.md`, *Functions*. |
| `heap_doom` | `src/region/heap_doom.c` | Marks a block to free: `docs/intern/region/heap_doom.c.md`, *Functions*. |
| `heap_settle` | `src/region/heap_doom.c` | Frees each marked block: `docs/intern/region/heap_doom.c.md`, *Functions*. |
| `heap_doom_type` | `src/region/heap_doom.c` | Marks each block of a type: `docs/intern/region/heap_doom.c.md`, *Functions*. |
| `heap_rekey` | `src/region/heap_doom.c` | Gives the blocks of a type to another type: `docs/intern/region/heap_doom.c.md`, *Functions*. |
