# src/storage/storage_age.c

This file moves the tick of the world, and keeps each stamp near enough to compare.

## The age of a stamp

A tick has 32 bits and wraps, and a compare subtracts: `docs/intern/storage/storage_page.h.md`.
Thus a stamp older than 2^31 ticks would compare as one of the future.
At each multiple of 2^29, each stamp older than `STAMP_AGE`, 2^30 ticks, becomes exactly that old.
So no stamp grows older than 2^30 and 2^29 ticks together, and each compare with a tick of that age or less stays right.

The run of a system that is off can be older too. Its `seen` then becomes 1 tick older than `STAMP_AGE`, which `has_changed` reads as a first run.

The marks of the rows, and the log of the ids of each module, get old in the same way: `docs/intern/storage/storage_age_marks.c.md`.
So a delta after the multiple still holds only what changed.
The time of this work depends on the tick alone, so 2 worlds with the same ticks and changes keep the same stamps.

## Functions

| Function | Result |
| --- | --- |
| `age_systems` | Moves up the last run of each system that is too old. |
| `age_ids` | Moves up the ticks of the ids that each module got. |
| `age_all` | Calls `storage_age_marks`, `age_systems` and `age_ids`, then `age_list` for each list of stamps. |
| `storage_tick` | Adds `BRIDGE_TICKS()` to `ticks`, and calls `age_all` at each multiple of 2^29. |
