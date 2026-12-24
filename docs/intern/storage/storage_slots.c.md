# src/storage/storage_slots.c

This file tells what is left of what a budget counts, records what a module may write, and forgets a type.

## Functions

| Function | Result |
| --- | --- |
| `storage_count_free_sets` | Gives how many more types a sparse set can keep: the free slots of `[budget] sparse_sets`. |
| `storage_count_free_direct` | Gives how many more types can be direct-indexed: the free slots of `[budget] direct_indexed`. |
| `storage_make_writable` | Makes the 2 sets of `writable` of a module in one block, once: what it may write, then what it declares. Gives false if there is no memory. Bridge calls it before it makes a type, so `storage_let_use` cannot fail. |
| `storage_let_use` | Puts a type in the second set of `writable` of a module, and in the first set if the module may write it. The first set gives the module a stake in each entity that carries the type: `docs/intern/storage/storage_stake.h.md`, *What a module may destroy*. |
| `storage_undeclare` | Forgets a type that nobody declares any more. No table holds the type by then, and a load that failed removes a type that no table ever held. Frees its id and its slot, takes it out of the counts, and gives back the block of a direct-indexed type or of a singleton. Clears the stamp of the rows of a sparse set. Drops the messages of a message type. Frees its list of references and its lists with `storage_forget_fields`: by then, no entry of the index names the type. |
