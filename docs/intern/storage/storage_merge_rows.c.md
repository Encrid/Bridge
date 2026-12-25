# src/storage/storage_merge_rows.c

This file joins the section 5, the rows: `docs/intern/storage/storage_image_rows.c.md` tells the form in a delta.

## The tables

The delta and the output each list the live tables that are not empty, in rising order.
A whole table of the delta goes to the output as it is.
A part comes from the base, with each column of the delta in place of its column in the base: `docs/intern/storage/storage_merge_part.c.md`.
A table of the base that the delta does not list has no rows now, so it stays out.

The rows of a table must not pass `top`, the `high` of the index. Else the join refuses the delta.
An entity has a row in 1 table, and 1 more in each sparse set. So the rows of all tables can pass `top`.

Each table has its block in `[budget] columns`, and its bytes in an image are not more than its block. So all tables must fit in these columns and in their heads.
The first pass writes nothing. Thus a damaged delta gets no memory for more than that.

The length of a column follows from the size and the kind of its type, and from the rows of its table.
A column whose id names no type is a refusal. The apply of the whole image checks that each column is a type of its table.

## Functions

| Function | Result |
| --- | --- |
| `storage_merge_column` | Copies one column of a stream, with its id and its pad, to an output. |
| `copy_whole` | Copies the ids of the rows and each column of a whole table of the delta. |
| `count_bytes` | Counts the bytes of a table, and checks the sum of all tables. |
| `merge_entry` | Reads the head of one table of the delta, checks its order and its kind, and joins it. |
| `storage_merge_rows` | Joins the section 5. |
