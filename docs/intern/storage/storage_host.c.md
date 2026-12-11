# src/storage/storage_host.c

This file reads the tables for the host: which tables hold rows, which types each one holds, and where a column is.
`docs/intern/bridge/bridge_read.c.md` claims the world first, so no barrier runs during a read.

## What it shows

A table shows when it holds a row and is not the table of a sparse set.
A table that closes drops its rows to 0, so its count of rows tells whether it is live.
An empty table that storage keeps does not show, nor does the table of a set: `docs/intern/storage/storage_inside.h.md`.
The tables show by id, and the types of one table by their place in the list.

A column gives a pointer into the shared memory, its stride and its rows.
Each type of a table that holds a row has a column. A tag has no bytes, so its `base` is null. A toggle gives its bits too: bit `row` is on for each row whose toggle is on.

## Functions

| Function | Result |
| --- | --- |
| `is_shown` | Whether the host sees a table: with rows, and not of a set. |
| `storage_list_tables` | Fills up to `max` rows, one for each table shown, and gives how many there are. |
| `storage_table_types` | Fills up to `max` indices of the list, one for each type of the table, and gives how many. -1 for a table not shown. |
| `storage_read_column` | Fills where a type of a table keeps its values. 1 when the table holds the type, else 0. |
