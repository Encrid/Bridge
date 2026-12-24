# src/storage/storage_check_made.c

This file checks the ids that the queued clones make, for `docs/intern/storage/storage_check_queue.c.md`.

## An id that a clone makes

A clone waits in the queue when an observer made it in the last pass of a barrier. Its new id is in 1 of 2 states:

- The id is still in the spawn block of its module, among the ids that the module took. Its row has the mark `BLOCKED`.
- The id left the block. `bridge_spawn` refilled the block between 2 phases, and gave the row 0 to each id that the module took: `docs/intern/bridge/bridge_spawn.c.md`. The entity is alive, and it has no component.

Each other id is refused: one with a component, one that another block holds, one of another generation, and one that is dead.

## The marks

The row of each id that a clone makes gets the mark `MADE`. So a second clone with the same id finds another row, and is refused.
The undo gives the row 0 to each id that still has the mark. It runs after the undo of the blocks, which gives `HELD` to the ids of a block.

## Functions

| Function | Result |
| --- | --- |
| `is_free` | Tells if an id is in 1 of the 2 states. |
| `storage_mark_made` | Checks and marks each id of 1 clone, or undoes the marks. False if an id is not free. |
