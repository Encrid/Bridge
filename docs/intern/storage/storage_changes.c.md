# src/storage/storage_changes.c

This file lists for the host what changed at or after a tick: `docs/extern/bridge.h.md`, *bridge_read_changes*.
It reads `stamps` and `row_stamps` of `docs/intern/storage/storage_inside.h.md`, and changes nothing.
`is_since` of `docs/intern/storage/storage_page.h.md` compares a stamp with the tick.

## The order

First come the types of `listed` that no table holds, in the item of the table 0. A message has no column, so it never comes.
Singletons and direct-indexed types always come. A sparse set comes by the stamp of its column, or of its rows. The stamp of its rows is a place of its own, since the set table goes free when the set is empty: `docs/intern/storage/storage_row_stamp.h.md`.

Then come the tables by id. The rows of a table come first, by their stamp. Then each type of `listed` that the table holds comes, by the stamp of its column.
A table that is no longer live lists only its rows. A table that lost its last row keeps the stamp of that barrier.

When a table goes, a sparse set can get its id. The id then lists its rows for that table, and no type.

## Functions

| Function | Result |
| --- | --- |
| `put` | Writes one item when it fits, and counts it in any case. |
| `is_apart_changed` | Whether a type kept out of the tables comes in the list. |
| `list_table` | Lists the rows and the changed columns of one table. |
| `storage_list_changes` | Lists the changes in the order above. Gives how many there are. |
