# src/bridge/bridge_systems.c

This file lists the systems and their terms for the host: `bridge_list_systems` and `bridge_system_terms`.
`docs/extern/bridge.h.md`, *Listing what runs*, tells what a host gets.

## The list

The world keeps its systems and observers in the order of their load, and a host names one by its place there.
`get_row` reads one of them as it stands: its module, its name, its phase or none, its events, its terms, its level and its slices.

A term names its type by the storage type. `find_index` turns it into the index of the list of `bridge_describe`. A term names only declared types, and the list holds each of them, so the walk always ends on one.
The access of a term is the one Bridge decided at `add_system`, as the scheduler and the access checks use it.

## Functions

| Function | Result |
| --- | --- |
| `get_row` | The row of one system or observer. |
| `bridge_list_systems` | Claims the world and fills the rows. -1 when it cannot claim it. |
| `find_index` | The index in the list of a storage type. |
| `list_terms` | Fills the terms of a system, and gives how many. |
| `bridge_system_terms` | Claims the world and calls `list_terms`. -1 for a place past the list. |
