# src/storage/storage_check_sets.c

This file checks the ids of the rows of a table: as they come in, and after the write.

## The checks

Each id of a row must be below `high`, and not 0, before the apply writes it.
After the write, a table of a sparse set is the one table of its slot.
That check does not read the id again, because the read refused each bad id.
Each of its rows holds a live entity with its generation, and the entity points back to that row.
So two rows cannot hold one entity.

## Functions

| Function | Result |
| --- | --- |
| `is_set_fit` | Tells if the rows of one sparse set hold live entities, once each. |
| `storage_check_sets` | Checks each table of a sparse set. |
| `storage_restore_who` | Reads the ids of the rows of a table and checks them. The pass that writes puts them in `who` and in the block of the table. |
