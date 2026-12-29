# src/storage/storage_check_queue.c

This file checks the ids that the modules hold, after an apply wrote them, for `docs/intern/storage/storage_check_world.c.md`.

## The checks

Each id of a spawn block must be held in the index with its generation, and no two spawn blocks may hold the same id.
Each id that a queued clone makes must be free for its copy: `docs/intern/storage/storage_check_made.c.md`.
Only the old instance of a reload has a `lender`, and it leaves the list of modules before the reload returns.
So between two phases, each clone makes ids from its own module.

Each held entry of the index is in 1 of these blocks. Else no module could spawn it or give it back, and the id would be lost.

An id that is not held lets an unload kill an entity that is free, or that another module owns.

## The marks

The check marks the row of each held entry with `BLOCKED`.
A second mark of an entry finds a row that is no longer `HELD`, and refuses.
After the checks, each row of a spawn block goes back to `HELD`. Then each mark of a clone that stays goes back to 0.

## Functions

| Function | Result |
| --- | --- |
| `mark_ids` | Marks the ids of a spawn block, or puts them back. False if an id is not held, or is held twice. |
| `visit` | Runs one step of the check on one module: its spawn block, its clones, or the undo of each. |
| `walk_modules` | Runs one step on each module and each worker. |
| `has_lost` | Tells if a held entry has no mark, so no spawn block has it. |
| `storage_check_queues` | Runs the checks of the ids. |
