# src/storage/storage_convert.c

This file does the second half of a move.
It places each entity once, takes its values before it leaves where they were, and writes them where it is now.
The move is in `docs/intern/storage/storage_convert.h.md`, *A move*.

## The values

`storage_convert` allocates `was`, with room for one value of each moved type, one after the other.
If there is no memory for it, it gives `STORAGE_NO_MEMORY`, and changes nothing.
It then folds the move with `storage_fold_moves`.
If that finds no room, it gives `STORAGE_NO_ROOM`, and nothing changed.

Otherwise, for each changed entity, in the order of the fold:

1. `take_values` copies into `was` the value of each moved type that the entity has. For a toggle, it notes if the row is off.
2. `place_one` places the entity.
3. `write_values` writes each value it had as its new type, where the entity now has that type. It carries the cells of its lists: `docs/intern/storage/storage_convert_lists.c.md`. It marks the value and its items as changed at this tick, as a write of a barrier does. It turns a toggle off again if its row was off.

A later reload can give a type the id and the table that it had before the last take. Without the mark, the next delta would then leave out a value that changed in between.

A new value is zero, except for the runs of the move, which `write_runs` copies.

Last, each block of the heap that an old type owned passes to its new type, with `storage_carry_blocks`: `docs/intern/storage/storage_convert_lists.c.md`.
The value of a singleton is on index 0.
At the end, storage settles the index of references, and forgets the fold with `forget_all`: `docs/intern/storage/storage_forget.h.md`.
Then it destroys the holders that a cascade doomed: `docs/intern/storage/storage_refs.c.md`, *The doom*.
The release or the delete of each old type then frees each empty table: `docs/intern/module/module_types.c.md` and `docs/intern/module/module_replaced.c.md`.

## The room of a conversion

`storage_convert` takes one block before it folds anything: a place for each move in `had`, and then the bytes of each old value in `was`.
`storage_fold_moves` takes the other memory, for the copy of the tables: `docs/intern/storage/storage_saved.h.md`.
So a conversion that has no memory changes nothing, and any number of moves fits.

## Functions

| Function | Result |
| --- | --- |
| `take_values` | Copies the value of each moved type that the entity at `index` has, one after the other. Writes into `had` `HAD_ON`, `HAD_OFF` for a toggle whose row is off, or 0 for a type it does not have. |
| `write_runs` | Writes the value of one moved type as its new type, at the index `owner`, and marks it as changed. It copies the runs of bytes of the old value `was`. |
| `write_values` | Writes each value that the placed entity had of a moved type, as the type it became. |
| `convert_all` | Places each changed entity once, with its values carried across. Then gives the blocks of each old type to its new type, settles the references and forgets the fold. |
| `storage_convert` | Writes the rows of components again as other types, all of them or none. Gives an `enum storage_moved`. |
