# src/storage/storage_list_gone.c

This file finds the blocks that a barrier frees: those of each value that goes.

## The pass

It runs after the clones are placed and before the rows move, so each old value still lies where it was.
For each changed entity, the types it carried before and does not carry after lose their values.
A destroy loses each type. A dropped or cloned entry has no old value, so the pass skips it.
The cascade of a destroy runs the pass again for the entities that it adds.

## Functions

| Function | Result |
| --- | --- |
| `storage_doom_gone` | Marks the blocks of each type of `before` that `after` lacks, or of each type when `after` is null. |
| `storage_doom_changed` | Runs `storage_doom_gone` for each changed entity of the barrier. |
