# src/say/say_gap.c

This file says the record of a failure, at most once in each gap of that failure.

## The gap

Each failure that Bridge writes a record for has a `say_gap_t`. A system and an observer have one each, and so does each barrier fault of a module.
`failure_gap` of the world gives the milliseconds that a gap stays shut after a record: `docs/extern/bridge.h.md`, *Failures*.
A gap lets its first record through at once.

A record that comes before the gap has passed goes nowhere. The gap counts it in `held`, and adds its `amount` to `sum`.
The next record that goes ends with the count, and with the sum when it is not 0. Then both go back to 0.
With `failure_gap` at `BRIDGE_NONE`, each record goes, and none is held.
`say_flushed` tells a count that is still held, with no new record: `docs/intern/say/say_flush.c.md`.

The time is `bridge_now`, in nanoseconds, read only when a failure happens: `docs/intern/bridge/bridge_clock.c.md`.

When the clock of the host goes back, its record gives the last time that the world kept in `at`. So its own gap reads no clock, and counts no read that went back.

The gap is `failure_gap` times 1000000 nanoseconds.
So a round with no failure reads no clock for it.
The gap changes only the records. The counts of `max_system_failures` see each failure: `docs/intern/schedule/schedule_run.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `gap_open` | Whether a record of the gap can go now. If it can, the gap notes the time. Else it counts one more record held back, and adds its amount. |
| `put_held` | Puts the count and the sum of the gap at the end of a text. |
| `say_held` | Says a text with what its gap held, then empties the gap. |
| `say_gapped` | Says the record of `held`, with the count of the records held back, if its gap is open. Else says nothing. |
| `say_flushed` | Says what the gap of `held` holds, if it holds a record. Else says nothing. |
