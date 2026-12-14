# src/storage/storage_image.c

This file writes a whole image, and the checksum of the sections: `docs/intern/storage/storage_image.h.md`.
`SECTIONS` holds the writer of each section in the order of the format.

## A take

`storage_take_image` first counts the image with no buffer. When the buffer is null or shorter, it gives the count and writes nothing.
Else it writes the header and each section, and gives the same count.
Each section runs twice: a count gives the length for its head, then the writer puts its body.
A take allocates nothing, and changes nothing in the world.

## The checksum

`storage_sum_image` hashes the sections of the image that a take would give now, without the header.
So the checksum does not depend on the length of a buffer or on the tick. It needs no buffer.

## Functions

| Function | Result |
| --- | --- |
| `put_section` | Puts the head of one section, its body and its pad. |
| `put_sections` | Puts each section in order. |
| `storage_take_image` | Gives the length of the image, and writes it when the buffer holds it all. |
| `storage_sum_image` | Gives the FNV-1a hash of the sections. |
