# src/storage/storage_age.c

This file moves the tick of the world, and keeps each stamp near enough to compare.

## The age of a stamp

A tick has 32 bits and wraps, and a compare subtracts: `docs/intern/storage/storage_page.h.md`.
Thus a stamp older than 2^31 ticks would compare as one of the future.
At each multiple of 2^29, each stamp older than `STAMP_AGE`, 2^30 ticks, becomes exactly that old.
So no stamp grows older than 2^30 and 2^29 ticks together, and each compare with a tick of that age or less stays right.

The run of a system that is off can be older too. Its `seen` then becomes 1 tick older than `STAMP_AGE`, which `has_changed` reads as a first run.

The marks of the rows go at the same time, since they hold ticks for each row.
The next delta then makes them again, and holds each row of the world 1 time.
The time of this work depends on the tick alone, so 2 worlds with the same ticks and changes keep the same stamps.

## Functions

| Function | Result |
| --- | --- |
| `age_list` | Moves up each stamp of a list that is too old. Does nothing for a list that is null. |
| `age_systems` | Moves up the last run of each system that is too old. |
| `age_all` | Drops the marks of the rows, and calls `age_systems`, then `age_list` for each list of stamps. |
| `storage_tick` | Adds 1 to `ticks`, and calls `age_all` at each multiple of 2^29. |
