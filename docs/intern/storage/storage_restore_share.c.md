# src/storage/storage_restore_share.c

This file reads the share of one module in the persistent arena, for `docs/intern/storage/storage_restore_space.c.md`.

## The checks

Each range must be inside the arena, and have a byte or more. A range of 0 bytes would leave a gap of 0 bytes at an unload. The world would then refuse its own next image.

Its place, its length and the place of the next `alloc` must be at a step of 8 bytes. The range in use must hold the place and the rest of the module. A share with no range has no place and no rest.

The bytes of a range come up to its use: all of a range before it, and none after it.
The pass that checks grows the list of the ranges of the module when the image holds more: `docs/intern/storage/storage_read_room.c.md`.
`own_room` keeps the room of the list apart from `own_count`.
So the apply of the copy of the world after a refusal finds its room, and asks for no memory.

The image holds no `arena_share`. The write sets it to the sum of the ranges, as a load and a reload keep it.
This share can be larger or smaller than the `persistent` that the module states in this world. A later reload adds only what this share lacks: `docs/intern/reload/reload_share.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `take_room` | Grows the list of the ranges of a module. |
| `read_range` | Reads one range and the bytes in use in it. |
| `put_cursors` | Writes the cursors of the share, and sets `arena_share` to the sum of the lengths of its ranges. |
| `storage_restore_share` | Reads the share of one module. |
