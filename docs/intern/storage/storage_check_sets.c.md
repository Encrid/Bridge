# src/storage/storage_check_sets.c

This file checks the ids of the rows of a table, as they come in and after the write. It checks the holders of the direct-indexed cells too.

## The checks

Each id of a row must be below `high`, and not 0, before the apply writes it.
After the write, a table of a sparse set is the one table of its slot.
That check does not read the id again, because the read refused each bad id.
Each of its rows holds a live entity with its generation, and the entity points back to that row.
So two rows cannot hold one entity.

The bits of a direct-indexed type name only live entities. Else an unload of the type can delete a dead entity, and its id goes free 2 times.
An id that a module holds for a later spawn is not live.

## Functions

| Function | Result |
| --- | --- |
| `is_live` | Tells if an entry is an entity that no module holds for a spawn. |
| `is_given_fit` | Tells if each bit of a direct-indexed type names a live entity. |
| `is_set_fit` | Tells if the rows of one sparse set hold live entities, once each. |
| `storage_check_sets` | Runs the 2 checks after the write, for each such table and each such type. |
| `storage_restore_who` | Reads the ids of the rows of a table and checks them. The pass that writes puts them in `who` and in the block of the table. |
