# src/storage/storage_forget.h

This header ends the work of a barrier, of a move, or of a delete at an unload, on rows.
It forgets the fold, and gives back each table that nothing is left in.
It keeps an empty table only when the hash finds it. A table with no name can serve no later row, so its id goes free at once: `docs/intern/storage/storage_inside.h.md`.

## Functions

| Function | Result |
| --- | --- |
| `unsize_table` | Forgets the room found for a table at this barrier: `incoming` becomes 0, and `sized` false. |
| `forget_changed` | Forgets what the fold decided of each changed entity, and the room found for its table. `changed` is then empty. |
| `forget_sets` | Forgets the room found for the table of each sparse set. |
| `free_kept` | Frees the empty tables that waited `table_keep` barriers, from the oldest. With `all`, frees each empty table. |
| `forget_all` | Forgets the fold, and moves each live table with a name and no row to the end of the empty tables. Frees each one with no name. Then frees those that waited long enough. |
