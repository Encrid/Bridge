# src/storage/storage_save.c

This file takes the copy of the tables that `docs/intern/storage/storage_saved.h.md` states.

`storage_save_tables` runs after the fold and before the first table changes.
`storage_save_blocks` runs after each entity has its table, and before a table grows.
At that time, a table that can grow has a count in `incoming`, and a table from before the move has a block.

## Functions

| Function | Result |
| --- | --- |
| `storage_save_tables` | Copies the fields of storage, the gaps, the sets, the tables and `table_next` into one allocation. |
| `may_grow` | Gives whether rows are to come to a table that has a block. |
| `copy_block` | Writes one `saved_block_t` with all that follows it at `at`. Gives the place after it. |
| `storage_save_blocks` | Copies each table that `may_grow` names into one allocation. |
| `storage_forget_saved` | Frees the copy, with its marks. |
