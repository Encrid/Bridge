# src/storage/storage_ref_settle.c

This file brings the index of references up to date after the values of a barrier are in place.
The barrier, the delete of an unload and the conversion of a reload each call it: `docs/intern/storage/storage_refs.c.md`.

## Two passes

The first pass takes, for each entity that the barrier changed, each entry that it holds.
It keeps the entries of a holder whose fields still name the same entities: `docs/intern/storage/storage_ref_same.c.md`.
For an entity that the barrier destroyed, it also walks the entries that name it, and calls `clear_named` for each holder that lives on.
The second pass goes over each changed entity that lives and holds no entry.
Each of its fields of clear or cascade that names a live entity gets an entry.
A dead target gets 0 in a field of clear, and dooms the holder in a field of cascade.

An entity that the barrier dropped keeps its entries: its set did not change.
The first pass also sets `ref_used`, from the room that `storage_room_refs` left: `docs/intern/storage/storage_refs.c.md`.
So a fold that is given up, as a reload that falls short, changes no count.

## Functions

| Function | Result |
| --- | --- |
| `settle_target` | Takes each entry that names a destroyed entity, and clears or dooms its holder. |
| `add_type` | Adds the entries of a type of a holder, from its value. Clears or dooms what names a dead entity. |
| `settle_holder` | Calls `add_type` for each type with references that the holder carries. |
| `storage_settle_refs` | The two passes over the entities that the fold changed. |
