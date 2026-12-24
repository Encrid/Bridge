# src/storage/storage_keep.c

This file takes a table out of the list of the empty tables, or frees them all: `docs/intern/storage/storage_keep.h.md`.
`storage_unkeep_table` does the first.
A change that picks a kept table, a table that storage frees, and a table that empties again all call it.
It does nothing to a table that is not in the list, so each caller calls it with no test.

## Functions

| Function | Result |
| --- | --- |
| `storage_unkeep_table` | Takes table `t` out of the list and clears `kept`, if the table is in it. |
| `storage_free_empty` | Frees each empty table. An unload or a reload calls it when it drops a type: `docs/extern/bridge.h.md`, *The empty tables*. |
