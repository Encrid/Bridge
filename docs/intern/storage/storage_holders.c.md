# src/storage/storage_holders.c

This file gives the list of references of a type, and the holders that the entry `holders` asks for.

## The list of a type

`storage_set_refs` keeps the list that `abi_check_refs` made: `docs/intern/abi/abi_refs.c.md`.
The type owns the list, and `storage_undeclare` frees it.

## The holders

`storage_list_holders` walks the entries that name the index of the target, in the order they came.
An entry counts when its full id is the target, so a stale id gets no holder, and when its type is the one asked.
The walk runs twice: once to count, and once to write, only when the count fits the room. A short room thus gets no byte.

## Functions

| Function | Result |
| --- | --- |
| `storage_set_refs` | Gives a type its list of references, and adds it to `ref_types` when some clear or cascade. |
| `storage_holds_refs` | How many fields of clear or cascade a type has. |
| `storage_has_type` | Whether a live entity carries a type, whatever keeps it. False for a dead id and for a singleton. |
| `walk_holders` | Counts the holders of a target and a type, and writes their ids when `out` is not null. |
| `storage_list_holders` | How many holders there are. Writes them when they fit. |
