# src/storage/storage_image_systems.c

This file writes the systems and the messages, the sections 10 and 11 of an image: `docs/intern/storage/storage_image.h.md`.

## The systems

Each system comes in the order of `systems`, the same as in the manifest.
It puts its flags, `seen` and `failures`, then its match: the count of its tables, two flags and the tables in their order.
The flags of a system are bit 0 `off`, bit 1 `ran` and bit 2 parked. A system is parked only inside a reload, so bit 2 is 0 in an image that a host takes. The flags of a match are bit 1 `lead_rows`. Bit 0 is 0.

## What stays out

`changed` of a match tells if its spans wait for the next publish. This is about the spans only.
After an apply, each span is written again. Thus `changed` is in neither the image nor the checksum.
The order of the tables of a match sets the order of the rows that a system walks, so it is state.

## The messages

The section 11 holds `message_used` and `messages_fresh`, then each message of the last call.
The take is a call of the host, so `messages_fresh` is 1 in each image. An apply refuses another value.
A message puts its head and its bytes, and zeros up to 8 bytes in place of the pad of the buffer.

## Functions

| Function | Result |
| --- | --- |
| `put_matched` | Puts the match of a system. |
| `put_system` | Puts one system. |
| `storage_image_systems` | Puts the section 10. |
| `storage_image_messages` | Puts the section 11. |
