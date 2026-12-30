# src/storage/storage_refold.c

This file does the first half of a move.
It folds the moves: it finds what each entity will carry.
The move is in `docs/intern/storage/storage_moving.h.md`, *A move*.

## The fold of a move

For each move, storage visits each entity that carries the old type.
The entity loses the old type, and gets the new type in its place.
A singleton is on index 0, which is no entity, so the new type goes there, with the value of the one carrier.
So for each move to a singleton that has a carrier, storage folds index 0 first.
Then the singleton has its place before its value comes.

The count of the references does not depend on this order: `docs/intern/storage/storage_refs.c.md`, *Room*.

`docs/intern/storage/storage_refold_room.c.md` finds the room for the fold.

## Functions

| Function | Result |
| --- | --- |
| `fold_in` | Counts the entity at `index` among those that the move changes, and starts its fold from what it carries. Does nothing the second time. |
| `retype` | Folds one entity that carries a moved type: it loses the old type, and it or index 0 gets the new one. |
| `fold_singles` | Folds index 0 first, for each move to a singleton that has a carrier. |
| `storage_fold_carriers` | Folds the moves for each entity that carries a moved type. |
