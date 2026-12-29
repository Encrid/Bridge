# src/storage/storage_ref_settle.c

This file brings the index of references up to date after the values of a barrier are in place.
The barrier, the delete of an unload and the conversion of a reload each call it: `docs/intern/storage/storage_refs.c.md`.

## The passes

1. `storage_forget_held` takes the entries of each changed entity: `docs/intern/storage/storage_ref_close.c.md`. It keeps those of a holder whose fields still name the same entities: `docs/intern/storage/storage_ref_same.c.md`.
2. `storage_settle_holder` takes each changed entity that lives and holds no entry. Each field of clear or cascade that names a live entity gets an entry. A dead target dooms the holder in a field of cascade. In a field of clear, it sets `unclear` and stays for now.
3. `storage_close_doom` dooms each holder that the cascades reach. With `left`, it takes the holders that stayed at an earlier barrier too: `docs/intern/storage/storage_ref_again.c.md`.
4. With `unclear`, `storage_clear_changed` takes the dead names off the changed holders that stay: `docs/intern/storage/storage_ref_left.c.md`.
5. Each entry that names a destroyed entity goes. `clear_named` clears the fields of its holder, unless the holder is doomed.

Each holder that `storage_settle_target` finds lives, as this file proves: `docs/intern/storage/storage_ref_close.c.md`, *A dead holder*.
An entity that the barrier dropped keeps its entries: its set did not change.
The passes start with `ref_used`, from the room that `storage_room_refs` left: `docs/intern/storage/storage_refs.c.md`.
So a fold that is given up, as a reload that falls short, changes no count.

## Functions

| Function | Result |
| --- | --- |
| `storage_settle_target` | Takes each entry that names a destroyed entity, and clears the fields of its holder, if that is not doomed. |
| `add_type` | Adds the entries of a type of a holder, from its value. Dooms the holder, or sets `unclear`, for what names a dead entity. |
| `storage_settle_holder` | Calls `add_type` for each type with references that the holder carries. |
| `storage_settle_refs` | The passes over the entities that the fold changed. `left` is true only for the settle of the barrier itself. |
