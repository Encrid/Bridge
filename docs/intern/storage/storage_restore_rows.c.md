# src/storage/storage_restore_rows.c

This file reads the rows of the tables, the section 5 of an image: `docs/intern/storage/storage_image_rows.c.md`.

## The checks

The tables must come in id order, with rows. The pass that writes checks each against the section 4: it must be live, with the same rows and the same count of types.
Each row must hold an id below `high`: `docs/intern/storage/storage_check_sets.c.md`.
Each column must name a type of the table, in id order. A toggle column must have no bit past its rows.
At the end, each live table with rows must have come.

## Functions

| Function | Result |
| --- | --- |
| `is_column_type` | Tells if a type can be a column of a table. |
| `read_column` | Reads one column into the block of its table. |
| `is_rows_fit` | Tells if the head of a table of rows fits the world and the section 4. |
| `read_rows` | Reads one table: its ids, then its columns. |
| `storage_restore_rows` | Reads the section 5. |
