# src/storage/storage_restore_modules.c

This file reads the modules and their workers, the section 9 of an image: `docs/intern/storage/storage_image_modules.c.md`.

## The checks

The flags must hold no other bit, and bit 1 must be 0. `renewed` must equal the world.
The ids of a spawn block must fit its room, and each must be below `entities`.
A queue must fit its room. Its marks must be in order and start at 0.

Each change must end inside the queue: `docs/intern/storage/storage_restore_change.c.md`.
The pass that checks grows the marks when the image holds more.

## Functions

| Function | Result |
| --- | --- |
| `take_marks` | Grows the marks of a module. |
| `read_marks` | Reads the marks of a queue. |
| `read_queue` | Reads a queue, change by change. |
| `read_module` | Reads the values, the ids and the queue of one module. |
| `storage_restore_modules` | Reads the section 9. |
