# src/storage/storage_put_blocks.c

This file puts back the blocks that a refused move changed: `docs/intern/storage/storage_put_back.c.md`.

The ids of the rows are not in the block. They are in `who`, at a place that follows the place of the block.
A table that grew into a gap wrote its ids over those of the table that left the gap. So the ids come back too.
For a sparse set, `reseat_set` reads the ids and writes the cells, so it runs after them.

An empty table has no block and no columns. A move can give it both, so each table with no block gets a row of zeros in `columns`.

## Functions

| Function | Result |
| --- | --- |
| `take` | Copies the next bytes of the copy to a place. Gives the place after them. |
| `put_block` | Puts back the columns, the block and the row ids of one table. Gives the place of the next one. |
| `storage_put_blocks` | Clears the columns of each table with no block. Then puts back each saved block. |
