# src/storage/storage_stamp.c

This file marks the columns that the systems write, and filters the query slot of a system with a term of `BRIDGE_CHANGED`.
The rules are in `docs/extern/bridge_abi.h.md`, *Changed columns*.

## The match

`has_changed` gives true when the system never ran, or when `now - seen` is 2147483648 or more.
Else it gives true when `now - number` is less than `now - seen`.
A number equal to `seen` is a write of the last run of the system itself, so the system does not see it.
The subtractions wrap, so a compare stays right for 2147483648 ticks. Past that, a column reads as changed.

## When it runs

1. `list_due` calls `storage_filter_spans` for each due system that filters, just before its job runs.
2. `account_job` calls `storage_mark_written` for each due system, after its level ran. The number is `ticks`, the tick of the level.
3. `schedule_run_batch` then adds 1 to `ticks`, and so does the end of a barrier and a toggle of the host.
4. An apply in an exclusive system marks with the tick of its level, and `abi_apply_now` calls `storage_filter_spans` again: `docs/intern/abi/abi_now.c.md`.

Thus each system of a level sees the same numbers, and a later level sees the marks of the levels before it.

## Functions

| Function | Result |
| --- | --- |
| `has_changed` | Whether a column of number `number` changed for system `s` at tick `now`. True at its first run. |
| `table_changed` | Whether one filtered column of table `t` changed for system `s`. |
| `storage_filter_spans` | Writes in the query slot of `s` the tables of its match that changed, at `span_at`, and their count. |
| `storage_mark_written` | Gives `ticks` to each column that a write term of `s` names, in each table that `docs/intern/storage/storage_written.h.md` gives. It also stamps the cells of each direct-indexed type that a write term names. Does nothing while `track_changes` is off. |
