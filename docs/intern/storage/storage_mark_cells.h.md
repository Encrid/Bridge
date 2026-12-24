# src/storage/storage_mark_cells.h

This file reads the cells of a column of a table for the marks of the rows: `docs/intern/storage/storage_marks.h.md`.

A `mark_source_t` points at the values and the toggle bits of one column of a table. It also holds the bytes of each value and a toggle flag.
The layout of a cell is in `docs/intern/storage/storage_mark_table.c.md`, *The block*.

## Functions

| Function | Result |
| --- | --- |
| `mark_bit` | Gives the bit of a toggle of row `i`. |
| `mark_is_same` | Tells whether a cell equals row `i` of the source. |
| `mark_put` | Copies row `i` of the source into a cell. |
