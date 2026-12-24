# src/storage/storage_image_part.c

This file writes a part of a table in the section 5 of a delta: `docs/intern/storage/storage_image_rows.c.md`, *A delta*.

## A part

A part puts the id of the table, its `rows`, the count of the columns that follow, and 1.
Then come the runs of the ids: their count and a zero.
Each run of the ids puts its first row, its count of rows and the ids, 8 bytes each.
Then each column whose `last` is at or after `since` comes in id order: its id, the count of its runs, then each run.

A run of a column puts its first row and its count of rows.
For a toggle, it then puts the bit of each row as one byte, padded to 8 bytes. Then the values of the rows, padded to 8 bytes.
The runs come from the marks: `docs/intern/storage/storage_marks.h.md`, *A run*. The ids, the bits and the values come from the world.

## Functions

| Function | Result |
| --- | --- |
| `put_cells` | Puts the bits and the values of the run `run` of `o`. |
| `put_column_runs` | Puts one column with its runs. |
| `put_who_runs` | Puts the runs of the ids. |
| `count_changed` | Gives the count of the columns whose `last` is at or after `since`. |
| `storage_image_part` | Puts the part of table `t`. |
