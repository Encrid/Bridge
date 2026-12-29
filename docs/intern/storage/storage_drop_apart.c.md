# src/storage/storage_drop_apart.c

This file drops a component that no table keeps: a direct-indexed one, one of a sparse set, or a singleton.
The policies are in `docs/extern/bridge_abi.h.md`, *bridge_on_unload*.

## An entity at a time

Storage works outside a barrier here, an entity at a time, with the functions of `src/storage/storage_unload.h`.
For each entity that has the component, it writes into `before` what the entity carries.
It writes into `scratch` the same set without the component.
If `is_swept` gives true for the entity left with `scratch`, storage destroys it, and its observers hear a leave.
Otherwise storage tells the observers what the entity loses, and takes the component from it.
An entity that goes here carries nothing else, so no table loses a row with it.

A sparse set loses its entities from its last row, until it has no table or no row.
Then storage gives back the table of each sparse set that has no row.
An entity that goes can be the last one of another set too.
A singleton is on no entity, so the three policies say one thing: it has no value.
Its observers hear that index 0 loses it. The blocks of its lists are marked before its bytes become 0.

## Functions

| Function | Result |
| --- | --- |
| `drop_cell` | Drops a direct-indexed component from the entity at `index`. It destroys the entity if `is_swept` says so, or takes its value and tells its observers. |
| `storage_drop_cells` | Drops a direct-indexed component from each entity that has a value of it. |
| `drop_member` | Drops the component of a sparse set from the entity `id`, which is in the set. It destroys the entity if `is_swept` says so. |
| `storage_drop_set` | Drops a component of a sparse set, an entity at a time, from the last row. |
| `storage_drop_single` | Drops a singleton: it has no value, and its observers hear it. Does nothing for a singleton with no value. |
