# src/module/module_workers.c

This file starts the workers of a module after `init` or `reload`.

## The start

A module whose `split` is above 1, and that has a split system, gets `split` minus 1 workers.
`docs/intern/module/module_slices.c.md` tells what each split system gets, and the room that is made first.
Each worker gets its private memory and its instance as the module does, and its header says its slice.

`instance_copy` then makes the own state of the worker equal to that of the instance after `init`.
If the backend cannot copy, the module does not start, and the line gives the reason of the backend.
Each worker then takes its first spawn block, which holds `spawns` ids as the block of the module does. Last, it finds the function of each split system.

A load whose block does not fill is refused, for a worker as for the module: `docs/intern/bridge/bridge_load.c.md`.
At a reload, the workers of the old instance hold their ids until the new one takes over. So a short block does not refuse a reload, and the barrier of the reload fills it: `docs/intern/block/block_work.c.md`, *A module that comes or goes*.

## Functions

| Function | Result |
| --- | --- |
| `copy_main` | Writes the slice in the header of a worker, then copies the own state of the instance into it. |
| `fill_ids` | Fills the spawn block of a worker. Gives 1, with the reason, for a load whose worker gets fewer ids than `spawns`. |
| `make_worker` | Makes one worker, copies into it, finds its functions and fills its spawn block. |
| `module_make_workers` | Makes each worker of a module. |
