# src/abi/abi_resize.c

This file answers `resize`: `docs/extern/bridge_abi.h.md`, *resize*.

## The checks

`resize` checks its slot, its grant and its id as `attach` does.
Then the field must be the head of a list, and the new room must fit in the whole heap.
It queues a change of 8 bytes: the offset of the list, then the room. The barrier applies it.

## Functions

| Function | Result |
| --- | --- |
| `find_list` | The list field whose head is at `field`, or null. |
| `check_resize` | Refuses an id, a field or a room that cannot be. 1 with a refusal. |
| `abi_resize` | Reads the statement and queues the change. 1 with a refusal. |
