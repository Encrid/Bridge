# src/storage/storage_restore_space.c

This file reads the free space, the section 8 of an image: `docs/intern/storage/storage_image_space.c.md`.

## The checks

The gaps of a region must be in order, apart, and below its `used`, which must be inside the region.
Each gap, and `used`, must be at a step of the region: `COLUMN`, 8 bytes of the arena, or `HEAP_STEP`. A column between 2 steps would break the alignment of its values.
The pass that checks grows the room of the gaps when the image holds more. When there is no memory for it, the text says so: `docs/intern/storage/storage_read_room.c.md`.
So the pass that writes always finds the room.

The blocks of the heap must be in order, apart, and each at a step of `HEAP_STEP`, with a length of whole steps. They must end below the `used` of the image.
A block that a resize doomed keeps `HEAP_DYING` in its type until the next settle. The count of such blocks must equal `dying`.
The count of shares must equal `arena_ranges`: `docs/intern/storage/storage_restore_share.c.md`.

## The ranges of the arena

A module gets one more range of the arena from each reload that takes more bytes. A new world gives it one range with all of them.
So an image can bring more ranges than the world made itself.
The pass that checks gets room for the gaps of so many ranges: `docs/intern/region/region.c.md`, *The room of the list*.
Without it, an unload after the image finds a full list, and the bytes of a range are lost.
It asks after the check of the count, so a wrong count takes no memory.

## Functions

| Function | Result |
| --- | --- |
| `read_gaps` | Reads the gaps of a region, and checks their order. |
| `read_region` | Reads the gaps and the `used` of a region, and gives that `used`. |
| `read_block` | Reads one block of the heap and its bytes. Gives 1 for a doomed block. |
| `read_heap` | Reads the heap: its gaps, then its blocks. |
| `storage_restore_space` | Reads the section 8. |
