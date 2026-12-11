# src/storage/storage_ref_mend.c

This file mends the index of references after a step that changes entities outside a fold.

## When

An unload strips or sweeps a type with no fold: `docs/intern/storage/storage_drop.c.md`.
A release of ids that a module never handed out destroys them with no fold: `docs/intern/storage/storage_ids.c.md`.
After both, an entry can name a holder that no longer carries its type, or a target that is gone.

## The walk

`storage_mend_refs` walks each entry of the pool. It frees an entry whose holder is gone or lost the type.
For an entry whose target is gone, it calls `clear_named`, then destroys the doomed holders.
At last it counts again the fields that the entities carry, so `ref_used` is right.
An unload and a release are rare, so the walk of the whole pool and index costs nothing at a barrier.

## Functions

| Function | Result |
| --- | --- |
| `is_carried` | True when the holder of an entry lives and carries its type. |
| `count_all` | Sets `ref_used` from the sets of each live entity. |
| `storage_mend_refs` | Frees the stale entries, clears or dooms what names a gone entity, and counts again. |
