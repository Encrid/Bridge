# src/storage/storage_merge_part.c

This file joins a part of a table: the columns of a table whose rows did not change since the base.

## A part

The join passes each table of the base before the table of the part. Those tables have no rows now.
Then the base must hold the table of the part, with the same rows.
The output takes the ids of the rows and the count of the types from the base.

Then each column of the base comes in order. When the next column of the delta has its type, the column of the delta comes.
Else the column of the base comes. Each column of the delta must find its type this way, in the same order.
So a part never adds a column, never drops one and never changes the rows of its table.

## Functions

| Function | Result |
| --- | --- |
| `skip_entry` | Passes one table of the base. |
| `is_base_fit` | Checks that the next table of the base is the table of the part, with its rows. |
| `merge_columns` | Puts each column of the base, or the column of the delta of that type. |
| `storage_merge_part` | Joins a part of table `t` with `n` columns. |
