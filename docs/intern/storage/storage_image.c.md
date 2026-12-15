# src/storage/storage_image.c

This file writes a whole image or a delta: `docs/intern/storage/storage_image.h.md`.
`SECTIONS` holds the writer of each section in the order of the format.

## A take

`storage_take_image` first counts the image with no buffer. When the buffer is null or shorter, it gives the count and writes nothing.
Else it writes the header and each section, and gives the same count.
Each section runs twice: a count gives the length for its head, then the writer puts its body.
A take allocates nothing, and changes nothing in the world.

`storage_take_delta` works the same way, with the header of a delta and a stream that holds `since`.
Its header holds the checksum of the world too. So a take of a delta walks the world 3 times: a count, a hash and a write.
The count of each section gets `since` and `delta` too, so its count matches its body.
The checksum walks the sections with `storage_image_sections`: `docs/intern/storage/storage_image_world.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `put_section` | Puts the head of one section, its body and its pad. |
| `storage_image_sections` | Puts each section in order. |
| `put_head` | Puts the header of 40 bytes, with its kind and its length. |
| `storage_take_image` | Gives the length of the image, and writes it when the buffer holds it all. |
| `storage_take_delta` | Gives the length of a delta since `since`, and writes it when the buffer holds it all. |
