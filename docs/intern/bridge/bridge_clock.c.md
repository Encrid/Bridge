# src/bridge/bridge_clock.c

This file is the one clock of a world: `docs/extern/bridge.h.md`, *The clock*.
Each read of time in Bridge goes through `bridge_now`. The gap of `docs/intern/say/say_gap.c.md` and the time of `docs/intern/schedule/schedule_dispatch.c.md` read it.

## The key

`bridge_create` refuses a `clock_ud` with no `clock`. Else the world keeps both.

## A clock that goes back

The world keeps the highest time that it read, in `clock_last`.
1 atomic maximum of clang puts the new time into it, so 2 threads need no loop.

`bridge_now` gives a time below it as `clock_last`, and adds 1 to `clock_back`.
Both are atomic, as each thread of a phase can read the clock at the same time.
Only the thread that asked for the phase can call the sink: `docs/extern/bridge.h.md`, *bridge_sink_fn_t*.
So a thread of a job only counts, and `bridge_say_clock` writes the record after each batch, through the gap of `clock_gap`.
Its gap reads `clock_last` in place of the clock, so the record adds no read of its own.

## Functions

| Function | Result |
| --- | --- |
| `bridge_take_clock` | Refuses a `clock_ud` with no `clock`, or keeps both in the world. 1 with a record if refused. |
| `bridge_now` | Gives `os_get_now` with no clock of the host. Else it gives the time of the host, or `clock_last` if that time is lower. |
| `bridge_say_clock` | Writes the record of the reads that went back since the last call, if the gap lets it go. |
| `bridge_flush_clock` | Tells the count that the gap still holds. The batch of a read has counted it already, so no read is left to count. |
