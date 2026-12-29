# src/storage/storage_make.h

This header makes a table for a set that has none, and gives a table back when its last row left.

## A table made

`make_table` gives the table of a set: the one that `find_table` finds, or a new one.
A set that holds the type of a sparse set is the table of that set.
Storage has room for the table of each sparse set beside `[budget] tables`, so it never refuses one of those.

A found table that waits empty leaves its list at once, before a row goes in: `docs/intern/storage/storage_keep.h.md`.
`make_table` puts it in `dirty` too. If the columns then have no room for the row, `forget_all` finds it there and keeps it again.

The table of a sparse set that exists does not come through here. It leaves its list only when it has a block: `docs/intern/storage/storage_grow.h.md`.
At `[budget] tables`, `make_table` first frees the oldest empty table of an archetype, then makes the new one.
`make_table` gives 0 for a table of an archetype past `[budget] tables` when no empty table waits.

Live tables stay below `table_room`, `[budget] tables` and one for each sparse set. `take_table_id` guards it: a table id past `table_room` is refused, and `make_table` leaves the table closed.
A new table is live, with no row and no column yet. A table that is not live has the column 0 for each type.
Storage puts it in `dirty`, in the hash, and in the lists of the systems: `docs/intern/storage/storage_named.h.md` and `docs/intern/storage/storage_listed.h.md`.

## A table given back

`free_table` ends the wait of an empty table. It gives its block back to the column region, and removes it from the hash and from each list.

It makes the columns of the table 0, and their hashes while `validate` is on. It marks the table touched, and puts its id on the free list.
`close_table` makes the record no table, and keeps what a barrier keeps of it: `incoming`, `sized` and `touched`.
An id given back at this barrier is in `dirty` already, so `open_table` keeps `touched` when it takes the id again.
Then a module that declared a type of the old table, and no type of the new one, could keep an old cell.
So `open_table` sets `layout_moved` when it takes an id that is still touched, and the next publish writes each module whole.

## Functions

| Function | Result |
| --- | --- |
| `close_table` | Makes a table no table: not live, with no row, no room, no block and no sparse set. |
| `take_table_id` | Gives a table id that nobody has: one given back, or the next one never used. Gives 0 if `table_high` is past `table_room`. |
| `open_table` | Makes table `t` the live table of a set, with no row and no column. Writes its set, and puts it in the hash and in the lists. |
| `make_table` | Gives the table of a set, made if there is none. Gives 0 if there is no room for it. |
| `free_table` | Gives back a table whose last row left. |
