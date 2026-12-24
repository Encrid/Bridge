# src/storage/storage_host.c

This file reads the tables for the host: which tables hold rows, which types each one holds, and where a column is.
`docs/intern/bridge/bridge_read.c.md` claims the world first, so no barrier runs during a read.

## What it shows

A table shows when it holds a row, or when storage keeps it empty, and it is not the table of a sparse set.
A table that closes drops its rows to 0 and is not kept, so it does not show.
A kept table shows with `kept` 1, 0 rows and no ids. The table of a set never shows: `docs/intern/storage/storage_inside.h.md`.
The tables show by id, and the types of one table by their place in the list.

A column gives a pointer into the shared memory, its stride and its rows.
Each type of a table that holds a row has a column. A kept table has no columns. Each of its types gives 0 rows, with `base` and `bits` on the empty column that a module reads too. A tag has no bytes, so its `base` is null. A toggle gives its bits too: bit `row` is on for each row whose toggle is on.

## Functions

| Function | Result |
| --- | --- |
| `is_shown` | Whether the host sees a table: with rows or kept, and not of a set. |
| `storage_list_tables` | Fills up to `max` rows, one for each table shown, and gives how many there are. A kept table gets `kept` 1, 0 rows and null ids. |
| `storage_table_types` | Fills up to `max` indices of the list, one for each type of the table, and gives how many. -1 for a table not shown. |
| `read_kept` | Fills the column of a type of a kept table: `BRIDGE_EMPTY_COLUMN` for `base`, and offset 0 for `bits`. |
| `storage_read_column` | Fills where a type of a table keeps its values. 1 when the table holds the type, else 0. |
