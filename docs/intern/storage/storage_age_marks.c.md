# src/storage/storage_age_marks.c

This file moves up the ticks of the marks that a delta reads: `docs/intern/storage/storage_marks.c.md`.

A mark holds a tick for each row, each cell, each block of the heap and each part of a share. It also holds when it began, and the last change of a column.
The marks keep the bytes that they compare, so an old tick is the only thing that changes here. To drop the marks would make the next delta hold each row.

`marked` is the tick of the last take. When it is as old as the oldest stamp, each column counts as stamped.
The take then compares more bytes, and finds the same rows.

## Functions

| Function | Result |
| --- | --- |
| `age_rows` | Moves up the ticks of the marks of one table. |
| `age_cells` | Moves up the ticks of the marks of one slot of the cells. |
| `age_space` | Moves up the ticks of the marks of the heap and of the shares. |
| `storage_age_marks` | Moves up `marked`, `typed` and each tick of the marks that exist. |
