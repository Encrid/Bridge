# src/bridge/bridge_describe.c

This file answers `bridge_describe`, `bridge_count_types` and `bridge_read_text`: what the host reads of the types and of the strings.
`docs/extern/bridge.h.md`, *bridge_describe*, tells what a host gets.

## The description

`bridge_describe` finds the type as the entry `describe` does, in the list of the world: `docs/intern/abi/abi_listed.c.md`.
It measures and writes with the code of the entry, with `base` at the buffer of the host: `docs/intern/abi/abi_description.c.md`.
So each offset counts from the start of the buffer, and the host reads the same bytes that a module reads.
A buffer too small gets nothing, and the result tells the size that it needs.

## The strings

A `bridge_text_t` names bytes of the persistent arena: `docs/extern/bridge_abi.h.md`, *alloc*.
`bridge_read_text` checks that the bytes lie in the arena, and gives a pointer into the shared memory.
It reads no byte, so a string of a row that a module never wrote gives bytes that no module chose.

## Functions

| Function | Result |
| --- | --- |
| `find_type` | The type of the list with that name, or at that index with no name. Null if there is none. |
| `describe_now` | The size of the description, written if the buffer holds it. 0 if no type is found. |
| `bridge_describe` | Claims the world, and calls `describe_now`. -1 when it cannot claim the world. |
| `bridge_count_types` | The length of the list of the world. -1 when it cannot claim the world. |
| `bridge_read_text` | 1 with a pointer to bytes of the arena, 0 for bytes outside it, -1 when it cannot claim the world. |
