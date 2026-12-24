# src/abi/abi_clone.c

This file answers `clone`: `docs/extern/bridge_abi.h.md`, *clone*.

## The call

The statement is read with its size first, then checked by `abi_check_clone`: `docs/intern/abi/abi_clone_check.c.md`.
The change goes to the queue with no type, and with 16 bytes for each source as its value.
Each pair holds the source id and a new id, taken from the block of the module, or of its lender, as `spawn` takes one.
The new ids go to `out` too, in the same order.
`from` and `out` can share bytes. So the call reads each source into the queue before it writes the first new id.

## Functions

| Function | Result |
| --- | --- |
| `put_sources` | Writes the source of each pair into the queue. |
| `hand_out` | Writes the sources, then takes a new id for each one. It writes the new ids into the pairs and into `out`. |
| `abi_clone` | The count of new ids. 1 with a refusal. |
