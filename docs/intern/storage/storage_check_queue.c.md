# src/storage/storage_check_queue.c

This file checks the ids that the modules hold, after an apply wrote them, for `docs/intern/storage/storage_check_world.c.md`.

## The checks

Each id of a spawn block must be held in the index with its generation, and no two spawn blocks may hold the same id.
Each id that a queued clone makes must be among the ids that its module took in the phase.
No two clones may make the same id.
Only the old instance of a reload has a `lender`, and it leaves the list of modules before the reload returns.
So between two phases, each clone makes ids from its own module.

An id that is not held lets an unload kill an entity that is free, or that another module owns.

## The marks

The check marks the row of each held entry with `BLOCKED`, and the row of each id that a clone makes with `MADE`.
A second mark of an entry finds a row that is no longer `HELD` or `BLOCKED`, and refuses.
After the checks, each row of a spawn block goes back to `HELD`.

## Functions

| Function | Result |
| --- | --- |
| `mark_ids` | Marks the ids of a spawn block, or puts them back. False if an id is not held, or is held twice. |
| `is_made_fit` | Tells if each id that a clone makes was taken by its module, and marks it. |
| `visit` | Runs one step of the check on one module: its spawn block, its clones, or the undo. |
| `walk_modules` | Runs one step on each module and each worker. |
| `storage_check_queues` | Runs the checks of the ids. |
