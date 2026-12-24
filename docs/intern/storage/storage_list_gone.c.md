# src/storage/storage_list_gone.c

This file finds the blocks that the next barrier frees: those of each value that goes.

## The pass

It runs after the clones are placed and before the rows move, so each old value still lies where it was.
For each changed entity, the types it carried before and does not carry after lose their values.
A destroy loses each type. A dropped entry keeps its old values, so the pass skips it.

A copy is already in its new row at that time, so the pass skips it too.
`place_pair` calls `storage_doom_seated` for it before it gets its row: `docs/intern/storage/storage_clone.c.md`.
The cascade of a destroy runs the pass again for the entities that it adds.

## A type that goes

An unload takes a type from each entity with no fold: `docs/intern/storage/storage_drop.c.md`.
When another module still finds the type, it stays, and so does the room for its cells.
`storage_doom_type` marks each block that the type owns, and makes each cell of it zero. A block that is marked stays marked.

## Functions

| Function | Result |
| --- | --- |
| `storage_doom_gone` | Marks the blocks of each type of `before` that `after` lacks, or of each type when `after` is null. |
| `storage_doom_seated` | Runs `storage_doom_gone` for 1 changed entity, which is still in its old row. |
| `storage_doom_changed` | Runs `storage_doom_seated` for each changed entity of the barrier, but the dropped ones and the copies. |
| `storage_doom_type` | Marks each block of a type that no entity has now, and makes its cells zero. |
