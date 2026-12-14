# src/storage/storage_read.c

This file holds the checks that each reader of an image uses: `docs/intern/storage/storage_read.h.md`.

## The checks

A pad byte must be zero, and a bit past its count must be zero, so one state has one image.
A name must equal the name that the world gives, byte for byte.
A section must have the number of its place, and its body must end inside the image.

## Functions

| Function | Result |
| --- | --- |
| `image_check` | Refuses with `why` when `ok` is false. Gives `ok`. |
| `image_pad` | Reads `n` pad bytes and refuses one that is not zero. |
| `image_bits` | Reads a bit set of `n` bits, refuses a bit past `n`, and writes it to `to` in the pass that writes. A null `to` takes only zero words. |
| `image_text` | Reads a name and its pad, and tells if it equals `want`. |
| `image_head` | Reads the head of a section and checks its number and its length. |
