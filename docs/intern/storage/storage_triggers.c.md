# src/storage/storage_triggers.c

This file publishes the triggers of an observer that hears entities, not messages: `docs/extern/bridge_abi.h.md`, *observe*.
The triggers come first. The records of removed values follow them, each at a multiple of 8: `docs/extern/bridge_abi.h.md`, *Removed values*.

The check before the writes counts a record for each trigger, so no write passes the end of the spans.
`pending_room` is the count that the whole spans hold, so a count past it never passes the check: `docs/intern/abi/abi_removed.c.md`.

## The lists of the observers

The list of an observer holds a `bridge_trigger_t` for each entity that triggered it since the last barrier: its id and its events.
Storage writes the lists when an observer has an entity, and when one had an entity at the last barrier.
Then a list with no entity gets a count of 0.
A list whose count is 0 has no record, so it needs no new place when the end of the spans moves.

## Functions

| Function | Result |
| --- | --- |
| `put_trigger` | Writes one trigger, and its record of removed values when it carries one. Gives where the next record goes. |
| `storage_write_triggers` | Writes the triggers of observer `q`, and their records. Gives 1 if they do not fit, with a record counted for each trigger. |
| `write_list` | Writes the list of observer `q`: its messages with `storage_write_messages`, else its triggers with `storage_write_triggers`. Gives 1 if it does not fit. |
| `storage_publish_lists` | Writes the lists of ids of the systems first, then the list of each observer of a module, when the rule above asks for it. Goes on after a list that does not fit, and then gives 1, with the first one in `full`. |
