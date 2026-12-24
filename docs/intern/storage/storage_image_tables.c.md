# src/storage/storage_image_tables.c

This file writes the tables, the section 4 of an image: `docs/intern/storage/storage_image.h.md`.

## The section

With `track_changes` and a sparse set, it starts with a mark, `IMAGE_SETS` less the count of the sets. A stamp for each set follows, by the id of its type: `docs/intern/storage/storage_row_stamp.h.md`.
An older build put no such stamp. Its section starts with `table_high`, which is never so large as the mark. So the read refuses that image, and never takes a stamp from other bytes.

Then it holds `table_high`, `table_free`, `keep_head` and `keep_tail`. Then come the tables 1 to `table_high`, each in 8 numbers.

| Number | Content |
| --- | --- |
| Flags | Bit 0 `live`, bit 1 `named`, bit 2 `kept`. |
| `rows`, `room`, `block` | The rows, the room and the place of the block of a live table. 0 for another table. |
| `emptied`, `keep_prev`, `keep_next` | The place of a kept table in the list of empty tables. 0 for another table. |
| Next | The next free table of a table that is not live. |

With `track_changes`, the stamp of the rows follows. A live table then holds its set, and the stamp of each of its types in id order.
An apply derives the columns, the hash of the sets and the index of each set from the sets.

## Functions

| Function | Result |
| --- | --- |
| `get_flags` | The flags of a table. |
| `put_stamps` | Puts the stamp of each type of a table. |
| `put_sets` | Puts the mark and the stamp of each sparse set. |
| `put_table` | Puts one table. |
| `storage_image_tables` | Puts the section 4. |
