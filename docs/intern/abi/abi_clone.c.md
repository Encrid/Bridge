# src/abi/abi_clone.c

This file answers `clone`: `docs/extern/bridge_abi.h.md`, *clone*.
The decision is `docs/decisions/clone.md`.

## The call

The statement is read with its size first, then checked by `abi_check_clone`: `docs/intern/abi/abi_clone_check.c.md`.
The change goes to the queue with no type, and with 16 bytes for each source as its value.
Each pair holds the source id and a new id, taken from the block of the module, or of its lender, as `spawn` takes one.
The new ids go to `out` too, in the same order.

## Functions

| Function | Result |
| --- | --- |
| `hand_out` | Takes a new id for each source, and writes the pairs into the queue and the ids into `out`. |
| `abi_clone` | The count of new ids. 1 with a refusal. |
