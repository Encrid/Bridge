# src/storage/storage_restore_tables.c

This file reads section 4 of an image, which holds the tables: `docs/intern/storage/storage_image_tables.c.md`.

## The checks

`table_high` must not pass `table_room`, and each head of a list must be below it.
A live table must hold at most its room in rows. A table that is not live holds no row, room, block or name.

A live table with no row is a kept one. Else no list holds it, and it never goes free.
A kept table is live, has a name and has no room. Each link must be below `table_high`.
A table that is not kept has no link and no count of empty ticks, so each world has only 1 image.
The pass that writes clears each used table past `table_high` of the image: `docs/intern/storage/storage_clear.h.md`.

## Functions

| Function | Result |
| --- | --- |
| `is_table_fit` | Tells if the values of one table keep the rules of the tables. |
| `read_table` | Reads one table, and its set when it is live. |
| `read_sets` | Reads what `put_sets` of the image put. |
| `storage_restore_tables` | Reads the section 4. |
