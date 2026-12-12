# src/bridge/bridge_messages.c

This file reads the messages of the batch for the host: `bridge_read_messages`.
`docs/extern/bridge.h.md`, *bridge_read_messages*, tells what a host gets.

## Functions

| Function | Result |
| --- | --- |
| `bridge_read_messages` | Claims the world, finds the type by its index in `listed`, and reads it with `storage_read_messages`. -1 for a type of no message, or when it cannot claim the world. |
