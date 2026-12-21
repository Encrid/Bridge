# src/say/say_gap.c

This file says the record of a failure, at most once in each gap of that failure.

## The gap

Each failure that Bridge writes a record for has a `say_gap_t`: each system and observer, and each fault of a module at a barrier.
`failure_gap` of the world is the least time between two records of one gap, in milliseconds: `docs/extern/bridge.h.md`, *Failures*.
The first record of a gap goes at once. A record that comes before the gap has passed goes nowhere, and the gap counts it in `held`.
The next record that goes ends with the count of the records held back, and the count goes back to 0.
With `failure_gap` at `BRIDGE_NONE`, each record goes, and none is held.

The time is `os_get_now` of the library of the platform, read only when a failure happens.
So a round with no failure reads no clock for it.
The gap changes only the records. The counts of `max_system_failures` see each failure: `docs/intern/schedule/schedule_run.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `gap_open` | Whether a record of the gap can go now. If it can, the gap notes the time. Else it counts one more record held back. |
| `say_gapped` | Says the record, with the count of the records held back, if the gap is open. Else says nothing. |
