# src/storage/storage_triggers.c

This file publishes the triggers of an observer that hears entities, not messages: `docs/extern/bridge_abi.h.md`, *observe*.
The triggers come first. The records of removed values follow them, each at a multiple of 8: `docs/extern/bridge_abi.h.md`, *Removed values*.

The check before the writes counts a record for each trigger, so no write passes the end of the spans.
`pending_room` is the count that the whole spans hold, so a count past it never passes the check: `docs/intern/abi/abi_removed.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `put_trigger` | Writes one trigger, and its record of removed values when it carries one. Gives where the next record goes. |
| `storage_write_triggers` | Writes the triggers of observer `q`, and their records. Gives 1 if they do not fit, with a record counted for each trigger. |
