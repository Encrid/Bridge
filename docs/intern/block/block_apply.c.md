# src/block/block_apply.c

This file runs an apply: the first five steps of a barrier, which change storage and write the views.
A barrier runs it first: `docs/intern/block/block_barrier.c.md`, *The steps of a barrier*.
An exclusive system runs it alone at each change: `docs/intern/abi/abi_now.c.md`.

## The steps of an apply

1. Storage ends the hold on each id that a module with work handed out: `docs/intern/storage/storage_held.c.md`.
2. Storage applies the queued changes of each module with work: `src/storage/storage_apply.c`.
3. Each module with work gets its ids topped up: `docs/intern/block/block_module.c.md`, *The ids set aside*. At a barrier, it also holds its asked types first.
4. The spans are published again: `docs/intern/block/block_publish.c.md`.
5. Storage ends the publish, and the layout counts as not moved. When `validate` is on, the columns become the baseline of the next check: `docs/intern/storage/storage_validate.c.md`.


## The asked types

`hold` tells whether the apply turns the types that a module asked with `find` into slots.
A barrier does. An apply in a call does not, so a slot never appears in a call: `docs/extern/bridge_abi.h.md`, *find*.
Without a new slot, the layout of the span region stays as the last barrier laid it out.

## The first apply after an image

An image tells which modules have work, and it can come from outside. A wrong flag would leave changes and ids in a module that no barrier visits.
An image can also come from a world whose module states fewer `spawns`. Then a module without work holds fewer ids than its config states.
So the first apply after an image looks at each module and each worker. It notes each one that has one of these:

- changes in its queue;
- used ids, too few ids, or a refill that came up short;
- `renewed`, so storage writes a lead or a list of its ids at each barrier: `docs/intern/storage/storage_spans.c.md`, *The smallest set*;
- `changed_now`, so it changed an entity and no account settled it.

It also notes the module of a worker that has changes in its queue or `changed_now`. The counts of these changes go to the module only if the module is on the list.
A worker that is only short of ids stays on the list alone. With its module, the next barrier would do work that the world of the image does not do.

In the image of a world whose modules state the same configs, each of these has work already. That is also so for the module of a worker with such changes. So this adds no visit there, and both worlds go on with the same bytes.
The flag of the image itself stays until then, because the checksum of the world must equal that of the image.

## Functions

| Function | Result |
| --- | --- |
| `refill_all` | Tops up the ids of each module on the work list, and first holds its asked types when `hold` is set. |
| `note_due` | Notes a module or a worker that has work, whatever the image told of it. |
| `block_note_told` | Does nothing if `work_told` is false. Else it runs `note_due` for each module and each worker, notes the module of each worker with changes, and clears `work_told`. |
| `block_hand_out` | Ends the hold on the ids that each module of the work list handed out. It also ends the hold on those that it took from its `lender`, from `lent` on. The first call after an image notes the modules that have work before. |
| `block_apply` | Runs the steps of *The steps of an apply*. `hold` is true at a barrier and false in a call. |
