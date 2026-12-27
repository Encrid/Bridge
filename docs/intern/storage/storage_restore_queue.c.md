# src/storage/storage_restore_queue.c

This file reads the queue of one module, for `docs/intern/storage/storage_restore_modules.c.md`.

## The checks

A queue must fit its room. Its marks must be in order and start at 0.
Each change must end inside the queue: `docs/intern/storage/storage_restore_change.c.md`.

Each mark must be at the start of a change. The walk of the changes counts the marks that it meets, and the count must equal the marks.
A mark inside a value lets the barrier read a change from bytes of a value, with a pointer and a size from the image.
The pass that checks grows the marks when the image or the world holds more. So the way back to the old world needs no memory. `docs/intern/storage/storage_read_room.c.md` tells what a refused room gives.

The header of a stopped module gets no publish after an image. So this file writes `changes_left`, and the shutdown of the module reads the room that is left.

## Functions

| Function | Result |
| --- | --- |
| `take_marks` | Grows the marks of a module, for those of the image and for its own. |
| `read_marks` | Reads the marks of a queue. |
| `walk_changes` | Reads each change of a queue. Gives the count of the marks at the start of a change. |
| `storage_restore_queue` | Reads a queue, change by change. |
