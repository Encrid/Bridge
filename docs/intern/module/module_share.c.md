# src/module/module_share.c

This file gives the share of a module of the persistent arena back to the arena.

## When a share goes back

While a module is loaded, nothing frees what it allocated: there is no mark and no reset.
The discipline is allocation for a lifetime, with no record for each object, and the lifetime is that of the module.
At an unload, the whole share goes back at once.
No component keeps bytes in a share: a list or a string lies in the heap, which its field owns: `docs/intern/region/heap.h.md`.
So no offset that a component holds becomes stale when its module goes.
An offset that a module keeps in its own memory is good only while that module is loaded.

## Functions

| Function | Result |
| --- | --- |
| `module_round_share` | Gives the share that a `persistent` takes: the bytes rounded up to a multiple of 8, in 64 bits, or 0 for none. |
| `module_give_share` | Gives each range of a share back to the persistent arena, and lowers the count of ranges that the world holds. |
| `module_settle_share` | Gives the share of a module back at its unload. |
