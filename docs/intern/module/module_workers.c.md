# src/module/module_workers.c

This file starts the workers of a module after `init` or `reload`: `docs/decisions/split_systems.md`.

## The start

A module whose `split` is above 1, and that has a split system, gets `split` minus 1 workers.
Each split system gets a slot of `slice_t` for each slice. Slot 0 holds the function of the instance of the module.
Each worker gets its private memory and its instance as the module does, and its header says its slice.

`instance_copy` then makes the own state of the worker equal to that of the instance after `init`.
If the backend cannot copy, the module does not start, and the line gives the reason of the backend.
Last, each worker finds the function of each split system, and takes its first spawn block.

## Functions

| Function | Result |
| --- | --- |
| `copy_main` | Writes the slice in the header of a worker, then copies the own state of the instance into it. |
| `make_worker` | Makes one worker, copies into it, finds its functions and fills its spawn block. |
| `give_slices` | Gives each split system its slots of `slice_t`. 1 if a system splits, 0 if none, -1 if the memory is short. |
| `module_make_workers` | Makes each worker of a module, and grows the room of a dispatch. |
