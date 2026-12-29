# src/storage/storage_share_marks.c

This file refreshes the mark of the shares of the modules: `docs/intern/storage/storage_space_marks.h.md`.

## The refresh

`storage_mark_rows` calls it at each take: `docs/intern/storage/storage_marks.c.md`.
A module writes its shares from any of its code, with no term, so they have no stamp.
So each refresh compares the bytes in use of each range with the copy, in chunks of `SHARE_CHUNK` bytes. A chunk that differs takes the new tick.
So a refresh costs each byte in use of the arena, and no block of the heap.

Each refresh also sums the places of the shares and their ranges. A new count or another range in use changes one of these too. When the sum differs, or the mark is new, `born` takes the new tick.
A delta then holds the shares whole: `docs/intern/storage/storage_image_share_part.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `mix` | Adds a number to a sum. |
| `get_share_sum` | Gives the sum of the layout of the shares. |
| `compare_range` | Compares the chunks of one range in use with the copy. |
| `make_share_mark` | Allocates the mark, with a copy of the whole arena. Null when the allocation fails. |
| `storage_mark_shares` | Refreshes the mark of the shares. False when an allocation fails. |
