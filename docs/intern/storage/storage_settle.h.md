# src/storage/storage_settle.h

This header gives the release, the last step of `docs/intern/storage/storage_apply.c.md`, *The steps of a barrier*.
It empties the queue of each module of the work list, and forgets the fold. It tells each of them which of its changes storage did not apply.
Only a module of the work list can have queued something: `docs/intern/block/block_work.c.md`.

## What a module hears

Each record comes from `docs/intern/storage/storage_settle_say.h.md`.
`settle_all` first sorts the work list, so the records come in the order of the modules: `docs/intern/block/block_sort.c.md`.
Before it tells a module, it folds the counts of its workers into it: `docs/intern/storage/storage_workers.h.md`.

`empty_queues` sets `changed_now` of each module that queued something, for the failure budget.
It never clears it: an apply of an exclusive system and the barrier after it both count, and `schedule_account` clears it.
It also calls `block_write_room` for each module that queued something since the last barrier.
The header of each other module already shows the whole room.

## Functions

| Function | Result |
| --- | --- |
| `empty_queues` | Empties the queue of each module of the work list and its marks, and records whether the module queued something. It writes the room into the header of each module that did. |
| `settle_all` | Ends the work of a barrier on rows. It sorts the work list, empties the queues, forgets the fold, and tells each module what storage did not apply. |
