# src/abi/abi_holders.c

This file answers `holders`: `docs/extern/bridge_abi.h.md`, *holders*.

## The checks

The statement is read as for `find`, with its size first. The slot must be declared, and the room must start at a multiple of 8, inside the scratch arena.
With `[budget] references` at `BRIDGE_NONE`, there is no index, and the call is refused.
An instance with `unseen` gets 0 after the same checks, since its view has no entity: `docs/intern/storage/storage_publish.c.md`.
The result is the count of holders. The room gets them only when they all fit: `docs/intern/storage/storage_holders.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `refuse_bare` | Refuses the call of a world with no `[budget] references`. |
| `check_room` | Checks the slot and the room. 1 with a refusal. |
| `abi_holders` | The count of holders. Writes them when they fit. 1 with a refusal. |
