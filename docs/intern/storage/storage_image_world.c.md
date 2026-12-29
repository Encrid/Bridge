# src/storage/storage_image_world.c

This file writes the sections 2 and 3 of an image, and gives the checksum: `docs/intern/storage/storage_image.h.md`.

## The world

The section 2 holds `barriers`, `ticks`, `end_asked`, `again_asked` and `turns`.
Then it holds the count of the id ranges and the `low` of each. A `low` is the first word of spare bits that can hold a free id.

## The index

The section 3 holds `high` and `free_head`, then each entry of the index up to `high`, with 12 bytes each.
Then it holds the bits of `spare` and of `husks` up to `high`.
An entry past `high` was never used, so an apply sets it to zero.
A delta puts its own form of the section 3: `docs/intern/storage/storage_image_pages.c.md`.

`storage_image_bits` puts the words of a bit set up to a count of bits, and masks the bits of the last word past the count.
A set that does not exist puts zero words. So the bits past a count never reach an image.

## The checksum

`storage_sum_image` hashes the sections of the image that a take would give now, without the header.
So the checksum does not depend on the length of a buffer or on the tick. It needs no buffer.

## After an apply

`storage_follow` notes that the last change of the world is an apply. It keeps the checksum in `follows_sum`.
After a delta, the checksum is the one that the delta stated, which the join matched. After a full image, it hashes the world.
A delta applies only while the world still has that checksum: `docs/intern/storage/storage_delta.c.md`.

If a system has terms that the sender of the delta does not have, the publish of the apply can set another `lead_rows`. Then the world has another checksum than the stated one, and refuses the next delta.

It stamps each page with the tick before the world now.
So a delta since the apply leaves out each page, and a delta since an earlier tick holds each page.

## Functions

| Function | Result |
| --- | --- |
| `storage_image_bits` | Puts a bit set up to `n` bits, masked. |
| `storage_image_world` | Puts the section 2. |
| `storage_image_index` | Puts the section 3. |
| `storage_sum_image` | Gives the FNV-1a hash of the sections. |
| `storage_follow` | Notes an apply that succeeded: the checksum, and the stamps of the pages and of the references. Keeps the checksum of a delta, or hashes the world. |
