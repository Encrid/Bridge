# src/storage/storage_restore_set.c

This file reads the set of a live table and its stamps, for `docs/intern/storage/storage_restore_tables.c.md`.

## The checks

Each bit of the set must name a type that a table holds: a table type, a toggle or a sparse set.
A set with the type of a sparse set holds only that type. Else its rows would name entities that do not have the other types.
`type_room` is a whole count of words, so no bit of a set can be past it.
The block must start inside `[budget] columns`, on a column, and the layout of the set for its room must end inside it.
The stamps follow the set, one for each of its types, when the world tracks changes.

## Functions

| Function | Result |
| --- | --- |
| `is_set_fit` | Tells if each bit of a set names a type of a table. |
| `is_block_fit` | Tells if the block of a table holds its layout inside the columns. |
| `read_stamps` | Reads the stamp of each type of the set. |
| `storage_restore_set` | Reads the set and the stamps of one table. |
