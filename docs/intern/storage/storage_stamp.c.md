# src/storage/storage_stamp.c

This file marks the columns that the systems write, and filters the query slot of a system with a term of `BRIDGE_CHANGED`.
The rules are in `docs/extern/bridge_abi.h.md`, *Changed columns*, and the decision in `docs/decisions/change_detection.md`.

## The match

`has_changed` follows the pseudo-code of `docs/decisions/change_detection.md`, *The match*, with `ran` and `seen` of the system.
The subtractions wrap, so a compare stays right for 2147483648 barriers. Past that, a column reads as changed.

## When it runs

1. `list_due` calls `storage_filter_spans` for each due system that filters, just before its job runs.
2. `account_job` calls `storage_mark_written` for each due system, after its level ran. The number is the next barrier.

Thus each system of a level sees the same numbers, and the marks of a level count from the barrier after it.

## Functions

| Function | Result |
| --- | --- |
| `has_changed` | Whether a column of number `number` changed for system `s` at barrier `now`. True at its first run. |
| `table_changed` | Whether one filtered column of table `t` changed for system `s`. |
| `storage_filter_spans` | Writes in the query slot of `s` the tables of its match that changed, at `span_at`, and their count. |
| `storage_mark_written` | Gives the next barrier to each column that a write term of `s` names, in each table of its spans. Does nothing while `track_changes` is off. |
