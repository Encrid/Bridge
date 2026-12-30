# src/abi/abi_spans.c

This file checks that a type, a system or an observer has its room in the spans.

## The room of the view

After its first call, a module can be called at any time, also for its `shutdown` alone. So its view must be whole at each time.
The view is the slots, the cells of the types, and the rows of access. A barrier cannot make it smaller, and it needs no more tables than `[budget]` has.
Thus only a new type, a new system or a new observer makes it larger. So the room is taken at the call that gives the slot, and not later.

The owned ranges belong to no slot. `module_start` asks for their 72 bytes before the first call, with 0 of each.

The view needs these bytes:

| Part | Bytes |
| --- | --- |
| A query for each system | 8 |
| A list for each observer | 8 |
| A cell of `column_base` for each type in each table id, counting 0 | 4 |
| A `kept`, `stride`, `write`, `kind` and `lists` cell for each type | 20 |
| An offset and a length for each of `BRIDGE_OWNED_CAP` ranges | 8 |
| The count of the owned ranges | 4 |

A byte of access for each type of each system and of each observer comes after them, and the sum is a multiple of 8.
The count of table ids is the count that storage has room for: `docs/intern/storage/storage_slots.c.md`.

`module_start`, `declare`, `add_system`, `observe` and `find` ask before they change anything, and refuse if the room is not there.
A `find` in a phase asks too, with the types that already wait for a barrier. So the barrier that makes slots of them always has the room. `storage_publish` claims it in the test build.
An image can bring found types to a module whose config states less `spans`. `src/storage/storage_restore_found.c` refuses such an image.

The spans of the queries and the lists of the observers follow the rows, so they are not in this sum. A barrier can lack room for them: `docs/intern/block/block_publish.c.md`, *A module that no longer fits*.

| Not used | Why | The condition that brings it back |
| --- | --- | --- |
| 1 check after `init`, with the bytes that all its calls need | The module then holds slots with no room, and its `shutdown` runs with a view that is not whole. | A backend can give a module more private memory after its start. |
| A stop of the module at the barrier | Its `shutdown` reads the cells of an earlier barrier, whose columns moved. | None. |

## Functions

| Function | Result |
| --- | --- |
| `abi_has_spans` | Whether the view has room with so many types in all. |
| `abi_check_spans` | Refuses a call if the view has no room for so many more types, systems and observers. 1 with a refusal. |
