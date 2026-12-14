# src/bridge/bridge_changes.c

This file gives the host the tick of the world and what changed since a tick: `bridge_read_tick` and `bridge_read_changes`.
`docs/extern/bridge.h.md`, *bridge_read_changes*, tells what a host gets.

## Functions

| Function | Result |
| --- | --- |
| `bridge_read_tick` | Claims the world and gives `ticks`. -1 when it cannot claim the world. |
| `bridge_read_changes` | Claims the world and lists the changes with `storage_list_changes`. -1 while `track_changes` is off, or when it cannot claim the world. |
