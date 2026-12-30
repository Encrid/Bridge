# src/reload/reload_recheck.c

This file finds what the changes of the old instances do to the moves of a reload.

## The rows of 2 times

A move to a singleton or to a message, and a loss, depend on how many rows the type has.

1. The `declare` of a new instance counts them. Nothing waits then: `docs/intern/reload/reload_waiting.c.md`. The changes of the new instance itself wait until it is in its place.
2. The `shutdown` of an old instance can add a row. So `reload_check_ended` counts again. It runs the same checks on the types that move.

The check for an accepted loss that no row makes is of time 1 alone. A `shutdown` that takes the last row away is no reason to stop the module.

## Functions

| Function | Result |
| --- | --- |
| `reload_note_types` | Notes how many types the world has. |
| `check_member` | Runs the checks for the types that 1 module of the list moves, and counts its losses again. 1 with a refusal. |
| `reload_blame_end` | Writes a reason that names the shutdown as its cause. Gives 1. |
| `reload_check_ended` | Runs the checks for each module of the list. 1 and why if one fails. |
