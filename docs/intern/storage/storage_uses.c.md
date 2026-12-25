# src/storage/storage_uses.c

This file records which types a module declares, and which of them it may write.

## Functions

| Function | Result |
| --- | --- |
| `storage_make_writable` | Makes the 2 sets of `writable` of a module in one block, once: what it may write, then what it declares. Gives false if there is no memory. Bridge calls it before it makes a type, so `storage_let_use` cannot fail. |
| `storage_let_use` | Puts a type in the second set of `writable` of a module, and in the first set if the module may write it. The first set gives the module a stake in each entity that carries the type: `docs/intern/storage/storage_stake.h.md`, *What a module may destroy*. |
| `storage_end_use` | Takes a type out of both sets, when another type takes its slot: `docs/intern/abi/abi_found.c.md`. |
