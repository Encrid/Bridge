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

Step 1 first sorts the work list: `docs/intern/block/block_sort.c.md`.

## The asked types

`hold` tells whether the apply turns the types that a module asked with `find` into slots.
A barrier does. An apply in a call does not, so a slot never appears in a call: `docs/extern/bridge_abi.h.md`, *find*.
Without a new slot, the layout of the span region stays as the last barrier laid it out.

## Functions

| Function | Result |
| --- | --- |
| `refill_all` | Tops up the ids of each module on the work list, and first holds its asked types when `hold` is set. |
| `block_apply` | Runs the steps of *The steps of an apply*. `hold` is true at a barrier and false in a call. |
