# src/storage/storage_restore_systems.c

This file reads sections 10 and 11 of an image, which hold the systems and the messages: `docs/intern/storage/storage_image_systems.c.md`.

## The checks

The flags of a system must hold no other bit, and bit 2 must be 0. The flags of a match must hold only bit 1.
A reload parks the systems of a module only inside its call, so no system is parked when a host takes or applies an image.
The matched tables of a system are below `table_room`, and their count is at most that room plus 1.
A system without terms has no list of matches, so its count must be 0.
Only the pass that writes can check this: the systems take the order of the image only in that pass.

Only a count above that room gives the text about `[budget] tables`. Each other fault of a system breaks a rule of the systems, and the text says so.

The tables are checked against their terms after the write: `docs/intern/storage/storage_check_tables.c.md`.
Each message must end inside `message_used`. It must name a message type and hold its size.
An unload marks the messages of its types as gone, with the id `UINT32_MAX`, until the next phase. A gone message can hold any size.

## Functions

| Function | Result |
| --- | --- |
| `read_matched` | Reads the tables that a system matches. |
| `read_system` | Reads the values of one system. |
| `storage_restore_systems` | Reads the section 10. |
| `read_message` | Reads one message. Gives its length, or 0 after a refusal. |
| `storage_restore_messages` | Reads the section 11. |
