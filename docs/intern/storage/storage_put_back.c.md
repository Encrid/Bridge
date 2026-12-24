# src/storage/storage_put_back.c

This file puts the copy of the tables back after a move that is refused: `docs/intern/storage/storage_saved.h.md`.

## The order

1. `free_made` frees each table that the move made. The hash, the lists of the systems and the slots of the sparse sets then lose it.
2. `put_tables` puts back each table with its set. An empty table that the move freed gets its name and its place in the lists again.
3. The gaps and the fields of storage come back. With them come the lists of the free ids, the empty tables and the dirty tables.
4. `put_blocks` puts back the bytes of each table that could grow. For a sparse set, `reseat_set` then writes the cells again.

The move wrote in gaps and in the blocks that it grew, and nowhere else. So the block of each other table is as it was.
The dirty tables are those from before the move, so the next publish gives no stamp to a table that did not change.

## Functions

| Function | Result |
| --- | --- |
| `is_same` | Gives whether a table was live before the move, with the same set. |
| `free_made` | Frees each live table that `is_same` does not know. |
| `put_tables` | Puts back the sets, `table_next` and the tables. |
| `put_blocks` | Puts back the columns and the block of each table that could grow. |
| `storage_put_back` | Does the 4 steps. |
