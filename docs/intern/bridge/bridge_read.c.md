# src/bridge/bridge_read.c

This file answers the reads of the tables and the cells: `bridge_list_tables`, `bridge_table_types`, `bridge_read_column` and `bridge_read_cells`.
`docs/extern/bridge.h.md`, *Reading the world*, tells what a host gets.

## The claim

Each function claims the world, and reads only when this call owns it.
A call from the sink, or from a module during a phase, does not own the world, so it gets -1.
Thus a read never meets a barrier in progress, and each pointer that it gives stays good until a call changes the world.

The host names a type by where it is in the list, as for `bridge_describe`.
`get_type` maps the index to the storage type, and storage does the read: `docs/intern/storage/storage_host.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `get_type` | The storage type at an index of the list, or null past the end. |
| `bridge_list_tables` | The tables that hold a row: `storage_list_tables`. -1 when it cannot claim the world. |
| `bridge_table_types` | Calls `storage_table_types`. -1 for no such table. |
| `bridge_read_column` | Calls `storage_read_column`. -1 for no such type. |
| `bridge_read_cells` | Calls `storage_read_cells`. -1 for a type of the tables. |
