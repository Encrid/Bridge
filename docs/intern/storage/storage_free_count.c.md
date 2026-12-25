# src/storage/storage_free_count.c

This file counts the ids that a spawn could take, and takes none.

A refused spawn of the host must leave the image as it was: `docs/extern/bridge.h.md`, *bridge_spawn*.
So the host calls count the free ids before they take one.
The walk stops at the limit that the caller gives, so its cost is the size of the request and not of the world.
In a range, it starts at `low`, as `storage_take_ranged` does: `docs/intern/storage/storage_range.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `count_range` | Counts the free indices of one range, up to `most`. |
| `storage_count_free` | Gives how many ids `storage_reserve` could take, up to `most`. `range` is the place of a range plus 1, or 0 for the common space: the free list, then the indices never used. |
