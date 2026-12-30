# src/storage/storage_list_resize.c

This file applies a `resize` when the barrier reaches it in its queue: `docs/extern/bridge_abi.h.md`, *resize*.

## The move

The items move to a new block of `room` items, or back to the row when `room` fits there.
The old block is marked, and frees at the next barrier.
The count keeps what the old room held, up to the new room. A count past the old room is read as that room.
An entity that went changes nothing. The call already refused a field that is no list.

The head of a list is in the column of its type. So a resize stamps that column in the table of the entity, as a write of a value does.
A system can resize a list that it states as a change, with no write term on its type: then no term stamps the column.
With the stamp, a filter of changes and `bridge_read_changes` see the resize.
A singleton has no column, so only its items take a stamp.

The new block holds 0 after the items that move: `docs/intern/storage/storage_list_put.c.md`, *The queued form*.

## Functions

| Function | Result |
| --- | --- |
| `storage_resize_gone` | Gives whether the entity of a resize is gone. It is gone when this barrier destroyed it or left it as it was. Else it is gone when `is_alive` of `src/storage/storage_tell.h` says dead, except for a singleton. A freed index has `DEAD` for its table, so an id of its next generation is dead too. |
| `open_resized` | The offset of the value that the change names, marked as changed, or 0 when `storage_resize_gone` says it is gone. `apply_resize` of `src/storage/storage_write.h` already counted such a resize. This check keeps the read off a freed index, whatever that count says. |
| `count_held` | How many items the old room really holds. |
| `move_items` | Moves the items into the new room, and writes the head. 1 when no block was found. |
| `storage_resize` | Applies one `resize`, and stamps the column of the list. 1 when no block was found. |
