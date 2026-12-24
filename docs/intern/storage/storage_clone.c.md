# src/storage/storage_clone.c

This file places the copies of one clone change, and copies their values.
It runs before `place_all`, so each source is still in its row: `docs/intern/storage/storage_apply.c.md`.

## A copy

`storage_fold_clone` gave each new id the set of its source, without the types of `husk_types`, and the bit `CLONED`: `docs/intern/storage/storage_clone_fold.c.md`.
The new id is placed in its table. Then, for each type of its work set that the source carries, the value is copied.
A toggle copies its bit, and the column is stamped for `track_changes`.
Each reference field of the value, of clear, cascade or keep, is remapped by `map_id`. `ref_at` lists the fields that keep after the others.

A new id can have components before its copy comes: in a reload, the `shutdown` of the old instance can attach to it.
So `storage_doom_seated` first marks the block of each list that the new id loses. `copy_word` marks the block of each list that the copy replaces.

Each list of the copy takes a new block and copies the items: `docs/intern/storage/storage_list_put.c.md`. Each that finds no block is counted for the module.
No copy is made when the new id was destroyed in the phase, or when its source is a copy of the same barrier.
A dropped copy is not placed, and each module that asked it counts it in `left`, as `write_value` does.
An attach over the copy is written later by `write_all`, so it wins.

## Functions

| Function | Result |
| --- | --- |
| `copy_value` | Copies the value of one type, and its toggle bit, and stamps the column. |
| `remap_value` | Points each reference field of a copied value at the copy of its source. |
| `copy_word` | Copies each type of one word of the work set that the source carries, and the blocks of its lists. |
| `place_pair` | Places the copy of one pair, and copies its values. A source that is not alive gives none: its index can be past the end of `folded`. |
| `storage_place_group` | Each pair of a group whose new id is alive, in order. The fold gave the others no place: `docs/intern/storage/storage_clone_fold.c.md`. |
