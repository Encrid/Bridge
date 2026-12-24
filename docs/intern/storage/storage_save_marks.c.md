# src/storage/storage_save_marks.c

This file copies the marks of the empty tables, and puts them back after a refused move: `docs/intern/storage/storage_saved.h.md`.

The marks of a table are its rows of `stamps` and of `col_hash`. A move can free an empty table when `[budget] tables` is full, and `forget_marks` then clears them.
A system stamps each table of its list, also an empty one, so these stamps are not always 0.
A table with rows is never freed by a move, and a move writes no mark. So the copy has the empty tables alone.

## Functions

| Function | Result |
| --- | --- |
| `is_empty` | Gives whether a table was live with no row before the move. |
| `copy_row` | Copies one row of marks into the copy, or out of it with `back`. Gives the place of the next one. |
| `copy_marks` | Copies the marks of each empty table, in one of the two directions. |
| `storage_save_marks` | Takes the memory and copies the marks into it. False when there is no memory. |
| `storage_put_marks` | Copies the marks back. |
