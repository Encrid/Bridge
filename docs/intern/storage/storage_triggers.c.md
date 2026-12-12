# src/storage/storage_triggers.c

This file publishes the triggers of an observer that hears entities, not messages: `docs/extern/bridge_abi.h.md`, *observe*.
The triggers come first. The records of removed values follow them, each at a multiple of 8: `docs/extern/bridge_abi.h.md`, *Removed values*.

## Functions

| Function | Result |
| --- | --- |
| `put_trigger` | Writes one trigger, and its record of removed values when it carries one that fits. Gives where the next record goes. |
| `storage_write_triggers` | Writes the triggers of observer `q`, and their records. Gives 1 if they do not fit. |
