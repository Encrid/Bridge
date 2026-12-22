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
A singleton has no column, and takes no stamp.

## The cut

| Constant | Value |
| --- | --- |
| `FREED` | True. The test build `bridge-cut-storage` sets `BRIDGE_CUT_RESIZE_GENERATION`, which makes it false. Then `find_resized` checks only the index and the generation, and passes an id of the next generation of a freed index. The program `seam-cut-storage` links it. |

Without `BRIDGE_TEST_BUILD`, the cut stops the compile with `#error BRIDGE_CUT_* is for the test build of Bridge only`.
`tests/shared/cut_guard.py` compiles each cut alone. A case of `tests/shared/cases/exports.toml` has a row for each cut.

## Functions

| Function | Result |
| --- | --- |
| `find_resized` | The offset of the value that the change names, or 0 when it is gone. It is gone when `is_alive` of `src/storage/storage_tell.h` says dead, or when this barrier destroyed it or left it as it was. A freed index has `DEAD` for its table, so an id of its next generation is dead too. |
| `count_held` | How many items the old room really holds. |
| `move_items` | Moves the items into the new room, and writes the head. 1 when no block was found. |
| `storage_resize` | Applies one `resize`, and stamps the column of the list. 1 when no block was found. |
