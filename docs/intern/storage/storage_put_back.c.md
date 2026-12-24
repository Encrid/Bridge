# src/storage/storage_put_back.c

This file puts the copy of the tables back after a move that is refused: `docs/intern/storage/storage_saved.h.md`.

## The order

1. `free_made` frees each table that the move made. The hash, the lists of the systems and the slots of the sparse sets then lose it.
2. `put_tables` puts back each table with its set. An empty table that the move freed comes back to the lists, and gets its name again. Each empty table that storage keeps has a name: `docs/intern/storage/storage_forget.h.md`.
3. The gaps and the fields of storage come back. With them come the lists of the free ids, the empty tables and the dirty tables.
4. `storage_put_blocks` puts back each table that could grow: `docs/intern/storage/storage_put_blocks.c.md`.
5. `storage_put_marks` puts back the stamps and the hashes of the empty tables: `docs/intern/storage/storage_save_marks.c.md`.

In the blocks, the move wrote in gaps and in those that it grew, and nowhere else. So the block of each other table is as it was.
The dirty tables are those from before the move, so the next publish gives no stamp to a table that did not change.

## Functions

| Function | Result |
| --- | --- |
| `is_same` | Gives whether a table was live before the move, with the same set. |
| `free_made` | Frees each live table that `is_same` does not know. |
| `put_tables` | Puts back the sets, `table_next` and the tables. |
| `storage_put_back` | Does the 5 steps. |
