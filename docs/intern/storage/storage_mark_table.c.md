# src/storage/storage_mark_table.c

This file makes the mark of one table: `docs/intern/storage/storage_marks.h.md`.

## The block

One allocation holds the mark of a table whose rows or types changed. First come the `row_mark_t`, the set, the ids and their ticks.
Then come the `row_mark_column_t` of each column, and then the cells and the ticks of each column.
Each part starts at a multiple of 8.

A column of marks takes each type of the set with a size, or a toggle. A cell holds the value, then the bit of a toggle as one byte.
Then `storage_compare_marks` fills the ids and the cells, and gives each row its tick: `docs/intern/storage/storage_mark_compare.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `get_mark_size` | Gives the bytes of the mark of table `t`, and counts its columns. |
| `lay_column` | Places the cells and the ticks of one column, and gives where the next column starts. |
| `lay_marks` | Places each part of the block, and copies the set. |
| `storage_mark_table` | Makes the mark of table `t` from the table and its old mark. Null when the allocation fails. |
