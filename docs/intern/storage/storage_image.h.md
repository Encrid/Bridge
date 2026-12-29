# src/storage/storage_image.h

This file states the format of an image, and the stream that writes one.
`docs/extern/bridge.h.md`, *bridge_take_image*, tells what a host gets.

## The stream

An `image_out_t` counts the bytes that the writers put, and does more in two modes.
With `at`, it copies each byte there. With `hashing`, it folds each byte into `hash` by FNV-1a of 64 bits.
A take first counts the whole image with no `at`, so the copy runs only when the buffer of the host holds it all.
The checksum hashes the sections and copies nothing. So one walk of the state serves the size, the take and the checksum.

An empty part comes as a null pointer with 0 bytes. C23 defines no copy from a null pointer, so `image_put` copies nothing then.

`image_put_zero` puts zero bytes, 8 at a time: to pad a part, or for rows and heads that a base does not hold.
`image_put_text` puts the length of a name, its bytes, and zeros up to 4 bytes.

## The header

The header has 40 bytes, and each number in an image is little-endian.
The writers put the numbers in the order of the host, so a `static_assert` stops a build for a big-endian target.

| Offset | Size | Content |
| --- | --- | --- |
| 0 | 8 | `IMAGE_MAGIC`, the bytes `BRIDGIMG`. |
| 8 | 4 | `IMAGE_VERSION`, 1. |
| 12 | 4 | The kind: `IMAGE_FULL`, 1, or `IMAGE_DELTA`, 2. |
| 16 | 4 | `ticks` of the world. |
| 20 | 4 | `IMAGE_SECTIONS`, the count of the sections. |
| 24 | 8 | The length of the whole image, the header included. |
| 32 | 8 | The hash of the shape: `docs/intern/storage/storage_image_shape.c.md`. |

## The sections

The sections follow the header in this order, each with a head of 16 bytes.
The head holds the number of the section from 1, 4 zero bytes, and the length of its body.
Zeros pad each body to 8 bytes, and the length leaves them out.

| Number | Section | Writer |
| --- | --- | --- |
| 1 | The manifest: modules, types, systems, found types | `docs/intern/storage/storage_image_manifest.c.md` |
| 2 | The world: barriers, ticks, asks, ranges | `docs/intern/storage/storage_image_world.c.md` |
| 3 | The entity index | `docs/intern/storage/storage_image_world.c.md` |
| 4 | The tables | `docs/intern/storage/storage_image_tables.c.md` |
| 5 | The rows of the tables | `docs/intern/storage/storage_image_rows.c.md` |
| 6 | The cells kept out of the tables | `docs/intern/storage/storage_image_cells.c.md` |
| 7 | The references | `docs/intern/storage/storage_image_refs.c.md` |
| 8 | The gaps of the regions, the heap and the shares | `docs/intern/storage/storage_image_space.c.md` |
| 9 | The modules and their workers | `docs/intern/storage/storage_image_modules.c.md` |
| 10 | The systems | `docs/intern/storage/storage_image_systems.c.md` |
| 11 | The messages | `docs/intern/storage/storage_image_systems.c.md` |

An image holds no pointer. It names a type by its storage id, a table by its id and an entity by its id.
It holds only what is in use, so two equal states give equal bytes. Each pad byte is zero.

## A delta

A delta has the kind `IMAGE_DELTA` and a header of 56 bytes, `IMAGE_DELTA_HEAD`.
At offset 40 it holds `since`, the tick that the delta starts from, and then 4 zero bytes.
At offset 48 it holds the checksum of the world that took it: the hash that a full image of that state gives.
The stream of a delta has `delta` set and holds `since`. Only four writers then put another form. `run` holds the run that a part puts now.

| Section | Form in a delta |
| --- | --- |
| 3 | The index, whole or only with the pages that changed: `docs/intern/storage/storage_image_pages.c.md`. |
| 5 | Each table with rows, whole or only with the rows that changed: `docs/intern/storage/storage_image_rows.c.md`. |
| 6 | Each slot of cells, whole or only with the holders that changed: `docs/intern/storage/storage_image_cell_part.c.md`. |
| 8 | The blocks of the heap and the shares, whole or only with what changed: `docs/intern/storage/storage_image_space.c.md`. |

Each other section is whole, as in a full image. `STAMP_PAGE` gives the entries of a page.

## Functions

| Function | Result |
| --- | --- |
| `image_put` | Counts `n` bytes, copies them when the stream has `at`, and hashes them when it hashes. |
| `image_put_u32` | Puts a number of 32 bits. |
| `image_put_u64` | Puts a number of 64 bits. |
| `image_put_zero` | Puts `n` zero bytes. |
| `image_put_text` | Puts a name with its length, padded to 4 bytes. |

The other functions that this file states are in `docs/intern/storage/storage_image.c.md`, `docs/intern/storage/storage_image_pages.c.md` and the file of each section.
