# src/storage/storage_slots.c

This file tells what is left of what a budget counts, and forgets a type.

## Functions

| Function | Result |
| --- | --- |
| `storage_count_free_sets` | Gives how many more types a sparse set can keep: the free slots of `[budget] sparse_sets`. |
| `storage_count_free_direct` | Gives how many more types can be direct-indexed: the free slots of `[budget] direct_indexed`. |
| `storage_undeclare` | Forgets a type that nobody declares any more. No table holds the type by then, and a load that failed removes a type that no table ever held. Frees its id and its slot, takes it out of the counts, and gives back the block of a direct-indexed type or of a singleton. The next type of its id gets an old stamp from `storage_declare`. Drops the messages of a message type. Frees its list of references and its lists with `storage_forget_fields`: by then, no entry of the index names the type. |
| `storage_count_tables` | Gives the count of table ids, with the id 0 of no table: `table_room` plus 1. |
