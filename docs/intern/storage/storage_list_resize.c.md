# src/storage/storage_list_resize.c

This file applies a `resize` when the barrier reaches it in its queue: `docs/extern/bridge_abi.h.md`, *resize*.

## The move

The items move to a new block of `room` items, or back to the row when `room` fits there.
The old block is marked, and frees at the next barrier.
The count keeps what the old room held, up to the new room. A count past the old room is read as that room.
An entity that went changes nothing. The call already refused a field that is no list.

## Functions

| Function | Result |
| --- | --- |
| `find_resized` | The offset of the value that the change names, or 0 when it is gone. |
| `count_held` | How many items the old room really holds. |
| `move_items` | Moves the items into the new room, and writes the head. 1 when no block was found. |
| `storage_resize` | Applies one `resize`. 1 when no block was found. |
