# src/bridge/bridge_spawn.c

This file takes ids and room for the host as a module: `bridge_spawn` and `bridge_alloc`.
`docs/extern/bridge.h.md`, *Writing the world*, tells what a host gets.

## As a module

`bridge_find_writer` turns an identity into its module, and refuses a module that is not loaded or that stopped.
It clears the refusal of the module, so a refusal of this call does not stay for its next call.
Then each function calls the entry of the module: `abi_spawn` or `abi_alloc`.
So the host uses the reserve of ids and the arena of the module, with the same checks and the same lender.

`spawn_now` checks the reserve first, so it takes all the ids or none.
`alloc_now` copies the bytes into the room it took, so no pointer of the host reaches the shared memory.

## Functions

| Function | Result |
| --- | --- |
| `bridge_find_writer` | The running module of an identity, or null with a record. |
| `spawn_now` | Takes `count` ids, or none with a record. |
| `bridge_spawn` | Claims the world and calls `spawn_now`. 1 when it cannot claim it. |
| `alloc_now` | Takes room and copies the bytes there. The offset, or -1 with a record. |
| `bridge_alloc` | Claims the world and calls `alloc_now`. -1 when it cannot claim it. |
