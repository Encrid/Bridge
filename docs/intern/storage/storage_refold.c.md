# src/storage/storage_refold.c

This file does the first half of a move.
It folds the moves, and finds where each changed entity goes, with room for it.
The move is in `docs/intern/storage/storage_convert.h.md`, *A move*.

## The fold of a move

For each move, storage visits each entity that carries the old type.
The entity loses the old type, and gets the new type in its place.
A singleton is on index 0, which is no entity, so the new type goes there, with the value of the one carrier.
So for each move to a singleton that has a carrier, storage folds index 0 first.
Then the singleton has its place before its value comes.

Only the count of the references takes index 0 last. The carrier gives its references back first, so a move never needs more of them than it keeps.

## The room of a move

After the fold, `find_room` finds a table and room for each changed entity, with the steps of a barrier.
A refused move changes nothing, but these steps make tables, free empty ones, and grow tables that have rows.
So `find_room` first saves the state of the tables, with the marks of the empty ones. It then saves the block of each table that can grow: `docs/intern/storage/storage_saved.h.md`.

If an entity gets the flag `DROPPED`, or if the copy finds no memory, `storage_put_back` puts the saved state back.
Then storage forgets the fold alone, with `forget_changed` and `forget_sets`: `forget_all` would give each empty table a new age.
The move then changes nothing.
`docs/intern/storage/storage_inside.h.md`, *enum folded*, tells what `DROPPED` is.

## Functions

| Function | Result |
| --- | --- |
| `fold_in` | Counts the entity at `index` among those that the move changes, and starts its fold from what it carries. Does nothing the second time. |
| `retype` | Folds one entity that carries a moved type: it loses the old type, and it or index 0 gets the new one. |
| `fold_singles` | Folds index 0 first, for each move to a singleton that has a carrier. |
| `find_room` | Saves the tables, and finds a table and room for each changed entity. Gives `STORAGE_NO_ROOM` or `STORAGE_NO_MEMORY` if it cannot. |
| `storage_fold_moves` | Folds the moves, and finds a table and room for each entity, with nothing moved. If it cannot, it puts the tables back, forgets the fold and gives the reason. |
