# src/abi/abi_queued.c

This file answers `queued`, which copies the changes that a module queued since the last barrier.
`docs/extern/bridge_abi.h.md`, *queued*, tells what a module gets.

## The copy

The queue of a module is a run of `change_t`, each followed by its value: `docs/intern/abi/abi_entry.h.md`.
A `change_t` holds a pointer to the declared type, which the module never sees.
So `copy_change` writes a `bridge_change_t` in its place, with the slot of the type, and keeps each offset.
Both heads take `BRIDGE_CHANGE_HEAD` bytes, so the copy takes as many bytes as the queue: `queue_len`.

The bytes after a value, up to a multiple of 8, are 0 in the copy. The queue never wrote them, and they go to no module.

A queued type always has a slot, since `attach`, `detach` and `resize` take one. No declaration takes the slot from a type with a queued change: `docs/intern/abi/abi_found.c.md`. So the search needs no bound. `destroy` and `clone` have no type, and get `BRIDGE_NO_SLOT`.
The items of `enum change_op` and of `enum bridge_change_kind` match, as the asserts at the top check.

The copy is all or nothing: a room smaller than the queue gets no byte, and the result tells the room to ask for.

## Functions

| Function | Result |
| --- | --- |
| `find_slot` | The slot of a type among the declared types of the module, or `BRIDGE_NO_SLOT` for a `destroy`. |
| `copy_change` | Writes the change at `at` of the queue into the room, at the same offset. Gives the offset of the next change. |
| `abi_queued` | The bytes of the queue. Copies it when it fits the room. 1 with a refusal. |
