# src/storage/storage_image_rows.c

This file writes the rows of each live table with rows, the section 5 of an image: `docs/intern/storage/storage_image.h.md`.

## The section

The section holds the count of the tables that it holds and a zero.
Each table puts its id, its `rows`, the count of its types, a zero and the ids of its rows, 8 bytes each.
Then each type of the table comes in id order, with its id and a zero.
So an apply reads the rows without the section 4, and checks them against it.

## A delta

In a delta, a table whose rows have a stamp at or after `since` comes whole, as above.
Each other table comes as a part: the 4th number is 1, and no ids of rows follow.
A part holds only its columns with a stamp at or after `since`, and its count of types counts only those.
A part with no column still comes, so the join knows each table that has rows.

## The columns

A toggle type puts its bits up to `rows`, masked: `docs/intern/storage/storage_image_world.c.md`, *The index*.
A type with a size puts its column up to `rows`, padded to 8 bytes. A tag puts nothing.
The room of a table past its rows never reaches an image.

## Functions

| Function | Result |
| --- | --- |
| `put_column` | Puts the toggle bits and the bytes of one column. |
| `count_columns` | Gives the count of the types of a table, or of those that changed for a part. |
| `put_rows` | Puts one table, whole or as a part. |
| `storage_image_rows` | Puts the section 5. |
