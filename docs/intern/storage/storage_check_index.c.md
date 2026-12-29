# src/storage/storage_check_index.c

This file checks the entity index, for `docs/intern/storage/storage_check_world.c.md`.

## The checks

The entry 0 is zero, not spare and no husk: no entity has it, and the singletons are on it. A dead entry is not a husk, and is spare only when it is in a range.

Each other entry has a generation from 1 to 4294967294, also a dead one, because the next spawn hands out the id with that generation. Bridge gives an entry the generation 1 when it is first used.

A held entry is not a husk. A live entry is held, empty, or at a row of a live table whose id points back to it.
That table must not be a sparse set, because the index never points into one.
So each entry in a table names a row of a table that the count of the rows holds.

Each free index of an id range is at its `low` or after it, or no spawn would find it: `docs/intern/storage/storage_free_count.c.md`.

The free entries form one list from `free_head`, with no loop, and the list holds each free entry.
The count of the entries in tables equals the count of the rows of the tables that are not sparse sets.

## Functions

| Function | Result |
| --- | --- |
| `is_entry_fit` | Tells if one entry keeps the rules of the index. |
| `count_free` | Gives the count of the free entries, and adds the count of the seated entries. |
| `is_free_fit` | Tells if the free list holds each free entry once. |
| `count_rows` | Gives the count of the rows of the tables that are not sparse sets. |
| `storage_check_index` | Runs the checks of the index. |
