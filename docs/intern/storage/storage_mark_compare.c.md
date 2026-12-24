# src/storage/storage_mark_compare.c

This file fills a mark from its table, and gives each row its tick, from the old mark: `docs/intern/storage/storage_marks.h.md`.
The new mark is the old mark itself when the table kept its rows and its types: `docs/intern/storage/storage_marks.c.md`.

## The ticks

The new tick is the tick of now less 1.
Each level, barrier and toggle moves the tick after its writes. So no change before the take is later than that tick.
So a delta since an earlier take holds the row, and a delta since this take does not.

The old mark counts only when it has the same set, and the same columns with the same sizes. Else each row takes the new tick, and `born` takes it too.
A row keeps its old tick when the old mark holds the row, with the same id or the same cell. Else it takes the new tick.
So a row past the rows of the old mark always takes the new tick.
In place, the ids are compared only when the rows of the table have a stamp at or after `marked`.

`stamped` tells whether the column has a stamp at or after `marked`. With none, no term allowed a write to it since the last refresh.
Then the compare reads no cell of the column. Each cell keeps its copy and its tick, except at a row whose id took the new tick.
Such a row takes the cell of the table, and the new tick. In place, a column with no stamp and no such row is not walked.

`last` takes the new tick when one row took it, and else keeps the old `last`.
With no old mark, each row takes the new tick, and a marked table has 1 row or more.

## Functions

| Function | Result |
| --- | --- |
| `is_same_shape` | Tells whether the old mark has the set and the columns of the new one. |
| `mark_who` | Gives the tick of each id of a row, and copies the ids. True when one row took the new tick. |
| `get_source` | Gives the source of a column of table `t`. |
| `mark_column` | Gives the cell and the tick of each row of a column, and its `last`. |
| `storage_compare_marks` | Gives `born`, `last` and each tick of the new mark of table `t`. |
