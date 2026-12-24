# src/storage/storage_clone_fold.c

This file folds a clone change, and runs the pass that places the copies.

## The fold

`fold_run` hands each clone change to `storage_fold_clone`, in the order of the queue.
Each new id begins as a changed entity, with the bit `CLONED`.
Its work set gets each type that its source carries, but those of `get_uncopied`: `docs/intern/storage/storage_husk.h.md`. With observers, its attached set gets them too.
A dead source gives nothing, so the copy stays empty.

A new id can be dead, and then its pair gives nothing.
In a reload, the queue of the new instance waits while the barrier of the `shutdown` of the old one applies.
That barrier also makes the new ids live, so a `destroy` of such an id in the `shutdown` kills it before its copy exists.
In a group, a change of another new instance can do the same, when its queue applies first.
The entry of a dead entity names no table, so a read of its set would be outside the array of the sets.

## The pass

`storage_place_clones` walks the runs of the queues again, in the order of the fold, and places each group: `docs/intern/storage/storage_clone.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `take_set` | Adds the types that the source carries, but those of `get_uncopied`, to the work set of the copy. |
| `storage_fold_clone` | Begins each new id of a clone change. |
| `place_run` | Places each group of one run of a queue. |
| `storage_place_clones` | Places each group of each queue, in the order of the fold. |
