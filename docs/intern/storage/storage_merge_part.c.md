# src/storage/storage_merge_part.c

This file joins a part of a table: the rows of a table that changed since the base: `docs/intern/storage/storage_image_part.c.md`.

## A part

The join passes each table of the base before the table of the part. Those tables have no rows now.
Then the base must hold the table of the part. Its rows can differ: the delta states the rows of now.
They must not pass the entities of the world, `[budget] entities`. Else the join refuses: `a part of the delta holds more rows than the world holds entities`.

The output takes the count of the types from the base.
The ids of the rows join the runs of the ids of the delta with the ids of the base: `docs/intern/storage/storage_merge_runs.c.md`.

Then each column of the base comes in order. When the next column of the delta has its type, its runs join the column of the base.
Else the column of the base comes with no run, cut or grown to the rows of now. Each column of the delta must find its type this way, in the same order.
So a part never adds a column, and never drops one.

## Functions

| Function | Result |
| --- | --- |
| `skip_entry` | Passes one table of the base. |
| `is_base_fit` | Checks that the next table of the base is the table of the part, and the rows of the part. |
| `take_runs` | Reads the id and the count of runs of the next column of the delta, when it has type `id`. Else gives 0. |
| `merge_columns` | Joins each column of the base with the runs of the delta of that type. |
| `storage_merge_part` | Joins a part of table `t` with `n` columns. |
