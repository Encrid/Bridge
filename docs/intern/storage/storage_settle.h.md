# src/storage/storage_settle.h

This header gives the release, the last step of `docs/intern/storage/storage_apply.c.md`, *The steps of a barrier*.
It empties the queue of each module of the work list, and forgets the fold. It tells each of them which of its changes storage did not apply.
Only a module of the work list can have queued something: `docs/intern/block/block_work.c.md`.

## What a module hears

`say_unapplied` writes an error record for each kind of shortage: for want of a table, of columns, of references, of heap, or of messages.
It reads one table of the five budgets, in the order of `left`, with the messages last.
The record names the module, the budget and its value, and how many of its changes storage did not apply.
`say_barred` writes an error record for the destroys that storage barred.
It says how many entities the module asked to destroy that carry nothing that it may write.

`say_unhanded` writes an error record for the attaches and detaches of a held id, and says how many storage left undone.
Each record sets `fault_now` of the module to the words of its fault, so the barrier counts against its budget: `docs/intern/schedule/schedule.h.md`, *The failure budget*.
`settle_all` first sorts the work list, so the records come in the order of the modules: `docs/intern/block/block_sort.c.md`.
Before it tells a module, it folds the counts of its workers into it: `docs/intern/storage/storage_workers.h.md`.

`empty_queues` sets `changed_now` of each module that queued something, for the same budget.
It never clears it: an apply of an exclusive system and the barrier after it both count, and `schedule_account` clears it.
It also calls `block_write_room` for each module that queued something since the last barrier.
The header of each other module already shows the whole room.

## Functions

| Function | Result |
| --- | --- |
| `say_unapplied` | Tells a module how many of its changes storage did not apply, for each of the five wants, each in its own gap: `docs/intern/say/say_gap.c.md`. Then sets the counts to 0. |
| `say_barred` | Tells a module how many entities it asked to destroy stay as they were, in its gap. Then sets the count to 0. |
| `say_unhanded` | Tells a module how many attaches or detaches of a held id storage left undone, in its gap. Then sets the count to 0. |
| `empty_queues` | Empties the queue of each module of the work list and its marks, and records whether the module queued something. It writes the room into the header of each module that did. |
| `settle_all` | Ends the work of a barrier on rows. It sorts the work list, empties the queues, forgets the fold, and tells each module what storage did not apply. |
