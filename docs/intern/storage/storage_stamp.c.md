# src/storage/storage_stamp.c

This file marks the columns that the systems write, and filters the query slot of a system with a term of `BRIDGE_CHANGED`.
The rules are in `docs/extern/bridge_abi.h.md`, *Changed columns*.

## The match

`has_changed` gives true when the system never ran, or when `now - seen` is more than `STAMP_AGE`.
Else it gives true when `now - number` is less than `now - seen`.
A number equal to `seen` is a write of the last run of the system itself, so the system does not see it.
The subtractions wrap, and no stamp grows too old for them: `docs/intern/storage/storage_age.c.md`.

## When it runs

1. `list_due` calls `storage_filter_spans` for each due system that filters, just before its job runs.
2. `account_job` calls `storage_mark_written` for each due system, after its level ran. The number is `ticks`, the tick of the level.
3. `storage_tick` then adds 1 to `ticks`. The end of a barrier and a toggle of the host do so too.
4. An apply in an exclusive system marks with the tick of its level. Then `abi_apply_now` filters the slot again: `docs/intern/abi/abi_now.c.md`.

Thus each system of a level sees the same numbers, and a later level sees the marks of the levels before it.

A system that filters and also writes marks only the tables that it walked.
Its run before is still in `seen` then, so `is_walked` gives the answer that the filter of its slot gave. The mark of an earlier term changes none: it is on a walked table.
A mark on the other tables would show each filter of that type a change that nobody made.

## Functions

| Function | Result |
| --- | --- |
| `has_changed` | Whether a column of number `number` changed for system `s` at tick `now`. True at its first run. |
| `is_walked` | Whether one filtered column of table `t` changed for system `s`. True for a system that does not filter. |
| `storage_filter_spans` | Writes in the query slot of `s` the tables that changed, of those that the slot has room for, at `span_at`, and their count. |
| `mark_tables` | Gives `ticks` to the column of one write term, in each table that `docs/intern/storage/storage_written.h.md` gives and that `is_walked` takes. |
| `storage_mark_written` | Calls `mark_tables` for each write term of `s`. It also stamps the cells of each direct-indexed type that a write term names. Does nothing while `track_changes` is off. |
