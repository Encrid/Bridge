# src/storage/storage_image_world.c

This file writes the sections 2 and 3 of an image: `docs/intern/storage/storage_image.h.md`.

## The world

The section 2 holds `barriers`, `ticks`, `end_asked` and `again_asked`.
Then it holds the count of the id ranges and the `low` of each. A `low` is the first word of spare bits that can hold a free id.

## The index

The section 3 holds `high` and `free_head`, then each entry of the index up to `high`, with 12 bytes each.
Then it holds the bits of `spare` and of `husks` up to `high`.
An entry past `high` was never used, so an apply rebuilds it from the ranges.

`storage_image_bits` puts the words of a bit set up to a count of bits, and masks the bits of the last word past the count.
A set that does not exist puts zero words. So the bits past a count never reach an image.

## Functions

| Function | Result |
| --- | --- |
| `storage_image_bits` | Puts a bit set up to `n` bits, masked. |
| `storage_image_world` | Puts the section 2. |
| `storage_image_index` | Puts the section 3. |
