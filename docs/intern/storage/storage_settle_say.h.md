# src/storage/storage_settle_say.h

This header gives the records that `settle_all` writes at the end of a barrier: `docs/intern/storage/storage_settle.h.md`.
Each record names a module and a count of its edits that had no effect.

## What a module hears

`say_unapplied` writes an error record for each kind of shortage: for want of a table, of columns, of references, of heap, or of messages.
It reads one table of the five budgets, in the order of `left`, with the messages last.
The record names the module, the budget and its value, and how many of its changes storage did not apply.
`say_barred` writes an error record for the destroys that storage barred.
It says how many entities the module asked to destroy that carry nothing that it may write.

`say_unhanded` writes an error record for the attaches and detaches of a held id, and says how many storage left undone.
`say_skipped` writes a warning record for the edits of a dead id or a husk, which changed nothing. The edits of systems count too.
It leaves out the module of a `bridge_write` in this barrier, `writer` of the world, since the call says that count with its result.
It sets no `fault_now`: the world changed under the module, and the module did no wrong.

Its record goes through the gap 7 of the module. So each gap gives at most one record, even when a module writes a dead id at each barrier.

Each other record sets `fault_now` of the module to the words of its fault, so the barrier counts against its budget: `docs/intern/schedule/schedule.h.md`, *The failure budget*.

## Functions

| Function | Result |
| --- | --- |
| `say_unapplied` | Tells a module how many of its changes storage did not apply, for each of the five wants, each in its own gap: `docs/intern/say/say_gap.c.md`. Then sets the counts to 0. |
| `say_barred` | Tells a module how many entities it asked to destroy stay as they were, in its gap. Then sets the count to 0. |
| `say_unhanded` | Tells a module how many attaches or detaches of a held id storage left undone, in its gap. Then sets the count to 0. |
| `say_skipped` | Tells a module, other than `writer`, how many of its edits changed nothing, in its gap. Then sets the count to 0. The fold already counts each edit, so the barrier adds only this test of `skipped` for each module with work. |
