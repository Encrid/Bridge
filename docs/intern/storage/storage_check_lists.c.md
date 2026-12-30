# src/storage/storage_check_lists.c

This file checks the cells of the lists after an apply wrote them, for `docs/intern/storage/storage_check_world.c.md`.

## The checks

A holder with no value of the type must have a cell of zero.
A cell with `at` 0 keeps its items in the row, so its room must be the room of the list in the row.
A cell with another `at` must name the start of a block of the heap.
The block must belong to the type and to the holder, and must hold `room` items.

No two cells may name one block. The check marks each block that a cell names in `pad`.
It sets each `pad` to 0 again at its end, so the list of the blocks stays as it was, and no image holds it.
Each block that no cell names must be a dying one. Else no barrier can free it.
Without these checks, a barrier can read past the shared memory, or free the block of another value.

## Functions

| Function | Result |
| --- | --- |
| `owner_at` | Gives the owner of the blocks of a holder: its full id, or 0 for a singleton. |
| `is_block_fit` | Tells if a cell names a block of its own that holds its room, and marks the block. |
| `is_cell_fit` | Tells if one cell keeps the rules. |
| `is_type_fit` | Tells if each cell of a type keeps the rules. |
| `storage_check_lists` | Runs the checks of the cells of each type with lists. |
