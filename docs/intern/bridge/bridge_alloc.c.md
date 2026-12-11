# src/bridge/bridge_alloc.c

This file takes room in the persistent arena for the host as a module: `bridge_alloc`.
`docs/extern/bridge.h.md`, *Writing the world*, tells what a host gets.

## As a module

`alloc_now` finds the module with `bridge_find_writer`, and takes the room through its entry `abi_alloc`.
So the host uses the arena of the module, its `persistent`, with the same checks.
`alloc_now` copies the bytes into the room it took, so no pointer of the host reaches the shared memory.

## Functions

| Function | Result |
| --- | --- |
| `alloc_now` | Takes room and copies the bytes there. The offset, or -1 with a record. |
| `bridge_alloc` | Claims the world and calls `alloc_now`. -1 when it cannot claim it. |
