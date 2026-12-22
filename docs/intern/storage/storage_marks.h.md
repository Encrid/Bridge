# src/storage/storage_marks.h

This file states the marks of the rows: `docs/decisions/row_deltas.md`. A delta reads them to find its rows.

## The marks

`row_marks` of storage holds a `row_mark_t` for each table with rows, by table id, or null.
Storage makes them at the first take, and only with `track_changes`: `docs/intern/storage/storage_marks.c.md`.
A mark is one block of memory. Its fields point into the same block.
A `mark_pass_t` holds one compare: the new mark, the old one, the new tick, whether the column has a new stamp, and its source.
The source is a `mark_source_t`: `docs/intern/storage/storage_mark_cells.h.md`.

| Field of `row_mark_t` | Content |
| --- | --- |
| `rows` | The rows of the table at the last refresh. |
| `count` | The count of its columns with bytes: a type with a size, or a toggle. A tag has no column of marks. |
| `born` | The tick before the refresh that first held the table with these types. |
| `last` | The last tick that a row of `ticks` took. |
| `set` | A copy of the set of the table, `words` words. |
| `who` | A copy of the ids of its rows. |
| `ticks` | For each row, the tick before the refresh at which its id last differed from the copy. |
| `columns` | A `row_mark_column_t` for each column with bytes, in id order. |

| Field of `row_mark_column_t` | Content |
| --- | --- |
| `id` | The storage id of the type. |
| `size`, `toggle` | The size of a value, and whether the type is a toggle. |
| `last` | The last tick that a row of `ticks` took. |
| `cells` | A copy of each row: `docs/intern/storage/storage_mark_table.c.md`, *The block*. |
| `ticks` | For each row, the tick before the refresh at which its cell last differed from the copy. |

## A run

A run is a sequence of rows whose tick is at or after `since`, with no other row between them.
`get_run` reads `at[0]` as the first row to look at, and gives the run from `at[0]` up to `at[1]`, not included.

## Functions

| Function | Result |
| --- | --- |
| `mark_align` | Gives `n`, up to the next multiple of 8. |
| `mark_width` | Gives the bytes of one cell of a column of marks. |
| `mark_is_kept` | Tells whether a type has a column of marks. |
| `get_run` | Finds the next run from `at[0]`. False when no row is left. |
| `count_runs` | Gives the count of the runs of a list of ticks. |

It also declares `storage_mark_table`, `docs/intern/storage/storage_mark_table.c.md`, and `storage_compare_marks`, `docs/intern/storage/storage_mark_compare.c.md`.
