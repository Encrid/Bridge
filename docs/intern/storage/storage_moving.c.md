# src/storage/storage_moving.c

This file opens, tries and closes the moves of a reload: `docs/intern/storage/storage_moving.h.md`.

## The memory

`storage_open_moves` takes 1 block: the moves, the copies of a plan, and then the old values of 1 entity.
The copies have the length of `storage_size_plan`, which no change of the world makes longer. So 1 block serves the try and the move.
A reload with no moved type opens no moves, so it takes no memory.

## Functions

| Function | Result |
| --- | --- |
| `bound_values` | Gives the bytes of `had` and `was`: a number for each move, and 1 old value of each. |
| `storage_open_moves` | Takes the memory of the moves. nullptr if there is none. |
| `storage_try_moves` | Tries the moves. Storage stays as it is. Gives an `enum storage_moved`. |
| `storage_close_moves` | Frees the memory. Takes nullptr too. |
