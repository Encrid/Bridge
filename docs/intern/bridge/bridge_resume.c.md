# src/bridge/bridge_resume.c

This file lets a world run again that stopped for the loss of a module: `docs/intern/bridge/bridge_stop.c.md`, *A stopped world*.

## The way back

A stopped world accepts two calls, both about the module that stopped it:

- A load of the module, if it never loaded, or a reload of it. If that succeeds, the world runs again, and a record says so.
- An unload of the module, by its name. The host so says that the deployment goes on without it. The world runs again, and a record says so.

If another loaded module of `fail` stopped while the world was stopped, neither call lets the world run.
`stop_on_other` then stops the world for that module, and the host repairs it the same way.

After that unload, the host can load any module, and a module of another name can take its place.
A module that never loaded has nothing to unload. For it, the ways on are a load that succeeds, or `bridge_destroy`.
Storage that runs out is no cause of a stop: `docs/intern/block/block_barrier.c.md`, *The count of a module*.
The world keeps why it stopped, and the stem of the module, in two arrays of its own: `docs/intern/inside.h.md`, *A world*.

While the world is stopped, only a call that names that stem passes `bridge_check_call`.
So the module that `bridge_resume` or `bridge_give_up` gets has that stem, and they test only that the world stopped.

## Functions

| Function | Result |
| --- | --- |
| `stop_on_other` | Forgets why the world stopped, and stops it again for the first other loaded module of `fail` that is stopped. Gives whether there is one. |
| `bridge_resume` | Lets the world run again, with a record, if it stopped and no other module holds it. |
| `bridge_give_up` | Lets the world run again without the module that stopped it, with a record, if it stopped and no other module holds it. |
