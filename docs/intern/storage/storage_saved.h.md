# src/storage/storage_saved.h

This header states the copy of the tables that a move of a reload takes before it finds its room.
With it, a move that is refused leaves the world as it was: `docs/intern/storage/storage_refold.c.md`, *The room of a move*.

## The copy

`storage_saved_t` has the fields of `storage_t`, the region of the columns with its gaps, and each table with its set and its `table_next`.
It also has the block and the columns of each table that the move can grow, in `blocks`.
There, each one is a `saved_block_t`, then its row of `columns`, then the bytes of its block, then the ids of its rows.
`marks` has the stamps and the hashes of each empty table, because a table that is freed loses them.

The copy takes memory for the time of the move alone. A reload is rare, so the copy costs no frame.
An undo of each step in turn was the other way. It needs the reverse of each step of a barrier, and one step frees the block that the next one takes.

## Functions

| Function | File | Result |
| --- | --- | --- |
| `storage_save_tables` | `src/storage/storage_save.c` | Copies the state of the tables. False when there is no memory. |
| `storage_save_blocks` | `src/storage/storage_save.c` | Copies the block of each table that the move can grow. False when there is no memory. |
| `storage_save_marks` | `src/storage/storage_save_marks.c` | Copies the marks of each empty table. False when there is no memory. |
| `storage_put_blocks` | `src/storage/storage_put_blocks.c` | Puts back the blocks and the ids of the rows. |
| `storage_put_marks` | `src/storage/storage_save_marks.c` | Puts back the marks. |
| `storage_put_back` | `src/storage/storage_put_back.c` | Puts the copy back. |
| `storage_forget_saved` | `src/storage/storage_save.c` | Frees the copy. |
