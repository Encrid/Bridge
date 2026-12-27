# src/abi/abi_now.c

This file gives the entries of a change their form for the instance: `destroy`, `attach` and `detach`.
Each form calls the entry, and then applies the change when an exclusive system calls it.
`src/abi/abi_now_items.c` holds those of `clone`, `resize` and `send`.

## The apply of a call

`abi_apply_now` does nothing when the entry refused, and outside an exclusive system.
A shared system, an observer and a lifecycle call keep their changes for the barrier.

In an exclusive system, it applies the queue of the module at once: `docs/intern/block/block_apply.c.md`.
The system runs alone on the calling thread, so no other call reads the storage during the apply.
It notes in `applied` of the system that its rows can have moved: `docs/intern/storage/storage_written.h.md`.
It first notes the module on the work list, since the apply walks only that list.

When `validate` is on, it first checks the writes of the system against the last baseline. It finds the system in `systems` by its slot, since `running` is read-only: `docs/intern/schedule/schedule_validate.c.md`. The apply then sets a new one.

No observer runs during the apply, so the call never enters a module.
Each observer runs at the barrier that follows the level: `docs/intern/schedule/schedule_run.c.md`.
The apply can lay out the span region again. `access` of the header stays right: the rows of access come after parts whose length the budget and the statements of the module set.
When the system has a term of `BRIDGE_CHANGED`, it filters the slot again, at the tick of the level: `docs/intern/storage/storage_stamp.c.md`.
The apply can write the slot with no filter, and the filter of the start of the call misses the changes of the call.

## Functions

| Function | Result |
| --- | --- |
| `abi_apply_now` | Gives `refused` back. When it is 0 and an exclusive system runs, applies the queue and writes the views first. |
| `abi_destroy_now` | `abi_destroy`, then `abi_apply_now`. |
| `abi_attach_now` | `abi_attach`, then `abi_apply_now`. |
| `abi_detach_now` | `abi_detach`, then `abi_apply_now`. |
