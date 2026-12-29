# src/storage/storage_free_count.c

This file counts the ids that a spawn could take, and takes none.

A refused spawn of the host must leave the image as it was: `docs/extern/bridge.h.md`, *bridge_spawn*.
So the host calls count the free ids before they take one.

The walk stops at the limit that the caller gives, so its cost is the size of the request and not of the world.
In a range it reads words of 64 indices, since the check of an image can walk a range of a million used ones.
In a range, it starts at `low`, as `storage_take_ranged` does: `docs/intern/storage/storage_range.c.md`.
So a free index before `low` would be in no count and in no spawn. `storage_skips_free` finds one, for the check of an image.

## Functions

| Function | Result |
| --- | --- |
| `count_spare` | Counts the free indices between two places, up to `most`. |
| `get_low` | Gives the first index of a range that a spawn looks at, or its end. |
| `storage_skips_free` | Tells if a range has a free index before its `low`. |
| `storage_count_free` | Gives how many ids `storage_reserve` could take, up to `most`. `range` is the place of a range plus 1, or 0 for the common space: the free list, then the indices never used. |
