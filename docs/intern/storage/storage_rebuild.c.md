# src/storage/storage_rebuild.c

This file builds what storage derives from the state, after an apply: `docs/intern/storage/storage_restore.c.md`.

## What it builds

An image holds no value that the world can build from the state.
For each live table, it builds the hash of the sets, the slot of a sparse set, the columns and the length of the block.
Then it seats each row of a sparse set in the cells of its type.
Then it builds the shown index, the lists of the terms and the directory: `docs/intern/storage/storage_rebuild_more.c.md`.
The read of the tables cleared each table and its columns, so no mark of the old state stays.

No table is dirty before it, and no entity is doomed: each barrier leaves none. The test build claims it.

The bytes of the hash have the size of an address: 2^30 places are 2^32 bytes.
No claim reaches that size. It needs more than 5,000,000 tables with a `table_hash_fill` of 1, and the build then writes all the 4 GiB of the hash.
So it also needs that memory: a block with only addresses, as in `tests/rules/rules_kept_vast.c`, does not do.

## Functions

| Function | Result |
| --- | --- |
| `rebuild_table` | Builds the slot, the name, the columns and the block length of one table. |
| `seat_rows` | Seats each row of a sparse set. |
| `rebuild_tables` | Clears the hash and the cells of the sets, then builds each table. |
| `storage_rebuild` | Builds all that storage derives from the state. |
