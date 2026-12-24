# src/module/module_worker.c

This file makes and frees the record of a worker: one more instance of a module, for one slice of its split systems.

## The record of a worker

A worker is a `module_t`. It starts as a copy of the record of the module, so it reads the same types, systems and limits.
`reset_runs` and `reset_links` then clear what each instance owns for itself.
Each worker owns its instance, its private memory, its spawn block, its queue and the marks of its queue.
Its spawn block and its queue take the room of the module and one more entry, so a room of 0 still gives memory.
`main` names the module, and `slice` is the slice that the worker runs, from 1.

A worker is never in the list of the modules, so it is not published and never runs `init`.
`reset_runs` sets its `published` apart from that of the module, so the first hand-out copies the layout into it.
It takes a share of no arena: `lender` is null, and `alloc` refuses a slice anyway.
So `reset_runs` sets the fields of the share to zero, from `arena_at` up to `queue`: the cursors, `owned` and its counts.
A worker then holds no pointer to the ranges of the share, which an apply can move.
A `static_assert` keeps these fields between `arena_at` and `queue`.

## Functions

| Function | Result |
| --- | --- |
| `reset_runs` | Clears what an instance owns: the memory, the ids and their log, the queue and its marks, and the fields of a share. |
| `reset_links` | Clears the links to other modules and the state of a call, and names the module and the slice. |
| `module_clone_worker` | A new worker for one slice, with its spawn block, queue and marks. Null if the memory is short. |
| `drop_worker` | Gives back the ids of a worker, then frees its instance, its memories and its record. |
| `module_drop_workers` | Frees each worker of a module. |
