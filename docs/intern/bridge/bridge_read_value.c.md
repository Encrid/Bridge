# src/bridge/bridge_read_value.c

This file answers `bridge_read_value`, the read of a single component by entity id.
`docs/extern/bridge.h.md`, *bridge_read_value*, tells what a host gets. The decision is `docs/decisions/read_value.md`.

## The claim

`docs/intern/bridge/bridge_read.c.md`, *The claim*, tells how a read claims the world.
Without the claim, the result is -1, with no record.
An index past the list gets -1 before storage reads.

## Functions

| Function | Result |
| --- | --- |
| `bridge_read_value` | Claims the world, then gives the storage type at the index to `storage_read_value`. -1 when it cannot claim the world. |
