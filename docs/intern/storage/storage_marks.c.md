# src/storage/storage_marks.c

This file refreshes the marks of the rows, and drops them: `docs/intern/storage/storage_marks.h.md`.

## The refresh

`bridge_take_image` and `bridge_take_delta` refresh the marks before each take: `docs/intern/bridge/bridge_image.c.md`.
A refresh does nothing while `track_changes` is off. It runs at each take, also twice in one tick, since a host can write between a size query and a take.
At the first refresh, storage allocates `row_marks`, a pointer for each table.

For each table, a refresh frees the mark of a table with no rows, or that is not live.
It keeps the mark of a table when neither its rows nor one of its columns has a stamp at or after `marked`. So it walks no row of it.
The mark must have the count of rows of the table too, since a stamp wraps after 2^31 ticks.

When the table has the rows, the set and the columns of its mark, the refresh compares the table with the mark in place.
It allocates nothing then. Else it makes a new mark from the table and the old mark, and frees the old one.
Then it refreshes the marks of the section 6, `docs/intern/storage/storage_cell_marks.c.md`, and of the section 8, `docs/intern/storage/storage_space_marks.h.md`. Then `marked` takes the tick of now.

When an allocation fails, the refresh drops each mark, and gives false. The next take then makes each mark again.

## The drop

`storage_drop_row_marks` frees each mark, `row_marks`, and the marks of the sections 6 and 8.
Storage drops them when it is destroyed, and after an apply that changed the world: `docs/intern/storage/storage_delta.c.md`.
So after a rollback, each row is new to the next take.

## Functions

| Function | Result |
| --- | --- |
| `has_moved` | Tells whether table `t` changed since `marked`: its count of rows is not that of its mark, or a stamp is at or after `marked`. |
| `is_alike` | Tells whether table `t` has the rows, the set and the columns of its mark. |
| `refresh_table` | Frees, keeps, refreshes in place or makes again the mark of table `t`. False when an allocation fails. |
| `storage_drop_row_marks` | Frees each mark. |
| `storage_mark_rows` | Refreshes the marks of each table. False when an allocation fails. |
