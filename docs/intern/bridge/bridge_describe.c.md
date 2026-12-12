# src/bridge/bridge_describe.c

This file answers `bridge_describe`, `bridge_count_types` and `bridge_read_list`: what the host reads of the types, the lists and the strings.
`docs/extern/bridge.h.md`, *bridge_describe*, tells what a host gets.

## The description

`bridge_describe` finds the type as the entry `describe` does, in the list of the world: `docs/intern/abi/abi_listed.c.md`.
It measures and writes with the code of the entry, with `base` at the buffer of the host: `docs/intern/abi/abi_description.c.md`.
So each offset counts from the start of the buffer, and the host reads the same bytes that a module reads.
A buffer too small gets nothing, and the result tells the size that it needs.

## The lists

A list or a `bridge_text_t` that outgrew its row names bytes of the heap: `docs/extern/bridge.h.md`, *The heap*.
`bridge_read_list` finds the declared type of the reference, and asks storage for the list: `docs/intern/storage/storage_list_read.c.md`.
It reads no byte and checks no owner, so it gives any bytes of the heap that the host names.

## Functions

| Function | Result |
| --- | --- |
| `find_type` | The type of the list with that name, or at that index with no name. Null if there is none. |
| `describe_now` | The size of the description, written if the buffer holds it. 0 if no type is found. |
| `bridge_describe` | Claims the world, and calls `describe_now`. -1 when it cannot claim the world. |
| `bridge_count_types` | The length of the list of the world. -1 when it cannot claim the world. |
| `bridge_read_list` | The count of the list. It also writes where the items are, and how many fit when `room` is not null. -1 for a null pointer, a type past the list, no such list, or when it cannot claim the world. |
