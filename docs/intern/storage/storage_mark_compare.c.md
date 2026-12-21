# src/storage/storage_mark_compare.c

This file gives each row of a new mark its tick, from the old mark: `docs/intern/storage/storage_marks.h.md`.

## The ticks

The new tick is the tick of now less 1: `docs/decisions/row_deltas.md`, *7. Tailor*, tells why.

The old mark counts only when it has the same set, and the same columns with the same sizes. Else each row takes the new tick, and `born` takes it too.
A row keeps its old tick when the old mark holds the row, with the same id or the same cell. Else it takes the new tick.
So a row past the rows of the old mark always takes the new tick.

`stamped` tells whether the column has a stamp at or after `marked`. With none, no term allowed a write to it since the last refresh.
Then a cell with the same id as the copy keeps its copy and its tick, also when its bytes differ.
A cell whose id changed is compared in each column all the same.
`last` takes the new tick when one row took it, and else keeps the old `last`.

## Functions

| Function | Result |
| --- | --- |
| `is_same_shape` | Tells whether the old mark has the set and the columns of the new one. |
| `mark_who` | Gives the tick of each id of a row. True when one row took the new tick. |
| `mark_column` | Gives the tick of each cell of a column, and keeps the copy of a cell that no allowed write changed. True when one row took the new tick. |
| `storage_compare_marks` | Gives `born`, `last` and each tick of the new mark of table `t`. |
