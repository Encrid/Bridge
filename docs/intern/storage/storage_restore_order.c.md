# src/storage/storage_restore_order.c

This file reads the systems of the manifest, and sorts the systems of the world as the image lists them.

## The order

The image and the world must have the same count of systems, and each name of the image must name a system of the world.

Each `init` adds its systems at the end of the list of the world. So no system of another module stands between 2 systems of a module.
The jobs of a level need that: a module that comes twice in a level would run on 2 threads. So an image that puts them apart is refused.
The world has the fewest changes of the module from a system to the next one. The image must have the same number of them.

The pass that writes moves each system to the place that the image gives it.
`docs/intern/bridge/bridge_apply.c.md` then builds the schedule for that order.

## Functions

| Function | Result |
| --- | --- |
| `find_system` | Gives the place of a system by its full name, from a start place. |
| `is_named` | Tells if each system of the world has a name in the image. |
| `put_system` | Reads one name, and in the pass that writes, moves its system to its place. Gives the module of the system. |
| `storage_restore_order` | Reads the systems of the manifest. |
