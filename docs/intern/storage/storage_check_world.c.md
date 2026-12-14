# src/storage/storage_check_world.c

This file checks a world after an apply wrote it, before the world runs: `docs/intern/storage/storage_restore.c.md`.

## The checks

The places in the columns, in the heap and in the arena must not overlap, and must end below `used`.
The read of the shares already checks that they count `arena_ranges` ranges: `docs/intern/storage/storage_restore_space.c.md`.
Then the index, the tables, the sparse sets and the references must agree.

## Functions

| Function | Result |
| --- | --- |
| `check_heap` | Checks that the gaps and the blocks of the heap do not overlap. |
| `check_arena` | Checks that the gaps and the shares of the arena do not overlap. |
| `count_room` | Gives the count of places that the checks need. |
| `storage_check_world` | Runs all checks of the world. |
