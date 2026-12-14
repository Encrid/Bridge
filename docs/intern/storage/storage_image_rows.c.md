# src/storage/storage_image_rows.c

This file writes the rows of each live table with rows, the section 5 of an image: `docs/intern/storage/storage_image.h.md`.

## A table

The ids of the rows come first, 8 bytes each. Then each type of the table with bytes or toggle bits comes, in id order.
A toggle type puts its bits up to `rows`, masked: `docs/intern/storage/storage_image_world.c.md`, *The index*.
A type with a size puts its column up to `rows`, padded to 8 bytes. A tag puts nothing.
The room of a table past its rows never reaches an image.

## Functions

| Function | Result |
| --- | --- |
| `put_column` | Puts the toggle bits and the bytes of one column. |
| `put_rows` | Puts the ids and the columns of one table. |
| `storage_image_rows` | Puts the section 5. |
