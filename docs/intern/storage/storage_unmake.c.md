# src/storage/storage_unmake.c

This file takes back the tables that a refused move of a reload made.
The move is in `docs/intern/storage/storage_convert.h.md`, *A move*.

## The new tables

A move first finds a table for each entity that it changes, and then room in that table.
Each table that it makes holds a new type, so no table from before the move is among them.
If there is no room, the new types go with the reload, and no table can hold them after that.

A new table is live, has no row, and is not in the list of the empty tables.
No other table is so between two barriers, since `forget_all` puts each table with no row in that list.

Storage gives the ids back as they were. So the next table gets the same id as with no refused reload:

1. The ids from `high` up go, and `table_high` is `high` again.
2. The ids that came from the list of the free ids go back in their old order. `table_next` still holds that order.
3. A new table can have the id of an empty table that `make_table` freed at `[budget] tables`. Storage frees that table last.

Then no table is dirty that was not dirty before the move, so the publish gives no new stamp to a table that went.
In the third case, each table stays dirty, and the empty table does not come back: `docs/extern/bridge.h.md`, *The empty tables*.

## Functions

| Function | Result |
| --- | --- |
| `is_new` | Gives whether a table is live with no row, and does not wait in the list of the empty tables. |
| `free_first` | Frees the new tables whose ids came from the list of the free ids, from `t` on, and keeps the order of the list. |
| `clean_tables` | Takes each table that the move made dirty off the list `dirty`, down to its count from before the move. |
| `storage_unmake_tables` | Frees each new table. `high`, `first` and `dirty` are `table_high`, `table_free` and `dirty_count` from before the move. |
