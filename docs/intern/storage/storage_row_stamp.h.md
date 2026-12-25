# src/storage/storage_row_stamp.h

This file stamps the rows of a table, for `bridge_read_changes` and for a delta: `docs/intern/storage/storage_changes.c.md`.

## The place of the stamp

A table keeps the stamp of its rows in `row_stamps`, by its id. A table that went free keeps it too, so a tool knows that the table is gone.
A sparse set keeps it by its type, in the table 0 of `stamps`. No table has the id 0, so no column has that place.
The table of a set goes free with its last row, and its id then goes to another table or set. So a stamp by the id of the table would name the wrong one.

The stamps are null while `track_changes` is off, and `stamp_rows` then does nothing.

## Functions

| Function | Result |
| --- | --- |
| `get_row_stamp` | Where the stamp of the rows of table `t` is. |
| `begin_stamps` | Gives the rows of each table, and the columns of table 0, the stamp of what never changed. The table of a sparse set keeps it in `row_stamps`, and the image has it. |
| `stamp_rows` | Gives the rows of table `t` the tick of the world. |
