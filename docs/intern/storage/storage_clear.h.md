# src/storage/storage_clear.h

This header clears the tables that an image does not hold, for `docs/intern/storage/storage_restore_tables.c.md`.

## The tables that were never used

The time of an apply follows the tables that the world used, and not `[budget] tables`.
`table_high` falls only in an apply and in `storage_put_back`, and both clear each table that they give up. So a table at or past `table_high` is clear.
The test build claims it at the end of a clear, and when `take_table_id` gives such a table. A table that is still `touched` would not come into `dirty`.

An apply can fail after it wrote some tables. So `storage_restore_tables` raises `table_high` before it writes. The apply that puts the world back then clears them all.

`open_table` writes the set, the columns and the stamps of the columns of a new table. So what a table past `table_high` holds there has no reader.
Its entry in `row_stamps` has one. The row stamp of a sparse set is in another place, so `open_table` does not write the entry, and an image holds it.
So `clear_rest` gives each entry the old stamp of now, also past `end`. That is 4 bytes for each table.

## Functions

| Function | Result |
| --- | --- |
| `clear_table` | Sets a table, its set and its columns to zero, and gives its stamps the old stamp of now. |
| `clear_rest` | Clears the tables `from` to `end`, and gives each entry of `row_stamps` from `end` on the old stamp of now. |
