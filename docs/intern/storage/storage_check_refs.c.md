# src/storage/storage_check_refs.c

This file checks the lists of the references, for `docs/intern/storage/storage_check_world.c.md`.

## The checks

Each list of a holder holds only entries in use with that holder. Each list of a target holds only entries in use with that target, and the target is alive.
The `t_prev` of each entry of a target list names the entry before it, and the head names the last entry.
The free list holds only free entries. No walk goes past `ref_high` steps, so a loop ends the walk.

The free entries and the entries of the holder lists count `ref_high` minus 1.
The target lists hold as many entries as the holder lists.

The entries of a living holder are those that its fields want: `docs/intern/storage/storage_check_names.c.md`. A dead one has none.
The sum of the fields of clear and cascade over all entities is `ref_used`. So `ref_used` bounds the entries, and `storage_room_refs` never lets the pool pass its budget.

## Functions

| Function | Result |
| --- | --- |
| `walk_holder` | Walks the list of one holder, and adds its count. |
| `walk_target` | Walks the list of one target, and adds its count. |
| `walk_free` | Walks the free list, and adds its count. |
| `walk_entity` | Walks both lists of one entity, compares its entries with its fields, and adds its count of fields. |
| `storage_check_refs` | Runs the checks of the references. |
