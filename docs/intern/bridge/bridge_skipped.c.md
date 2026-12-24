# src/bridge/bridge_skipped.c

This file tells the host which part of its write changed nothing: `BRIDGE_WRITE_SKIPPED` of `bridge_write`.

## The count

The fold of the barrier counts each attach, detach and destroy that it skips in `skipped` of the module.
It skips one whose entity is dead, or was destroyed earlier in the barrier.
It skips a husk too, when the change attaches to it or destroys it: `docs/intern/storage/storage_change.h.md`, *The fold*.
`bridge_say_skipped` reads the count after the barrier of the call, and sets it to 0.
With a count, it writes one record of the level `BRIDGE_WARN`, and the module does not fail.

A host can test an id first with `bridge_read_value`, which gives `BRIDGE_READ_DEAD` for a dead id.
It cannot test an edit of the same list that destroys the entity first, nor a husk, so the count tells it.

## Functions

| Function | Result |
| --- | --- |
| `bridge_say_skipped` | 0 when the fold skipped no edit. Else `BRIDGE_WRITE_SKIPPED`, with a record of the count. |
