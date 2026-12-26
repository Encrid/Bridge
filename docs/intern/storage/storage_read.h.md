# src/storage/storage_read.h

This file states the stream that reads an image, and the readers of its sections: `docs/intern/storage/storage_image.h.md`.

## The stream

An `image_in_t` reads an image as bytes that it cannot trust, from `pos` up to `end`.
`image_take` gives the next `n` bytes, and refuses when fewer than `n` bytes are left. It compares in 64 bits, so no sum can wrap.
After the first refusal, `why` holds the reason and `pos` is at `end`. So each read after it gives zero and writes nothing.

`image_get` copies only when `write` is set. An apply reads each section twice: once to check, then once to write.
`section`, `high` and `last` carry what a section needs from the sections before it, in both passes.
`line` holds a reason that names a type.
A `found_t` holds how many types a module found and asked for, and their storage ids in the image.

## Functions

| Function | Result |
| --- | --- |
| `image_refuse` | Keeps the first reason and stops the stream. Gives false. |
| `image_take` | Gives the next `n` bytes, or null after a refusal. |
| `image_u32` | Reads a number of 32 bits, or zero after a refusal. |
| `image_u64` | Reads a number of 64 bits, or zero after a refusal. |
| `image_get` | Reads `n` bytes, and copies them to `to` in the pass that writes. |
